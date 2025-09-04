#ifndef HEADERS_H
#define HEADERS_H

#include <bits/stdc++.h>
#include <stdio.h>
#include <unistd.h>
#include <pwd.h>
#include <limits.h>
#include <dirent.h>
#include <grp.h>
#include <time.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <fcntl.h> 
#include <sys/wait.h>
#include <sys/stat.h> 
#include <sys/utsname.h>
#include <cstdlib> 
#include <iomanip>
#include <signal.h>


using namespace std;

//to store the redirection details
struct Redirection {
    bool input_redir;
    bool output_redir;
    bool append_redir;
    string input_file_name;
    string output_file_name;

    Redirection(){
        input_redir = 0;
        output_redir = 0;
        append_redir = 0;
        input_file_name = "";
        output_file_name = "";
    }
};

//signal handlers
void sigintHandler(int signum);
void sigchldHandler(int sig);

// for file handling
int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

//main.cpp functions
string buildMyTerminal(char *home_dir);
int checkValidIntegerAndConvert(const char* str, const char* type);

//for the history manintainence
queue<string> getHistory(const char *history_file_path);
int saveHistoryToFile(queue<string> &history, const char *history_file_path);
void printHistory(int n, queue<string> &history);

//for the cd command
int myChangeDir(char* home_dir, char* prev_dir, vector<string> &command_parameters, int command_len);

//for the  commands no said to be executed
int nonMyShellCommands(int command_len, vector<string> &v_str, bool is_bg_process);

//for searching the folders for a file
int searchFileFolder(const char* dir_to_search, string &file_name_to_search, int *count);

//for the command auto complete
void load_system_commands();
char* command_generator(const char* text, int state);
char** my_completion(const char* text, int start, int end);

//for list command (ls)
void printPermissions(mode_t mode);
string expandHome(string &path);
int listFileFolders(vector<string> &command);

//for program information command (pinfo)
string convertFileContentToString(const string &path);
void programInfo(const vector<string> &command);

//tokenization
Redirection tokenize_redir(vector<string> &tokens);
vector<string> tokenize_pipe(string &input);
vector<string> tokenize_level1(char* input);
vector<string> tokenize_space(string &l1_tokenization);

//pipeline.cpp
int executeBuiltinWithPipe(vector<string> &cmd, int in_fd, int out_fd, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history);
int runPipeline(vector<vector<string>> &commands, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history);

//cmd.cpp
int command_decision(vector<string> &tokenized_str, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history);



#endif