/*
  Trabajo Final Sistemas Operativos - MiniLS
  Integrantes: Catalina Ibañez y Daniel Navarrete
*/

#include <stdio.h>
#include <string.h>
#include <dirent.h>   // para opendir, readdir y closedir
#include <errno.h>    // para errno con eso sabemos si falló algo
#include <sys/stat.h> // para lstat y struct stat que los necesitamos para los datos de los archivos
#include <time.h>      // para localtime_r y strftime
#include <unistd.h>    // para readlink que sirve para ver donde es que apunta un enlace
#include <stdlib.h>    // para realloc, free, qsort y exit

// Ficha con todos los datos de una entrada (archivo, carpeta o enlace)
// la usamos para guardar todo primero y despues ordenarlo
struct Entradita {
    char tipo;                 // f, d, l u o (que son los unicos tipos que vemos)
    char permisos[10];         // tomé como ejemplo algo estilo rw-r--r es por eso la cantidad que destiné
    unsigned int uid;          // numero del dueño
    unsigned int gid;          // numero del grupito
    unsigned long inodo;       // numero de i-nodo
    unsigned long enlaces;     // guardamos la cantidad de enlaces duros
    long long bytes;           // tamaño (el size)
    char fecha[20];            // formato fecha por ejemplo 2026-12-05
    char ruta[4096];           // la ruta completa
    char destino[4096];        // a donde apunta exactamente
};

// la lista de entraditas (global para poder usarla en cualquier funcion)
struct Entradita *lista_entraditas = NULL;  // parte vacia
int cantidad_entraditas = 0;                // cuantas fichas hay guardadas
int espacio_lista = 0;                      // cuantas fichas caben ahora

// opciones globales para que la funcion recursiva las pueda usar
int opcion_recursivo = 0;               // 1 si escribieron --recursivo
char opcion_tipo = 0;                   // 'f', 'd' o 'l', y 0 = todos
int opcion_hay_minimo = 0;              // 1 si escribieron --min-tamano
unsigned long long opcion_minimo = 0;   // el N de --min-tamano
int opcion_orden_tamano = 0;            // 1 si escribieron --orden tamano

// pasa a 1 si hubo cualquier error (el codigo de salida depende de esto)
int hubo_error = 0;

// Esta funcion agrega una entradita al final de la lista
// si la lista esta llena, la agranda al doble
void agregar_entradita(struct Entradita nueva_entradita) {

    if (cantidad_entraditas == espacio_lista) {
        int nuevo_espacio;
        if (espacio_lista == 0) {
            nuevo_espacio = 21;              // vamos a partir con 21 por primera vez la verdad podiamos elegir cualquier numero y este encontramos que era una buena opción
        } else {
            nuevo_espacio = espacio_lista * 2;
        }

        struct Entradita *lista_agrandada =
            realloc(lista_entraditas, nuevo_espacio * sizeof(struct Entradita));

        // si no hay memoria directamente no podemos seguir
        if (lista_agrandada == NULL) {
            fprintf(stderr, "Error: no hay memoria suficiente\n");
            free(lista_entraditas);
            exit(1);
        }

        lista_entraditas = lista_agrandada;
        espacio_lista = nuevo_espacio;
    }

    // guardamos la "entradita" en el siguiente lugar disponible
    lista_entraditas[cantidad_entraditas] = nueva_entradita;
    cantidad_entraditas++;
}

// Esta funcion muestra una entradita en una sola linea
// ocupamos el formato %-numero que es ocupar espacios asi queda todo alineado
void mostrar_entradita(struct Entradita una_entradita) {
    printf("%-4c %-9s %-5u %-5u %-9lu %-7lu %-8lld %-19s %s",
           una_entradita.tipo,
           una_entradita.permisos,
           una_entradita.uid,
           una_entradita.gid,
           una_entradita.inodo,
           una_entradita.enlaces,
           una_entradita.bytes,
           una_entradita.fecha,
           una_entradita.ruta);

    // si efectivamente se cumple que sea enlace mostramos donde es que apunta
    if (una_entradita.tipo == 'l') {
        printf(" -> %s", una_entradita.destino);
    }

    printf("\n");
}

// la logica que usamos es que si hay una a primero es negativo, 0 significa iguales y positivo si efectivamente va despues
int comparar_por_ruta(const void *a, const void *b) {
    const struct Entradita *primera = a;
    const struct Entradita *segunda = b;
    return strcmp(primera->ruta, segunda->ruta);
}

// orden por tamaño de mas grande a mas chico
// si pesan lo mismo, desempatamos por la ruta (igual que comparar_por_ruta)
int comparar_por_tamano(const void *a, const void *b) {
    const struct Entradita *primera = a;
    const struct Entradita *segunda = b;
    if (primera->bytes > segunda->bytes) return -1;   // la mas grande va antes
    if (primera->bytes < segunda->bytes) return 1;    // la mas chica va despues
    return strcmp(primera->ruta, segunda->ruta);      // empate: por ruta
}

