#include "../headers.h"
#include "global.h"

//in user_management.cpp
void viewUserAuthTable();//comment this later
bool logout(string &username);
void viewLoggedInUsers();

//in group_management.cpp
bool createGroup(string &grp_id, string &user_name);
bool joinGroup(string &grp_id, string &user_name);
string listGroup();
int leaveGroup(string &grp_id, string &user_name);
void listGroupMembers(string &grp_id);

string listRequests(string &grp_id, string &user_name);
int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name);




// to handle the menu
string menuHandler(vector<string> &command, string &username){

    if(command[0] == "create_user"){
        return "User already exists and is logged in";
    }

    else if(command[0] == "login"){
        return "User already logged in";
    }

    else if(command[0] == "create_group"){
        if(command.size() > 2)
            return "too many parameters for command : create_group";
        if(command.size() < 2)
            return "too few parameters for command : create_group";

        if(createGroup(command[1], username)){
            if (peer_fd_out != -1) {
                string msg = "SYNC " + command[0] + " " + command[1] + " " + username;
                if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
                    close(peer_fd_out);
                    peer_fd_out = -1;
                }
            }
            return "Group created successfully";
        }

        return "Group already exists for owner ";
        
    }

    else if(command[0] == "join_group"){
        if(command.size() > 2)
            return "too many parameters for command : join_group";
        if(command.size() < 2)
            return "too few parameters for command : join_group";

        if(joinGroup(command[1], username)){
            if (peer_fd_out != -1) {
                string msg = "SYNC " + command[0] + " " + command[1] + " " + username;
                if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
                    close(peer_fd_out);
                    peer_fd_out = -1;
                }
            }
            return "Join request successfully queued";
        }

        return "No such group exists";
    }

    else if(command[0] == "leave_group"){
        if(command.size() > 2)
            return "too many parameters for command : leave_group";
        if(command.size() < 2)
            return "too few parameters for command : leave_group";

        int res = leaveGroup(command[1], username);
        if(res == 1){
            if (peer_fd_out != -1) {
                string msg = "SYNC " + command[0] + " " + command[1] + " " + username;
                if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
                    close(peer_fd_out);
                    peer_fd_out = -1;
                }
            }
            return "left group successfully";
        }
        else if(res == -1){
            return "you are not a member of this group";
        }
        return "this group id don't exists";
        
    }

    else if(command[0] == "list_groups"){
        if(command.size() > 1)
            return "too many parameters for command : list_groups";
        if(command.size() < 1)
            return "too few parameters for command : list_groups";

        return listGroup();
    
    }

    else if(command[0] == "list_requests"){
        if(command.size() > 2)
            return "too many parameters for command : list_requests";
        if(command.size() < 2)
            return "too few parameters for command : list_requests";

        return listRequests(command[1], username);
    }

    else if(command[0] == "accept_request"){
        if(command.size() > 3)
            return "too many parameters for command : accept_requests";
        if(command.size() < 3)
            return "too few parameters for command : accept_requests";

        int res = acceptRequest(command[1], command[2], username);
        if(res == 1){
            if (peer_fd_out != -1) {
                string msg = "SYNC " + command[0] + " " + command[1] + " " + command[2] + " " + username;
                if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
                    close(peer_fd_out);
                    peer_fd_out = -1;
                }
            }
            return "accepted the user : " + command[2];
        }
        else if(res == -1){
            return "you are not the owner (command invalid)";
        }
        else if(res == -2){
            return "no requets to accept from";
        }
        else if(res == -3){
            return "no such user to accept exists";
        }
        return "this group id don't exists";
    }

    else if(command[0] == "logout"){
        if(command.size() > 1)
            return "too many parameters for command : logout";
        if(command.size() < 1)
            return "too few parameters for command : logout";
        
        if(logout(username)){
            if (peer_fd_out != -1) {
                string msg = "SYNC " + command[0] + " " + username;
                if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
                    close(peer_fd_out);
                    peer_fd_out = -1;
                }
            }
            username.clear();
            return "logout successfully";
        }
        return "you are not logged in";
    }

    // comment it out
    else if(command[0] == "show_users"){
        viewUserAuthTable();
        return "see user table on tracker terminal";
    }

    else if(command[0] == "show_loggedin"){
        viewLoggedInUsers();
        return "see logged user in tracker terminal";
    }

    else if(command[0] == "show_group_mem"){
        if(command.size() > 2)
            return "too many parameters for command : show_gtoup_mem";
        if(command.size() < 2)
            return "too few parameters for command : show_group_mem";
        
        listGroupMembers(command[1]);
        return "see group members in tracker terminal";
    }

    
    return "invalid command given by user";
}