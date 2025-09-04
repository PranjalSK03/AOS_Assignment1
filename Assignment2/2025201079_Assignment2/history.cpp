#include "headers.h"

queue<string> getHistory(const char *history_file_path){

    queue<string> history;
    char read_hist_buffer[4096];
    string line;

    int fd = openFile(history_file_path, 1, 0, 0);
    if(fd == -1){
        int x = openFile(history_file_path, 0, 1, 0);
        closeFile(x);
        fd =  openFile(history_file_path, 1, 0, 0);
    }
        
    if(fd == -1){
        cout<<"failed to load history text file to read\n";
        history.push(".%.");
        return history;
    }
    else{
        ssize_t units_read = 0;
        while ((units_read = read(fd, read_hist_buffer, 4096)) > 0){
            for(int i = 0; i<units_read; i++){
                if(read_hist_buffer[i] == '\n'){
                    if (history.size() == 20) {
                        history.pop();
                    }
                    history.push(line);
                    line = "";
                }
                else{
                    line.push_back(read_hist_buffer[i]);
                }
            }
        }
        if (!line.empty()) { // leftover line
            if (history.size() == 20) history.pop();
            history.push(line);
        }
        closeFile(fd);
    } 
    
    return history;
}

int saveHistoryToFile(queue<string> &history, const char *history_file_path){
    int fd = openFile(history_file_path, 0, 1, 0);
    if (fd == -1) {
        perror("error opening the history file to write");
        return -1;
    }
    while(!history.empty()){
        string line = history.front() + "\n";
        history.pop();
        ssize_t written = write(fd, line.c_str(), line.size());
        if (written == -1) {
            perror("could'nt write in the history file");
            closeFile(fd);
            return -1;
        }
    }
    closeFile(fd);

    return 1;
}

void printHistory(int k, queue<string> &history){
    vector<string> v_hist;
    while(!history.empty()) {
        v_hist.push_back(history.front());
        history.pop();
    }
    int n = v_hist.size();
    if(n < k){
        k = n;
    }
    for(int i = n-k; i<n; i++)
        cout<<v_hist[i]<<endl;
}