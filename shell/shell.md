# shell

### Búsqueda en $PATH

#### ¿Cuáles son las diferencias entre la syscall execve(2) y la familia de wrappers proporcionados por la librería estándar de C (libc) exec(3)?

La syscal `exceve(2)` es una funcion a nivel de kernel mientras que `exec(3)` es una familia de funciones de alto nivel proporcionada por la libreria standar de C que internamente llama `execve(2)`.
En la función `execve(2)` siempre se requiere de los 3 parametros de manera explicita
Otra de las diferencia es que `exceve(2)` es una syscall y no busca en PATH mientras que `exec(3)` lo hace de manera automatica en la variable PATH (`execlp` y `execvp`)
Otra diferencia en estos wrappers es el manejo del entorno ya que permiten pasar un entorno personalizado (`execle` y `execvpe`).
Finalmente tienen distintos formatos los argumentos. Donde algunos wrappers pueden contener una lista de argumentos, y otra un array de argumentos. 

#### ¿Puede la llamada a exec(3) fallar? ¿Cómo se comporta la implementación de la shell en ese caso?

Si, puede fallar, en caso de error exec devolvera `-1` y en la implementacion se captura el resultado de la operacion `execvp()`. En caso de ser `-1` es un error y se hace una llamada a `perror` y continuaria el flujo del programa.

---

### Procesos en segundo plano

#### ¿Por qué es necesario el uso de señales?

Las señales (o signals) son una forma de comunicarse que tienen el kernel o los dispositivos de entrada/salida y un proceso. Cuando ese proceso recibe una señal, esta se interrumpe y se ejecuta la funcion que indica la señal. Luego de que se ejecute esa función, se vuelve al checkpoint del proceso original desde donde se interrumpió para continuar la ejecución. Esto es fundamental ya que permite coordinar la ejecución de procesos, con datos de tamaño reducido (flags y señales).

---

### Flujo estándar

#### Investigar el significado de 2>&1, explicar cómo funciona su forma general

`2>&1` sirve como otro símbolo que le indica al kernel la redirección del flujo, en este caso, de salida. Sabiendo que los file descriptors 1 y 2 representan `stdout` y `stderr`, respectivamente; esta forma de redirección apunta la salida de errores hacia el flujo de salida "normal". Con esta sintaxis, `&` sirve de indicador de file descriptor, entonces:

                 2                 >               &            1
        "salida de errores" "hacia salida" "file descriptor" "stdout"

#### Mostrar qué sucede con la salida de cat out.txt en el ejemplo. Luego; repetirlo, invirtiendo el orden de las redirecciones (es decir, 2>&1 >out.txt). ¿Cambió algo? Compararlo con el comportamiento en bash(1).

        $ ls -C /home /noexiste >out.txt 2>&1
        $ cat out.txt
        ls: cannot access '/noexiste': No such file or directory
        /home:
        lucas

        // invertido
        $ ls -C /home /noexiste 2>&1 >out.txt
        ls: cannot access '/noexiste': No such file or directory
        $ cat out.txt
        /home:
        lucas

Se puede observar que no hay efecto en las salidas al invertir el orden, **pero** sí en dónde se presentan. Con el orden invertido, la salida del error es redirigida a la salida estandar stdout y se imprime "normalmente" (sólo sería diferenciable si hubiera un formateado de impresión de errores, por ejemplo, con distinto color de fuente). En cambio, la salida del comando fue redirigida al archivo `out.txt`; por lo que no se "chocó" con la salida de errores.
Todo esto, a diferencia del uso de la primera forma que, redirigió las dos salidas al mismo archivo. Importa el orden!

---

### Tuberías múltiples

#### Investigar qué ocurre con el exit code reportado por la shell si se ejecuta un pipe ¿Cambia en algo?

Cuando se ejecuta un pipe el exit code reportado es el del ultimo comando ejecutado de ese pipe.
El `0` es el resultado de que se ejecuto correctamente el pipe y si es distinto de cero representa un error (Ej: 1-fallo generico (`grep` no encontro nada) o 127-comando no encontrado).

#### ¿Qué ocurre si, en un pipe, alguno de los comandos falla? Mostrar evidencia (e.g. salidas de terminal) de este comportamiento usando bash. Comparar con su implementación.

Algunos ejemplos usando `bash`:

        1. Caso satisfactorio
                $ ls -l | grep Doc
                -rw-rw-r-- 1 cesar cesar    332 abr  3 23:21 Dockerfile
                $ echo $?
                0
                El 0 es el resultado satisfactorio de la operacion
    
        2. Caso donde falla la ultima operacion ejecutada
                $ ls -l | grep Zoc
                $ echo $?
                1
                El 1 corresponde a un error de no encontrar nada en la operacion grep
    
        3. Caso donde falla la primera operacion ejecutada
    
                $ ls -z | grep Doc
                ls: opción incorrecta -- «z»
                Pruebe 'ls --help' para más información.
                $ echo $?
                1
                El 1 corresponde a un error de no encontrar nada en la operacion grep

