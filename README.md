# MiniLS

Trabajo práctico de INF-325 Sistemas Operativos, Universidad Católica del Maule.

Integrantes: Catalina Ibañez y Daniel Navarrete

`minils` es una herramienta de consola que lista archivos, directorios y enlaces de Linux mostrando sus metadatos (tipo, permisos, UID, GID, i-nodo, enlaces duros, tamaño, fecha de modificación y ruta). Permite recorrer, filtrar y ordenar los resultados.

## Archivos

- `minils.c`: código fuente (un solo archivo).
- `README.md`: este archivo.
- Informe PDF con la explicación del código, la tabla de pruebas y las respuestas a las preguntas.

## Compilación

Comando exacto:

```bash
gcc -std=c11 -D_POSIX_C_SOURCE=200809L minils.c -o minils
```

Genera el ejecutable `minils`. Compila sin advertencias con `-Wall -Wextra`.

## Uso

```
./minils [--recursivo] [--tipo f|d|l] [--min-tamano N] [--orden nombre|tamano] RUTA
./minils --ayuda
```

| Opción | Qué hace |
|---|---|
| (sin opciones) | Lista el contenido inmediato de un directorio, ordenado por ruta. |
| `--recursivo` | Incluye lo que hay dentro de los subdirectorios. Nunca entra por enlaces simbólicos. |
| `--tipo f\|d\|l` | Muestra solo archivos (`f`), directorios (`d`) o enlaces (`l`). |
| `--min-tamano N` | Muestra solo las entradas con `st_size` mayor o igual a N bytes. |
| `--orden nombre` | Ordena por ruta (orden por defecto). |
| `--orden tamano` | Ordena por tamaño descendente; los empates se resuelven por ruta. |
| `--ayuda` | Muestra la ayuda. |

Las opciones se pueden combinar entre sí.

## Ejemplos

```bash
./minils ./datos
./minils --recursivo ./datos
./minils --recursivo --tipo f --min-tamano 1024 ./datos
./minils --orden tamano ./datos
./minils --tipo l ./datos
```

## Salida

Cada entrada va en una línea, con estas columnas:

```
TIPO PERMISOS  UID  GID  INODO  ENLACES BYTES  MODIFICACION  RUTA
```

Los enlaces simbólicos muestran su destino después de `->`. Al final se imprime un resumen con el total de entradas mostradas, la cantidad por tipo y la suma de `st_size` de los archivos regulares mostrados. Esa suma no es el espacio físico ocupado.

Tipos: `f` archivo regular, `d` directorio, `l` enlace simbólico, `o` otro.

## Errores y código de salida

- Los errores se informan por `stderr` con la ruta y la causa.
- Si un directorio no se puede abrir (por ejemplo `sin_acceso`) o un archivo desaparece durante el recorrido, el programa sigue con las demás entradas y termina con código 1.
- Termina con código 0 si no hubo errores, incluso cuando el resultado está vacío.
- Se rechazan con código 1 las opciones desconocidas, los tamaños inválidos, los tipos u órdenes inválidos, más de una ruta y las rutas iniciales que no existen.

## Pruebas

El escenario de prueba se crea con el script entregado y se ejecuta como usuario normal:

```bash
D=$(sh preparar_pruebas.sh)
./minils --recursivo "$D"; echo "codigo: $?"
```

Al terminar, para poder borrar la carpeta de prueba hay que restaurar el acceso:

```bash
chmod 700 "$D/sin_acceso"
```

Para revisar errores de memoria se puede compilar con:

```bash
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -g -fsanitize=address,undefined minils.c -o minils_asan
```

## Restricciones cumplidas

El programa solo usa funciones de C y de Linux (`opendir`, `readdir`, `closedir`, `lstat`, `readlink`, `localtime_r`, `strftime`, `qsort`, `realloc`). No usa `system()`, `popen()`, la familia `exec*()` ni `posix_spawn()`.
