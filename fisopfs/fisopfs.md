# fisop-fs

## Documentación de diseño

### Estructuras

Para la representación del sistema de archivos se utilizaron principalmente en dos structs y composición: `filesystem_t` y `inode_t`.

#### filesystem_t

Estructura que representa al superbloque del fs. Al utilizar arrays de tamaño fijo, los atributos de `filesystem_t` sirven de tablas de datos sobre los inodos; y los tamaños se definieron con constantes presentes en el header correspondiente.
Si bien todo tiene tamaño fijo dentro del struct, todo el tiempo fue almacenado en el heap; aplicando `malloc()` en su inicialización (`init`) para la reserva de memoria y `free()` en la posterior liberación de recursos (`destroy`).
Dentro de este struct se guardan:

- Los struct `inode_t`
- Vectores de distintos tipos de metadata según el tipo de inodo.
- A su vez, el contenido de los archivos del fs, como una tira de bytes representando los bloques de datos; también de tamaño fijo (`char[MAX_DATA_BLOCKS]`).

Con esta separación se logra un indexado más sencillo de directorios en este caso: el sistema permite directorios anidados hasta el límite `MAX_DIR_DEPTH definido`.

#### inode_t

Estructura que representa un inodo y la metadata que se decidió representar. Cada inodo se identifica con un entero `id`, y se los etiqueta con un booleano `used` para determinar si la posición de memoria está ocupada.
Entre otros atributos del struct, se guardan su nombre, campos de tiempo de acceso y modificación del inodo, modo de creación y tipo (definidos en un enum `filetype_t`).
Para esta implementación, se utilizó el `id` como índice de guardado de los otros vectores de metadata.
Otro campo importante es el entero `directory`, que guarda el `id` del directorio padre de un inodo. El inodo `root` como caso especial; tiene mismo `id` y `directory`.

### Cómo se encuentra un archivo dado un path

#### Búsqueda de un inodo por path

Otro tipo de clave-identificación de los inodos en las estructuras utilizadas es el nombre. Para cada inodo su path absoluto es almacenado, por lo que es único también (en un fs de verdad, no hay dos archivos con el mismo nombre aunque sean de distinto tipo).
Definida en `fs_utils.c`, la función `find_inode_by_path` permite encontrar un inodo recorriendo el vector de inodos presente en un `filesystem_t`. Para devolver el puntero a un `inode_t`, verifica que el inodo esté siendo usado y que el nombre coincida con el path.

#### Map de data de un archivo regular

Al estar separados inodo de contenido de archivo, para mapear la data de un inodo `FILETYPE_REG` el método más sencillo para indexar su bloque de datos es:

- Apuntar al array `all_data` del `filesystem_t`.
- Avanzar un offset definido por `id` y el tamaño máximo de un archivo `MAX_FILE_SIZE`.

        char *file_data = fs->all_data + (inode->id * MAX_FILE_SIZE);

#### Indexado de metadata de un inodo

Los arrays con metadata de cada tipo de inodo soportado conviven en el `struct filesystem_t`, y para relacionar los inodos con su información respectiva, se utiliza el mismo índice en el array `inodes` que en el correspondiete `*_data`.
Por ejemplo:

1. Se inicializa un inodo para un archivo regular (`FILETYPE_REG`) con un `id`.
2. En inodes, se guarda el inodo en la posición `inodes[i]`, siendo `i = id`.
3. En la misma inicialización, se identifica el tipo de inodo en set up y se agrega información al vector de metadata correspondiente: en este caso de ejemplo, `reg_data`.
4. Se carga información del archivo en la posición `reg_data[j]`, siendo `i = j = id`.

### Estructuras Auxiliares

#### reg_t

Estructura que guarda la metadata de inodos de tipo específico `regular file`. Sus campos particulares: `size` - tamaño (del contenido en los bloques de datos).

#### dir_t

Estructura que guarda la metadata de inodos de tipo específico directory. Sus campos particulares:

- `size` - tamaño (cantidad de inodos hijos)
- `children` - hijos (array de enteros que contiene los ids de los inodos hijos de un directorio)
- `depth` - profundidad (entero que representa a qué nivel se ubica un directorio anidado; para `root`: 0)

