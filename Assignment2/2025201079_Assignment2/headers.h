#ifndef HEADERS_H
#define HEADERS_H

#include <bits/stdc++.h>
#include <stdio.h>
#include <unistd.h>
#include <pwd.h>
#include <sys/utsname.h>
#include <limits.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <fcntl.h> 
#include <signal.h>

using namespace std;

// for file handling
int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

//redirection function
int inputRedirect(string file_name_str);
int outputRedirectAppend(string s, string file_name_str);
int outputRedirectTrunc(string s, string file_name_str);

//main.cpp functions
string buildMyTerminal(char *home_dir);
vector<vector<string>> tokenize(char* input);

//for the history manintainence
queue<string> getHistory(const char *history_file_path);
int saveHistoryToFile(queue<string> &history, const char *history_file_path);
void printHistory(int n, queue<string> &history);

//for the cd command
int myChangeDir(char* home_dir, char* prev_dir, vector<string> &command_parameters, int command_len);


#endif