
#include "headers.h"

// to show the initial command line
string buildMyTerminal(char *home_dir){

    char cwd[PATH_MAX];
    if(!getcwd(cwd, PATH_MAX)){
        perror("could'nt get the current working !");
        exit(1);
    }

    char sys_name[HOST_NAME_MAX];
    if(gethostname(sys_name, HOST_NAME_MAX) != 0){
        perror("could'nt get the current working !");
        exit(1);
    }

    struct passwd *user = getpwuid(getuid());

    if(!user){
        cout<<"could'nt get user id"<<endl;
        exit(1);
    }
    string username = user->pw_name;

    string curr_path(cwd);
    string home_path(home_dir);

    if (curr_path.find(home_path) == 0) {
        curr_path.replace(0, home_path.length(), "~");
    }

    return "\033[31m" + username + "@" +  sys_name + ":" + "\033[0m" + "\033[34m" + curr_path + "> " + "\033[0m";

}

// To Tokenize the string
vector<vector<string>> tokenize(char* input){
    //separating multiple command
    char* command = strtok(input, ";\n");
    vector<vector<string>> tokenized_str;
    while(command){
        vector<string> token;
        int i = 0;
        
        while(command[i] == ' ' || command[i] == '\t'){
            i++;
        }
        while(command[i] != '\0'){
            string s = "";
            while (command[i] != '\0' && command[i] != ' ' && command[i] != '\t') {
                s.push_back(command[i]);
                i++;
            }
            if(s.size() > 0){
                token.push_back(s);
            }
            while(command[i] == ' ' || command[i] == '\t'){
                i++;
            }        
        }
        tokenized_str.push_back(token);
        command = strtok(NULL, ";\n");
    }
    
    return tokenized_str;
}

//check valid integer or not, if yes then return it
int checkValidIntegerAndConvert(const char* str, const char* type){
    const char* err_string = "not a valid value for "; 
    int str_len1 = strlen(err_string);
    int str_len2 = strlen(type);
    int str_total_len = str_len1 + str_len2 + 1;


    char* to_print_err = (char*)malloc(str_total_len);
    if(!to_print_err){
        perror("Malloc failed to allocate space! \n");
        return -1;
    }

    strcpy(to_print_err, err_string);
    strcat(to_print_err, type);

    int j = 0;
    while(str[j] != '\0'){
        if(str[j] <'0' || str[j] > '9'){
            perror(to_print_err);
            return -2;
        }
        j++;
    }

    free(to_print_err);

    return stoi(str);
}


