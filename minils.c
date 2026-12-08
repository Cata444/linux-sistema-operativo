/*
  Trabajo Final Sistemas Operativos - MiniLS
  Integrantes: Catalina Ibañez y Daniel Navarrete
*/

#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>

struct Entradita {
    char tipo;
    char permisos[10];
    unsigned int uid;
    unsigned int gid;
    unsigned long inodo;
    unsigned long enlaces;
    long long bytes;
    char fecha[20];
    char ruta[4096];
    char destino[4096];
};

struct Entradita *lista_entraditas = NULL;
int cantidad_entraditas = 0;
int espacio_lista = 0;

// opciones globales para que la funcion recursiva las pueda usar
int opcion_recursivo = 0;
char opcion_tipo = 0;                 // 0 = todos
int opcion_hay_minimo = 0;
unsigned long long opcion_minimo = 0;
int opcion_orden_tamano = 0;

// pasa a 1 si hubo cualquier error (el codigo de salida depende de esto)
int hubo_error = 0;

void agregar_entradita(struct Entradita nueva_entradita) {
    if (cantidad_entraditas == espacio_lista) {
        int nuevo_espacio;
        if (espacio_lista == 0) {
            nuevo_espacio = 21;
        } else {
            nuevo_espacio = espacio_lista * 2;
        }

        struct Entradita *lista_agrandada =
            realloc(lista_entraditas, nuevo_espacio * sizeof(struct Entradita));

        if (lista_agrandada == NULL) {
            fprintf(stderr, "Error: no hay memoria suficiente\n");
            free(lista_entraditas);
            exit(1);
        }

        lista_entraditas = lista_agrandada;
        espacio_lista = nuevo_espacio;
    }

    lista_entraditas[cantidad_entraditas] = nueva_entradita;
    cantidad_entraditas++;
}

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

    if (una_entradita.tipo == 'l') {
        printf(" -> %s", una_entradita.destino);
    }

    printf("\n");
}

// orden por ruta (strcmp)
int comparar_por_ruta(const void *a, const void *b) {
    const struct Entradita *primera = a;
    const struct Entradita *segunda = b;
    return strcmp(primera->ruta, segunda->ruta);
}

