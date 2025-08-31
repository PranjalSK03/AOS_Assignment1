#include "headers.h"

int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append){
    int file_desc;
    if(flag_read && flag_write){
        //open in read and write mode both
        file_desc = open(file_name, O_RDWR | O_CREAT, 0600);
        if(file_desc == -1){
            perror("Error !!! could'nt open the file in read write mode\n");
        }
    }
    else if(flag_read){
        //open in read only mode
        file_desc = open(file_name, O_RDONLY, 0644);

        if(file_desc == -1){
            if(errno == ENOENT){
                write(STDERR_FILENO, "No File named : ", strlen("No File named : "));
                write(STDERR_FILENO, file_name, strlen(file_name));
                perror("\n");
            }
            else{
                perror("Error !!! could'nt open the file\n");
            }
        }
    } 
    else if(flag_write && !flag_append){
        //open file in write only mode, and if no file exits create it, or if file exists then clear its content
        file_desc = open(file_name, O_TRUNC | O_WRONLY | O_CREAT, 0644);
        if(file_desc == -1){
            perror("Error !!! could'nt open file to write \n");
        }
    }
    else if(flag_write && flag_append){
        file_desc = open(file_name, O_APPEND | O_WRONLY, 0644);
        if(file_desc == -1){
            perror("Error !!! could'nt open file to write \n");
        }
    }
    else{
        perror("Invalid operation choosen to do with a file \n");
        return -1;
    }
    
    return file_desc;
}

int closeFile(int file_desc){
    if(close(file_desc) == -1){
        perror("error occured while closing a file\n");
        return -1;
    }
    return 1;
}


