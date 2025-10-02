#include "../headers.h"
#include "global.h"

// struct OwnerDetails{
//     string ip;
//     int port;
//     string file_path;
// };

// struct FileInfo {
//     string file_name;
//     string file_sha1; 
//     string file_path; 
//     string owner;
//     string owner_ip;
//     int owner_port;                  
//     size_t file_size;                   
//     size_t total_chunks; //no. of chunks             

//     //to maintain the piecewise chunks sha (only)
//     vector<string> piece_sha;
//     unordered_map<string, OwnerDetails> owners; // other owners their ip and port
// };

mutex file_mutex;
unordered_map<string, unordered_map<string, FileInfo>> files_table; // group_id, file_name, file_info


//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//to upload the file metadata to the tracker
int upload_file(string &username, string &group_id, string &file_name, string &file_path, string &file_sha, string &file_size, string &no_of_chunks, vector<string> &piece_sha){
    
    {
        lock_guard<mutex> g_lock(group_mutex);

        bool flag = 0; // does this group id exists ?
        for(int i = 0; i<group_list.size(); i++){
            if(group_list[i].group_id == group_id){
                if(group_list[i].in_group_mem.find(username) == group_list[i].in_group_mem.end()){
                    return -3; // user not member of the group
                }
                flag = 1;
            }
        }

        if(!flag){
            return -1; //no such group exists
        }
    }

    lock_guard<mutex> f_lock(file_mutex);
    if(files_table.find(group_id) == files_table.end()){

        FileInfo temp_file_info;

        temp_file_info.file_sha1 = file_sha;
        temp_file_info.file_path = file_path;
        temp_file_info.file_name = file_name;
        temp_file_info.owner = username;
        {
            lock_guard<mutex> u_lock(users_mutex);
            temp_file_info.owner_ip = user_auth_details[username].second.ip;
            temp_file_info.owner_port = user_auth_details[username].second.port;
        }
        temp_file_info.file_size = (size_t)stoll(file_size);
        temp_file_info.total_chunks = (size_t)stoll(no_of_chunks);
        {
            lock_guard<mutex> u_lock(users_mutex);
            temp_file_info.owners[username] = {user_auth_details[username].second.ip, user_auth_details[username].second.port, file_path};
        }
        temp_file_info.piece_sha = piece_sha;

        files_table[group_id][file_name] = temp_file_info;
    }
    else{
        if(files_table[group_id].find(file_name) == files_table[group_id].end()){

            FileInfo temp_file_info;

            temp_file_info.file_sha1 = file_sha;
            temp_file_info.file_path = file_path;
            temp_file_info.file_name = file_name;
            temp_file_info.owner = username;
            {
                lock_guard<mutex> u_lock(users_mutex);
                temp_file_info.owner_ip = user_auth_details[username].second.ip;
                temp_file_info.owner_port = user_auth_details[username].second.port;
            }
            temp_file_info.file_size = (size_t)stoll(file_size);
            temp_file_info.total_chunks = (size_t)stoll(no_of_chunks);
            {
                lock_guard<mutex> u_lock(users_mutex);
                temp_file_info.owners[username] = {user_auth_details[username].second.ip, user_auth_details[username].second.port, file_path};
            }
            temp_file_info.piece_sha = piece_sha;

            files_table[group_id][file_name] = temp_file_info;
        }
        else{
            if(files_table[group_id][file_name].owners.find(username) != files_table[group_id][file_name].owners.end()){
                return -2; // you have uploaded the file already
            }
            if(files_table[group_id][file_name].file_sha1 == file_sha){
                files_table[group_id][file_name].owners[username] = {user_auth_details[username].second.ip, user_auth_details[username].second.port, file_path};
                return 2;
            }
            return 0;//file already exists thus try to upload a file with different name
        }
    }

    return 1; // successfully uploaded the file
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// to list all available file in a group
string list_files(string &username, string &group_id){

    {
        lock_guard<mutex> g_lock(group_mutex);

        bool flag = 0; // does this group id exists ?
        for(int i = 0; i<group_list.size(); i++){
            if(group_list[i].group_id == group_id){
                if(group_list[i].in_group_mem.find(username) == group_list[i].in_group_mem.end()){
                    return "you are not member of group to access its list"; // user not member of the group
                }
                flag = 1;
            }
        }
        if(!flag){
            return "no such group exists";
        }
    }

    lock_guard<mutex> f_lock(file_mutex);
    if(files_table.find(group_id) == files_table.end()){
        return "no file available to list for this group";
    }
    string file_list;
    for(auto &ele : files_table[group_id]){
        file_list += ele.first + "\n";
    }

    return file_list;
    
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
int stopShareFile(string &username, string &group_id, string &file_name){
    {
        lock_guard<mutex> g_lock(group_mutex);

        bool flag = 0; // does this group id exists ?
        for(int i = 0; i<group_list.size(); i++){
            if(group_list[i].group_id == group_id){
                if(group_list[i].in_group_mem.find(username) == group_list[i].in_group_mem.end()){
                    return -2;// user not member of the group
                }
                flag = 1;
            }
        }
        if(!flag){
            cout << "no such group exists";//no such group exists
            return -1;
        }
    }

    lock_guard<mutex> f_lock(file_mutex);

    // Check if group exists in files_table
    if (files_table.find(group_id) == files_table.end()) {
        return -3; // no entry for this group to have any file
    }

    if(files_table[group_id][file_name].owners.find(username) == files_table[group_id][file_name].owners.end()){
        return 0; // you have'nt shared this file yet
    }

    
    files_table[group_id][file_name].owners.erase(username);
    return 1; //successfully removed from shared file 
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// to view the files in a group
void viewGroupFileData(string username, string &group_id){

    {
        lock_guard<mutex> g_lock(group_mutex);

        bool flag = 0; // does this group id exists ?
        for(int i = 0; i<group_list.size(); i++){
            if(group_list[i].group_id == group_id){
                if(group_list[i].in_group_mem.find(username) == group_list[i].in_group_mem.end()){
                    cout << "user no member of this group";
                }
                flag = 1;
            }
        }
        if(!flag){
            cout << "no such group exists"; 
            return;
        }
    }


    lock_guard<mutex> f_lock(file_mutex);

    // Check if group exists in files_table
    if (files_table.find(group_id) == files_table.end()) {
        cout << "No files available in group: " << group_id << endl;
        return;
    }

    auto &file_in_group = files_table[group_id];

    if (file_in_group.empty()) {
        cout << "Group " << group_id << " has no files uploaded." << endl;
        return;
    }

    cout << "Files in group: " << group_id << endl;
    cout << "--------------------------------------------" << endl;

    for (const auto &entry : file_in_group) {
        const FileInfo &info = entry.second;

        cout << "File Name   : " << info.file_name << endl;
        cout << "File SHA1   : " << info.file_sha1 << endl;
        cout << "File Path   : " << info.file_path << endl;
        cout << "Owner       : " << info.owner << endl;
        cout << "Owner ip    : " << info.owner_ip << endl;
        cout << "Owner port  : " << info.owner_port << endl;
        cout << "File Size   : " << info.file_size << " bytes" << endl;
        cout << "Total Chunks: " << info.total_chunks << endl;

        // Owners list
        cout << "Available From: ";
        for (const auto &own : info.owners) {
            cout << own.first << " -> " << own.second.ip << " || " << own.second.port << " || " << own.second.file_path <<endl;
        }
        cout << endl;

        // Piece SHA1 hashes
        cout << "Chunk Hashes: ";
        for (size_t i = 0; i < info.piece_sha.size(); i++) {
            cout << "[" << i << "]:" << info.piece_sha[i].substr(0, 8) << "... ";
            // printing only first 8 chars for readability
        }
        cout << endl;

        cout << "--------------------------------------------" << endl;
    }
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
int download_file(string &username, string &group_id, string &file_name, string &ret_string) {
    // Check group membership
    {
        lock_guard<mutex> g_lock(group_mutex);

        bool flag = false; // does this group exist?
        for (auto &grp : group_list) {
            if (grp.group_id == group_id) {
                if (grp.in_group_mem.find(username) == grp.in_group_mem.end()) {
                    return -2; // user not member of the group
                }
                flag = true;
                break;
            }
        }
        if (!flag) return -1; // no such group
    }

    lock_guard<mutex> f_lock(file_mutex);

    // Check if file exists
    if (files_table.find(group_id) == files_table.end() ||
        files_table[group_id].find(file_name) == files_table[group_id].end()) {
        return -3; // file not found
    }

    const FileInfo &info = files_table[group_id][file_name];

    // Format:
    // <file_name> <file_sha1> <file_size> <total_chunks> 
    // <num_owners> <owner1> <ip1> <port1> <file_path1> ... <ownerN> <ipN> <portN> <file_pathN>
    // <num_piece_sha> <piece_sha1> ... <piece_shaN>
    ret_string.clear();
    ret_string += info.file_name + " " + info.file_sha1 + " " +
                  to_string(info.file_size) + " " + to_string(info.total_chunks) + " ";

    // Owners with IP and port
    ret_string += to_string(info.owners.size()) + " ";
    for (const auto &owner_pair : info.owners) {
        ret_string += owner_pair.first + " " + owner_pair.second.ip + " " + to_string(owner_pair.second.port) + " " + owner_pair.second.file_path + " ";
    }

    // Piecewise SHA
    ret_string += to_string(info.piece_sha.size()) + " ";
    for (const auto &sha : info.piece_sha) {
        ret_string += sha + " ";
    }

    return 1; // success
}