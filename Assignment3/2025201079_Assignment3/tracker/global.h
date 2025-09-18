#ifndef GLOBAL_H
#define GLOBAL_H

#include "../headers.h"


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
