#include <inc/lib.h>

void
umain(int argc, char **argv)
{
    envid_t self = sys_getenvid();

    int prio = sys_get_priority(self);
    cprintf("Prioridad actual de proceso %x: %d\n", self, prio);

    int try_raise = prio - 1;
    int res = sys_set_priority(self, try_raise);
    if (res == 0) {
        cprintf("ERROR: Se aumentó la prioridad del proceso %x (ilegal)\n", self);
    } else {
        cprintf("OK: Mejora de prioridad ilegal de %x rechazada correctamente (código: %d)\n", try_raise, res);
    }

    int try_lower = prio + 10;
    res = sys_set_priority(self, try_lower);
    if (res == 0) {
        int new_prio = sys_get_priority(self);
        cprintf("OK: Se disminuyó la prioridad a %d\n", new_prio);
        
    } else {
        cprintf("ERROR: Disminución de prioridad rechazada (código: %d)\n", res);

    }

    envid_t fake = 0xdeadbeef;
    res = sys_get_priority(fake);
    if (res < 0) {
        cprintf("OK: ID inválido %x rechazado (código: %d)\n", fake, res);
    } else {
        cprintf("ERROR: Se obtuvo prioridad %d para un env inválido %x\n", res, fake);
    }

    cprintf("==========================\n");
}
