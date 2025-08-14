#include<iostream>
#include<unistd.h>
#include<sys/stat.h>
#include<sys/types.h>
#include<fcntl.h>
#include<string.h>
#include<libgen.h> // for getting the file and it's directory name seperate
#include<cstring>
#include<cstdlib>
using namespace std;

//reversing a string
void flipString(char* str, ssize_t n){
    for(ssize_t i = 0; i < n/2; i++){
        char temp = str[i];
        str[i] = str[n - i -1];
        str[n - i -1] = temp;
    }
}

//function to check if directory exists
void checkDirExists(const char *dirname){
   
    struct stat dir_status = {0}; // standard status structure to get directory status

    if(stat(dirname, &dir_status) == -1){ // function to intialize directory status strucutre and if it returns -1 then 
        perror("Directory is created : No\n");
        exit(1);
    }
    else{
        if(S_ISDIR(dir_status.st_mode)) // function to check if given directory exists or not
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
    int file_desc = open(file_name, O_RDONLY, 0400); // open function to open a file

    if(file_desc == -1){ // file could'nt be opened then file descriptor is -1
        if(errno == ENOENT){ // if errno number is same as error no. for no file throw error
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

// to get the file size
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

// function to print user or group or other permission of any file or directory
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

// to display the all the permission of a file or directory
void displayPermission(const char* file_name, bool isDir){

    struct stat status = {0};

    const char* yes = "Yes";
    int sz_y = strlen(yes);
    const char* no = "No";
    int sz_n = strlen(no);


    if(stat(file_name, &status) == -1){//could'nt get file status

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

        char* path = strdup(file_name);
        char* name = basename(path);

        printPermission(user_type1, name, isDir, S_IRUSR, status.st_mode, 0);
        printPermission(user_type1, name, isDir, S_IWUSR, status.st_mode, 1);
        printPermission(user_type1, name, isDir, S_IXUSR, status.st_mode, 2);
        printPermission(user_type2, name, isDir, S_IRGRP, status.st_mode, 0);
        printPermission(user_type2, name, isDir, S_IWGRP, status.st_mode, 1);
        printPermission(user_type2, name, isDir, S_IXGRP, status.st_mode, 2);
        printPermission(user_type3, name, isDir, S_IROTH, status.st_mode, 0);
        printPermission(user_type3, name, isDir, S_IWOTH, status.st_mode, 1);
        printPermission(user_type3, name, isDir, S_IXOTH, status.st_mode, 2);

        free(path);
        
    }
    else{
        if(isDir)
            perror("could'nt get the permissions of the directory\n");
        else    
            perror("could'nt get the permissions of the file\n");
        exit(1);
    }
}

//function to check if the Filename corresponds with the input file
void checkFilenameCorrespondence(int op_type, const char* new_file, const char* old_file){
    char* initial = (char*)malloc(strlen(old_file) + 2);
    if(op_type == 0)
        strcpy(initial, "0_");
    else if(op_type == 1){
        strcpy(initial, "1_");
    }
    else if(op_type == 2){
        strcpy(initial, "2_");
    }
    else{
        perror("wrong operation type given while checking file name (dev_bug)");
        exit(1);
    }

    strcat(initial, old_file);

    if(strcmp(initial, new_file) != 0){
        perror("new file format  not in correspondence with old file name");
        exit(1);
    }
}

// --------------------------------------------- validation LOGIC -----------------------------------------------------

// function to valid if block by block reversal was successful
void blockReversalValidation(const char* file_name_new, const char* file_name_old, int file_desc_new, int file_desc_old, long long block_size){

    //creating buffer for new file to read block by block
    char* read_buffer_new = (char*)malloc(block_size);
    if(!read_buffer_new){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    //creating buffer for old file to read block by block
    char* read_buffer_old = (char*)malloc(block_size);
    if(!read_buffer_old){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    ssize_t units_read_new, units_read_old;
    bool flag = 1;// to know if any block we got did'nt matched, if no then it becomes 0 and while breaks

    while(flag){

        // read data from new file block by block from start
        units_read_new = read(file_desc_new, read_buffer_new, block_size);
        if(units_read_new == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        // read data from old fiel block by block from start
        units_read_old = read(file_desc_old, read_buffer_old, block_size);
        if(units_read_old == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        // reversing content form new file so as to compare with old file content
        flipString(read_buffer_new, units_read_new);

        //if no data to read break out of loop
        if(units_read_old == 0 && units_read_new == 0){
            break;
        }

        //matching if block by block content same
        if(units_read_old != units_read_new || memcmp(read_buffer_new, read_buffer_old, units_read_old) != 0){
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

// function to do validate full file reversal
void fullReversalValidation(const char* file_name_new, const char* file_name_old, int file_desc_new, int file_desc_old){

    ssize_t file_new_sz = getFileSize(file_desc_new);

    //choosing the appropriate block size
    long long block_size = decideBlockSize(file_new_sz);

    //creating buffer for new file to read block by block
    char* read_buffer_new = (char*)malloc(block_size);
    if(!read_buffer_new){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    //creating buffer for old file to read block by block
    char* read_buffer_old = (char*)malloc(block_size);
    if(!read_buffer_old){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    ssize_t units_read_new, units_read_old;
    bool flag = 1; // to know if any block we got did'nt matched, if no then it becomes 0 and while breaks
    off_t ptr = file_new_sz;

    while(flag){

        // read old file form start block by block till we keep getting data
        units_read_old = read(file_desc_old, read_buffer_old, block_size);
        if(units_read_old == -1){
            perror("failed to read data form the new file\n");
            closeFile(file_desc_new);
            closeFile(file_desc_old);
            free(read_buffer_new);
            free(read_buffer_old);
            exit(1);
        }

        // read new file from end of file to start of file block by block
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

        // reversing content form new file so as to compare with old file content
        flipString(read_buffer_new, units_read_new);

        //if no data to read break out of loop
        if(units_read_old == 0 && units_read_new == 0){
            break;
        }

        //matching if block by block content same
        if(units_read_old != units_read_new || memcmp(read_buffer_new, read_buffer_old, units_read_old) != 0){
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

//function to do the partial Reversal Validation of any file
void partialReversalValidation(const char* file_name_new, const char* file_name_old, int file_desc_new, int file_desc_old, long long start_index, long long end_index){

    ssize_t file_new_sz = getFileSize(file_desc_new);
    ssize_t file_old_sz = getFileSize(file_desc_old);

    //validating the indexes
    if(start_index < 0 || end_index < 0){
        perror("start index and end index value shoudl be >= 0\n");
        closeFile(file_desc_new);
        exit(1);
    }
    if(end_index >= file_new_sz || start_index >= file_new_sz){
        char file_lim[90];
        snprintf(file_lim, sizeof(file_lim), "index values should be < %ld\n", file_new_sz);
        perror(file_lim);
        closeFile(file_desc_new);
        exit(1);
    }
    if(start_index > end_index){
        perror("start index value greater than end index value\n");
        closeFile(file_desc_new);
        exit(1);
    }

    //choosing the appropriate block size
    long long block_size = decideBlockSize(file_new_sz);

    //creating buffer for new file to read block by block
    char* read_buffer_new = (char*)malloc(block_size);
    if(!read_buffer_new){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    //creating buffer for old file to read block by block
    char* read_buffer_old = (char*)malloc(block_size);
    if(!read_buffer_old){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        exit(1);
    }

    //first part validation
    ssize_t units_read_new, units_read_old;
    bool flag = 1;// to know if any block we got did'nt matched, if no then it becomes 0 and while breaks
    off_t ptr_new = start_index, ptr_old = 0;

    while(flag && ptr_new > 0){

        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)ptr_new);

        // read the file from 0 to start - 1 block by block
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

        // read the new file from start - 1 to 0 block by block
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

        // reversing content form new file so as to compare with old fiel content
        flipString(read_buffer_new, units_read_new);

        //matching if block by block content same
        if(units_read_old != units_read_new || memcmp(read_buffer_new, read_buffer_old, units_read_old) != 0){
            flag = 0;
        }

    }

    if(flag == 0 || ptr_new > 0){
        write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        free(read_buffer_new);
        free(read_buffer_old);
        return;
    }   
    else
        flag = 1;


    //validate for the middle part
    ptr_new = (off_t)start_index;
    ptr_old = (off_t)start_index;

    while(flag && ptr_new <= end_index ){
        
        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)end_index - (ssize_t)ptr_new + 1);

        // new file pointer moves from start to end index block by block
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

        // old file pointer moves from start to end index block by block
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

        //matching if block by block content same
        if(units_read_old != units_read_new || memcmp(read_buffer_new, read_buffer_old, units_read_old) != 0){
            flag = 0;
        }

    }

    if(flag == 0 || ptr_new <= end_index){
        write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
        closeFile(file_desc_new);
        closeFile(file_desc_old);
        free(read_buffer_new);
        free(read_buffer_old);
        return;
    }  
    else
        flag = 1;


    //validate for the end part
    ptr_new = file_new_sz;
    ptr_old = end_index+1;

    while(flag && ptr_new > end_index + 1){

        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)ptr_new - (ssize_t)end_index - 1);

        // old file pointer moves from end index + 1 to end of file (block by block)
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

        // new file pointer moves from end of file till end_index + 1 (block by block)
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
        
        // reversing content form new file so as to compare with old fiel content
        flipString(read_buffer_new, units_read_new);

        //matching if block by block content same
        if(units_read_old != units_read_new || memcmp(read_buffer_new, read_buffer_old, units_read_old) != 0){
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

//------------------------------------------------Validaton Logic ends --------------------------------------------

//------------------------------------------------Main Function starts --------------------------------------------
int main(int argc , char* argv[]){
    // checking if the type of operation value passed is correct or not
    if(argc < 5){
        perror("for any operation min. no. o arguments is 5 and max 7\n");
        exit(1);
    }
    //if stirng length of operation type > 1 means some wrong input
    if(strlen(argv[4]) > 1){
        perror("type of operation value given wrong : (choose from 0, 1 or 2)\n");
        exit(1);
    }
    //chekcking if operation type given is valid integer value and if it is then convert it to the a long long type
    int file_reversal_type = (int)checkValidIntegerAndConvert(argv[4], "Type of operation");

    //checking if the directory name matches with Assignment1
    const char* dir = "Assignment1";
    char* dir_path = strdup(argv[3]);
    char* dir_name = basename(dir_path);
    if(strcmp(dir, dir_name) != 0){
        perror("Directory name given wrong, must be 'Assignment1'\n");
        exit(1);
    }

    char* newfile_path = strdup(argv[1]);//copy the file path string a new array
    char* newfile_name = basename(newfile_path);//extracting the new filename from user given path
    char* newfile_dir_path = dirname(newfile_path);
    char* newfile_dir_name = basename(newfile_dir_path);//extracting the directory name from the user give path

    //checking if the new file directory matches with given directory
    if(strcmp(dir_name, newfile_dir_name) != 0){
        perror("new file directory not same as directory given\n");
        exit(1);
    }

    //to choose which operation to validate
    // case 0 : block reversal validation
    // case 1 : full file reversal validation
    // case 2 : partial file reversal validation
    switch(file_reversal_type){

        case 0:{
            // to check if no. of arguments are correct
            if(argc != 6){
                if(argc < 6)
                    perror("Too few arguments for Block wise Reversal Validataion \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 0 <block_size>\n");
                else
                    perror("Uneccessary arguments for Block wise Reversal Validation \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 0 <block_size>\n");
                exit(1);
            }

            //check if block size entered is valid or not
            long long block_size = checkValidIntegerAndConvert(argv[5], "Block size");
            if(block_size <= 0){
                perror("block size not valid ... either 0 or -ve\n");
                exit(1);
            }
            if(block_size > 16*1024*1024){// if block size more than 16MB throw error for user system safety
                perror("block size too large .... your system might crash, give block size <= 16 MB\n");
                exit(1);
            }

            //checking if directory exists
            checkDirExists(argv[3]);

            //chekcing if new file directory same as given directory
            if(strcmp(newfile_dir_name, dir_name) != 0){
                perror("new file directory name not same as directory name given\n");
                free(newfile_path);
                exit(1);
            }
            free(dir_path);

            
            // to check if filename of new file an old file is in correspondence
            char* oldfile_path = strdup(argv[2]);
            char* oldfile_name = basename(oldfile_path);
            checkFilenameCorrespondence(0, newfile_name, oldfile_name);
            free(oldfile_path);

            int file_desc_new = openFile(argv[1]);
            int file_desc_old = openFile(argv[2]);

            // to compare the file sizes are same or not
            if(compareFileSizes(file_desc_new, file_desc_old)){
                // if same then perform whether file operation is performed optimally or not
                blockReversalValidation(argv[1], argv[2], file_desc_new, file_desc_old, block_size);
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "Yes\n", strlen("Yes\n"));
            }
            else{
                write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "No\n", strlen("No\n"));
            }

            //display permission for the new file
            displayPermission(argv[1], 0);

            //display permission for the old file
            displayPermission(argv[2], 0);

            //display permission for the directory
            displayPermission(argv[3], 1);

            break;
        }

        case 1:{

            // to check if no. of arguments are correct
            if(argc != 5){
                if(argc < 5)
                    perror("Too few arguments for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1\n");
                else
                    perror("Uneccessary arguments give for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1\n");
                exit(1);
            }
            
            //checking if directory exists or not
            checkDirExists(argv[3]);

            //chekcing if new file directory same as given directory
            if(strcmp(newfile_dir_name, dir_name) != 0){
                perror("new file directory name not same as directory name given\n");
                free(newfile_path);
                exit(1);
            }
            free(dir_path);


            // to check if filename of new file an old file is in correspondence
            char* oldfile_path = strdup(argv[2]);
            char* oldfile_name = basename(oldfile_path);
            checkFilenameCorrespondence(1, newfile_name, oldfile_name);
            free(oldfile_path);

            int file_desc_new = openFile(argv[1]);
            int file_desc_old = openFile(argv[2]);

            // to compare the file sizes are same or not
            if(compareFileSizes(file_desc_new, file_desc_old)){
                // if same then perform whether file operation is performed optimally or not
                fullReversalValidation(argv[1], argv[2], file_desc_new, file_desc_old);
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "Yes\n", strlen("Yes\n"));
            }
            else{
                write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "No\n", strlen("No\n"));
            }

            //display permission for the new file
            displayPermission(argv[1], 0);

            //display permission for the old file
            displayPermission(argv[2], 0);

            //display permission for the directory
            displayPermission(argv[3], 1);

            break;
        }

        case 2:{

            // to check if no. no. of arguments are correct
            if(argc != 7){
                if(argc < 7)
                    perror("Too few arguments for Partial Range Reversal Validation \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1 <start_index> <end_index>\n");
                else
                    perror("Uneccessary arguments give for Partial Range Reversal Validation \n EXPECTED FORMAT : <file_to_run> <old_file_path> <new_file_path> 1 <start_index> <end_index>\n");
                exit(1);
                
            }

            // validating if start and end index value are valid integers or not
            long long start_index = checkValidIntegerAndConvert(argv[5], "Start Index");
            long long end_index = checkValidIntegerAndConvert(argv[6], "End Index");


            //checking if directory exists or not
            checkDirExists(argv[3]);

            //chekcing if new file directory same as given directory
            if(strcmp(newfile_dir_name, dir_name) != 0){
                perror("new file directory name not same as directory name given\n");
                free(newfile_path);
                exit(1);
            }
            free(dir_path);

            // to check if filename of new file an old file is in correspondence
            char* oldfile_path = strdup(argv[2]);
            char* oldfile_name = basename(oldfile_path);
            checkFilenameCorrespondence(2, newfile_name, oldfile_name);
            free(oldfile_path);

            int file_desc_new = openFile(argv[1]);
            int file_desc_old = openFile(argv[2]);

            // to compare the file sizes are same or not
            if(compareFileSizes(file_desc_new, file_desc_old)){
                // if same then perform whether file operation is performed optimally or not
                partialReversalValidation(argv[1], argv[2], file_desc_new, file_desc_old, start_index, end_index);
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "Yes\n", strlen("Yes\n"));
            }
            else{
                write(STDOUT_FILENO, "Whether file contents are correctly processed : No\n", strlen("Whether file contents are correctly processed : No\n"));
                write(STDOUT_FILENO, "Both File Sizes are Same : ", strlen("Both File Sizes are Same : "));
                write(STDOUT_FILENO, "No\n", strlen("No\n"));
            }
            
             //display permission for the new file
            displayPermission(argv[1], 0);

            //display permission for the old file
            displayPermission(argv[2], 0);

            //display permission for the directory
            displayPermission(argv[3], 1);

            break;
        }

        default:{
            //case if user give value for operation other than 0 1 2
            perror("No such operation exists \n");
            free(newfile_path);
            return 1;
        }
    }

    free(newfile_path);

    return 0;
}