#### filetype_t

Enum con los tipos de inodos soportados por el fs, incluyendo un identificador de "no especificado" `FILETYPE_NOT_SPECIFIED`.

#### void *private_data

Si bien no es una estructura que se implementó en este fs, se utilizó el contexto provisto por la librería `fuse.h` para la abstracción y encapsulamiento del `filesystem_t` con respecto al resto de archivos fuente.
En cada operación se accedió al puntero almacenado en el contexto de FUSE (e inicializado en `init`) para no depender de variables globales (al menos para este fín).

    filesystem_t *fs = (filesystem_t *) fuse_get_context()->private_data;

:x: Quedó pendiente el cambio de firmas de las funciones definidas en `fs.c`. Estas deberían recibir un puntero a void (`void*`), para castear recién a `filesystem_t*`.

### Serialización

Para la serialización del sistema de archivos completos, sólo se hizo escritura y lectura de un "stream" (una tira de bytes) de tamaño fijo (`sizeof(filesystem_t)`).
El proceso de deserialización solo consistió en rellenar un `struct filesystem_t` desde el archivo. Para mantener la consistencia de los datos; al inicializar un fs vacío, se rellena un struct de ceros en toda la estructura. Se decidió esto por el tamaño "amigable" del trabajo práctico. De otra forma:

- El guardado hubiera implicado recorrer los inodos usados para almacenar.
- Al inicializarse, se debería haber parseado el stream de chars para recuperar los inodos existentes.

Se utilizaron las syscalls `write()` y `read()` para el guardado y reestablecimiento del struct, así como `open()` y `close()` para el archivo de persistencia.
Se serializó el fs en el archivo de persistencia en cada llamada a `flush` y en `destroy` antes de liberar los recursos.
La cadena con el nombre del archivo permaneció como una variable global en `fisopfs.c`, asignada en la función `main` antes de ejecutar el fs con `fuse_main`.

### Otros detalles de implementación

#### Tamaño del sistema de archivos

Con respecto a las especificaciones de espacio, el tamaño máximo de un archivo es `MAX_FILE_SIZE = 16384`, aproximadamente 16KB.
La cantidad de inodos permitidos es `MAX_INODES = 128` para este TP, ytomando en cuenta 1 archivo por inodo, se denota también la máxima cantidad de archivos o inodos soportados.
El espacio que van a ocupar todos los bloques de datos  soportados `MAX_DATA_BLOCKS`, va a ser de unos 2MB, cifra que se consideró razonable para este trabajo práctico.

#### Manejo de erorres, operaciones exitosas y debug

En las funciones de `fs.c`, para intentar procesar una operación dado un path se inicializa un entero que sirve de flag (o `errno`) para conocer los detalles del resultado de la operación.
Por ejemplo, para obtener un puntero con `fs_get_inode`, a ésta se le manda un entero por referencia para conocer detalles sobre el posible error al no obtener un puntero válido.
Estos detalles se imprimen por pantalla en las operaciones de `fisopfs.c` con `strerror(error_code)`, siendo `error_code` un entero negativo, en general. Se utilizaron los códigos de error definidos en `errno.h`.
Como casos especiales, para las operaciones sin valor de retorno como init o destroy, también se utilizaron enteros por referencia desde fisopfs.c para obtener detalles sobre los errores.
Por otro lado, las operaciones exitosas fueron verificadas con los punteros válidos y código de éxito `0` (también correcto para el contexto POSIX).
A su vez, se incluyeron algunos enteros por referencia en declaraciones de `fs.h` para verificar el resultado de algunas operaciones como `truncate` y `mkdir`:

    int fs_truncate(filesystem_t *fs, ..., int *old_size);
    int fs_create_directory(filesystem_t *fs, ..., int *new_inode_id, int *parent_inode_id);

#### Hard Links

