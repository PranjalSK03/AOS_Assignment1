#include "headers.h"

int executeBuiltinWithPipe(vector<string> &cmd, int in_fd, int out_fd, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history){
    
    int saved_stdin = dup(STDIN_FILENO);
    int saved_stdout = dup(STDOUT_FILENO);

    if (in_fd != STDIN_FILENO) {
        dup2(in_fd, STDIN_FILENO);
    }
    if (out_fd != STDOUT_FILENO) {
        dup2(out_fd, STDOUT_FILENO);
    }


    if(cmd[0] == "ls" || cmd[0] == "cd" || cmd[0] == "search" || cmd[0] == "pinfo" || cmd[0] == "echo" || cmd[0] == "exit" || cmd[0] == "history"){
        int decision = command_decision(cmd, init_home_cwd, prev_dir, home_path_history, history);
    }
    else{
        vector<char*> argv;
        for (string &s : cmd) argv.push_back((char*)s.c_str());
        argv.push_back(NULL);
        execvp(argv[0], argv.data());
        perror("execvp failed");
        exit(1);
    }

    // Restore stdin/stdout
    dup2(saved_stdin, STDIN_FILENO);
    dup2(saved_stdout, STDOUT_FILENO);
    close(saved_stdin);
    close(saved_stdout);

    return 0;
}


int runPipeline(vector<vector<string>> &commands, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history) {
    int n = commands.size();
    int pipes[n-1][2];

    for (int i = 0; i < n-1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe failed");
            return -1;
        }
    }

    for (int i = 0; i < n; i++) {
        pid_t pid = fork();
        if (pid == 0) { // child
            int in_fd = (i == 0 ? STDIN_FILENO : pipes[i-1][0]);
            int out_fd = (i == n-1 ? STDOUT_FILENO : pipes[i][1]);

            // close unused pipes
            for (int j = 0; j < n-1; j++) {
                if (j != i-1) close(pipes[j][0]);
                if (j != i) close(pipes[j][1]);
            }

            executeBuiltinWithPipe(commands[i], in_fd, out_fd, init_home_cwd, prev_dir, home_path_history, history);
            exit(0);
        }
    }

    // Parent closes all pipes
    for (int i = 0; i < n-1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    // Wait for all children
    for (int i = 0; i < n; i++) {
        int status;
        wait(&status);
    }

    return 0;
}