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
extern FileInfo donwload_file_data;