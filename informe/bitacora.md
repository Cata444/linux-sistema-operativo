# Bitácora de como fuimos trabajando con MINILS

## Comienzo: leer los argumentos y mostrar la ayuda

- Partimos viendo la sección 3, debiamos ver cual era el formato que
teniamos que usar para el programa, porque así sabiamos que debia mostrar
la futura función que teniamos que crear
- La siguiente misión fue hacer que el programa recorriera argv con un solo for
de la posicion 1 porque ocurrpia que en la posición 0 estaba el nombre del programa
- Quisimos separarlos en tres casos exactamente: si la palabra viene siendo --ayuda, si empieza
con un guion (que es una opción desconocida) o si es la ruta como tal
- los errores los mostramos con fprint(stderr,.....) y terminamos con el return 1
eso fue una decisión que tomamos porque el enunciado nos dice que debemos informar errores por stderr
y terminar con codigo que sea distinto de 0
- por último probamos: --ayuda, una ruta nada mas, sin ruta, opción que no existe y dos rutas.

