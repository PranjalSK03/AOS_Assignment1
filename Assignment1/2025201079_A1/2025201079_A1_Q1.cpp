#include<iostream>
#include<unistd.h>
#include<sys/stat.h>//to get status of file and directories
#include<sys/types.h>//to get variable types used e.g ssize_t
#include<fcntl.h>// to get file control options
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

//create directory with given name
void createDir(const char *dirname){
   
    struct stat dir_status = {0}; // standard status structure to get directory status

    if(stat(dirname, &dir_status) == -1){ // function to intialize directory status strucutre and if it returns -1 then 
        if(mkdir(dirname, 0700) == -1){
            perror("Error creating directory\n");
            exit(1);
        }
        else{
            write(STDOUT_FILENO, "Directory created\n", strlen("Directory created\n"));
        }
    }
    else{
        if(S_ISDIR(dir_status.st_mode)) // function to check if given directory exists or not
            write(STDOUT_FILENO, "Directory already exists\n", strlen("Directory already exists\n"));
        else
            write(STDERR_FILENO, "An files exists in the folder with same name\n", strlen("An files exists in the folder with same name\n"));
    }

    return;
}

// takes a filename and returns file descriptor if file exists
int openFile(const char* file_name, bool flag_read, bool flag_write){
    int file_desc;
    if(flag_read && flag_write){
        //open in read and write mode both
        file_desc = open(file_name, O_RDWR | O_CREAT, 0600);
        if(file_desc == -1){
            perror("Error !!! could'nt open the file in read write mode\n");
            exit(1);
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
            exit(1);
        }
    } 
    else if(flag_write){
        //open file in write only mode, and if no file exits create it, or if file exists then clear its content
        file_desc = open(file_name, O_TRUNC | O_WRONLY | O_CREAT, 0600);
        if(file_desc == -1){
            perror("Error !!! could'nt open file to write \n");
            exit(1);
        }
    }
    else{
        perror("Invalid operation choosen to do with a file \n");
        exit(1);
    }
    
    //returing the file descriptor
    return file_desc;
}

//function to close a file
void closeFile(int file_desc){
    if(close(file_desc) == -1){
        perror("error occured while closing a file\n");
        exit(1);
    }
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

//to claculate the file size
ssize_t getFileSize(int file_desc){
    struct stat file_status;
    if(fstat(file_desc, &file_status) == -1){
        perror("could'nt get the file status !\n");
        closeFile(file_desc);
        exit(1);
    }
    return file_status.st_size;
}

//function for block wise reversal
int blockWiseReversal(const char* file_name, long long block_size){

    //create directory to store the write file
    createDir("Assignment1");

    //open file to read
    int file_desc_r = openFile(file_name, 1, 0);

    long long read_file_sz = (long long)getFileSize(file_desc_r);

    //to check if block size is < file size if no then throw error
    if(block_size > read_file_sz){
        write(STDERR_FILENO, "You gave block size greater than file size\n", strlen("You gave block size greater than file size\n"));
        char file_size[100];
        snprintf(file_size, sizeof(file_size), "choose a block size < %lld \n", read_file_sz);
        write(STDERR_FILENO, file_size, strlen(file_size));
        closeFile(file_desc_r);
        exit(1);
    }

    //creating and open new file to write into
    const char* initial_name = "Assignment1/0_";
    char* new_file = (char*)malloc(strlen(initial_name) + strlen(file_name) + 1);
    if(!new_file){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_r);
        exit(1);
    }
    strcpy(new_file, initial_name);
    strcat(new_file, file_name);

    int file_desc_w = openFile(new_file, 0, 1);
    free(new_file);


    //creating the buffer to read
    char* read_buffer = (char*)malloc(block_size);
    if(!read_buffer){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_r);
        closeFile(file_desc_w);
        exit(1);
    }

    off_t read_file_size = (off_t)read_file_size;
    off_t progress = 0;
    int prev_percentage = -1;


    // reading the file and reversing the block and writing it
    ssize_t units_read, units_written;

    //loop goes till no data left to read or error occurs
    while((units_read = read(file_desc_r, read_buffer, block_size)) > 0){ // units read > 0 means some content is read
        flipString(read_buffer, units_read);

        //writing the file using buffer content
        units_written = write(file_desc_w, read_buffer, units_read);
        if(units_written != units_written){
            perror("writing in the file failed");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }
        
        //calculation of progress percentage and to display it
        progress = progress + units_written;
        double percentage = ((double)progress * 100) / (double)read_file_size;
        if(percentage != prev_percentage){
            prev_percentage = percentage;
            char percentage_to_show[64];
            snprintf(percentage_to_show, sizeof(percentage_to_show), "\r Progress : %.2f%%", percentage);
            write(STDERR_FILENO, percentage_to_show, strlen(percentage_to_show));
            fflush(stdout);
        }

    }
    if(units_read == -1){ //if loops exits and units read value is -1 then throw as could'nt read data
        perror("failed to read data form the file");
        closeFile(file_desc_r);
        closeFile(file_desc_w);
        free(read_buffer);
        exit(1);
    }


    free(read_buffer);
    closeFile(file_desc_r);
    closeFile(file_desc_w);

    return 1;
}


