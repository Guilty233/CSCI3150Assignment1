#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

/*	
    |-----------Group Information-----------|
    |---------------------------------------|
*/

typedef struct {
    char **argv;
    int argc;
} Command;

void spawn_proc(int in_fd, int out_fd, Command *cmd) {
    pid_t child_pid = fork();
    
    if (child_pid < 0) {
        perror("fork() error \n");
        exit(1);
    }
    
    if (child_pid == 0) {  
        if (in_fd != STDIN_FILENO) {
            close(STDIN_FILENO);
            dup(in_fd);
            close(in_fd);
        }

        if (out_fd != STDOUT_FILENO) {
            close(STDOUT_FILENO);
            dup(out_fd);
            close(out_fd);
        }

        if (execvp(cmd->argv[0], cmd->argv) < 0) {
            perror("execvp() error \n");
            exit(1);
        }
    }
}

Command* create_command(char **args, int start, int end) {
    Command *cmd = malloc(sizeof(Command));
    cmd->argc = end - start;
    cmd->argv = malloc(sizeof(char *) * (cmd->argc + 1));
    for (int i = 0; i < cmd->argc; i++) {
        cmd->argv[i] = args[start + i];
    }
    cmd->argv[cmd->argc] = NULL;
    return cmd;
}

static void free_command(Command *cmd) {
    if (cmd) {
        free(cmd->argv);
        free(cmd);
    }
}

int shell_execute(char **args, int argc) {
    if (!args || argc <= 0) 
        return 0;
    if (strcmp(args[0], "EXIT") == 0) 
        return -1;
    int status, child_pid, wait_return;
    int pipe_fd[2];
    int input_fd = STDIN_FILENO;
    int head = 0, tail = 0;

    while (head < argc) {
        tail = head;
        while (tail < argc && args[tail] != NULL && strcmp(args[tail], "|") != 0) 
            tail++;
        Command *cmd = create_command(args, head, tail);
        if (tail >= argc || args[tail] == NULL) {
            spawn_proc(input_fd, STDOUT_FILENO, cmd);
            free_command(cmd);
            if (input_fd != STDIN_FILENO) 
                close(input_fd);
            break;
        } else {
            if (pipe(pipe_fd) < 0) {
                free_command(cmd);
                return 0;
            }
            spawn_proc(input_fd, pipe_fd[1], cmd);
            close(pipe_fd[1]);
            if (input_fd != STDIN_FILENO) {
                close(input_fd);
            }
            input_fd = pipe_fd[0];
            free_command(cmd);
            head = tail + 1;
        }
    }
    
    while (wait_return = wait(&status) > 0);

    return 0;
}