// lo sacamos de la seccion 3 del enunciado
void mostrar_ayuda() {
    printf("Uso:\n");
    printf("  ./minils [--recursivo] [--tipo f|d|l] [--min-tamano N]\n");
    printf("           [--orden nombre|tamano] RUTA\n");
    printf("  ./minils --ayuda\n");
    printf("\n");
    printf("Opciones:\n");
    printf("  --recursivo        muestra tambien lo que hay dentro de las subcarpetas\n");
    printf("  --tipo f|d|l       muestra solo archivos (f), directorios (d) o enlaces (l)\n");
    printf("  --min-tamano N     muestra solo lo que pese N bytes o mas\n");
    printf("  --orden nombre     ordena por ruta (es el orden normal)\n");
    printf("  --orden tamano     ordena de mas grande a mas chico\n");
    printf("  --ayuda            muestra esta ayuda\n");
}

// Esta funcion arma el texto de permisos
void armar_permisos(mode_t modo, char permisos[10]) {
    strcpy(permisos, "---------");

    // usuario
    if (modo & S_IRUSR) permisos[0] = 'r';
    if (modo & S_IWUSR) permisos[1] = 'w';
    if (modo & S_IXUSR) permisos[2] = 'x';

    // grupo
    if (modo & S_IRGRP) permisos[3] = 'r';
    if (modo & S_IWGRP) permisos[4] = 'w';
    if (modo & S_IXGRP) permisos[5] = 'x';

    // otros
    if (modo & S_IROTH) permisos[6] = 'r';
    if (modo & S_IWOTH) permisos[7] = 'w';
    if (modo & S_IXOTH) permisos[8] = 'x';
}

// Esta funcion revisa que el texto de --min-tamano sea un numero valido
// devuelve 1 si esta bien (y deja el numero en "resultado") o 0 si esta mal
int leer_tamano(const char *texto, unsigned long long *resultado) {
    // tiene que empezar con un digito: asi rechazamos negativos, "+5" y texto vacio
    if (texto[0] < '0' || texto[0] > '9') {
        return 0;
    }
    char *fin;
    errno = 0;
    unsigned long long valor = strtoull(texto, &fin, 10);
    // si el numero es demasiado grande (ERANGE) o sobran letras despues (ej: 12abc), esta mal
    if (errno == ERANGE || *fin != '\0') {
        return 0;
    }
    *resultado = valor;
    return 1;
}

// Arma la entradita de "ruta" con sus datos y la guarda SOLO si pasa los filtros.
// Esto no decide si se baja a un subdirectorio, eso se decide aparte.
void procesar_entrada(const char *ruta, const struct stat *datos) {

    // vemos de que tipo es lo que tenemos
    char tipo;
    if (S_ISREG(datos->st_mode)) {
        tipo = 'f';   // archivo comun
    } else if (S_ISDIR(datos->st_mode)) {
        tipo = 'd';   // directorio (viene siendo una carpeta)
    } else if (S_ISLNK(datos->st_mode)) {
        tipo = 'l';   // enlace simbolico
    } else {
        tipo = 'o';   // cualquier otro tipo
    }

    // filtros: si no pasa, no se guarda (pero la recursion no se ve afectada)
    if (opcion_tipo != 0 && tipo != opcion_tipo) {
        return;
    }
    if (opcion_hay_minimo && (unsigned long long)datos->st_size < opcion_minimo) {
        return;
    }

    // llenamos una entradita con todos los datos exactamente
    struct Entradita nueva_entradita;
    nueva_entradita.tipo = tipo;

    // armamos el texto de permisos
    armar_permisos(datos->st_mode, nueva_entradita.permisos);

    nueva_entradita.uid = datos->st_uid;
    nueva_entradita.gid = datos->st_gid;
    nueva_entradita.inodo = datos->st_ino;
    nueva_entradita.enlaces = datos->st_nlink;
    nueva_entradita.bytes = datos->st_size;

    // armamos la fecha de modificacion
    struct tm fecha_separada;
    localtime_r(&datos->st_mtime, &fecha_separada);
    strftime(nueva_entradita.fecha, sizeof(nueva_entradita.fecha),
             "%Y-%m-%d %H:%M:%S", &fecha_separada);

    // la ruta ya viene revisada (cabe en 4096)
    strcpy(nueva_entradita.ruta, ruta);

    // si es un enlace simbolico vamos a ver donde apunta
    nueva_entradita.destino[0] = '\0';
    if (tipo == 'l') {
        ssize_t largo = readlink(ruta, nueva_entradita.destino,
                                 sizeof(nueva_entradita.destino) - 1);
        if (largo == -1) {
            // error como para ver  si es que no se puede leer el destino
            fprintf(stderr, "Error: no se pudo leer el enlace %s: %s\n",
                    ruta, strerror(errno));
            nueva_entradita.destino[0] = '\0';
            hubo_error = 1;
        } else if ((size_t)largo >= sizeof(nueva_entradita.destino) - 1) {
            // si lleno todo el espacio, puede que el destino se haya cortado (truncado)
            fprintf(stderr, "Error: destino del enlace %s truncado\n", ruta);
            nueva_entradita.destino[largo] = '\0';
            hubo_error = 1;
        } else {
            // tenemos que poner manual el /0 final porque readlink no lo pone
            nueva_entradita.destino[largo] = '\0';
        }
    }

    // y la guardamos en la lista
    agregar_entradita(nueva_entradita);
}