Como comentario sobre los campos de un inodo, no se incluyó la cantidad de hard links que posee un inodo (`nlink` en `stat_t`) y se considera únicamente 1 para los archivos regulares (el que tiene su directorio padre) y dos para inodos directorios (los del directorio actual y el del padre).
Como no se agregó como campo especificado, sólo se muestran como literales en la información brindada por `getattr`, asignada al campo correspondiente en el `stat_t` de cada inodo:

    st->st_nlink = (inode->type == FILETYPE_DIR) ? 2 : 1;

#### Huso horario y ctime

No se modificaron las configuraciones por defecto de la librería `time.h`, por lo que el tiempo para las estadísticas (por ejemplo, al ejecutar `stat`) que se van a mostrar de los campos `mtime` y `atime` de un inodo va a estar 3 horas desfasado de la hora actual (UTC+0).
Por otro lado, no se modificó el campo `ctime` al cambiar el estado de un archivo en ningún momento. En las estadísticas sólo pueden apreciarse los cambios de tiempo de acceso y modificación (`atime` y `mtime`).

---

## Pruebas y salidas de ejemplo

### minitests.sh

Se agregó un script de bash a este directorio.
Es ejecutable con la instrucción test. Sólo fue probado dentro del entorno del contenedor de Docker. Por lo que se corre de la siguiente manera:

    > make
    > make docker-build
    > make docker-run
    > make test

Estas pruebas verifican la salida de los prints de debug y operación exitosa/fallida que se encuentran presentes en cada operación.
El script prueba la funcionalidad de:

- Inicialización y desmontaje del fs
- Lectura/Escritura/Truncamiento de archivos
- Creación de archivos y directorios
- Remoción de archivos y directorios

#### Salida de ejemplo esperada

    > make test
    bash minitests.sh
    ⏳ Esperando a que el FS se monte...
    ✅ FS montado correctamente
    Salida:
    holaa
    contenido
    contenido2
    probando
    probando2
    probando2
    probando3

    // [...] suites de tests y sus resultados

    🧹 FS desmontado correctamente


#### Visualización de tests

    ✅ test resultó exitoso


    ❌ test fallido

### Otras verificaciones de ejemplo

El trabajo cuenta con salidas por consola cuando se corre el fs en el foreground (con el flag `-f`), con distintos prefijos:

    [debug] informan la entrada a una función (llamada a una operación) y describen el flujo de llamadas ante cada comando ejecutado


    [nombre_de_operación] informan casos de operación exitosa (returning code 0) y los detalles disponibles


    [error] redirigidas a stderr, pero también presentes en la salida por consola; informan sobre un error en una operación y el mensaje asociado al tipo de error


#### utimens

    > /fisopfs/mountpoint/testdir# touch utimens_test
    > /fisopfs/mountpoint/testdir# ls
    utimens_test
    > /fisopfs/mountpoint/testdir# stat utimens_test 
    File: utimens_test
    Size: 0         	Blocks: 0          IO Block: 4096   regular empty file
    Device: 0,71	Inode: 5           Links: 1
    Access: (0644/-rw-r--r--)  Uid: (    0/    root)   Gid: (    0/    root)
    Access: 2025-06-15 21:59:28.000000000 +0000
    Modify: 2025-06-15 21:59:28.000000000 +0000
    Change: 1970-01-01 00:00:00.000000000 +0000
    Birth: -
    > /fisopfs/mountpoint/testdir# touch -t 202506112301 utimens_test 
    > /fisopfs/mountpoint/testdir# stat utimens_test 
    File: utimens_test
    Size: 0         	Blocks: 0          IO Block: 4096   regular empty file
    Device: 0,71	Inode: 5           Links: 1
    Access: (0644/-rw-r--r--)  Uid: (    0/    root)   Gid: (    0/    root)
    Access: 2025-06-11 23:01:00.000000000 +0000
    Modify: 2025-06-11 23:01:00.000000000 +0000
    Change: 1970-01-01 00:00:00.000000000 +0000
    Birth: -

#### flush / getattr / readdir