// function for full file reversal
int fullFileReversal(const char* file_name){

    // create directory
    createDir("Assignment1");

    //open the file to read
    int file_desc_r = openFile(file_name, 1, 0);

    //create the file for copying data
    const char* initial_name = "Assignment1/1_";
    char* new_file = (char*)malloc(strlen(initial_name) + strlen(file_name) + 1);
    if(!new_file){
        perror("malloc failed to allocate space\n");
    }
    strcpy(new_file, initial_name);
    strcat(new_file, file_name);

    //open file to write
    int file_desc_w = openFile(new_file, 0, 1);
    free(new_file);

    off_t read_file_size = (off_t)getFileSize(file_desc_r);
    off_t block_size = decideBlockSize(read_file_size);

    //allocating buffer of block size to read data block by block
    char* read_buffer = (char*)malloc(block_size);
    if(!read_buffer){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_r);
        closeFile(file_desc_w);
        exit(1);
    }
    
    off_t ptr = read_file_size;
    ssize_t units_read, units_written;

    while(ptr > 0){
        
        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)ptr);

        // the blocks are read from back of the file
        ptr = ptr - units_to_read;

        if(lseek(file_desc_r, ptr, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        units_read = read(file_desc_r, read_buffer, units_to_read);
        if(units_read != units_to_read){
            perror("failed to read data form the file");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        //reverse the content of buffer
        flipString(read_buffer, units_read);

        //write the block in the new file
        units_written = write(file_desc_w, read_buffer, units_read);
        if(units_written == -1){
            perror("error while writing the file\n");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        //to display the progress percentage
        double percentage = ((double)(read_file_size - ptr)  * 100)/ (double)read_file_size;
        char percentage_to_show[64];
        snprintf(percentage_to_show, sizeof(percentage_to_show), "\r Progress : %.2f%%", percentage);
        write(STDOUT_FILENO, percentage_to_show, strlen(percentage_to_show));
        fflush(stdout);//flushes the content of stdout immediatedly from the buffer

    }

    free(read_buffer);
    closeFile(file_desc_r);
    closeFile(file_desc_w);

    return 1;
}


// funciton for partial range reversal
int partialRangeReversal(const char* file_name, long long start_index, long long end_index){

    // create directory
    createDir("Assignment1");

    //open the file to read
    int file_desc_r = openFile(file_name, 1, 0);

    ssize_t read_file_size = getFileSize(file_desc_r);
    
    //validating the indexes
    if(start_index < 0 || end_index < 0){
        perror("start index and end index value shoudl be >= 0\n");
        closeFile(file_desc_r);
        exit(1);
    }
    if(end_index > read_file_size || start_index > read_file_size){
        char file_lim[90];
        snprintf(file_lim, sizeof(file_lim), "index values should be < %ld", read_file_size);
        write(STDERR_FILENO, file_lim, strlen(file_lim));
        write(STDERR_FILENO, "\n", strlen("\n"));
        closeFile(file_desc_r);
        exit(1);
    }
    if(start_index > end_index){
        perror("start index value greater than end index value\n");
        closeFile(file_desc_r);
        exit(1);
    }

    //create the file for copying data
    const char* initial_name = "Assignment1/2_";
    char* new_file = (char*)malloc(strlen(initial_name) + strlen(file_name) + 1);
    if(!new_file){
        perror("malloc failed to allocate space\n");
    }
    strcpy(new_file, initial_name);
    strcat(new_file, file_name);

    //open file to write
    int file_desc_w = openFile(new_file, 0, 1);
    free(new_file);


    ssize_t block_size = decideBlockSize(read_file_size);

    //allocating buffer for the reading the input file content
    char* read_buffer = (char*)malloc(block_size);
    if(!read_buffer){
        perror("malloc failed to allocate space\n");
        closeFile(file_desc_r);
        closeFile(file_desc_w);
        exit(1);
    }
    
    //first part reversal i.e reversing 0 to start - 1
    off_t ptr = start_index;
    off_t unit_ctr = 0;
    ssize_t units_read, units_written;

    while(ptr > 0){
        
        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)ptr);

        //readin the file from start - 1 index to the start of file
        ptr = ptr - units_to_read;

        if(lseek(file_desc_r, ptr, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        units_read = read(file_desc_r, read_buffer, units_to_read);
        if(units_read != units_to_read){
            perror("failed to read data form the file");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        //reverse the buffer content
        flipString(read_buffer, units_read);

        //write the buffer content to the new file
        units_written = write(file_desc_w, read_buffer, units_read);
        if(units_written == -1){
            perror("error while writing the file\n");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        //to display the progress percentage
        unit_ctr = unit_ctr + units_to_read;
        double percentage = ((double)unit_ctr * 100)/ (double)read_file_size;
        char percentage_to_show[64];
        snprintf(percentage_to_show, sizeof(percentage_to_show), "\r Progress : %.2f%%", percentage);
        write(STDOUT_FILENO, percentage_to_show, strlen(percentage_to_show));
        fflush(stdout);

    }

    // copying the middle part as it is i.e start to end
    ptr = (off_t)start_index;

    while(ptr <= end_index){
        
        ssize_t units_to_read = min((ssize_t)block_size, (ssize_t)end_index - ptr + 1);

        //reading the file from the start
        if(lseek(file_desc_r, ptr, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        units_read = read(file_desc_r, read_buffer, units_to_read);
        if(units_read != units_to_read){
            perror("failed to read data form the file");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        //writing the buffer content to the new file
        units_written = write(file_desc_w, read_buffer, units_read);
        if(units_written == -1){
            perror("error while writing the file\n");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        ptr = ptr + units_to_read;

        //to display the progress percentage
        unit_ctr = unit_ctr + units_to_read;
        double percentage = ((double)unit_ctr * 100)/ (double)read_file_size;
        char percentage_to_show[64];
        snprintf(percentage_to_show, sizeof(percentage_to_show), "\r Progress : %.2f%%", percentage);
        write(STDOUT_FILENO, percentage_to_show, strlen(percentage_to_show));
        fflush(stdout);

    }

    //reversing last part end + 1 to EOF
    ptr = read_file_size;

    while(ptr > end_index + 1){
        
        ssize_t units_to_read = min(block_size, ptr - (off_t)end_index - 1);

        //reading the file from the end of file till end + 1
        ptr = ptr - units_to_read;

        if(lseek(file_desc_r, ptr, SEEK_SET) == -1){
            perror("failed to move file pointer");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        units_read = read(file_desc_r, read_buffer, units_to_read);
        if(units_read != units_to_read){
            perror("failed to read data form the file");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        //reversing the buffer content
        flipString(read_buffer, units_read);

        //writing the content of the buffer to the new file
        units_written = write(file_desc_w, read_buffer, units_read);
        if(units_written == -1){
            perror("error while writing the file\n");
            closeFile(file_desc_r);
            closeFile(file_desc_w);
            free(read_buffer);
            exit(1);
        }

        //to diplay the progress percentage
        unit_ctr = unit_ctr + units_to_read;
        double percentage = ((double)unit_ctr * 100)/ (double)read_file_size;
        char percentage_to_show[64];
        snprintf(percentage_to_show, sizeof(percentage_to_show), "\r Progress : %.2f%%", percentage);
        write(STDOUT_FILENO, percentage_to_show, strlen(percentage_to_show));
        fflush(stdout);

    }

    free(read_buffer);
    closeFile(file_desc_r);
    closeFile(file_desc_w);

    return 1;
}


// the main function starts here
int main(int argc, char* argv[]){

    //if no. of argument not in valid range throw error
    if(argc < 3 && argc > 5){
        perror("no. of arguments should be minimum 3 and maximum 5\n");
        perror("Flag 0 EXPECTED FORMAT : <file_to_run> <input_file> 0 <block_size>\n");
        perror("Flag 1 EXPECTED FORMAT : <file_to_run> <input_file> 1\n");
        perror("Flag 2 EXPECTED FORMAT : <file_to_run> <input_file> 2 <start_index> <end_index>\n");
        exit(1);
    }
    
    // checking if the type of operation value passed is correct or not
    if(strlen(argv[2]) > 1){
        perror("type of operation value given wrong\n");
        exit(1);
    }
    int file_reversal_type = stoi(argv[2]);

    switch(file_reversal_type){
        case 0:{
            // if valid no. of arguments for operation type 1
            if(argc != 4){
                if(argc < 4)
                    perror("Too few arguments for Block wise Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 0 <block_size>\n");
                else
                    perror("Uneccessary arguments for Block wise Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 0 <block_size>\n");
                exit(1);
            }

            //checking if the block size is valid integer or not
            long long block_size = checkValidIntegerAndConvert(argv[3], "Block size");
            if(block_size <= 0){
                perror("block size not valid ... entered either 0 or -ve value");
                exit(1);
            }
            if(block_size > 268435456){
                perror("block size too large .... your system might crash, give block size < 268,435, 456 (256 MB)");
                exit(1);
            }
            

            //to perform the block wise reversal
            int status = blockWiseReversal(argv[1], block_size);
            if(status)
                write(STDOUT_FILENO, "\nBlock by block reversal was successful !\n", strlen("\nBlock by block reversal was successful !\n"));
            else    
                write(STDOUT_FILENO, "\nFail!!! Block by block reversal was unsuccessful !\n", strlen("\nFail!!! Block by block reversal was unsuccessful !\n"));


            break;
        }

        case 1:{
            // if valid no. of arguments for operation type 1
            if(argc != 3){
                if(argc < 3)
                    perror("Too few arguments for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 1\n");
                else
                    perror("Uneccessary arguments give for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 1\n");
                exit(1);
            }

            //performing full file reversal
            int status = fullFileReversal(argv[1]);
            if(status == 1){
                write(STDOUT_FILENO, "\n file reversed successfully\n", strlen("\n file reversed successfully\n"));
            }

            break;
        }

        case 2:{
            // if valid no. of arguments for operation type 1
            if(argc != 5){
                if(argc < 5)
                    perror("Too few arguments for Partial Range Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 2 <start_index> <end_index>\n");
                else
                    perror("Uneccessary arguments give for Partial Range Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 2 <start_index> <end_index>\n");
                exit(1);
            }

            //check valid integer value for start and end index
            long long start_index = checkValidIntegerAndConvert(argv[3], "Start Index");
            long long end_index = checkValidIntegerAndConvert(argv[4], "End Index");

            //performing partial range reversal
            int status = partialRangeReversal(argv[1], start_index, end_index);
            if(status == 1){
                write(STDOUT_FILENO, "\n partial range reversal of file successful\n", strlen("\n partial range reversal of file successful\n"));
            }

            break;
        }

        default:
            //if none of the valid flags given then exit
            perror("No such operation exists \n");
            return 1;
    }

    return 0;
}