#include "../headers.h"
#include "global.h"

// struct Address{
//     string ip;
//     int port;
// };

// struct ServerAddress{
//     string ip;
//     int port;
// };

//variables to be used for user_management
mutex users_mutex;
unordered_map<string, pair<string, ServerAddress>> user_auth_details;
mutex login_mutex;
unordered_map<string, Address> logged_in_users;


//in group_management.cpp
int leaveGroup(string &grp_id, string &user_name);


// functions to use for user management
bool createUser(string &user_name, string &password, string &server_ip, int server_port){
    lock_guard<mutex> lock(users_mutex);

    if(user_auth_details.find(user_name) == user_auth_details.end()){
        user_auth_details[user_name] = {password, {server_ip, server_port}};
        return 1;
    }
    return 0; 
}

int authUser(string &user_name, string &password, string ip, int port ){
    lock_guard<mutex> lock(users_mutex);

    if(user_auth_details.find(user_name) == user_auth_details.end()){
        return -1;
    }

    if(logged_in_users.find(user_name) != logged_in_users.end()){
        return -2;
    }

    if(user_auth_details.find(user_name) != user_auth_details.end() && user_auth_details[user_name].first == password){
        lock_guard<mutex> lock(login_mutex);

        logged_in_users[user_name] = {ip, port};
        return 1;
    } 
    return 0;
}

void viewUserAuthTable(){
    lock_guard<mutex> lock(users_mutex);

    for(auto &ele: user_auth_details){
        cout<<ele.first<< " --> "<<ele.second.first<<endl;
    }
}

bool logout(string &user_name){
    lock_guard<mutex> lock(users_mutex);
    
    if(logged_in_users.find(user_name) == logged_in_users.end())
        return 0;

    logged_in_users.erase(user_name);
    return 1;
}

void viewLoggedInUsers(){
    lock_guard<mutex> lock(login_mutex);
    for (auto &ele : logged_in_users) {
        cout << ele.first << " @ " << ele.second.ip << ":" << ele.second.port << endl;
    }
}