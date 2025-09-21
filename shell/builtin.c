#include "builtin.h"

// returns true if the 'exit' call
// should be performed
//
// (It must not be called from here)
int
exit_shell(char *cmd)
{
	if (strlen(cmd) != 4)
		return 0;
	if ((cmd[0] == 'e') && (cmd[1] == 'x') && (cmd[2] == 'i') &&
	    (cmd[3] == 't') && (cmd[4] == END_STRING))
		return 1;
	return 0;
}

// returns true if "chdir" was performed
//  this means that if 'cmd' contains:
// 	1. $ cd directory (change to 'directory')
// 	2. $ cd (change to $HOME)
//  it has to be executed and then return true
//
//  Remember to update the 'prompt' with the
//  	new directory.
//
// Examples:
//  1. cmd = ['c','d', ' ', '/', 'b', 'i', 'n', '\0']
//  2. cmd = ['c','d', '\0']
int
cd(char *cmd)
{
	// strlen devuelve el tamaño sin el terminator
	if (strlen(cmd) < 2)
		return 0;
	char buf[BUFLEN] = { 0 };
	char *dir = NULL;
	if ((cmd[0] == 'c') && (cmd[1] == 'd') &&
	    (cmd[2] == SPACE || cmd[2] == END_STRING)) {
		if ((cmd[2] == END_STRING) || (cmd[3] == END_STRING)) {
			dir = getenv("HOME");
		} else if (cmd[2] == SPACE) {
			dir = cmd + 3;
		}
		if (chdir(dir) < 0) {
			snprintf(buf, sizeof buf, "cannot cd to %s ", dir);
			perror(buf);
		}
		if (getcwd(prompt, sizeof prompt) != NULL)
			return 1;
	}
	return 0;
}

// returns true if 'pwd' was invoked
// in the command line
//
// (It has to be executed here and then
// 	return true)
int
pwd(char *cmd)
{
	if (strlen(cmd) != 3)
		return 0;
	char buf[BUFLEN] = { 0 };
	if ((cmd[0] == 'p') && (cmd[1] == 'w') && (cmd[2] == 'd') &&
	    (cmd[3] == END_STRING)) {
		if (getcwd(buf, sizeof buf) != NULL) {
			printf("%s\n", buf);
			return 1;
		} else {
			snprintf(buf, sizeof buf, "cannot print working directory");
			perror(buf);
		}
	}
	return 0;
}

// returns true if `history` was invoked
// in the command line
//
// (It has to be executed here and then
// 	return true)
int
history(char *cmd)
{
	// Your code here

	return 0;
}
