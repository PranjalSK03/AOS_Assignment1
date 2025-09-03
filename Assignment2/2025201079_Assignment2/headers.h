#ifndef HEADERS_H
#define HEADERS_H

#include <bits/stdc++.h>
#include <stdio.h>
#include <unistd.h>
#include <pwd.h>
#include <limits.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <fcntl.h> 
#include <sys/wait.h>
#include <sys/stat.h> 
#include <sys/utsname.h>
#include <set>
#include <cstdlib> 
#include <dirent.h>
#include <grp.h>
#include <time.h>
#include <iomanip>
#include <signal.h>


using namespace std;

//signal handler
void sigintHandler(int signum);
void sigchldHandler(int sig);

// for file handling
int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

//redirection function
int inputRedirect(string file_name_str);
int outputRedirectAppend(string s, string file_name_str);
int outputRedirectTrunc(string s, string file_name_str);

//main.cpp functions
string buildMyTerminal(char *home_dir);
vector<string> tokenize_level1(char* input);
vector<string> tokenize_space(string &l1_tokenization);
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
int listFileFolders(vector<string> &command);

//for program information command (pinfo)
string convertFileContentToString(const string &path);
void programInfo(const vector<string> &command);

//cmd.cpp
int command_decision(vector<string> &tokenized_str, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history);

//pipeline.cpp
int executeBuiltinWithPipe(vector<string> &cmd, int in_fd, int out_fd, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history);
int runPipeline(vector<vector<string>> &commands, char* init_home_cwd, char* prev_dir, string &home_path_history, queue<string> &history);


#endif