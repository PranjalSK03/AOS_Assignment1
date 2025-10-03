#include "../headers.h"

//global variabels 
extern bool connection_estd;
extern int client_sock_fd;
extern int current_tracker; // to track which tracker is currently active
extern int buff_size;
extern mutex cout_mutex;

extern string client_ip; // for server 
extern int client_port; // for server

//donwload realted
struct OwnerDetails{
    string ip;
    int port;
    string file_path;
};
struct FileInfo {
    string file_name;
    string file_sha1;                
    size_t file_size;                   
    size_t total_chunks; //no. of chunks             

    //to maintain the piecewise chunks sha (only)
    vector<string> piece_sha;
    unordered_map<string, OwnerDetails> owners; // other owners their ip and port
};

extern string to_download_file_path;
extern FileInfo download_file_data;


// client_download
struct Task
{
    size_t chunk_number;
    size_t chunk_size;
    string filename;
    vector<string> owners; // owner info "ip port path"
};
struct WorkerArg
{
    int fd;
    const FileInfo *info;
};

extern mutex q_mutex, done_mutex;
extern  condition_variable q_cv, done_cv;
extern  queue<Task> task_queue;
extern atomic<size_t> completed_chunks(0);
extern  size_t total_chunks = 0;
extern bool stop_all = false;

extern unordered_map<string, int> is_downloaded;