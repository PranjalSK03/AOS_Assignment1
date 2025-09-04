#include "headers.h"

int myChangeDir(char* home_dir, char* prev_dir, vector<string> &command_parameters, int command_len){

    if(command_len > 2){
        cout<<"uneccessary parameters for cd"<<endl;
        return 0;
    }

    char cwd[PATH_MAX];
    if (!getcwd(cwd, PATH_MAX)) {
        perror("could'nt get the current working !");
        return -1;
    }

    string curr_dir_str(cwd);
    string home_dir_str(home_dir);
    string prev_dir_str(prev_dir);
    string target_dir_str;
    
    if(command_len == 1 || command_parameters[1] == "~"){
        target_dir_str = getenv("HOME");
    }
    else if(command_parameters[1] == "."){
        target_dir_str = curr_dir_str + "/.";
    }
    else if(command_parameters[1] == ".."){
        target_dir_str = curr_dir_str + "/..";
    }
    else if(command_parameters[1] == "-"){
        if (prev_dir_str.length() == 0) {
            perror("for there is no previous directory to move to\n");
            return -1;
        }
        target_dir_str = prev_dir_str;
        cout<<prev_dir_str<<"\n"; 
    }
    else{
        target_dir_str = command_parameters[1];
    }

    if (chdir(target_dir_str.c_str()) != 0) {
        perror("directory path given not correct");
        return -1;
    }
    else//saveing previous directory
        strcpy(prev_dir, cwd);

    return 1;
}