#include "headers.h"

vector<string> tokenize_space(string &l1_tokenization){

    vector<string> tokenized_str;

    int j = 0;
    while(l1_tokenization[j] == ' ' || l1_tokenization[j] == '\t'){
        j++;
    }
    while(l1_tokenization[j] != '\0'){
        string s = "";
        while (l1_tokenization[j] != '\0' && l1_tokenization[j] != ' ' && l1_tokenization[j] != '\t') {
            s.push_back(l1_tokenization[j]);
            j++;
        }
        if(s.size() > 0){
            tokenized_str.push_back(s);
        }
        while(l1_tokenization[j] == ' ' || l1_tokenization[j] == '\t'){
            j++;
        }        
    }
    
    return tokenized_str;
    
}

// To Tokenize the string on basis of ; and \n
vector<string> tokenize_level1(char* input){
    //separating multiple command
    char* command = strtok(input, ";\n");
    vector<string> tokenized_str_l1;
    while(command){
        string cmd(command);
        tokenized_str_l1.push_back(cmd);
        command = strtok(NULL, ";\n");
    }
    
    return tokenized_str_l1;
}

// To tokenize the string basis on pipe
vector<string> tokenize_pipe(string &input) {

    vector<string> result;
    string temp_str = "";

    for (int i = 0; i<input.size(); i++) {
        if (input[i] == '|') {
            if (!temp_str.empty()) {
                result.push_back(temp_str);
                temp_str = "";
            }
        } else {
            temp_str.push_back(input[i]);
        }
    }

    if (!temp_str.empty()) {
        result.push_back(temp_str);
    }

    return result;
}

Redirection tokenize_redir(vector<string> &tokens){

    Redirection redir_info;
    vector<string> compressed;
    
    for (size_t i = 0; i < tokens.size(); i++){

        if (tokens[i] == "<") {
            if(i+1 < tokens.size()){
                if (redir_info.input_redir){
                    perror("Error!!!! multiple input redirections given\n");
                }
                redir_info.input_redir = 1;

                redir_info.input_file_name = tokens[i+1];
                i++; //done as to skip filename
            } 
            else{
                perror("Error!!! missing filename after redirection operator\n");
            }
        }

        else if (tokens[i] == ">") {
            if(i+1 < tokens.size()){
                if(redir_info.output_redir){
                    perror("Error!!!! as multiple output redirections given not possible)\n");
                }

                redir_info.output_redir = 1;
                redir_info.append_redir = 0;

                if(tokens[i] == ">>")
                    redir_info.append_redir = 1;
                else{
                    
                }

                redir_info.output_file_name = tokens[i+1];
                i++;
            } 
            else{
                perror("Error!!!! no filename given for redirection\n");
            }
        }
        else if(tokens[i] == ">>"){
            if(i+1 < tokens.size()){
                if(redir_info.output_redir){
                    perror("Error!!!! as multiple output redirections given not possible)\n");
                }

                redir_info.output_redir = 1;
                redir_info.append_redir = 1;

                if(tokens[i] == ">>")
                    redir_info.append_redir = 1;
                else{
                    
                }

                redir_info.output_file_name = tokens[i+1];
                i++;
            } 
            else{
                perror("Error!!!! no filename given for redirection\n");
            }
        }
        else {
            compressed.push_back(tokens[i]);
        }
    }
    
    //changing the tokens to
    tokens = compressed;
    return redir_info;
}