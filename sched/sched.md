# sched

Lugar para respuestas en prosa, seguimientos con GDB y documentación del TP.

## Visualización de cambio de contexto desde gdb

Ventana de qemu, se crean los tres procesos definidos en kern/init.c (hello, priorities y syscalls)

![qemu-gdb](screenshots/Screenshot%20from%202025-05-19%2013-56-06.png)

Registros al inicio de la llamada a env_run

![entrada a env_run](screenshots/Screenshot%20from%202025-05-19%2014-02-54.png)

Registros antes de entrar (step) a context_switch

![previo a entrar a context_switch](screenshots/Screenshot%20from%202025-05-19%2014-03-15.png)

Registros enteros y stack al inicio de la llamada a context_switch

![entrada a context_switch](screenshots/Screenshot%20from%202025-05-19%2013-57-12.png)

Registros y stack instrucción a instrucción de context_switch

![después de línea 11 de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-03-27.png)

![después de línea 12 de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-03-39.png)

![después de línea 13 de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-03-53.png)

![después de línea 14 de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-04-09.png)

![después de línea 15 de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-04-30.png)

![después de línea 16 de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-06-10.png)

![después de línea 17 de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-06-44.png)

Después de iret en context_switch: Sin información del stack ni posibilidad de avanzar en la función, cambio de contexto realizado exitosamente

![después de context_switch](screenshots/Screenshot%20from%202025-05-19%2014-16-47.png)

![registros después de iret](screenshots/Screenshot%20from%202025-05-19%2014-38-34.png)

---

## Scheduler con prioridades: Basado en round-robin y env_runs

### Funcionamiento

1. Al igual que para round-robin, se recorre envs a partir del siguiente a curenv.
2. Se elige el proceso con menor prioridad como mejor candidato (al menos mejor prioridad que curenv).
3. Entre procesos con igual prioridad, se elige el que menos veces fue ejecutado (env_runs como segundo criterio de orden de elección).
4. Si no se encontró un mejor candidato, se sigue ejecutando curenv.
5. Si no se encuentra ningún proceso como runnable, se pasa al halting de la CPU para esperar.

### Modificación de prioridades

Tomé el criterio 'a menor número, mayor prioridad'. Todo proceso se inicializa con el valor por defecto ENV_PRIORITY_DEFAULT, a fines prácticos, implementada como la mayor prioridad posible.
- Ejecutar un proceso una cierta cantidad de veces (SCHEDULING_RUNS_THRESHOLD) disminuye su prioridad (aumenta su número) para deja lugar a los procesos "ignorados".
- Por otro lado, tomando una prioridad máxima MAX_PRIORITY (relativamente baja igual); si un proceso sobrepasa dicho umbral, se aumenta/resetea su prioridad al valor por defecto (en este caso, la más alta posible), para volver a darle importancia a los más "marginados".