int main(){

    char init_home_cwd[PATH_MAX], prev_dir[PATH_MAX];
    if(!getcwd(init_home_cwd, PATH_MAX)){
        perror("could'nt get the home directory\n");
        exit(1);
    }

    //intializing the handlers
    signal(SIGINT, sigintHandler);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);


    pid_t pskShell_pgid = getpid();
    setpgid(pskShell_pgid, pskShell_pgid);
    tcsetpgrp(STDIN_FILENO, pskShell_pgid);

    //loading commands to so to autocomplete on TAB
    load_system_commands();
    rl_attempted_completion_function = my_completion;

    //loading previous history
    string home_path_history(init_home_cwd);
    string prev_command = "";
    queue<string> history = getHistory((home_path_history + "/history.txt").c_str());
    while(!history.empty()){
        add_history(history.front().c_str());
        prev_command = history.front();
        history.pop();
    }


    // the repetetive shell
    while(1){

        char *inp = readline(buildMyTerminal(init_home_cwd).c_str());
        if(!inp){//for Ctrl + D
            return 0;
        }

        // to add the new command to the history text file
        string whole_command(inp);

        history = getHistory((home_path_history + "/history.txt").c_str());
        if(!history.empty() && history.front() == ".%."){
            cout<<"error maintaing the history (read)"<<endl;
        }
        else{
            if (!whole_command.empty()) {
                if(prev_command != whole_command){
                    if(history.size() == 20) 
                        history.pop();
                    history.push(whole_command);
                    prev_command = whole_command;
                }
                int save_status = saveHistoryToFile(history, (home_path_history + "/history.txt").c_str());
                if(save_status == -1){
                    cout<<"error maintaing the history (write)"<<endl;
                }
            }
        }
        add_history(whole_command.c_str());


        //recieving tokenized string
        vector<vector<string>> tokenized_str = tokenize(inp);
        int no_of_commands = tokenized_str.size();
        if(no_of_commands == 0)
            continue;

        //parsing each command
        for(int i = 0; i<no_of_commands; i++){

            int command_len = tokenized_str[i].size();
            if(command_len == 0){ //if no command then skip
                break;
            }

            //executing for different commands
            if(tokenized_str[i][0] == "cd"){
                int res_val = myChangeDir(init_home_cwd, prev_dir, tokenized_str[i], command_len);
                if(res_val == -1){
                    break;
                }
                if(res_val == 0){
                    continue;
                }
            }

            //to list the files in current directory
            else if(tokenized_str[i][0] == "ls"){
                int ret_val = listFileFolders(tokenized_str[i]);
                if(ret_val == -1){
                    cout<<"error executing listing command"<<endl;
                }
            }

            //echo
            else if(tokenized_str[i][0] == "echo"){

                string text = "";
                bool for_file = 0;

                for(int j = 1; j<command_len; j++){
                    if(j != 1){
                        text += " ";
                    }
                    if(tokenized_str[i][j] == ">"){
                        for_file = 1;
                        j++;
                        string file_name_str = tokenized_str[i][j];
                        int res_val = outputRedirectTrunc(text, file_name_str);
                        if(res_val == -1){
                            break;
                        }
                        continue;
                    }
                    else if(tokenized_str[i][j] == ">>"){
                        for_file = 1;
                        j++;
                        string file_name_str = tokenized_str[i][j];
                        int res_val = outputRedirectAppend(text, file_name_str);
                        if(res_val == -1){
                            break;
                        }
                        continue;
                    }

                    text += tokenized_str[i][j];
                }
                if(!for_file)
                    cout<<text<<endl;
            }

            //pwd
            else if(tokenized_str[i][0] == "pwd"){

                char cwd[PATH_MAX];

                if (!getcwd(cwd, PATH_MAX)) {
                    perror("could'nt get the current working !");
                    return -1;
                }

                string curr_path(cwd);
                string home_path(init_home_cwd);

                if (curr_path.find(home_path) == 0) {
                    curr_path.replace(0, home_path.length(), "~");
                }
                cout<<curr_path<<endl;
            }

            //pinfo
            else if(tokenized_str[i][0] == "pinfo"){
                if(command_len > 2){
                    cout<<"uneccessary parameters for pinfo"<<endl;
                    continue;
                }
                programInfo(tokenized_str[i]);
            }

            //history
            else if(tokenized_str[i][0] == "history"){

                queue<string> cmd_hist = getHistory((home_path_history + "/history.txt").c_str());

                if(!history.empty() && history.front() == ".%.")
                    cout<<"error executing the command"<<endl;

                if(command_len > 2){
                    cout<<"uneccessary parameters"<<endl;
                }
                else if(command_len == 1){
                    printHistory(10, cmd_hist);
                    continue;
                }
                else if(tokenized_str[i][1].size()){
                    int ret_val = checkValidIntegerAndConvert(tokenized_str[i][1].c_str(), "history command");
                    if(ret_val == -1){
                        cout<<"error verifying the value of history"<<endl;
                    }
                    else if(ret_val == -2){
                        cout<<"wrong kind of value is given as parameter for history command"<<endl;
                    }
                    else{
                        if(ret_val <= 0 && ret_val > 20){
                            cout<<"min history 1 shown, max history 20 shown"<<endl;
                        }
                        else
                            printHistory(ret_val, cmd_hist);
                    }

                }
                else{
                    cout<<"wrong kind of parameter give for history command"<<endl;
                }

            }

            //to search for file or folder
            else if(tokenized_str[i][0] == "search"){

                for(int j = 1; j<command_len; j++){
                    int true_count = 0;
                    cout<<"for : " + tokenized_str[i][j]<<" ---> ";
                    int ret_val = searchFileFolder(init_home_cwd, tokenized_str[i][j], &true_count);
                    if(ret_val == -1){
                        cout<<"internal error while searching for file or folder"<<endl;
                        continue;
                    }
                    if(true_count == 0){
                        cout<<"False"<<endl;
                    }
                }
                    
            }

            else if(tokenized_str[i][0] == "exit"){
                return 0;
            }
            
            else{
                //use of execvp for non myshell commands
                bool is_background = false;

                //checkin for background process if 
                if (!tokenized_str[i].empty() && tokenized_str[i].back() == "&") {
                    is_background = true;
                    tokenized_str[i].pop_back();
                    command_len--;
                }

                int ret_val = nonMyShellCommands(command_len, tokenized_str[i], is_background);
                if(ret_val == -1){
                    cout<<"error while trying to execute you command";
                }
                else if(ret_val == 0){
                    cout<<"some other kind of error with child process occured";
                }

            }
        }

    }
    return 0;
}


