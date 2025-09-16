#ifndef GLOBAL_H
#define GLOBAL_H

#include "../headers.h"


//tracker needed details
extern bool tracker_running;
extern int tracker_fd;
extern vector<int> active_clients;
extern mutex clients_mutex;

//for peer tracker
extern int peer_tracker_fd;// socket for syncing with the other tracker
extern bool is_primary_tracker; 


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
extern mutex users_mutex;
extern mutex login_mutex;
extern unordered_map<string, string> user_auth_details;
extern unordered_map<string, Address> logged_in_users;


//group detail variables
struct Groups{
    string group_id;
    string owner; //stores username of the creator
    queue<string> req_list;
    unordered_set<string> in_group_mem;
};
extern mutex group_mutex;
extern vector<Groups> group_list;

#endif
