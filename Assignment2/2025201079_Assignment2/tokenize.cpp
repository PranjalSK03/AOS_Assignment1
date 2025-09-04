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
    string temp = "";

    for (int i = 0; i<input.size(); i++) {
        if (input[i] == '|') {
            if (!temp.empty()) {
                result.push_back(temp);
                temp = "";
            }
        } else {
            temp.push_back(input[i]);
        }
    }

    if (!temp.empty()) {
        result.push_back(temp);
    }

    return result;
}

Redirection tokenize_redir(std::vector<std::string> &tokens) {
    Redirection rinfo;
    vector<string> cleaned;
    
    for (size_t i = 0; i < tokens.size(); i++) {
        if (tokens[i] == "<") {
            if (i + 1 < tokens.size()) {
                if (rinfo.input_redir) {
                    perror("Error: multiple input redirections given (<)\n");
                }
                rinfo.input_redir = true;
                rinfo.input_file = tokens[i + 1];
                i++; //done as to skip filename
            } else {
                perror("Error: missing filename after <\n");
            }
        }
        else if (tokens[i] == ">" || tokens[i] == ">>") {
            if (i + 1 < tokens.size()) {
                if (rinfo.output_redir) {
                    perror("Error!!!! as multiple output redirections given (not possible)\n");
                }
                rinfo.output_redir = true;
                rinfo.append_redir = (tokens[i] == ">>");
                rinfo.output_file = tokens[i + 1];
                i++;//done as to skip filename
            } else {
                perror("Error: missing filename after > or >>\n");
            }
        }
        else {
            cleaned.push_back(tokens[i]);
        }
    }
    
    tokens.swap(cleaned);
    return rinfo;
}