En la consola secundaria:

    > /fisopfs/mountpoint/testdir# touch test1
    > /fisopfs/mountpoint/testdir# touch test2
    > /fisopfs/mountpoint/testdir# touch test3
    > /fisopfs/mountpoint/testdir# touch test4
    > /fisopfs/mountpoint/testdir# mkdir dir1
    > /fisopfs/mountpoint/testdir# mkdir dir2
    > /fisopfs/mountpoint/testdir# touch dir1/test5inside
    > /fisopfs/mountpoint/testdir# touch dir2/test6inside
    > /fisopfs/mountpoint/testdir# touch dir1/test7inside
    > /fisopfs/mountpoint/testdir# ls
    dir1  dir2  test1  test2  test3  test4
    > /fisopfs/mountpoint/testdir# ls dir1
    test5inside  test7inside
    > /fisopfs/mountpoint/testdir# ls dir2
    test6inside

En la consola de ejecución:

    ...
    // en la otra consola: touch dir1/test7inside
    ...
    [debug] fisopfs_getattr - path: /testdir/dir1
    [debug] fisopfs_getattr - path: /testdir/dir1/test7inside
    [getattr] archivo o directorio no encontrado: /testdir/dir1/test7inside
    [debug] fisopfs_create - path: /testdir/dir1/test7inside, mode: 100644
    [create] archivo /testdir/dir1/test7inside creado en inode 11 y directorio 7
    [debug] fisopfs_getattr - path: /testdir/dir1/test7inside
    [debug] fisopfs_flush - path: /testdir/dir1/test7inside
    [flush] se escribió el archivo de disco correctamente: /fisopfs/persistence_file.fisopfs
    [debug] fisopfs_utimens - path: /testdir/dir1/test7inside
    [utimens] actualizó el tiempo para: /testdir/dir1/test7inside
    ... 
    // en la otra consola: ls dir1
    ...
    [debug] fisopfs_getattr - path: /testdir/dir1
    [debug] fisopfs_readdir - path: /testdir/dir1
    [readdir] entrada 0: .
    [readdir] entrada 1: ..
    [readdir] entrada 2: test5inside
    [readdir] entrada 3: test7inside
    [readdir] directorio /testdir/dir1 leído correctamente
    [debug] fisopfs_getattr - path: /testdir/dir1/test5inside
    [debug] fisopfs_getattr - path: /testdir/dir1/test7inside

## Challenges

### Directorios anidados

Desde la entrega original, se soportan directorios anidados, también se utilizan las constantes `MAX_PATH_LENGTH` y `MAX_DIR_DEPTH` para limitar el nombre de un path y la cantidad de directorios anidados, respectivamente.
Para la entrega original, al menos un nivel de directorios anidados era requerido, por lo que las constantes tomarían los vslores:

    #define MAX_PATH_LENGTH     (MAX_FILE_NAME + 1)
    #define MAX_DIR_DEPTH       1

La creación, lectura y escritura de archivos y directorios es funcional en esta versión también.
Se utilizan los paths absolutos para guardar los nombres de los inodos.
Los tests ya contaban con pruebas para esta funcionalidad (ver `minitests.sh`).

### Symlinks

Se agrega la funcionalidad de creación, eliminación y "escaneo" de un tipo de archivo `symlink` al fs.

Se agregó

- el struct `symlink_t`, que sólo contiene un string `target` para guardar el path del archivo original al que va a apuntar el enlace.
- a `filesystem_t` el vector de metadata `symlink_t` `symlink_data[MAX_INODES]` que se integra al mismo sistema de indexado que ya existía en el fs.
- el `filetype_t` `FILETYPE_SYMLINK`.

Se implementó

- `symlink` para la creación de un inodo de tipo `FILETYPE_SYMLINK`.
- `readlink` para el acceso de lectrua a lo que apunta el enlace simbólico.

Se modificó

- `unlink` para soportar la remoción de symlinks.

#### Tests agregados

##### minitests.sh

Ahora, la salida esperada de los tests se ve así:

    > make test
    bash minitests.sh
    ⏳ Esperando a que el FS se monte...
    ✅ FS montado correctamente
    Salida:
    holaa
    contenido
    contenido2
    probando
    probando2
    probando2
    probando3
    contenido del archivo symlink
    archivo_symlink
    archivo_symlink

    // [...] suites de tests y sus resultados

    🧹 FS desmontado correctamente

