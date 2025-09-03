#include "headers.h"

//to execute the commands not manually implemented
int nonMyShellCommands(int command_len, vector<string> &v_str, bool is_bg_process){

    pid_t pid = fork();

    if (pid < 0) {
        perror("failed to create child process (fork failure)"); //error creating child process
        return -1;
    }
    else if (pid == 0) { //child process will enter here
        
        setpgid(0,0);
        if(!is_bg_process){
            tcsetpgrp(STDIN_FILENO, getpid());
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGTTIN, SIG_DFL);
            signal(SIGTTOU, SIG_DFL);
        }
        else{
            //dumping the content to the null file that discards all the data written to it
            int devnull_out = openFile("/dev/null", 1, 1, 0);
            if (devnull_out != -1) {
                dup2(devnull_out, STDOUT_FILENO);
                dup2(devnull_out, STDERR_FILENO);
                closeFile(devnull_out);
            }
            signal(SIGTTIN, SIG_DFL);
            signal(SIGTTOU, SIG_DFL);
        }
           
        char* argv[command_len + 1];

        for (int j = 0; j < command_len; j++) {
            argv[j] = (char*)v_str[j].c_str();
        }
        
        argv[command_len] = NULL;//terminating the arguments

        if (execvp(argv[0], argv) == -1) {
            perror(("Error executing command: " + v_str[0] + "\n").c_str());
            exit(EXIT_FAILURE);
        }
    }
    else {
        //parent process will enter here and wait for child if a foreground process
        if (is_bg_process) {
            //for background
            cout << "Started background process with pid --> " << pid << endl <<flush;
        }
        else {
            // for foreground
            tcsetpgrp(STDIN_FILENO, pid);

            int status;
            if (waitpid(pid, &status, WUNTRACED) == -1) {
                perror("waitpid failed");
            }

            tcsetpgrp(STDIN_FILENO, getpgrp());

            if(WIFEXITED(status)) {
                int exit_status = WEXITSTATUS(status);
                if (exit_status != 0) {
                    string err = "Process " + to_string(pid) + " exited with status " + to_string(exit_status) + "\n";
                    perror(err.c_str());
                }
            }
            else if (WIFSTOPPED(status)){
                string err = "Process " +  to_string(pid) + " stopped by (Ctrl + Z) signal" +  to_string(WSTOPSIG(status)) + "\n";
                perror(err.c_str());
            }
            else if(WIFSIGNALED(status)){
                string err =  "Process " + to_string(pid) + " terminated by (Ctrl + C) signal" + to_string(WTERMSIG(status)) + "\n";
                perror(err.c_str());
            }
            else{
                return 0;
            }
        }
    }

    return 1;
}