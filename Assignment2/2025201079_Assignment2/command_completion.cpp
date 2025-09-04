#include "headers.h"

// Cache of all available commands
static vector<string> all_commands;

// Helper: load commands from PATH
void load_system_commands(){
    all_commands.clear();

    set<string> uniq_cmds;

    char* path_env = getenv("PATH");
    if(!path_env) 
        return;

    string path_str(path_env);
    size_t start = 0, end;

    while((end = path_str.find(':', start)) != string::npos){

        string dir = path_str.substr(start, end - start);
        start = end + 1;

        DIR* dp = opendir(dir.c_str());
        if(!dp) 
            continue;

        struct dirent* entry;
        while ((entry = readdir(dp)) != NULL) {
            string file = entry->d_name;
            string fullpath = dir + "/" + file;

            struct stat st;
            if (stat(fullpath.c_str(), &st) == 0 && (st.st_mode & S_IXUSR)) {
                if (uniq_cmds.insert(file).second)
                    all_commands.push_back(file);
            }
        }
        closedir(dp);
    }
}

// Generator function for readline
char* command_generator(const char* text, int state){
    static size_t idx;
    static size_t len;

    if (state == 0) { // first call
        idx = 0;
        len = strlen(text);
    }

    while (idx < all_commands.size()) {
        const string& cmd = all_commands[idx++];
        if (cmd.compare(0, len, text) == 0) {
            return strdup(cmd.c_str());
        }
    }
    return NULL;
}

// Completion function
char** my_completion(const char* text, int start, int end){
       
    (void)end;

    // If the cursor is at the first word → complete both commands and files
    if (start == 0) {
        // First try commands from PATH
        char** matches = rl_completion_matches(text, command_generator);

        // If no command matched then filenames
        if (matches == NULL) {
            matches = rl_completion_matches(text, rl_filename_completion_function);
        }
        return matches;
    }
    else {
        // For arguments, always complete filenames
        return rl_completion_matches(text, rl_filename_completion_function);
    }
}