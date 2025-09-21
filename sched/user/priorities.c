#include <inc/lib.h>

void
run_and_monitor(const char *label) {
    envid_t self = sys_getenvid();
    int last_prio = sys_get_priority(self);

    for (int i = 0; i < MAX_PRIORITY * 2; i++) {
        int prio = sys_get_priority(self);
        if (prio != last_prio) {
            if (prio < last_prio)
                cprintf("[%s %x] Prioridad bajó de %d a %d\n", label, self, last_prio, prio);
            else
                cprintf("[%s %x] Prioridad subió de %d a %d\n", label, self, last_prio, prio);
            last_prio = prio;
        }
        sys_yield();
    }

    cprintf("[%s %x] Finaliza tras 40 ciclos\n", label, self);
    exit();
}

void
umain(int argc, char **argv)
{
    envid_t self = sys_getenvid();
    cprintf("[PADRE %x] Prioridad inicial: %d\n", self, sys_get_priority(self));

    for (int i = 1; i <= 2; i++) {
        if (fork() == 0) {
            char label[16];
            snprintf(label, sizeof(label), "HIJO%d", i);
            run_and_monitor(label);
        }
    }

    run_and_monitor("PADRE");
}

