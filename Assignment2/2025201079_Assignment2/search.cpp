#include "headers.h"

int searchFileFolder(const char* dir_to_search, string &file_name_to_search, int *true_count){

    DIR *dir = opendir(dir_to_search);
    if (!dir){
        perror("failed to open directory to search\n");
        return -1;
    }

    struct dirent *files;
    while ((files = readdir(dir)) != NULL){

        string file_name = files->d_name;

        if (file_name == "." || file_name == "..") //skipping because infinite loop will be there and search in children only
            continue;

        string new_path = string(dir_to_search) + "/" + file_name;

        if (file_name == file_name_to_search || file_name == "." + file_name_to_search){
            if(*true_count == 0)
                cout<< "True"<<endl;
            cout<< "    Path: "<<new_path<<"/"<<file_name<<endl;
            (*true_count)++;
        }

        // If directory type found then recurse
        if (files->d_type == DT_DIR){
            searchFileFolder(new_path.c_str(), file_name_to_search, true_count);
        }
    }

    if(closedir(dir) == -1){
        perror("error occured while closing the file\n");
        return -1;
    }

    return 1;
}
