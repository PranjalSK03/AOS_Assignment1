#include "headers.h"

int command_decision(vector<string> &tokenized_str, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history){

    int command_len = tokenized_str.size();
    if (command_len == 0) 
        return 0;

    //redirection chekcking and application
    Redirection rinfo = tokenize_redir(tokenized_str);
    command_len = tokenized_str.size();
    if(command_len == 0){ //after redirection parsing checking if no command
        return 0;
    }

    // backup stdin/stdout if redirection is needed
    int saved_stdin = -1, saved_stdout = -1;
    if (rinfo.input_redir)  
        saved_stdin = dup(STDIN_FILENO);
    if (rinfo.output_redir) 
        saved_stdout = dup(STDOUT_FILENO);

    // apply redirections
    if (rinfo.input_redir) {
        int fd_in = openFile(rinfo.input_file_name.c_str(), 1, 0, 0);
        if (fd_in < 0) {
            perror("input redirection Failed !!!");
            return 1; 
        }
        dup2(fd_in, STDIN_FILENO);
        closeFile(fd_in);
    }
    if (rinfo.output_redir) {
        int fd_out = -1;
        if(rinfo.append_redir)
            fd_out = openFile(rinfo.output_file_name.c_str(), 0, 1, 1);
        else
            fd_out = openFile(rinfo.output_file_name.c_str(), 0, 1, 0);

        if (fd_out < 0) {
            perror("output redirection Failed !!!");
            return 1;
        }
        dup2(fd_out, STDOUT_FILENO);
        closeFile(fd_out);
    }

    //exit
    if(tokenized_str[0] == "exit"){
        // restore stdin/stdout
        if (saved_stdin != -1) {
            dup2(saved_stdin, STDIN_FILENO);
            closeFile(saved_stdin);
        }
        if (saved_stdout != -1) {
            dup2(saved_stdout, STDOUT_FILENO);
            closeFile(saved_stdout);
        }
        return -1;
    }

    //executing for different commands
    else if(tokenized_str[0] == "cd"){
        int res_val = myChangeDir(init_home_cwd, prev_dir, tokenized_str, command_len);
        if(res_val == -1){

            if (saved_stdin != -1) {
                dup2(saved_stdin, STDIN_FILENO);
                closeFile(saved_stdin);
            }
            if (saved_stdout != -1) {
                dup2(saved_stdout, STDOUT_FILENO);
                closeFile(saved_stdout);
            }
            return 0;
        }
        if(res_val == 0){

            // restore stdin/stdout
            if (saved_stdin != -1) {
                dup2(saved_stdin, STDIN_FILENO);
                closeFile(saved_stdin);
            }
            if (saved_stdout != -1) {
                dup2(saved_stdout, STDOUT_FILENO);
                closeFile(saved_stdout);
            }
            return 1;
        }
    }

    //to list the files in current directory
    else if(tokenized_str[0] == "ls"){
        int ret_val = listFileFolders(tokenized_str);
        if(ret_val == -1){
            cout<<"error executing listing command\n"<<flush;
        }
    }

    //echo
    else if(tokenized_str[0] == "echo"){
        for(int j = 1 ; j<command_len; j++){
            if(j != 1)
                cout<<" "<<flush;
            cout<<tokenized_str[j]<<flush;
        }
        cout<<endl<<flush;
    }

    //pwd
    else if(tokenized_str[0] == "pwd"){

        char cwd[PATH_MAX];

        if (!getcwd(cwd, PATH_MAX)) {
            perror("could'nt get the current working !");
            // restore stdin and stdout
            if (saved_stdin != -1) {
                dup2(saved_stdin, STDIN_FILENO);
                closeFile(saved_stdin);
            }
            if (saved_stdout != -1) {
                dup2(saved_stdout, STDOUT_FILENO);
                closeFile(saved_stdout);
            }
            return 1;
        }

        string curr_path(cwd);
        string home_path(init_home_cwd);

        if (curr_path.find(home_path) == 0) {
            curr_path.replace(0, home_path.length(), "~");
        }
        cout<<curr_path<<endl;
    }

    //pinfo
    else if(tokenized_str[0] == "pinfo"){
        if(command_len > 2){
            cout<<"uneccessary parameters for pinfo\n"<<flush;
            // restore stdin/stdout
            if (saved_stdin != -1) {
                dup2(saved_stdin, STDIN_FILENO);
                closeFile(saved_stdin);
            }
            if (saved_stdout != -1) {
                dup2(saved_stdout, STDOUT_FILENO);
                closeFile(saved_stdout);
            }
            return 1;
        }
        programInfo(tokenized_str);
    }

    //history
    else if(tokenized_str[0] == "history"){

        queue<string> cmd_hist = getHistory((home_path_history + "/history.txt").c_str());

        if(!history.empty() && history.front() == ".%.")
            cout<<"error executing the command\n"<<flush;

        if(command_len > 2){
            cout<<"uneccessary parameters\n"<<flush;
        }
        else if(command_len == 1){
            printHistory(10, cmd_hist);
            // restore stdina and stdout
            if (saved_stdin != -1) {
                dup2(saved_stdin, STDIN_FILENO);
                closeFile(saved_stdin);
            }
            if (saved_stdout != -1) {
                dup2(saved_stdout, STDOUT_FILENO);
                closeFile(saved_stdout);
            }
            return 1;
        }
        else if(tokenized_str[1].size()){
            int ret_val = checkValidIntegerAndConvert(tokenized_str[1].c_str(), "history command");
            if(ret_val == -1){
                cout<<"error verifying the value of history\n"<<flush;
            }
            else if(ret_val == -2){
                cout<<"wrong kind of value is given as parameter for history command\n"<<flush;
            }
            else{
                if(ret_val <= 0 && ret_val > 20){
                    cout<<"min history 1 shown, max history 20 shown\n"<<flush;
                }
                else
                    printHistory(ret_val, cmd_hist);
            }

        }
        else{
            cout<<"wrong kind of parameter give for history command\n"<<flush;
        }

    }

    //to search for file or folder
    else if(tokenized_str[0] == "search"){

        for(int j = 1; j<command_len; j++){
            int true_count = 0;
            cout<<"for : " + tokenized_str[j]<<" ---> ";
            int ret_val = searchFileFolder(init_home_cwd, tokenized_str[j], &true_count);
            if(ret_val == -1){
                cout<<"internal error while searching for file or folder\n"<<flush;
                continue;
            }
            if(true_count == 0){
                cout<<"False\n"<<flush;
                break;
            }
        }
            
    }
    
    else{
        //use of execvp for non myshell commands
        bool is_background = false;

        //checkin for background process if 
        if (!tokenized_str.empty() && tokenized_str.back() == "&") {
            is_background = true;
            tokenized_str.pop_back();
            command_len--;
        }

        int ret_val = nonMyShellCommands(command_len, tokenized_str, is_background);
        if(ret_val == -1){
            cout<<"error while trying to execute you command\n"<<flush;
        }
        else if(ret_val == 0){
            cout<<"some other kind of error with child process occured\n"<<flush;
        }

    }

    // restore stdin/stdout
    if (saved_stdin != -1) {
        dup2(saved_stdin, STDIN_FILENO);
        closeFile(saved_stdin);
    }
    if (saved_stdout != -1) {
        dup2(saved_stdout, STDOUT_FILENO);
        closeFile(saved_stdout);
    }

    return 1;
}