Se agregó la suite `SYMLINKS` con el mismo formato de muestra de resultados que la entrega original. Se incluyen pruebas de funcionalidad de
- creación de symlinks (con `ln -s`)
- eliminación de symlink (con `rm`)
- lectura de contenido del archivo original (con `cat`)
- lectura del nombre del archivo original al que apunta el symlink (con `readlink`)


##### Salidas de ejemplo

En una consola conectada por docker-exec:

    > echo "pruebo symlink" > original
    > ln -s original link_nuevo
    > ls
    link_nuevo  original
    > cat link_nuevo
    pruebo symlink
    > readlink link_nuevo
    original
    > rm link_nuevo


En la consola con docker-run y el fs corriendo en foreground:

    [debug] fisopfs_getattr - path: /original
    [getattr] archivo o directorio no encontrado: /original
    [debug] fisopfs_create - path: /original, mode: 100644
    [create] archivo /original creado en inode 1 y directorio 0
    [debug] fisopfs_getattr - path: /original
    [debug] fisopfs_flush - path: /original
    [flush] se escribió el archivo de disco correctamente: /fisopfs/persistence_file.fisopfs
    [debug] fisopfs_write - path: /original, size: 15, offset: 0
    [write] archivo /original escrito, offset 0, size 15
    [debug] fisopfs_flush - path: /original
    [flush] se escribió el archivo de disco correctamente: /fisopfs/persistence_file.fisopfs
    [debug] fisopfs_getattr - path: /link_nuevo
    [getattr] archivo o directorio no encontrado: /link_nuevo
    [debug] fisopfs_symlink - linkname: /link_nuevo, path: original
    [symlink] enlace simbolico /link_nuevo creado en inode 2 y padre 0
    [debug] fisopfs_getattr - path: /
    [debug] fisopfs_readdir - path: /
    [readdir] entrada 0: .
    [readdir] entrada 1: ..
    [readdir] entrada 2: original
    [readdir] entrada 3: link_nuevo
    [readdir] directorio / leído correctamente
    [debug] fisopfs_getattr - path: /original
    [debug] fisopfs_getattr - path: /link_nuevo
    [debug] fisopfs_readlink - path: /link_nuevo
    [readlink] enlace simbolico /link_nuevo leído correctamente
    [debug] fisopfs_readlink - path: /link_nuevo
    [readlink] enlace simbolico /link_nuevo leído correctamente
    [debug] fisopfs_getattr - path: /link_nuevo
    [debug] fisopfs_getattr - path: /link_nuevo
    [debug] fisopfs_readlink - path: /link_nuevo
    [readlink] enlace simbolico /link_nuevo leído correctamente
    [debug] fisopfs_getattr - path: /original
    [debug] fisopfs_read - path: /original, size: 4096, offset: 0
    [read] archivo /original leído, offset 0, size 15
    [debug] fisopfs_flush - path: /original
    [flush] se escribió el archivo de disco correctamente: /fisopfs/persistence_file.fisopfs
    [debug] fisopfs_getattr - path: /link_nuevo
    [debug] fisopfs_readlink - path: /link_nuevo
    [readlink] enlace simbolico /link_nuevo leído correctamente
    [debug] fisopfs_getattr - path: /link_nuevo
    [debug] fisopfs_unlink - path: /link_nuevo
    [unlink] se eliminó /link_nuevo

### Reentrega de challenge - 3/8/25

#### Corrección 

Los enlaces simbólicos sólo funcionan si el symlink se encuentra en el mismo directorio que el `target`, o sea, el comando `ln -s dir1/a link` ejecutado en `root` crea un symlink en `/link` a `/a`, no a `/dir1/a`.

#### Fixes

El fallo consistía en un error de parseo para el acceso al `target`. Luego del fix, se probó la funcionalidad con paths relativos y absolutos.
- Se modificó la operación `readlink`: antes cortaba el string del `path` recibido para obtener el relativo. Ahora, devuelve la entrada del usuario tal cuál fue ingresada para el acceso al `target` del symlink. Es decir, ahora el symlink funciona según la ubicación de éste y, problemas con un path relativo dependen del usuario al crear el symlink.
