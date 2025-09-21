#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <stdio.h>


const int CHILD_PROCESS_CODE = 0;
const int END_OF_PIPE = 0;
const int READ = 0;
const int WRITE = 1;

#define ERROR 1
#define ERROR_FORK -1
#define ERROR_PIPE -1


void
filter_primes(int read_fd)
{
	int prime;
	if (read(read_fd, &prime, sizeof(int)) == END_OF_PIPE) {
		close(read_fd);
		exit(0);
	}
	printf("primo %d\n", prime);
	fflush(stdout);
	int fds_child_filter[2];
	if (pipe(fds_child_filter) == ERROR_PIPE) {
		fprintf(stderr, "Error al crear pipe en proceso filtro\n");
		exit(ERROR);
	}
	pid_t recursive_filter = fork();
	if (recursive_filter == ERROR_FORK) {
		fprintf(stderr, "Error al crear un proceso filtro\n");
		exit(ERROR);
	}
	if (recursive_filter == CHILD_PROCESS_CODE) {
		close(fds_child_filter[WRITE]);
		close(read_fd);
		filter_primes(fds_child_filter[READ]);
		close(fds_child_filter[READ]);
		exit(0);
	} else {
		close(fds_child_filter[READ]);
		int next;
		while (read(read_fd, &next, sizeof(int)) > END_OF_PIPE) {
			if (next % prime != 0) {
				write(fds_child_filter[WRITE], &next, sizeof(int));
			}
		}
		close(fds_child_filter[WRITE]);
		close(read_fd);
	}
}

int
main(int argc, char *argv[])
{
	if (argc != 2) {
		fprintf(stderr, "Cantidad de argumentos incorrecta\n");
		return ERROR;
	}
	int n = atoi(argv[1]);
	int fds_father_to_child[2];
	if (pipe(fds_father_to_child) == ERROR_PIPE) {
		fprintf(stderr, "Error al crear pipe padre-hijo principal\n");
		return ERROR;
	}
	pid_t only_child = fork();
	if (only_child == ERROR_FORK) {
		fprintf(stderr, "Error al crear el primer proceso hijo\n");
		return ERROR;
	}
	if (only_child == CHILD_PROCESS_CODE) {
		close(fds_father_to_child[WRITE]);
		filter_primes(fds_father_to_child[READ]);
		close(fds_father_to_child[READ]);
		exit(0);
	} else {
		close(fds_father_to_child[READ]);
		for (int i = 2; i <= n; i++) {
			write(fds_father_to_child[WRITE], &i, sizeof(i));
		}
		close(fds_father_to_child[WRITE]);
		wait(NULL);
	}
	return 0;
}
