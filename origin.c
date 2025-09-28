#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

typedef struct {
	char **argv;
	int argc;
} Command;

void spawn_command(int in, int out, Command *cmd){
	pid_t child_pid;

	if((child_pid = fork()) < 0){
		perror("fork() error \n");
	}
	
	if (child_pid == 0 ){

		if (in != STDIN_FILENO){
			close(STDIN_FILENO);
			dup(in);
			close(in);
		}

		if (out != STDOUT_FILENO){
			close(STDOUT_FILENO);
			dup(out);
			close(out);
		}

		if (execvp(cmd->argv[0], cmd->argv) < 0){
			perror("execvp() error");
			exit(1);
		}

	}
}

int shell_execute(char ** args, int argc){

	if ( strcmp(args[0], "EXIT") == 0)
		return -1;
	
	int PIPE_FD[2];
	int INPUT_FD = STDIN_FILENO;
	int OUTPUT_FD = STDOUT_FILENO;
	int head = 0;
	int tail = 0;
	int child_pid, wait_return, status;
	while (head < argc - 1){
		
		while(tail < argc - 1 && args[tail][0] != '|') 
			tail++;
		
		Command *cmd = malloc(sizeof(Command));
		cmd->argc = tail - head;
		cmd->argv = malloc(sizeof(char *) * (tail - head + 1));
		for (int i = 0; i < tail - head; i++)
			cmd->argv[i] = (args + head)[i];
		cmd->argv[tail - head] = NULL;

		if (tail == argc - 1){
			OUTPUT_FD = STDOUT_FILENO;
			
            if((child_pid = fork()) < 0){
                perror("fork() error \n");
            }
            
            if (child_pid == 0 ){

                if (INPUT_FD != STDIN_FILENO){
                    close(STDIN_FILENO);
                    dup(INPUT_FD);
                    close(INPUT_FD);
                }

                if (OUTPUT_FD != STDOUT_FILENO){
                    close(STDOUT_FILENO);
                    dup(OUTPUT_FD);
                    close(OUTPUT_FD);
                }

                if (execvp(cmd->argv[0], cmd->argv) < 0){
                    perror("execvp() error");
                    exit(1);
                }

            }
		} else {
			
			pipe(PIPE_FD);
			OUTPUT_FD = PIPE_FD[1];
            pid_t child_pid;
            if((child_pid = fork()) < 0){
                perror("fork() error \n");
            }
			if (child_pid == 0 ){

                if (INPUT_FD != STDIN_FILENO){
                    close(STDIN_FILENO);
                    dup(INPUT_FD);
                    close(INPUT_FD);
                }

                if (OUTPUT_FD != STDOUT_FILENO){
                    close(STDOUT_FILENO);
                    dup(OUTPUT_FD);
                    close(OUTPUT_FD);
                }

                if (execvp(cmd->argv[0], cmd->argv) < 0){
                    perror("execvp() error");
                    exit(1);
                }

            }
			INPUT_FD = PIPE_FD[0];
		}
		close(PIPE_FD[1]);
		free(cmd);
		if (tail >= argc - 1) 
            break;
		if (args[tail][0] == '|') {
    		tail += 1;
    		head = tail;
		} else {
    		break;
		}
	}

	while ((wait_return = wait(&status)) > 0); 

	return 0;
}