// Recorre un directorio. Si hay --recursivo baja solo por directorios REALES
// (el lstat no sigue enlaces, asi que un enlace a carpeta sale como 'l' y no se recorre)
void recorrer_directorio(const char *ruta_dir) {

    // abrimos la carpeta que nos pasaron
    DIR *carpeta = opendir(ruta_dir);

    // si no se pudo abrir, mostramos el error y seguimos con lo demas (no terminamos)
    if (carpeta == NULL) {
        fprintf(stderr, "Error: no se pudo abrir %s: %s\n", ruta_dir, strerror(errno));
        hubo_error = 1;
        return;
    }

    // si la ruta ya termina en '/', no agregamos otra para no tener "dir//archivo"
    size_t largo_dir = strlen(ruta_dir);
    int termina_en_barra = (largo_dir > 0 && ruta_dir[largo_dir - 1] == '/');

    // guardamos lo que  vamos leyendo de la carpeta
    struct dirent *entrada;

    // leemos 1 po 1 las cosas hasta que este null osea no quede mas
    while ((entrada = readdir(carpeta)) != NULL) {

        char *nombre_ahora = entrada->d_name;

        // vamos a saltar . y .. porque tenemos que hacer que no se muestren
        if (strcmp(nombre_ahora, ".") == 0 || strcmp(nombre_ahora, "..") == 0) {
            continue;
        }

        // armamos la ruta completa del estilo: carpeta/nombre
        char ruta_completa[4096];
        int escrito = snprintf(ruta_completa, sizeof(ruta_completa), "%s%s%s",
                               ruta_dir, termina_en_barra ? "" : "/", nombre_ahora);
        // si la ruta no cabe en 4096, avisamos y seguimos con la siguiente
        if (escrito < 0 || (size_t)escrito >= sizeof(ruta_completa)) {
            fprintf(stderr, "Error: ruta demasiado larga en %s\n", ruta_dir);
            hubo_error = 1;
            continue;
        }

        // le pedimos al sistema los datos de esta cosa
        struct stat datos;
        if (lstat(ruta_completa, &datos) == -1) {
            fprintf(stderr, "Error: no se pudo leer %s: %s\n",
                    ruta_completa, strerror(errno));
            hubo_error = 1;
            continue;   // seguimos con la siguiente
        }

        // armamos su entradita (y se guarda solo si pasa los filtros)
        procesar_entrada(ruta_completa, &datos);

        // bajar a subcarpetas, sin importar los filtros
        // la funcion se llama a si misma con la subcarpeta (eso es la recursividad)
        if (opcion_recursivo && S_ISDIR(datos.st_mode)) {
            recorrer_directorio(ruta_completa);
        }
    }

    // acabamos cerrando la carpeta cuando terminemos
    closedir(carpeta);
}

