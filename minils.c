/*
  Trabajo Final Sistemas Operativos - MiniLS
  Integrantes: Catalina Ibañez y Daniel Navarrete
*/

#include <stdio.h>
#include <string.h>
#include <dirent.h>   // para opendir, readdir y closedir
#include <errno.h>    // para errno con eso sabemos si falló algo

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

    // leemos 1 po 1 las cosas hasta que este null osea no quede mas
    while ((entrada = readdir(carpeta)) != NULL) {

        char *nombre_ahora = entrada->d_name;

        // vamos a saltar . y .. porque tenemos que hacer que no se muestren
        if (strcmp(nombre_ahora, ".") == 0 || strcmp(nombre_ahora, "..") == 0) {
            continue;
        }

        // mostramos la ruta completa del estilo: carpeta/nombre
        printf("%s/%s\n", ruta_encontrada, nombre_ahora);
    }

    // acabamos cerrando la carpeta cuando terminemos
    closedir(carpeta);
    return 0;
}