// orden por tamano descendente, si empatan se desempata por ruta ascendente
int comparar_por_tamano(const void *a, const void *b) {
    const struct Entradita *primera = a;
    const struct Entradita *segunda = b;
    if (primera->bytes > segunda->bytes) return -1;
    if (primera->bytes < segunda->bytes) return 1;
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

void armar_permisos(mode_t modo, char permisos[10]) {
    strcpy(permisos, "---------");

    if (modo & S_IRUSR) permisos[0] = 'r';
    if (modo & S_IWUSR) permisos[1] = 'w';
    if (modo & S_IXUSR) permisos[2] = 'x';

    if (modo & S_IRGRP) permisos[3] = 'r';
    if (modo & S_IWGRP) permisos[4] = 'w';
    if (modo & S_IXGRP) permisos[5] = 'x';

    if (modo & S_IROTH) permisos[6] = 'r';
    if (modo & S_IWOTH) permisos[7] = 'w';
    if (modo & S_IXOTH) permisos[8] = 'x';
}

int leer_tamano(const char *texto, unsigned long long *resultado) {
    if (texto[0] < '0' || texto[0] > '9') {
        return 0;
    }
    char *fin;
    errno = 0;
    unsigned long long valor = strtoull(texto, &fin, 10);
    if (errno == ERANGE || *fin != '\0') {
        return 0;
    }
    *resultado = valor;
    return 1;
}

// Arma la entradita de "ruta" con sus datos y la guarda SOLO si pasa los filtros.
// Esto no decide si se baja a un subdirectorio, eso se decide aparte.
void procesar_entrada(const char *ruta, const struct stat *datos) {
    char tipo;
    if (S_ISREG(datos->st_mode)) {
        tipo = 'f';
    } else if (S_ISDIR(datos->st_mode)) {
        tipo = 'd';
    } else if (S_ISLNK(datos->st_mode)) {
        tipo = 'l';
    } else {
        tipo = 'o';
    }

    // filtros: si no pasa, no se guarda (pero la recursion no se ve afectada)
    if (opcion_tipo != 0 && tipo != opcion_tipo) {
        return;
    }
    if (opcion_hay_minimo && (unsigned long long)datos->st_size < opcion_minimo) {
        return;
    }

    struct Entradita nueva_entradita;
    nueva_entradita.tipo = tipo;
    armar_permisos(datos->st_mode, nueva_entradita.permisos);
    nueva_entradita.uid = datos->st_uid;
    nueva_entradita.gid = datos->st_gid;
    nueva_entradita.inodo = datos->st_ino;
    nueva_entradita.enlaces = datos->st_nlink;
    nueva_entradita.bytes = datos->st_size;

    struct tm fecha_separada;
    localtime_r(&datos->st_mtime, &fecha_separada);
    strftime(nueva_entradita.fecha, sizeof(nueva_entradita.fecha),
             "%Y-%m-%d %H:%M:%S", &fecha_separada);

    // la ruta ya viene revisada (cabe en 4096)
    strcpy(nueva_entradita.ruta, ruta);

    nueva_entradita.destino[0] = '\0';
    if (tipo == 'l') {
        ssize_t largo = readlink(ruta, nueva_entradita.destino,
                                 sizeof(nueva_entradita.destino) - 1);
        if (largo == -1) {
            fprintf(stderr, "Error: no se pudo leer el enlace %s: %s\n",
                    ruta, strerror(errno));
            nueva_entradita.destino[0] = '\0';
            hubo_error = 1;
        } else if ((size_t)largo >= sizeof(nueva_entradita.destino) - 1) {
            // pudo haberse truncado
            fprintf(stderr, "Error: destino del enlace %s truncado\n", ruta);
            nueva_entradita.destino[largo] = '\0';
            hubo_error = 1;
        } else {
            nueva_entradita.destino[largo] = '\0';
        }
    }

    agregar_entradita(nueva_entradita);
}

// Recorre un directorio. Si hay --recursivo baja solo por directorios REALES
// (el lstat no sigue enlaces, asi que un enlace a carpeta sale como 'l' y no se recorre)
void recorrer_directorio(const char *ruta_dir) {
    DIR *carpeta = opendir(ruta_dir);
    if (carpeta == NULL) {
        fprintf(stderr, "Error: no se pudo abrir %s: %s\n", ruta_dir, strerror(errno));
        hubo_error = 1;
        return;
    }

    // si la ruta ya termina en '/', no agregamos otra para no tener "dir//archivo"
    size_t largo_dir = strlen(ruta_dir);
    int termina_en_barra = (largo_dir > 0 && ruta_dir[largo_dir - 1] == '/');

    struct dirent *entrada;
    while ((entrada = readdir(carpeta)) != NULL) {
        char *nombre_ahora = entrada->d_name;

        if (strcmp(nombre_ahora, ".") == 0 || strcmp(nombre_ahora, "..") == 0) {
            continue;
        }

        char ruta_completa[4096];
        int escrito = snprintf(ruta_completa, sizeof(ruta_completa), "%s%s%s",
                               ruta_dir, termina_en_barra ? "" : "/", nombre_ahora);
        if (escrito < 0 || (size_t)escrito >= sizeof(ruta_completa)) {
            fprintf(stderr, "Error: ruta demasiado larga en %s\n", ruta_dir);
            hubo_error = 1;
            continue;
        }

        struct stat datos;
        if (lstat(ruta_completa, &datos) == -1) {
            fprintf(stderr, "Error: no se pudo leer %s: %s\n",
                    ruta_completa, strerror(errno));
            hubo_error = 1;
            continue;
        }

        procesar_entrada(ruta_completa, &datos);

        // bajar a subcarpetas, sin importar los filtros
        if (opcion_recursivo && S_ISDIR(datos.st_mode)) {
            recorrer_directorio(ruta_completa);
        }
    }

    closedir(carpeta);
}

int main(int argc, char *argv[]) {
    char *ruta_encontrada = NULL;

    for (int i = 1; i < argc; i++) {

        char *palabra_ahora = argv[i];

        if (strcmp(palabra_ahora, "--ayuda") == 0) {
            mostrar_ayuda();
            return 0;
        }
        else if (strcmp(palabra_ahora, "--recursivo") == 0) {
            opcion_recursivo = 1;
        }
        else if (strcmp(palabra_ahora, "--tipo") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --tipo necesita un valor (f, d o l)\n");
                return 1;
            }
            i++;
            if (strcmp(argv[i], "f") != 0 && strcmp(argv[i], "d") != 0 &&
                strcmp(argv[i], "l") != 0) {
                fprintf(stderr, "Error: tipo invalido '%s' (use f, d o l)\n", argv[i]);
                return 1;
            }
            opcion_tipo = argv[i][0];
        }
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
        else if (palabra_ahora[0] == '-') {
            fprintf(stderr, "Error: no conozco la opcion %s\n", palabra_ahora);
            return 1;
        }
        else {
            if (ruta_encontrada != NULL) {
                fprintf(stderr, "Error: solo se puede poner una ruta\n");
                return 1;
            }
            ruta_encontrada = palabra_ahora;
        }
    }

    if (ruta_encontrada == NULL) {
        fprintf(stderr, "Error: falta la ruta. Use ./minils --ayuda\n");
        return 1;
    }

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

    // ordenamos segun la opcion
    if (cantidad_entraditas > 0) {
        qsort(lista_entraditas, cantidad_entraditas, sizeof(struct Entradita),
              opcion_orden_tamano ? comparar_por_tamano : comparar_por_ruta);
    }

    // encabezado y lista
    printf("%-4s %-9s %-5s %-5s %-9s %-7s %-8s %-19s %s\n",
           "TIPO", "PERMISOS", "UID", "GID", "INODO", "ENLACES", "BYTES", "MODIFICACION", "RUTA");

    int total_f = 0, total_d = 0, total_l = 0, total_o = 0;
    long long suma_bytes_f = 0;

    for (int i = 0; i < cantidad_entraditas; i++) {
        mostrar_entradita(lista_entraditas[i]);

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

    free(lista_entraditas);

    // distinto de cero si hubo algun error durante el recorrido
    return hubo_error ? 1 : 0;
}