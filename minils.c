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

// lo sacamos de la seccion 3 del enunciado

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

// Esta funcion muestra una entradita en una solita linea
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

    // aqui vemos si es enlace, si cumple, mostramos exactamente donde apunta
    if (una_entradita.tipo == 'l') {
        printf(" -> %s", una_entradita.destino);
    }


    printf("\n");
}
    // guardamos la "entradita" en el siguiente lugar disponible
    lista_entraditas[cantidad_entraditas] = nueva_entradita;
    cantidad_entraditas++;
}

// Esta funcion muestra una entradita en una sola linea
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

        // por ahora solo mostramos la ruta que encontramos
        // abrimos la carpeta que nos pasaron
    DIR *carpeta = opendir(ruta_encontrada);

    // si no se pudo abrir, mostramos el error y terminamos
    if (carpeta == NULL) {
        fprintf(stderr, "Error: no se pudo abrir %s: %s\n",
                ruta_encontrada, strerror(errno));
        return 1;
    }

    // guardamos lo que  vamos leyendo de la carpeta
    struct dirent *entrada;
    // encabezado que deben llevar las columnas
     printf("%-4s %-9s %-5s %-5s %-9s %-7s %-8s %-19s %s\n",
           "TIPO", "PERMISOS", "UID", "GID", "INODO", "ENLACES", "BYTES", "MODIFICACION", "RUTA");
    // leemos 1 po 1 las cosas hasta que este null osea no quede mas
    while ((entrada = readdir(carpeta)) != NULL) {

        char *nombre_ahora = entrada->d_name;

        // vamos a saltar . y .. porque tenemos que hacer que no se muestren
        if (strcmp(nombre_ahora, ".") == 0 || strcmp(nombre_ahora, "..") == 0) {
            continue;
        }

        // mostramos la ruta completa del estilo: carpeta/nombre
        char ruta_completa[4096];
        snprintf(ruta_completa, sizeof(ruta_completa), "%s/%s",
                 ruta_encontrada, nombre_ahora);

        // le pedimos al sistema los datos de esta cosa
        struct stat datos;
        if (lstat(ruta_completa, &datos) == -1) {
            fprintf(stderr, "Error: no se pudo leer %s: %s\n",
                    ruta_completa, strerror(errno));
            continue;   // seguimos con la siguiente
        }

        // vemos de que tipo es lo que tenemos
        char tipo;
        if (S_ISREG(datos.st_mode)) {
            tipo = 'f';   // archivo comun
        } else if (S_ISDIR(datos.st_mode)) {
            tipo = 'd';   // directorio (viene siendo una carpeta) 
        } else if (S_ISLNK(datos.st_mode)) {
            tipo = 'l';   // enlace simbolico
        } else {
            tipo = 'o';   // cualquier otro tipo
        }
        // armamos el texto de permisos
        char permisos[10];
        armar_permisos(datos.st_mode, permisos);

        // armamos la fecha de modificacion
        struct tm fecha_separada;
        localtime_r(&datos.st_mtime, &fecha_separada);
        char fecha[20];
        strftime(fecha, sizeof(fecha), "%Y-%m-%d %H:%M:%S", &fecha_separada);
        // mostramos todos los datos, ocupamos el formato %-numero que es ocupar espacios asi queda todo alineado

        // si es un enlace simbolico vamos a ver donde apunta
        char destino[4096];
        destino[0] = '\0';

        if (tipo == 'l') {
            ssize_t largo = readlink(ruta_completa, destino, sizeof(destino) - 1);

            if (largo == -1) {
                // error como para ver  si es que no se puede leer el destino
                fprintf(stderr, "Error: no se pudo leer el enlace %s: %s\n",
                        ruta_completa, strerror(errno));
                destino[0] = '\0';
            } else {
                // tenemos que poner manual el /0 final porque readlink no lo pone
                destino[largo] = '\0';
            }
        }        
        // llenamos una entradita con todos los datos exactamente
        struct Entradita nueva_entradita;
        nueva_entradita.tipo = tipo;
        strcpy(nueva_entradita.permisos, permisos);
        nueva_entradita.uid = datos.st_uid;
        nueva_entradita.gid = datos.st_gid;
        nueva_entradita.inodo = datos.st_ino;
        nueva_entradita.enlaces = datos.st_nlink;
        nueva_entradita.bytes = datos.st_size;
        strcpy(nueva_entradita.fecha, fecha);
        strcpy(nueva_entradita.ruta, ruta_completa);
        strcpy(nueva_entradita.destino, destino);

        // y la guardamos en la lista nueva
        agregar_entradita(nueva_entradita);
}

    // acabamos cerrando la carpeta cuando terminemos
    closedir(carpeta);
    // ordenamos la lista por una ruta
    if (cantidad_entraditas > 0) {
        qsort(lista_entraditas, cantidad_entraditas,
              sizeof(struct Entradita), comparar_por_ruta);
    }
    // ahora que tenemos todo guardado vamos a mostrar la lista
    for (int i = 0; i < cantidad_entraditas; i++) {
        mostrar_entradita(lista_entraditas[i]);
    }

    // finalmente liberamos la memoria de la lista
    free(lista_entraditas);
return 0;
}
