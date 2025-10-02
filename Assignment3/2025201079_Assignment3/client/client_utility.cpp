#include "../headers.h"

//check valid integer or not, if yes then return it
int checkValidIntegerAndConvert(const char* str, const char* type){
    const char* err_string = "not a valid value for "; 
    int str_len1 = strlen(err_string);
    int str_len2 = strlen(type);
    int str_total_len = str_len1 + str_len2 + 1;


    char* to_print_err = (char*)malloc(str_total_len);
    if(!to_print_err){
        perror("Malloc failed to allocate space! (checking for valid non -ve integer) \n");
        exit(1);
    }

    strcpy(to_print_err, err_string);
    strcat(to_print_err, type);

    int j = 0;
    while(str[j] != '\0'){
        if(str[j] <'0' || str[j] > '9'){
            perror(to_print_err);
            exit(1);
        }
        j++;
    }

    free(to_print_err);

    return stoi(str);
}

void tokenizeIpPort(char* ip_port, string &ip, int &port){
    char *token = strtok(ip_port, ":");
    if (!token) {
        perror("Invalid format ... expected format ip:port)\n");
        exit(1);
    }
    ip = token; 

    token = strtok(NULL, ":");
    if (!token) {
        cerr << "Invalid format ... expected format ip:port)" << endl;
        exit(1);
    }
    port = checkValidIntegerAndConvert(token, "client port value");
}

vector<string> tokenize(string& str){
    vector<string> tokens;
    char* cstr = strdup(str.c_str()); 
    char* token = strtok(cstr, " ");

    while (token != NULL) {
        tokens.push_back(string(token));
        token = strtok(NULL, " ");
    }
    free(cstr); // free allocated memory
    
    return tokens;
}