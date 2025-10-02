#ifndef GLOBAL_H
#define GLOBAL_H

#include "../headers.h"


extern thread_local string user_name;

//tracker needed details for peer tracker
extern bool tracker_running;
extern int tracker_fd;  // socket for clients
extern int peer_fd_out; // outgoing socket to peer
extern int peer_listen_fd; // incoming socket from peer
extern vector<int> active_clients;
extern mutex clients_mutex;


//to pass thread arguments
struct ThreadArgs {
    int client_fd;
    string client_ip;
    int client_port;
};


//user details variables
struct Address{
    string ip;
    int port;
};
struct ServerAddress{
    string ip;
    int port;
};
extern mutex users_mutex;
extern mutex login_mutex;
extern unordered_map<string, pair<string, ServerAddress>> user_auth_details;
extern unordered_map<string, Address> logged_in_users;


//group detail variables
struct Groups{
    string group_id;
    string owner; //stores username of the creator
    unordered_set<string> req_list;
    unordered_set<string> in_group_mem;
};
extern mutex group_mutex;
extern vector<Groups> group_list;


//File structure
struct OwnerDetails{
    string ip;
    int port;
    string file_path;
};
struct FileInfo {
    string file_name;
    string file_sha1; 
    string file_path; 
    string owner;
    string owner_ip;
    int owner_port;                   
    size_t file_size;                   
    size_t total_chunks; //no. of chunks             

    //to maintain the piecewise chunks sha (only)
    vector<string> piece_sha;
    unordered_map<string, OwnerDetails> owners; // other owners
};
extern mutex file_mutex;
extern unordered_map<string, unordered_map<string, FileInfo>> files_table;

#endif