int main(int argc, char *argv[]) {
    // aqui vamos a guardar la ruta cuando la vayamos a encontrar
    char *ruta_encontrada = NULL;

    // vamos a partir con i=1 porque con 0 lee el nombre del programa
    for (int i = 1; i < argc; i++) {

        char *palabra_ahora = argv[i];

        // si la palabra es --ayuda vamos a mostrar la función que habiamos hecho
        if (strcmp(palabra_ahora, "--ayuda") == 0) {
            mostrar_ayuda();
            return 0;
        }
        // --recursivo: solo guardamos que lo pidieron
        else if (strcmp(palabra_ahora, "--recursivo") == 0) {
            opcion_recursivo = 1;
        }
        // --tipo X: X esta en la palabra siguiente y tiene que ser f, d o l
        else if (strcmp(palabra_ahora, "--tipo") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --tipo necesita un valor (f, d o l)\n");
                return 1;
            }
            i++;   // saltamos a la palabra siguiente (el valor)
            if (strcmp(argv[i], "f") != 0 && strcmp(argv[i], "d") != 0 &&
                strcmp(argv[i], "l") != 0) {
                fprintf(stderr, "Error: tipo invalido '%s' (use f, d o l)\n", argv[i]);
                return 1;
            }
            opcion_tipo = argv[i][0];
        }
        // --min-tamano N: N tiene que ser un entero no negativo
        else if (strcmp(palabra_ahora, "--min-tamano") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --min-tamano necesita un valor numerico\n");
                return 1;
            }
            i++;
            if (!leer_tamano(argv[i], &opcion_minimo)) {
                fprintf(stderr, "Error: tamano invalido '%s' (debe ser un entero no negativo)\n",
                        argv[i]);
                return 1;
            }
            opcion_hay_minimo = 1;
        }
        // --orden X: X tiene que ser nombre o tamano
        else if (strcmp(palabra_ahora, "--orden") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --orden necesita un valor (nombre o tamano)\n");
                return 1;
            }
            i++;
            if (strcmp(argv[i], "nombre") == 0) {
                opcion_orden_tamano = 0;
            } else if (strcmp(argv[i], "tamano") == 0) {
                opcion_orden_tamano = 1;
            } else {
                fprintf(stderr, "Error: orden invalido '%s' (use nombre o tamano)\n", argv[i]);
                return 1;
            }
        }
        // caso 2: empieza con guion pero directamente no lo conocemos
        else if (palabra_ahora[0] == '-') {
            fprintf(stderr, "Error: no conozco la opcion %s\n", palabra_ahora);
            return 1;
        }
        // el ultimo caso es para cuando  no empieza con guion, entonces es una ruta
        else {
            // si ya habiamos encontrado una ruta antes, es un error
            if (ruta_encontrada != NULL) {
                fprintf(stderr, "Error: solo se puede poner una ruta\n");
                return 1;
            }
            ruta_encontrada = palabra_ahora;
        }
    }

    // si terminamos de revisar y no hubo ruta, es un error
    if (ruta_encontrada == NULL) {
        fprintf(stderr, "Error: falta la ruta. Use ./minils --ayuda\n");
        return 1;
    }

    // si la ruta es demasiado larga no cabe en nuestras entraditas
    if (strlen(ruta_encontrada) >= 4096) {
        fprintf(stderr, "Error: la ruta es demasiado larga\n");
        return 1;
    }

    // revisamos la ruta inicial con lstat (si es un enlace, se inspecciona el enlace)
    struct stat datos_inicial;
    if (lstat(ruta_encontrada, &datos_inicial) == -1) {
        fprintf(stderr, "Error: no se pudo leer %s: %s\n",
                ruta_encontrada, strerror(errno));
        return 1;
    }

    if (S_ISDIR(datos_inicial.st_mode)) {
        // directorio: listamos su contenido (sin incluirlo a el)
        recorrer_directorio(ruta_encontrada);
    } else {
        // archivo, enlace u otro: mostramos solo esa entrada si cumple los filtros
        procesar_entrada(ruta_encontrada, &datos_inicial);
    }

    // ordenamos la lista segun la opcion: por ruta (normal) o por tamaño
    if (cantidad_entraditas > 0) {
        qsort(lista_entraditas, cantidad_entraditas, sizeof(struct Entradita),
              opcion_orden_tamano ? comparar_por_tamano : comparar_por_ruta);
    }

    // encabezado que deben llevar las columnas
    printf("%-4s %-9s %-5s %-5s %-9s %-7s %-8s %-19s %s\n",
           "TIPO", "PERMISOS", "UID", "GID", "INODO", "ENLACES", "BYTES", "MODIFICACION", "RUTA");

    // contadores para el resumen
    int total_f = 0, total_d = 0, total_l = 0, total_o = 0;
    long long suma_bytes_f = 0;   // solo se suman los archivos regulares mostrados

    // ahora que tenemos todo guardado vamos a mostrar la lista
    for (int i = 0; i < cantidad_entraditas; i++) {
        mostrar_entradita(lista_entraditas[i]);

        // y de paso contamos cada tipo para el resumen
        char t = lista_entraditas[i].tipo;
        if (t == 'f') {
            total_f++;
            suma_bytes_f += lista_entraditas[i].bytes;
        } else if (t == 'd') {
            total_d++;
        } else if (t == 'l') {
            total_l++;
        } else {
            total_o++;
        }
    }

    // resumen de lo que se mostro
    printf("\nResumen:\n");
    printf("Entradas mostradas: %d\n", cantidad_entraditas);
    printf("Archivos regulares: %d\n", total_f);
    printf("Directorios: %d\n", total_d);
    printf("Enlaces simbolicos: %d\n", total_l);
    printf("Otros: %d\n", total_o);
    printf("Bytes de archivos regulares: %lld\n", suma_bytes_f);

    // finalmente liberamos la memoria de la lista
    free(lista_entraditas);

    // distinto de cero si hubo algun error durante el recorrido
    return hubo_error ? 1 : 0;
}
