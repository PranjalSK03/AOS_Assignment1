#include "headers.h"


void printPermissions(mode_t mode){
    // File type
    if(S_ISDIR(mode))
        cout << "d";
    else
        cout << "-";

    // Owner
    if(mode & S_IRUSR)
        cout << "r";
    else
        cout << "-";

    if(mode & S_IWUSR)
        cout << "w";
    else
        cout << "-";

    if(mode & S_IXUSR)
        cout << "x";
    else
        cout << "-";

    // Group
    if(mode & S_IRGRP)
        cout << "r";
    else
        cout << "-";

    if(mode & S_IWGRP)
        cout << "w";
    else
        cout << "-";
        
    if(mode & S_IXGRP)
        cout << "x";
    else
        cout << "-";

    // Others
    if(mode & S_IROTH)
        cout << "r";
    else
        cout << "-";

    if(mode & S_IWOTH)
        cout << "w";
    else
        cout << "-";

    if(mode & S_IXOTH)
        cout << "x";
    else
        cout << "-";
}


int listFileFolders(vector<string> &command){

    bool show_all = false;
    bool long_version = false;
    string dir_path = ".";

    //checking what kind of arguments and flags
    for(size_t i = 1; i < command.size(); i++) {
        if (command[i] == "-a") 
            show_all = true;
        else if (command[i] == "-l") 
            long_version = true;
        else if (command[i] == "-al" || command[i] == "-la"){
            show_all = true;
            long_version = true;
        } 
        else{
            dir_path = command[i];
        }
    }

    DIR *dir = opendir(dir_path.c_str());
    if (!dir) {
        perror(("ls: cannot access " + dir_path).c_str());
        return -1;
    }

    struct dirent *entry;
    vector<string> files;

    while((entry = readdir(dir)) != NULL){
        string name = entry->d_name;

        // Skip hidden unless -a
        if (!show_all && name[0] == '.')
            continue;

        files.push_back(name);
    }
    closedir(dir);

    // Sort alphabetically
    sort(files.begin(), files.end());

    
    for (int i = 0; i<files.size(); i++){

        if(long_version){
            string full_path = dir_path + "/" + files[i];
            struct stat st;

            if (stat(full_path.c_str(), &st) == -1) {
                perror(("ls: cannot stat " + files[i]).c_str());
                continue;
            }

            printPermissions(st.st_mode);

            cout<< " " <<setw(3)<<st.st_nlink<< " ";

            // User and group
            struct passwd *pw = getpwuid(st.st_uid);
            struct group  *gr = getgrgid(st.st_gid);
            cout << (pw ? pw->pw_name : to_string(st.st_uid)) << " ";
            cout << (gr ? gr->gr_name : to_string(st.st_gid)) << " ";

            // Size
            cout<< setw(8) << st.st_size << " ";
           
            char timebuf[100];
            strftime(timebuf, sizeof(timebuf), "%b %d %H:%M", localtime(&st.st_mtime)); // Modification time
            cout<< timebuf << " ";

            cout<< files[i] << endl;
        }
        else{
            cout<< files[i] << endl;
        }
    }
    
    return 1;
}