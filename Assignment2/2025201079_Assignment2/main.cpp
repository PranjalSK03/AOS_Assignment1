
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
        cout<<"could'nt get user id\n"<<flush;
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

vector<string> tokenize_space(string &l1_tokenization){

    vector<string> tokenized_str;

    int j = 0;
    while(l1_tokenization[j] == ' ' || l1_tokenization[j] == '\t'){
        j++;
    }
    while(l1_tokenization[j] != '\0'){
        string s = "";
        while (l1_tokenization[j] != '\0' && l1_tokenization[j] != ' ' && l1_tokenization[j] != '\t') {
            s.push_back(l1_tokenization[j]);
            j++;
        }
        if(s.size() > 0){
            tokenized_str.push_back(s);
        }
        while(l1_tokenization[j] == ' ' || l1_tokenization[j] == '\t'){
            j++;
        }        
    }
    
    return tokenized_str;
    
}

// To Tokenize the string on basis of ; and \n
vector<string> tokenize_level1(char* input){
    //separating multiple command
    char* command = strtok(input, ";\n");
    vector<string> tokenized_str_l1;
    while(command){
        string cmd(command);
        tokenized_str_l1.push_back(cmd);
        command = strtok(NULL, ";\n");
    }
    
    return tokenized_str_l1;
}

// To tokenize the string basis on pipe
vector<string> tokenize_pipe(string &input) {
    vector<string> result;
    string temp = "";

    for (char c : input) {
        if (c == '|') {
            if (!temp.empty()) {
                result.push_back(temp);
                temp = "";
            }
        } else {
            temp.push_back(c);
        }
    }

    if (!temp.empty()) {
        result.push_back(temp);
    }

    return result;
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
    signal(SIGCHLD, sigchldHandler);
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


    vector<pid_t> bg_process;

    // the repetetive shell
    while(1){

        char *inp = readline(buildMyTerminal(init_home_cwd).c_str());

        if(!inp){
            return 0;
        }

        // to add the new command to the history text file
        string whole_command(inp);

        history = getHistory((home_path_history + "/history.txt").c_str());
        if(!history.empty() && history.front() == ".%."){
            cout<<"error maintaing the history (read)\n"<<flush;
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
                    cout<<"error maintaing the history (write)\n"<<flush;
                }
            }
        }
        add_history(whole_command.c_str());

        //recieving tokenized string
        vector<string> commands = tokenize_level1(inp);
        int no_of_commands = commands.size();
        if(no_of_commands == 0)
            continue;

        //parsing each command
        for(int i = 0; i<no_of_commands; i++){

            bool hasPipe = false;
            for (char c : commands[i]) {
                if (c == '|') {
                    hasPipe = true;
                    break;
                }
            }

            if(hasPipe){
                vector<string> pipe_commands = tokenize_pipe(commands[i]);
                vector<vector<string>> tokenized_str;
                for(int j = 0; j<pipe_commands.size(); j++){
                    tokenized_str.push_back(tokenize_space(pipe_commands[j]));
                }
                runPipeline(tokenized_str, init_home_cwd, prev_dir, home_path_history, history);
            }
            else{
                vector<string> tokenized_str = tokenize_space(commands[i]);
                int decision = command_decision(tokenized_str, init_home_cwd, prev_dir, home_path_history, history);
                if(decision == -1){
                    return 0;
                }
                else if(decision == 0){
                    break;
                }
                else{
                    continue;
                }
            }

            
        }

    }
    return 0;
}


