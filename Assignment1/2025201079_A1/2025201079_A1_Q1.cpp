#include<iostream>
#include<unistd.h>
#include<sys/stat.h>
#include<sys/types.h>
#include<fcntl.h>
#include<string.h>
using namespace std;

// takes a filename and returns file descriptor if file exists
int openFile(const char* file_name, bool flag_read, bool flag_write){
    int file_desc;
    if(flag_read && flag_write){

        file_desc = open(file_name, O_RDWR | O_CREAT, 0600);
        if(file_desc == -1){
            perror("Error !!! could'nt open the file in read write mode\n");
        }
    }
    else if(flag_read){

        file_desc = open(file_name, O_RDONLY, 0400);

        if(file_desc == -1){
            if(errno == ENOENT){
                write(STDERR_FILENO, "File named '", strlen("File named '"));
                write(STDERR_FILENO, file_name, strlen(file_name));
                write(STDERR_FILENO, "' doesn't exists\n", strlen("' doesn't exists\n"));
            }
            else{
                perror("Error !!! could'nt open the file\n");
            }
            exit(1);
        }
    } 
    else{

        file_desc = open(file_name, O_WRONLY | O_CREAT, 0600);
        if(file_desc == -1){
            perror("Error !!! could'nt open file to write\n");
        }
    }
    

    return file_desc;
}

//check valid integer or not, if yes then return it
long long checkValidInteger(const char* str, const char* type){
    const char* err_string = "not a valid integer value for "; 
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
    while(str[j] != '\0'){
        if(!(str[j] >= '0' && str[j] <= '9')){
            perror(to_print_err);
            exit(1);
        }
        j++;
    }

    free(to_print_err);

    return stoll(str);
}

int blockWiseReversal(const char* file_name, long long block_size){
//function for block wise reversal
    int file_desc_r = openFile(file_name, 1, 0);

    if(close(file_desc_r) == -1){
        perror("error occured while closing file\n");
        exit(1);
    }

    return 1;
}

int fullFileReversal(const char* file_name){
// function for full file reversal
    int file_desc_r = openFile(file_name, 1, 0);
    
    // create directory
    const char *dirname = "Assignment1";
    struct stat dir_status = {0};

    if(stat(dirname, &dir_status) == -1){
        if(mkdir(dirname, 0700) == -1){
            perror("Error creating directory\n");
            exit(1);
        }
        else{
            write(STDOUT_FILENO, "Directory created\n", strlen("Directory created\n"));
        }
    }
    else{
         if(S_ISDIR(dir_status.st_mode))
            write(STDOUT_FILENO, "Directory already exists\n", strlen("Directory already exists\n"));
        else
            write(STDERR_FILENO, "An files exists in the folder with same name\n", strlen("An files exists in the folder with same name\n"));
    }

    //create the file for copying data
    char read_buffer[2048];
    ssize_t units_read, units_written;

    const char* initial_name = "Assignment1/2_";
    char* new_file = (char*)malloc(strlen(initial_name) + strlen(file_name) + 1);
    if(!new_file){
        perror("malloc failed to allocate space\n");
    }
    strcpy(new_file, initial_name);
    strcat(new_file, file_name);
    int file_desc_w = openFile(new_file, 1, 1);
    free(new_file);

    while((units_read = read(file_desc_r, read_buffer, sizeof(read_buffer))) > 0){
        units_written = write(file_desc_w, read_buffer, units_read);
        if(units_written == -1){
            perror("error while writing the file\n");
            if(close(file_desc_r) == -1){
                perror("error occured while closing to read file\n");
                exit(1);
            }
            if(close(file_desc_w) == -1){
                perror("error occured while closing to write file\n");
                exit(1);
            }
            exit(1);
        }
    }
    if(units_read == -1){
        perror("error occured while reading the file\n");
    }

    if(close(file_desc_r) == -1){
        perror("error occured while closing to read file\n");
        exit(1);
    }
    if(close(file_desc_w) == -1){
        perror("error occured while closing to write file\n");
        exit(1);
    }

    return 1;
}

int partialRangeReversal(const char* file_name, long long start_index, long long end_index){
// funciton for partial range reversal
    int file_desc_r = openFile(file_name, 1, 0);

    if(close(file_desc_r) == -1){
        perror("error occured while closing file\n");
        exit(1);
    }

    return 1;
}


int main(int argc, char* argv[]){

    //parsing the command line arguments
    
    // checking if the type of operation value passed is correct or not
    int j = 0;
    if(strlen(argv[2]) > 1){
        perror("type of operation value given wrong\n");
        exit(1);
    }
    int file_reversal_type = stoi(argv[2]);

    switch(file_reversal_type){
        case 0:{
            if(argc != 4){
                if(argc < 4)
                    perror("Too few arguments for Block wise Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 0 <block_size>\n");
                else
                    perror("Uneccessary arguments for Block wise Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 0 <block_size>\n");
                exit(1);
            }
            long long block_size = checkValidInteger(argv[3], "Block size");
            
            int status = blockWiseReversal(argv[1], block_size);
            break;
        }

        case 1:{
            if(argc != 3){
                if(argc < 3)
                    perror("Too few arguments for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 1\n");
                else
                    perror("Uneccessary arguments give for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 1\n");
                exit(1);
            }

            int status = fullFileReversal(argv[1]);

            if(status == 1){
                write(STDOUT_FILENO, "file reversed successfully\n", strlen("file reversed successfully\n"));
            }

            break;
        }

        case 2:{
            if(argc > 5){
                if(argc < 5)
                    perror("Too few arguments for Partial Range Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 2 <start_index> <end_index>\n");
                else
                    perror("Uneccessary arguments give for Partial Range Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 2 <start_index> <end_index>\n");
                exit(1);
            }

            long long start_index = checkValidInteger(argv[3], "Start Index");

            long long end_index = checkValidInteger(argv[4], "End Index");

            int status = partialRangeReversal(argv[1], start_index, end_index);

            break;
        }

        default:
            perror("No such operation exists \n");
            return 1;
    }

    // creating a folder with given permissions

    return 0;
}
