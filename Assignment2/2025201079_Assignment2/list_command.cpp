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

// --- put near the top of the file (or in a utils .cpp/.h) ---
string expandHome(string &path){
    if (path.empty() || path[0] != '~') return path;

    // case 1: "~" or "~/something"  -> current user's $HOME
    if (path.size() == 1 || path[1] == '/') {
        const char *home = getenv("HOME");
        if (!home) {
            struct passwd *pw = getpwuid(getuid());
            if (pw) home = pw->pw_dir;
        }
        if (!home) return path; // fallback: leave unchanged
        return string(home) + path.substr(1);
    }

    // case 2: "~user" or "~user/dir"
    size_t slash = path.find('/');
    string user = (slash == string::npos) ? path.substr(1) : path.substr(1, slash - 1);
    struct passwd *pw = getpwnam(user.c_str());
    if (!pw) 
        return path;
    string rest = (slash == string::npos) ? "" : path.substr(slash);
    return string(pw->pw_dir) + rest;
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
        else if (command[i] == "-al" || command[i] == "-la") {
            show_all = true;
            long_version = true;
        }
        else {
            dirs.push_back(command[i]);
        }
    }

    if (dirs.empty()) {
        dirs.push_back(".");  // default
    }

    // Process each directory
    for (size_t d = 0; d < dirs.size(); d++) {
        string arg = dirs[d];
        string dir_path = expandHome(arg);
        
        DIR *dir = opendir(dir_path.c_str());
        if (!dir) {
            perror(("ls: cannot access " + dir_path).c_str());
            continue;
        }

        vector<string> files;
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            string name = entry->d_name;
            if (!show_all && name[0] == '.')
                continue;
            files.push_back(name);
        }
        closedir(dir);

        sort(files.begin(), files.end());

        // Print directory name if multiple dirs
        if (dirs.size() > 1) {
            cout << dir_path << ":" << endl;
        }

        for (size_t i = 0; i < files.size(); i++) {
            if (long_version) {
                string full_path = dir_path + "/" + files[i];
                struct stat st;
                if (stat(full_path.c_str(), &st) == -1) {
                    perror(("ls: cannot stat " + files[i]).c_str());
                    continue;
                }

                printPermissions(st.st_mode);
                cout << " " << setw(3) << st.st_nlink << " ";

                // user/group
                struct passwd *pw = getpwuid(st.st_uid);
                struct group *gr = getgrgid(st.st_gid);
                cout << (pw ? pw->pw_name : to_string(st.st_uid)) << " ";
                cout << (gr ? gr->gr_name : to_string(st.st_gid)) << " ";

                // size
                cout << setw(8) << st.st_size << " ";

                char timebuf[100];
                strftime(timebuf, sizeof(timebuf), "%b %d %H:%M", localtime(&st.st_mtime));
                cout << timebuf << " ";

                cout << files[i] << endl;
            } 
            else {
                cout << files[i] << endl;
            }
        }
        cout << endl;

        if(d < dirs.size() - 1){
            cout << endl;  // blank line between dir listings
        }
    }
    return 1;
}
