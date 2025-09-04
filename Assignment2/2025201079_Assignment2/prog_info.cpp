#include "headers.h"

// Helper function to read a file into a string (low-level I/O)
string convertFileContentToString(const string &path){
    int fd = openFile(path.c_str(), 1, 0, 0);
    if (fd == -1) {
        perror("error reading file for pinfo\n");
        return "";
    }

    string content;
    char buffer[4096];
    ssize_t units_read;

    while ((units_read = read(fd, buffer, 4096)) > 0) {
        content.append(buffer, units_read);
    }
    if (units_read == -1) {
        perror(("error while reading (pinfo)" + path).c_str());
    }

    if(closeFile(fd) == -1){
        perror("error closing file for (pinfo)");
    }

    return content;
}

// Actual pinfo function
void programInfo(const vector<string> &command){
    pid_t pid;

    if (command.size() == 1) {
        pid = getpid();
    } 
    else{
        pid = checkValidIntegerAndConvert(command[1].c_str(), "program id");
        if(pid == -1)
            return;
    }

    cout << "pid -- " << pid << "\n";

    // 1. /proc/<pid>/stat → status + pgrp info
    string prog_status_path = "/proc/" + to_string(pid) + "/stat";
    string status = convertFileContentToString(prog_status_path);

    if(!status.empty()){
        stringstream ss(status); //tokenizing the data recived 

        int pidNum;
        string comm;
        char state;
        int ppid, pgrp, session, tty_nr, tpgid;
        unsigned long flags;
        unsigned long long vsize;

        ss >> pidNum >> comm >> state >> ppid >> pgrp >> session >> tty_nr >> tpgid;
        
        pid_t fg_pgrp = tcgetpgrp(STDIN_FILENO);
        if (pgrp == fg_pgrp) {
            cout << "Process status -- " << state << "+\n";
        } else {
            cout << "Process status -- " << state << "\n";
        }
    }
    else{
        cout<<"could'nt get program status"<<endl;
    }

    // 2. /proc/<pid>/statm → memory usage
    string prog_mem_stat_path = "/proc/" + to_string(pid) + "/statm";
    string mem_status = convertFileContentToString(prog_mem_stat_path);
    
    if (!mem_status.empty()) {
        stringstream ss(mem_status);
        unsigned long size;
        long page_size = sysconf(_SC_PAGESIZE);
        ss >> size;
        cout << "memory -- " << size*page_size << " bytes\n";
    }
    else{
        cout<<"could'nt get program memory status using pinfo"<<endl;
    }

    // 3. /proc/<pid>/exe → executable path
    string prog_exe_path = "/proc/" + to_string(pid) + "/exe";
    char exe_buffer[PATH_MAX];

    ssize_t len = readlink(prog_exe_path.c_str(), exe_buffer, sizeof(exe_buffer) - 1);
    if (len != -1) {
        exe_buffer[len] = '\0';
        cout << "Executable Path -- " << exe_buffer << "\n";
    } else {
        perror(("exe file can't be read using pinfo for --- " + to_string(pid)).c_str());
    }
}