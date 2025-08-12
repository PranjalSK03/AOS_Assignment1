#include<iostream>
#include<unistd.h>
#include<sys/stat.h>
#include<sys/types.h>
#include<fcntl.h>
#include<string.h>
using namespace std;

//reversing a string
void flipString(char* str, ssize_t n){
    for(ssize_t i = 0; i < n/2; i++){
        char temp = str[i];
        str[i] = str[n - i -1];
        str[n - i -1] = temp;
    }
}

void checkDirExists(const char *dirname){
   
    struct stat dir_status = {0};

    if(stat(dirname, &dir_status) == -1){
        perror("Directory is created : No\n");
        exit(1);
    }
    else{
        if(S_ISDIR(dir_status.st_mode))
            write(STDOUT_FILENO, "Directory is created : Yes\n", strlen("Directory is created : Yes\n"));
        else{
            perror("Someother problem with reading directory\n");
            exit(1);
        }
    }

    return;
}

// to open the file and return the file descriptor for it
int openFile(const char* file_name){
    int file_desc = open(file_name, O_RDONLY, 0400);

    if(file_desc == -1){
        if(errno == ENOENT){
            write(STDERR_FILENO, "No File named : ", strlen("No File named : "));
            write(STDERR_FILENO, file_name, strlen(file_name));
            write(STDOUT_FILENO, "\n", strlen("\n"));
        }
        else{
            perror("Error !!! could'nt open the file\n");
        }
        exit(1);
    }

    return file_desc;
}

//function to close a file
void closeFile(int file_desc){
    if(close(file_desc) == -1){
        perror("error occured while closing a file\n");
        exit(1);
    }
}

ssize_t getFileSize(int file_desc){
    struct stat file_status;
    if(fstat(file_desc, &file_status) == -1){
        perror("could'nt get the file status !\n");
        closeFile(file_desc);
        exit(1);
    }
    return file_status.st_size;
}

//to compare file size
bool compareFileSizes(int file_desc_new, int file_desc_old){

    ssize_t file_new_sz = getFileSize(file_desc_new);
    ssize_t file_old_sz = getFileSize(file_desc_old);

    if(file_new_sz == file_old_sz){
        return 1;
    }
    
    return 0;

}

//check valid integer or not, if yes then return it
long long checkValidIntegerAndConvert(const char* str, const char* type){
    const char* err_string = "not a valid value for "; 
    int str_len1 = strlen(err_string);
    int str_len2 = strlen(type);
    int str_total_len = str_len1 + str_len2 + 1;


    char* to_print_err = (char*)malloc(str_total_len);
    if(!to_print_err){
        perror("Malloc failed to allocate space! \n");
        exit(1);
    }

    strcpy(to_print_err, err_string);
    strcat(to_print_err, type);

    int j = 0;
    if(str[j] == '-')
        j++;
    if(str[j] == '\0'){
        perror(to_print_err);
        exit(1);
    }
    while(str[j] != '\0'){
        if(str[j] <'0' || str[j] > '9'){
            perror(to_print_err);
            exit(1);
        }
        j++;
    }

    free(to_print_err);

    return stoll(str);
}

//dynamically decide block size 
ssize_t decideBlockSize(ssize_t file_size){
    ssize_t block_size;
     //dynamic size of block according to the size of file
    if(file_size < 10485760) //if less than 10 MB
        block_size = 128;//128B
    else if(file_size < 524288000) //if less than 500 MB
        block_size = 1024;//1KB
    else if(file_size < 1073741824) //if less than 1 GB
        block_size = 4LL*1024;//4KB
    else                                 // if more than or equal to 1GB
        block_size = 512LL*1024;//512KB

    return block_size;
}


