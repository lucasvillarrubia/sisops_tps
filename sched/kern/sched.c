#include <inc/assert.h>
#include <inc/x86.h>
#include <kern/spinlock.h>
#include <kern/env.h>
#include <kern/pmap.h>
#include <kern/monitor.h>


int total_executions = 0;
#define SCHEDULING_RUNS_THRESHOLD 5
void sched_halt(void);
void round_robin(void);
void priority_scheduler(void);
// Choose a user environment to run and run it.
void
sched_yield(void)
{
#ifdef SCHED_ROUND_ROBIN
	// Implement simple round-robin scheduling.
	//
	// Search through 'envs' for an ENV_RUNNABLE environment in
	// circular fashion starting just after the env this CPU was
	// last running. Switch to the first such environment found.
	//
	// If no envs are runnable, but the environment previously
	// running on this CPU is still ENV_RUNNING, it's okay to
	// choose that environment.
	//
	// Never choose an environment that's currently running on
	// another CPU (env_status == ENV_RUNNING). If there are
	// no runnable environments, simply drop through to the code
	// below to halt the cpu.

	// Your code here - Round robin
	round_robin();
#endif

#ifdef SCHED_PRIORITIES
	// Implement simple priorities scheduling.
	//
	// Environments now have a "priority" so it must be consider
	// when the selection is performed.
	//
	// Be careful to not fall in "starvation" such that only one
	// environment is selected and run every time.

	// Your code here - Priorities
	priority_scheduler();
#endif

	// Without scheduler, keep runing the last environment while it exists
	if (curenv) {
		env_run(curenv);
	}

	// sched_halt never returns
	sched_halt();
}

void
priority_scheduler()
{
	total_executions++;
	struct Env *best_candidate = NULL;
	int best_priority = MAX_PRIORITY;
	int start_index = curenv ? (curenv - envs + 1) % NENV : 0;
	for (int i = 0; i < NENV; i++) {
		int idx = (start_index + i) % NENV;
		struct Env *aux = &envs[idx];
		if (aux->env_status == ENV_RUNNABLE) {
			if (!best_candidate || aux->env_priority < best_priority ||
			    (aux->env_priority == best_priority &&
			     aux->env_runs < best_candidate->env_runs)) {
				best_candidate = aux;
				best_priority = aux->env_priority;
			}
		}
	}
	if (best_candidate) {
		if (best_candidate->env_runs > SCHEDULING_RUNS_THRESHOLD)
			best_candidate->env_priority++;
		if (best_candidate->env_priority > MAX_PRIORITY)
			best_candidate->env_priority = ENV_PRIORITY_DEFAULT;
		env_run(best_candidate);
	}
	if (curenv && curenv->env_status == ENV_RUNNING)
		env_run(curenv);
	sched_halt();
}

void
round_robin()
{
	int start_index = 0;
	if (curenv) {
		start_index = (curenv - envs + 1) % NENV;
	} else {
		start_index = 0;
	}
	for (int i = 0; i < NENV; i++) {
		int next_index = (start_index + i) % NENV;
		if (envs[next_index].env_status == ENV_RUNNABLE) {
			env_run(&envs[next_index]);
		}
	}
	// si el entorno se estaba corriendo en este CPU, se puede correr de nuevo!!!!!!
	if (curenv && curenv->env_status == ENV_RUNNING) {
		env_run(curenv);
	}
	sched_halt();
}

// Halt this CPU when there is nothing to do. Wait until the
// timer interrupt wakes it up. This function never returns.
//
void
sched_halt(void)
{
	int i;

	// For debugging and testing purposes, if there are no runnable
	// environments in the system, then drop into the kernel monitor.
	for (i = 0; i < NENV; i++) {
		if ((envs[i].env_status == ENV_RUNNABLE ||
		     envs[i].env_status == ENV_RUNNING ||
		     envs[i].env_status == ENV_DYING))
			break;
	}
	if (i == NENV) {
		cprintf("No runnable environments in the system!\n");

		cprintf("\n======= [Estadísticas] =======\n");
		cprintf("\nTotal de ejecuciones con prioridades: %d\n",
		        total_executions);
		cprintf("\n=> Procesos: \n");
		for (int i = 0; i < NENV; i++) {
			if (envs[i].env_runs != 0) {
				cprintf("Id de proceso: \t %d\n", envs[i].env_id);
				cprintf("Cantidad de veces que se ejecutó: \t "
				        "%d\n",
				        envs[i].env_runs);
			}
		}
		cprintf("==============================\n\n");

		while (1)
			monitor(NULL);
	}

	// Mark that no environment is running on this CPU
	curenv = NULL;
	lcr3(PADDR(kern_pgdir));

	// Mark that this CPU is in the HALT state, so that when
	// timer interupts come in, we know we should re-acquire the
	// big kernel lock
	xchg(&thiscpu->cpu_status, CPU_HALTED);

	// Release the big kernel lock as if we were "leaving" the kernel
	unlock_kernel();

	// Once the scheduler has finishied it's work, print statistics on
	// performance. Your code here


	// Reset stack pointer, enable interrupts and then halt.
	asm volatile("movl $0, %%ebp\n"
	             "movl %0, %%esp\n"
	             "pushl $0\n"
	             "pushl $0\n"
	             "sti\n"
	             "1:\n"
	             "hlt\n"
	             "jmp 1b\n"
	             :
	             : "a"(thiscpu->cpu_ts.ts_esp0));
}
