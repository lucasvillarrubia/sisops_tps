#ifndef NARGS
#define NARGS 4
#endif


#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>


const int CHILD_PROCESS_CODE = 0;

#define ERROR 1
#define ERROR_FORK -1
#define ERROR_GETLINE -1
#define END_OF_FILE '\0'


void
execute_command(char *command, char *args[])
{
	pid_t exec_process = fork();
	if (exec_process == ERROR_FORK) {
		fprintf(stderr, "Error al crear proceso hijo de ejecución\n");
		exit(ERROR);
	}
	if (exec_process == CHILD_PROCESS_CODE) {
		execvp(command, args);
	} else {
		wait(NULL);
	}
}

int
main(int argc, char *argv[])
{
	if (argc < 2) {
		fprintf(stderr, "Cantidad de argumentos incorrecta\n");
		return ERROR;
	}
	char *line = NULL;
	char *args[NARGS + 2] = { 0 };
	args[0] = argv[1];
	int args_qty = 0;
	size_t length = 0;
	while (getline(&line, &length, stdin) != ERROR_GETLINE) {
		line[length - 1] = END_OF_FILE;
		args[args_qty + 1] = line;
		args_qty++;
		if (args_qty == NARGS) {
			args[args_qty + 1] = NULL;
			execute_command(args[0], args);
			args_qty = 0;
		}
		line = NULL;
	}
	if (args_qty > 0) {
		args[args_qty + 1] = NULL;
		execute_command(args[0], args);
	}
	return 0;
}