// To valid if block by block reversal was successful
void blockReversalValidation(const char* file_name_new, const char* file_name_old, int file_desc_new, int file_desc_old, long long block_size){

    char* read_buffer_new = (char*)malloc(block_size);
    if(!read_buffer_new){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    char* read_buffer_old = (char*)malloc(block_size);
    if(!read_buffer_old){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    ssize_t units_read_new, units_read_old;
    bool flag = 1;

    while(flag){

        units_read_new = read(file_desc_new, read_buffer_new, block_size);
        if(units_read_new == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        flipString(read_buffer_new, units_read_new);

        units_read_old = read(file_desc_old, read_buffer_old, block_size);
        if(units_read_old == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        if(units_read_old == 0 && units_read_new == 0){
            break;
        }

        if(units_read_old != units_read_new || strcmp(read_buffer_new, read_buffer_old) != 0){
            flag = 0;
            cout<<"0_broke";
        }

    }

    if(flag == 0)
        write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
    else
        write(STDOUT_FILENO, "Whether file contents are correctly processed : Yes\n", strlen("Whether file contents are correctly processed : Yes\n"));

    closeFile(file_desc_new);
    closeFile(file_desc_old);
    free(read_buffer_new);
    free(read_buffer_old);
}

void fullReversalValidation(const char* file_name_new, const char* file_name_old, int file_desc_new, int file_desc_old){

    ssize_t file_new_sz = getFileSize(file_desc_new);

    long long block_size = decideBlockSize(file_new_sz);

    char* read_buffer_new = (char*)malloc(block_size);
    if(!read_buffer_new){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    char* read_buffer_old = (char*)malloc(block_size);
    if(!read_buffer_old){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    ssize_t units_read_new, units_read_old;
    bool flag = 1;
    off_t ptr = file_new_sz;

    while(flag){

        units_read_old = read(file_desc_old, read_buffer_old, block_size);
        if(units_read_old == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        ssize_t units_to_read = min((ssize_t)block_size, ptr);

        ptr = ptr - units_to_read;

        if(lseek(file_desc_new, ptr, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        units_read_new = read(file_desc_new, read_buffer_new, units_to_read);
        if(units_read_new == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        flipString(read_buffer_new, units_read_new);

        if(units_read_old == 0 && units_read_new == 0){
            break;
        }

        if(units_read_old != units_read_new || strcmp(read_buffer_new, read_buffer_old) != 0){
            flag = 0;
        }

    }

    if(flag == 0)
        write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
    else
        write(STDOUT_FILENO, "Whether file contents are correctly processed : Yes\n", strlen("Whether file contents are correctly processed : Yes\n"));

    closeFile(file_desc_new);
    closeFile(file_desc_old);
    free(read_buffer_new);
    free(read_buffer_old);
    
}

void partialReversalValidation(const char* file_name_new, const char* file_name_old, int file_desc_new, int file_desc_old, long long start_index, long long end_index){

    ssize_t file_new_sz = getFileSize(file_desc_new);
    ssize_t file_old_sz = getFileSize(file_desc_old);

    long long block_size = decideBlockSize(file_new_sz);

    char* read_buffer_new = (char*)malloc(block_size);
    if(!read_buffer_new){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    char* read_buffer_old = (char*)malloc(block_size);
    if(!read_buffer_old){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    //first part validation
    ssize_t units_read_new, units_read_old;
    bool flag = 1;
    off_t ptr_new = start_index, ptr_old = 0;

    while(flag && ptr_new > 0){

        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)ptr_new);

        if(lseek(file_desc_old, ptr_old, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        units_read_old = read(file_desc_old, read_buffer_old, units_to_read);
        if(units_read_old == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        ptr_old = ptr_old + units_to_read;

        ptr_new = ptr_new - units_to_read;

        if(lseek(file_desc_new, ptr_new, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        units_read_new = read(file_desc_new, read_buffer_new, units_to_read);
        if(units_read_new == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        flipString(read_buffer_new, units_read_new);

        if(units_read_old != units_read_new || strcmp(read_buffer_new, read_buffer_old) != 0){
            flag = 0;
        }

    }

    if(flag == 0 || ptr_new > 0){
        write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
        //return;
    }   
    else
        flag = 1;

    
    //check for the middle part
    ptr_new = (off_t)start_index;
    ptr_old = (off_t)start_index;

    while(flag && ptr_new <= end_index ){
        
        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)end_index - (ssize_t)ptr_new + 1);

        if(lseek(file_desc_old, ptr_old, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        units_read_old = read(file_desc_old, read_buffer_old, units_to_read);
        if(units_read_old == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        ptr_old = ptr_old + units_to_read;

        if(lseek(file_desc_new, ptr_new, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        units_read_new = read(file_desc_new, read_buffer_new, units_to_read);
        if(units_read_new == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        ptr_new = ptr_new + units_to_read;

        if(units_read_old != units_read_new || strcmp(read_buffer_new, read_buffer_old) != 0){
            flag = 0;
        }

    }

    if(flag == 0 || ptr_new <= end_index){
        write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
        //return;
    }  
    else
        flag = 1;


    //check for the end part
    ptr_new = file_new_sz;
    ptr_old = end_index+1;

    while(flag && ptr_new > end_index + 1){

        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)ptr_new - (ssize_t)end_index - 1);

        if(lseek(file_desc_old, ptr_old, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        units_read_old = read(file_desc_old, read_buffer_old, units_to_read);
        if(units_read_old == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        ptr_old = ptr_old + units_to_read;

        ptr_new = ptr_new - units_to_read;

        if(lseek(file_desc_new, ptr_new, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        units_read_new = read(file_desc_new, read_buffer_new, units_to_read);
        if(units_read_new == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        flipString(read_buffer_new, units_read_new);

        if(units_read_old != units_read_new || strcmp(read_buffer_new, read_buffer_old) != 0){
            flag = 0;
        }

    }

    if(flag == 0 || ptr_new > end_index + 1)
        write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
    else
        write(STDOUT_FILENO, "Whether file contents are correctly processed : Yes\n", strlen("Whether file contents are correctly processed : Yes\n"));
    
    closeFile(file_desc_new);
    closeFile(file_desc_old);
    free(read_buffer_new);
    free(read_buffer_old);
    
}

void printPermission(const char* usr_type, const char* file_name, bool isDir, int flag_to_check, int status_mode, int operation_type){
    const char* yes = "Yes";
    int sz_y = strlen(yes);
    const char* no = "No";
    int sz_n = strlen(no);

    write(STDOUT_FILENO, usr_type, strlen(usr_type));
    write(STDOUT_FILENO, "has ", strlen("has "));
    switch(operation_type){
        case 0:
            write(STDOUT_FILENO, "read ", strlen("read "));
            break;
        case 1:
            write(STDOUT_FILENO, "write ", strlen("write "));
            break;
        case 2:
            write(STDOUT_FILENO, "execute ", strlen("execute "));
            break;
        default:
            write(STDOUT_FILENO, "---- ", strlen("---- "));
            break;
    }
    write(STDOUT_FILENO, "permission on ", strlen("permission on "));
    write(STDOUT_FILENO, file_name, strlen(file_name));
    if(isDir){
        write(STDOUT_FILENO, " Directory : ", strlen("Directory : "));
    } 
    else{
        write(STDOUT_FILENO, " File : ", strlen("File : "));
    }
    if(status_mode & flag_to_check){  
        write(STDOUT_FILENO, yes, sz_y);
    }
    else{
        write(STDOUT_FILENO, no, sz_n);
    }
    write(STDOUT_FILENO, "\n", strlen("\n"));
}

// to display the file permision
void displayPermission(const char* file_name, bool isDir){

    struct stat status = {0};

    const char* yes = "Yes";
    int sz_y = strlen(yes);
    const char* no = "No";
    int sz_n = strlen(no);


    if(stat(file_name, &status) == -1){

        if(isDir)
            perror("Directory don't exists\n");
        else    
            perror("File don't exists\n");
        exit(1);

    }
    else if(stat(file_name, &status) == 0){

        const char* user_type1 = "User ";
        const char* user_type2 = "Group ";
        const char* user_type3 = "Others ";

        printPermission(user_type1, file_name, isDir, S_IRUSR, status.st_mode, 0);
        printPermission(user_type1, file_name, isDir, S_IWUSR, status.st_mode, 1);
        printPermission(user_type1, file_name, isDir, S_IXUSR, status.st_mode, 2);
        printPermission(user_type2, file_name, isDir, S_IRGRP, status.st_mode, 0);
        printPermission(user_type2, file_name, isDir, S_IWGRP, status.st_mode, 1);
        printPermission(user_type2, file_name, isDir, S_IXGRP, status.st_mode, 2);
        printPermission(user_type3, file_name, isDir, S_IROTH, status.st_mode, 0);
        printPermission(user_type3, file_name, isDir, S_IWOTH, status.st_mode, 1);
        printPermission(user_type3, file_name, isDir, S_IXOTH, status.st_mode, 2);
        
    }
    else{
        if(isDir)
            perror("could'nt get the permissions of the directory\n");
        else    
            perror("could'nt get the permissions of the file\n");
        exit(1);
    }
}



int main(int argc , char* argv[]){
        // checking if the type of operation value passed is correct or not
    if(argc < 4){
        perror("for any operation min. no. o arguments is 4 and max 6\n");
        exit(1);
    }
    if(strlen(argv[3]) > 1){
        perror("type of operation value given wrong\n");
        exit(1);
    }
    int file_reversal_type = (int)checkValidIntegerAndConvert(argv[3], "Type of operation");

    const char* dir = "Assignment1";

    switch(file_reversal_type){
        case 0:{

            if(argc != 5){
                if(argc < 5)
                    perror("Too few arguments for Block wise Reversal Validataion \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 0 <block_size>\n");
                else
                    perror("Uneccessary arguments for Block wise Reversal Validation \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 0 <block_size>\n");
                exit(1);
            }

            long long block_size = checkValidIntegerAndConvert(argv[4], "Block size");
            if(block_size <= 0){
                perror("block size not valid ... either 0 or -ve\n");
                exit(1);
            }
            if(block_size > 16*1024*1024){
                perror("block size too large .... your system might crash, give block size <= 16 MB\n");
                exit(1);
            }

            checkDirExists(dir);

            int file_desc_new = openFile(argv[1]);
            int file_desc_old = openFile(argv[2]);

            if(compareFileSizes(file_desc_new, file_desc_old)){
                blockReversalValidation(argv[1], argv[2], file_desc_new, file_desc_old, block_size);
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "Yes\n", strlen("Yes\n"));
            }
            else{
                write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "No\n", strlen("No\n"));
            }

            displayPermission(dir, 1);

            displayPermission(argv[1], 0);

            displayPermission(argv[2], 0);

            break;
        }

        case 1:{

            if(argc != 4){
                if(argc < 4)
                    perror("Too few arguments for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1\n");
                else
                    perror("Uneccessary arguments give for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1\n");
                exit(1);
            }

            int file_desc_new = openFile(argv[1]);
            int file_desc_old = openFile(argv[2]);

            checkDirExists(dir);

            if(compareFileSizes(file_desc_new, file_desc_old)){
                fullReversalValidation(argv[1], argv[2], file_desc_new, file_desc_old);
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "Yes\n", strlen("Yes\n"));
            }
            else{
                write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "No\n", strlen("No\n"));
            }

            displayPermission(dir, 1);

            displayPermission(argv[1], 0);

            displayPermission(argv[2], 0);

            break;
        }

        case 2:{

            if(argc != 6){
                if(argc < 6)
                    perror("Too few arguments for Partial Range Reversal Validation \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1 <start_index> <end_index>\n");
                else
                    perror("Uneccessary arguments give for Partial Range Reversal Validation \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1 <start_index> <end_index>\n");
                exit(1);
                
            }

            long long start_index = checkValidIntegerAndConvert(argv[4], "Start Index");

            long long end_index = checkValidIntegerAndConvert(argv[5], "End Index");

            int file_desc_new = openFile(argv[1]);
            int file_desc_old = openFile(argv[2]);

            checkDirExists(dir);

            if(compareFileSizes(file_desc_new, file_desc_old)){
                partialReversalValidation(argv[1], argv[2], file_desc_new, file_desc_old, start_index, end_index);
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "Yes\n", strlen("Yes\n"));
            }
            else{
                write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "No\n", strlen("No\n"));
            }
            
            displayPermission(dir, 1);

            displayPermission(argv[1], 0);

            displayPermission(argv[2], 0);

            break;
        }

        default:{
            perror("No such operation exists \n");
            return 1;
        }
    }

    return 0;
}