En nuestra implementacion este es el resultado de las ejecuciones:

        1. Caso satisfactorio en nuestra shell:
                $ ls -l | grep Doc
                drwxr-xr-x  2 cesar cesar      4096 abr 20 22:17 Documentos
    
        2. Caso donde falla la ultima operacion ejecutada
                $ ls -l | grep Zoc
                Process 79263 exited
                (/home/cesar) 
                $ echo $?
                0
                        Program: [echo $?] exited, status: 0 
    
        3. Caso donde falla la primera operacion ejecutada
                $ ls -z | grep Doc
                ls: opción incorrecta -- «z»
                Pruebe 'ls --help' para más información.
                Process 79424 exited
                (/home/cesar) 
                $ echo $?
                0
                        Program: [echo $?] exited, status: 0 

---

### Variables de entorno temporarias

#### ¿Por qué es necesario hacerlo luego de la llamada a fork(2)?

`fork()` hace una copia del padre para el proceso hijo, entonces a la hora de expandir variables temporarias debe ser ejecutado primero de manera que el proceso hijo defina dichas variables dentro de su stack para su utilización y su posterior 'desalojo' al terminar el proceso. De otra manera, las variables serían instadas a 'vivir' en el stack compartido por los procesos padre-hijo (provocando dificultades de recursos compartidos y race conditions por su alteración, entre otros); o incluso en el stack de C en el cuál otros procesos también podrían tener acceso a tal memoria y definiciones.

> En algunos de los wrappers de la familia de funciones de exec(3) (las que finalizan con la letra e), se les puede pasar un tercer argumento (o una lista de argumentos dependiendo del caso), con nuevas variables de entorno para la ejecución de ese proceso. Supongamos, entonces, que en vez de utilizar setenv(3) por cada una de las variables, se guardan en un arreglo y se lo coloca en el tercer argumento de una de las funciones de exec(3).

#### ¿El comportamiento resultante es el mismo que en el primer caso? Explicar qué sucede y por qué. Describir brevemente (sin implementar) una posible implementación para que el comportamiento sea el mismo.

El comportamiento de la lista en alguna función de `exec()` es distinto al uso de `setenv()`, simplemente porque ésta última cambia el entorno de ejecución general, que es heredado por el proceso dentro del wrapper. En cambio, desde el proceso hijo dentro del wrapper, también tiene su entorno 'personalizado', donde también 'viven' las variables temporarias de ejecución. Entonces desde el exterior del proceso hijo, no se van a poder ver cambios en `environ` con esta lista como tercer argumento, a diferencia de lo que pasaría con `setenv()`.
Una manera de lograr el mismo comportamiento puede lograrse asignando a `environ` un entorno actualizado con esa lista de argumentos. Al igual que en el tp, se puede usar la palabra reservada `extern` para obtener accesso al puntero global: Esto implica generar una copia del contenido original de `environ` y editarla adentro del proceso hijo para después reasignar el puntero.

---

### Pseudo-variables

####  Investigar al menos otras tres variables mágicas estándar, y describir su propósito. Incluir un ejemplo de su uso en bash (u otra terminal similar).

Van acompañadas con el signo `$`. Como tres ejemplos se pueden enunciar, junto con sus ejemplos en `bash`:
- $$ que devuelve el PID del proceso actual

                $ echo $$
                56955

- $0, que devuelve el nombre del proceso actual

                $ echo $0
                bash

- $! que devuelve el pid del ultimo proceso ejecutado en segundo plano.

                $ ls & sleep 5
                [1] 58902
                Desktop  Documents  Downloads  Music  Pictures  snap  Templates  Videos
                $ echo $!
                58902

---

### Comandos built-in

#### ¿Entre cd y pwd, alguno de los dos se podría implementar sin necesidad de ser built-in? ¿Por qué? ¿Si la respuesta es sí, cuál es el motivo, entonces, de hacerlo como built-in? (para esta última pregunta pensar en los built-in como true y false)

Sólo `pwd` podría implementarse como un binario que no está construído junto con la shell. Este, a diferencia de `cd`, chequea el directorio actual en el momento accediendo al resultado de una syscall (`getcwd()`). Además de que la llamada es ejecutada desde `cd`, se puede guardar el string del directorio actual en una variable y mostrar dicha variable desde otro binario.
Se puede decir que se elije adaptar `pwd` como builtin por una sencillez de procesos. Casi podría decirse para que sea atómico. Si el programa se ejecutase desde otro binario se debería asegurar la espera del proceso para un resultado correcto; y esto, implica un `fork()` y otro uso de `exec()`. A la vez, entonces el kernel se "ahorra" CPU y se mejora la eficiencia de aprovechamiento de recursos (aunque sea mínimamente).

