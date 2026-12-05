/*
  Trabajo Final Sistemas Operativos - MiniLS
  Integrantes: Catalina Ibañez y Daniel Navarrete
*/

#include <stdio.h>
#include <string.h>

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

    // vamos a partir con i=1 porque con 0 lee el nombre del programa
    for (int i = 1; i < argc; i++) {

        char *palabra_ahora = argv[i];

        // si la palabra es --ayuda vamos a mostrar la función que habiamos hecho
        if (strcmp(palabra_ahora, "--ayuda") == 0) {
            mostrar_ayuda();
            return 0;
        }
    }

    // es directamente porque nadié escribió la consulta
    printf("No escribieron --ayuda\n");

    return 0;
}
