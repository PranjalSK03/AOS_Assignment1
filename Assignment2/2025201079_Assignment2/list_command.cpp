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

string expandHome(string &path) {
    if (path.empty() || path[0] != '~') 
        return path;

    // "~" or "~/...."
    char *home = getenv("HOME");
    if (!home) {
        struct passwd *pw = getpwuid(getuid());
        if (pw)
            home = pw->pw_dir;
        else
            return path;   // fallback
    }

    // replace '~' with $HOME and append rest path
    //getting rest path
    string rest_path(path.begin() + 1, path.end());
    return string(home) + rest_path;
}



int listFileFolders(vector<string> &command) {
    bool show_all = false;
    bool long_version = false;
    vector<string> dirs;  

    // Parse flags and dirs
    for (size_t i = 1; i < command.size(); i++) {
        if (command[i] == "-a") {
            show_all = true;
        }
        else if (command[i] == "-l") {
            long_version = true;
        }
        else if(command[i] == "-al" || command[i] == "-la"){
            show_all = true;
            long_version = true;
        }
        else {
            dirs.push_back(command[i]);
        }
    }

    if (dirs.size() == 0) {
        dirs.push_back(".");  // default is the directory itself
    }

    // Process each directory
    int n = dirs.size();
    for (size_t i = 0; i < n; i++) {
        string arg = dirs[i];
        string dir_path = expandHome(arg);
        
        DIR *dir = opendir(dir_path.c_str());
        if (!dir) {
            perror(("ls failed to access " + dir_path).c_str());
            continue;
        }
        
        struct dirent *dir_entry;
        vector<string> files;

        while ((dir_entry = readdir(dir)) != NULL) {
            string file_name(dir_entry->d_name);
            if (!show_all && file_name[0] == '.')
                continue;
            files.push_back(file_name);
        }
        closedir(dir);

        //sort file names
        sort(files.begin(), files.end());

        // if multiple dirs then show the name of directories
        if (dirs.size() > 1){
            if(dir_path == ".")
                dir_path = "curr directory";
            if(dir_path == "..")
                dir_path = "parent directory";

            cout << dir_path << ":" << endl;

            if(dir_path == "curr directory")
                dir_path = ".";
            if(dir_path == "parent directory")
                dir_path = "..";
        }

        for (size_t i = 0; i < files.size(); i++) {
            if (long_version){

                string full_path = dir_path + "/" + files[i];
                struct stat st;
                if (stat(full_path.c_str(), &st) == -1) {
                    perror(("can't get stat for ls for ---> " + files[i]).c_str());
                    continue;
                }

                //printing the permissions
                printPermissions(st.st_mode);
                cout << " " << setw(3) << st.st_nlink << " ";

                // user and group printing
                struct passwd *user= getpwuid(st.st_uid);
                struct group *group = getgrgid(st.st_gid);
                cout << (user ? user->pw_name : to_string(st.st_uid)) << " ";
                cout << (group ? group->gr_name : to_string(st.st_gid)) << " ";

                // size
                cout<<setw(8)<< st.st_size<<" ";

                char timebuf[100];
                strftime(timebuf, sizeof(timebuf), "%b %d %H:%M", localtime(&st.st_mtime));
                //time of change
                cout << timebuf << " ";

                cout<<files[i]<<endl;
            } 
            else{
                cout<<files[i]<<endl;
            }
        }
        cout <<endl;

        if(i < n - 1){ //leaving the last directory for endl
            cout<<"-------------------------------------------------------------------------------------" ; 
            cout<<endl;
        }
    }
    return 1;
}
