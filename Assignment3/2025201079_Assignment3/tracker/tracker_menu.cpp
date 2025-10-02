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
void viewGroupDetails(string &group_id);

string listRequests(string &grp_id, string &user_name);
int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name);

//in tracker_file_management.cpp
int upload_file(string &username, string &group_id, string &file_name, string &file_path, string &file_sha, string &file_size, string &no_of_chunks, vector<string> &piece_sha);
string list_files(string &username, string &group_id);
void viewGroupFileData(string username, string &group_id);
int download_file(string &username, string &group_id, string &file_name, string &ret_string);
int stopShareFile(string &username, string &group_id, string &file_name);

// to handle the menu
string menuHandler(vector<string> &command, string &username){

    if(command[0] == "create_user"){
        return "you can't create user now";
    }

    else if(command[0] == "login"){
        return "you are alredy logged in can't login again";
    }

    else if(command[0] == "create_group"){
        if(command.size() > 2)
            return "too many parameters for command : create_group";
        if(command.size() < 2)
            return "too few parameters for command : create_group";

        if(createGroup(command[1], username)){
            if (peer_fd_out != -1) {
                string msg = "SYNC " + command[0] + " " + command[1] + " " + username + "\n";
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
                string msg = "SYNC " + command[0] + " " + command[1] + " " + username + "\n";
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
                string msg = "SYNC " + command[0] + " " + command[1] + " " + username + "\n";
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
                string msg = "SYNC " + command[0] + " " + command[1] + " " + command[2] + " " + username + "\n";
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

    else if(command[0] == "upload_file"){
        if(command.size() < 7)
            return "too few parameters for command : upload_file";

        string group_id = command[1];
        string file_name = command[2];
        string file_path = command[3];
        string file_sha = command[4];
        string file_size = command[5];
        string no_of_chunks = command[6];

        string piece_wise_sha;

        vector<string> piece_sha;
        for(int i = 7; i<command.size(); i++){
            piece_sha.push_back(command[i]);
            piece_wise_sha += (" " + command[i]);
        }

        int ret_val = upload_file(username, group_id, file_name, file_path, file_sha, file_size, no_of_chunks, piece_sha);
        if(ret_val == 1){
            if (peer_fd_out != -1) {
                string msg = "SYNC " +  command[0] + " " + username + " " + command[1] + " " + command[2] + " " + command[3] + " " + command[4] + " " + command[5] + " " + command[6] + piece_wise_sha +"\n";
                if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
                    close(peer_fd_out);
                    peer_fd_out = -1;
                }
            }
        }
        else if(ret_val == -1){
            return "no such group exists";
        }
        else if(ret_val == -2){
            return " you have uploaded the file already";
        }
        else if(ret_val == -3){
            return "you are not member of group yet";
        }
        else if(ret_val == 0){
            return "a file already exists with this name upload with different name ";
        }
        else if(ret_val == 2){
            return "added to the file structure as seeder";
        }

        return "File uploaded successfully";
        
    }

    else if(command[0] == "list_files"){
        if(command.size() > 2 || command.size() < 2){
            return "only 2 parameter required : <list_files> <group_id>";
        }
        return list_files(username, command[1]);
    }

    else if(command[0] == "download_file"){
        if(command.size() > 3 || command.size() < 3){
            return "only 3 parameter required : <donwload_file> <group_id> <file_name>";
        }

        string meta_data;
        int ret_val = download_file(username, command[1], command[2], meta_data);

        if(ret_val == -1){
            cout << "no such group exists" <<flush;
            return "\n";
        }
        else if(ret_val == -2){
            cout << "you are not member of this group"<<flush;
            return "\n";
        }
        else if(ret_val == -3){
            cout << "no such file you are requesting for"<<flush;
            return "\n";
        }

        return meta_data;

    }

    else if(command[0] == "stop_share"){
        if(command.size() > 3 || command.size() < 3){
            return "only 3 parameter required : <stop_share> <group_id> <file_name>";
        }

        int ret_val = stopShareFile(username, command[1], command[2]);

        if(ret_val == 0){
            return "you haven't shared file yet";
        }
        else if(ret_val == -1){
            return "no such group exists";
        }
        else if(ret_val == -2){
            return "you are not member of this group";
        }
        else if(ret_val == -3){
            return "no entry for this group to have any file";
        }

        string msg = "SYNC " + command[0] + " " + username + " " + command[1] + " " + command[2] + "\n";
        if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
            close(peer_fd_out);
            peer_fd_out = -1;
        }

        return "stop sharing successful";
    }

    else if(command[0] == "logout"){
        if(command.size() > 1)
            return "too many parameters for command : logout";
        if(command.size() < 1)
            return "too few parameters for command : logout";
        
        if(logout(username)){
            if (peer_fd_out != -1) {
                string msg = "SYNC " + command[0] + " " + username + "\n";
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

    else if(command[0] == "show_group_details"){
        if(command.size() != 2){
            return "only 2 parameters requried : <show_group_details> <group_id>";
        }
        viewGroupDetails(command[1]);
        if (peer_fd_out != -1) {
            string msg = "SYNC " + command[0] + " " + command[1] + "\n";
            if (write(peer_fd_out, msg.c_str(), msg.size()) == -1) {
                close(peer_fd_out);
                peer_fd_out = -1;
            }
        }
        return "see group details in the tracker terminal";
    }

    else if(command[0] == "show_group_file_data"){
        if(command.size() < 2 || command.size() > 2){
            cout<< "only 2 parameters required : <command> <group_id>";
        }
        viewGroupFileData(username, command[1]);
        return "see filed for group in tracker terminal";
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