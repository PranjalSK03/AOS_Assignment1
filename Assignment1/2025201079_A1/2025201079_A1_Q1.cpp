#include<iostream>
#include<unistd.h>
#include<sys/stat.h>
#include<fcntl.h>
using namespace std;

int blockWiseReversal(){
//function for block wise reversal
}

int fullFileReversal(){
// function for full file reversal
}

int partialRangeReversal(){
// funciton for partial range reversal
}

int main(int argc, char* argv[]){

    //parsing the command line arguments
    
    // checking if the type of operation value passed is correct or not
    int j = 0;
    while(argv[2][j] == '\0'){
        if(!(argv[2][j] >= '0' && argv[2][j] <= '9')){
            perror("type of operation value given wrong");
            return 1;
        }  
        j++;
    }

    int file_reversal_type = stoi(argv[2]);

    switch(file_reversal_type){
        case 0:
            if(argc != 4){
                if(argc < 4)
                    perror("Too few arguments for Block wise Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 0 <block_size>");
                else
                    perror("Uneccessary arguments for Block wise Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 0 <block_size>");
                return 1;
            }
            int status = blockWiseReversal();
            break; 

        case 1:
            if(argc != 3){
                if(argc < 3)
                    perror("Too few arguments for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 1");
                else
                    perror("Uneccessary arguments give for Full File Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 1");
                return 1;
            }
            int status = fullFileReversal();
            break;

        case 2:
            if(argc > 5){
                if(argc < 5)
                    perror("Too few arguments for Partial Range Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 2 <start_index> <end_index>");
                else
                perror("Uneccessary arguments give for Partial Range Reversal \n EXPECTED FORMAT : <file_to_run> <input_file> 2 <start_index> <end_index>");
                return 1;
            }
            int status = partialRangeReversal();
            break;

        default:
            perror("No such operation exists");
            return 1;
    }

    char * dir_name = argv[1];
    // creating a folder with given permissions

    return 0;
}
