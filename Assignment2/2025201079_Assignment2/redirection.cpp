#include "headers.h"

int inputRedirect(string file_name_str){
    return 1;
}
int outputRedirectAppend(string s, string file_name_str){
    int fd = openFile(file_name_str.c_str(), 0, 1, 1);
    if (fd == -1) {
        return -1;
    }

    int units_written = write(fd, s.c_str(), strlen(s.c_str()));
    if(units_written == -1){
        perror("error occured while writing file");
        if(closeFile(fd) == -1){
            return -1;
        }
        return -1;
    }

    if(closeFile(fd) == -1){
        return -1;
    }

    return 1;
}
int outputRedirectTrunc(string s, string file_name_str){
    int fd = openFile(file_name_str.c_str(), 0, 1, 0);
    if (fd == -1) {
        return -1;
    }

    int units_written = write(fd, s.c_str(), strlen(s.c_str()));
    if(units_written == -1){
        perror("error occured while writing file");
        if(closeFile(fd) == -1){
            return -1;
        }
        return -1;
    }

    if(closeFile(fd) == -1){
        return -1;
    }

    return 1;
}