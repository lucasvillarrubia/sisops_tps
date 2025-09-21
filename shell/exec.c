#include "exec.h"

// sets "key" with the key part of "arg"
// and null-terminates it
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  key = "KEY"
//
static void
get_environ_key(char *arg, char *key)
{
	int i;
	for (i = 0; arg[i] != '='; i++)
		key[i] = arg[i];

	key[i] = END_STRING;
}

// sets "value" with the value part of "arg"
// and null-terminates it
// "idx" should be the index in "arg" where "=" char
// resides
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  value = "value"
//
static void
get_environ_value(char *arg, char *value, int idx)
{
	size_t i, j;
	for (i = (idx + 1), j = 0; i < strlen(arg); i++, j++)
		value[j] = arg[i];

	value[j] = END_STRING;
}

// sets the environment variables received
// in the command line
//
// Hints:
// - use 'block_contains()' to
// 	get the index where the '=' is
// - 'get_environ_*()' can be useful here
static void
set_environ_vars(char **eargv, int eargc)
{
	for (int i = 0; i < eargc; i++) {
		char *arg = eargv[i];

		int idx = block_contains(arg, '=');
		if (idx == -1) {
			continue;
		}

		char key[256];
		char value[1024];

		get_environ_key(arg, key);
		get_environ_value(arg, value, idx);
		setenv(key, value, 1);
	}
}

// opens the file in which the stdin/stdout/stderr
// flow will be redirected, and returns
// the file descriptor
//
// Find out what permissions it needs.
// Does it have to be closed after the execve(2) call?
//
// Hints:
// - if O_CREAT is used, add S_IWUSR and S_IRUSR
// 	to make it a readable normal file
static int
open_redir_fd(char *file, int flags)
{
	int fd = 0;
	if (flags & O_CREAT)
		fd = open(file, flags, S_IWUSR | S_IRUSR);
	else
		fd = open(file, flags);
	if (fd < 0) {
		fprintf(stderr, "Error opening file %s with flags %d\n", file, flags);
		// print errno
		perror("Error");
		return -1;
	}
	return fd;
}

// executes a command - does not return
//
// Hint:
// - check how the 'cmd' structs are defined
// 	in types.h
// - casting could be a good option
void
exec_cmd(struct cmd *cmd)
{
	// To be used in the different cases
	struct execcmd *e;
	struct backcmd *b;
	struct execcmd *r;
	struct pipecmd *p;

	switch (cmd->type) {
	case EXEC:
		// spawns a command
		e = (struct execcmd *) cmd;
		set_environ_vars(e->eargv, e->eargc);
		if (execvp(e->argv[0], e->argv) == -1) {
			fprintf(stderr, "Error executing command %s\n", e->argv[0]);
			_exit(-1);
		}
		break;


	case BACK: {
		// runs a command in background
		b = (struct backcmd *) cmd;
		setpgid(0, 0);
		exec_cmd(b->c);
		break;
	}

	case REDIR: {
		// redirects the stdin/stdout/stderr
		r = (struct execcmd *) cmd;
		int fd = 0;
		if (strlen(r->in_file) > 0) {
			fd = open_redir_fd(r->in_file, O_CLOEXEC | O_RDONLY);
			if (fd < 0) {
				fprintf(stderr, "Error opening file\n");
				_exit(-1);
			}
			if (dup2(fd, STDIN_FILENO) < 0) {
				fprintf(stderr,
				        "Error duplicating file descriptor\n");
				close(fd);
				_exit(-1);
			}
			if (close(fd) < 0) {
				printf_debug(
				        "error cerrando el archivo input\n");
				perror("close");
				fprintf(stderr, "Error closing file descriptor\n");
				_exit(-1);
			}
		}
		if (strlen(r->out_file) > 0) {
			fd = open_redir_fd(r->out_file,
			                   O_CLOEXEC | O_CREAT | O_WRONLY |
			                           O_TRUNC);
			if (fd < 0) {
				printf_debug(
				        "error abriendo el archivo output\n");
				fprintf(stderr, "Error opening file\n");
				perror("open output");
				exit(-1);
			}
			if (dup2(fd, STDOUT_FILENO) < 0) {
				printf_debug(
				        "error duplicando el archivo output\n");
				fprintf(stderr,
				        "Error duplicating file descriptor\n");
				close(fd);
				perror("dup2");
				_exit(-1);
			}
			if (close(fd) < 0) {
				printf_debug(
				        "error cerrando el archivo output\n");
				perror("close");
				fprintf(stderr, "Error closing file descriptor\n");
				_exit(-1);
			}
		}
		if (strlen(r->err_file) > 0) {
			if (strcmp(r->err_file, "&1") == 0) {
				if (dup2(STDOUT_FILENO, STDERR_FILENO) < 0) {
					fprintf(stderr, "Error redirectioning stderr to stdout\n");
					close(fd);
					_exit(-1);
				}
			} else {
				fd = open_redir_fd(r->err_file,
				                   O_CLOEXEC | O_CREAT |
				                           O_RDWR | O_TRUNC);
				if (fd < 0) {
					fprintf(stderr, "Error opening file\n");
					_exit(-1);
				}
				if (dup2(fd, STDERR_FILENO) < 0) {
					fprintf(stderr, "Error duplicating file descriptor\n");
					close(fd);
					_exit(-1);
				}
				if (close(fd) < 0) {
					printf_debug("error cerrando el "
					             "archivo error\n");
					perror("close");
					fprintf(stderr, "Error closing file descriptor\n");
					_exit(-1);
				}
			}
		}
		r->type = EXEC;
		exec_cmd((struct cmd *) r);
		break;
	}

	case PIPE: {
		// pipes two commands
		p = (struct pipecmd *) cmd;
		int filedes[2];  //[0] para leer, [1] para escribir
		// 1. Creacion de pipe. Para que sean tenidos en cuenta por los dos hijos
		int result = pipe(filedes);
		if (result == -1) {
			perror("Error en PIPE\n");
			_exit(-1);
		};
		// 2. Creacion de 1er fork (Son hijos de EXEC en simultaneo )
		pid_t pid_1 = fork();
		if (pid_1 < 0) {
			perror("Error en fork[1] en PIPE \n");
			_exit(-1);
		}
		// 3. conectar las salidas y la entradas
		if (pid_1 == 0) {
			// Redirigir STDOUT al extremo de escritura del pipe y no a la salida estandar
			dup2(filedes[1], STDOUT_FILENO);
			// Cerrar los fd
			close(filedes[0]);
			close(filedes[1]);
			exec_cmd(p->leftcmd);
			_exit(0);
		}

		// 2. Creacion de 2do forks (ambos forks son hijos de EXEC en simultaneo )
		pid_t pid_2 = fork();
		if (pid_2 < 0) {
			perror("Error en fork[2] en PIPE \n");
			_exit(-1);
		}
		// 3. conectar las salidas y la entradas
		if (pid_2 == 0) {
			//  Redirigir STDIN al extremo de lectura del pipe
			dup2(filedes[0], STDIN_FILENO);
			// Cerrar los fd
			close(filedes[1]);
			close(filedes[0]);
			exec_cmd(p->rightcmd);
			_exit(0);
		}
		close(filedes[0]);
		close(filedes[1]);
		// 4. esperar a los hijos.
		wait(NULL);
		wait(NULL);
		free_command(parsed_pipe);
		_exit(0);
		break;
	}
	}
}
