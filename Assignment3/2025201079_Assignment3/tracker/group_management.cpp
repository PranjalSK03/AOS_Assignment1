#include "../headers.h"
#include "global.h"

// struct Groups{
//     string group_id;
//     string owner; //stores username of the creator
//     queue<string> req_list;
//     unordered_set<string> in_group_mem;
// };


//variable used -------------------------------------------------------------------------
mutex group_mutex;
vector<Groups> group_list;


//function to work upon ------------------------------------------------------------------
bool createGroup(string &grp_id, string &user_name){

    lock_guard<mutex> lock(group_mutex);

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id)
            return 0;
    }

    queue<string> q;
    unordered_set<string> s;
    s.insert(user_name);
    group_list.push_back({grp_id, user_name, q, s});

    return 1;
}

bool joinGroup(string &grp_id, string &user_name){

    lock_guard<mutex> lock(group_mutex);

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){
            group_list[i].req_list.push(user_name);
            return 1;
        }       
    }

    return 0;
}

string listGroup(){

    lock_guard<mutex> lock(group_mutex);

    string result = "\n";

    for(int i = 0; i<group_list.size(); i++){
        result += group_list[i].group_id;
        result += "\n";
    }

    return result;

}

void listGroupMembers(string &grp_id){
    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){
            for(auto ele : group_list[i].in_group_mem)
                cout<<ele<<endl;
        }
    }
}

int leaveGroup(string &grp_id, string &user_name){

    lock_guard<mutex> lock(group_mutex);

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){
            
            //if no. of members is only 1 then delete the Group
            if(group_list[i].in_group_mem.size() == 1){ 
                swap(group_list[i], group_list[group_list.size()-1]);
                group_list.pop_back();
                return 1;
            }

             //if leaver is owner itself
            if(group_list[i].owner == user_name){
                //find new owner
                if(!group_list[i].in_group_mem.empty()){
                    group_list[i].owner = *group_list[i].in_group_mem.begin();
                }
                else{
                    swap(group_list[i], group_list[group_list.size()-1]);
                    group_list.pop_back();
                }
                //remove the member
                if(group_list[i].in_group_mem.find(user_name) != group_list[i].in_group_mem.end()){
                    group_list[i].in_group_mem.erase(user_name);
                }
                else{
                    return -1;
                }

                return 1;
            }
            else{
                if(group_list[i].in_group_mem.find(user_name) != group_list[i].in_group_mem.end()){
                    group_list[i].in_group_mem.erase(user_name);
                }
                else{
                    return -1;
                }

                return 1;
            }

        }

    }

    return 0;

}

string listRequests(string &grp_id, string &user_name){

    lock_guard<mutex> lock(group_mutex);

    string result = "\n";
    bool is_owner = false;
    bool is_group = false;

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){
            is_group = true;
            if(group_list[i].owner == user_name){
                is_owner = true;
                int sz = group_list[i].req_list.size();
                if(sz == 0)
                    return "No requests yet to show";
                while(sz--){
                    string client_req = group_list[i].req_list.front();
                    result += client_req;
                    result += "\n";
                    group_list[i].req_list.pop();
                    group_list[i].req_list.push(client_req);
                }
            }
        }  
    }

    if(!is_group){
        return "No such group exists";
    }

    if(is_owner)
        return result;
    return "You are not authorized to ask for list of requests (not owner)";
}
    

int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name){

    lock_guard<mutex> lock(group_mutex);

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){
            if(group_list[i].owner == owner_user_name){
                int sz = group_list[i].req_list.size();
                if(sz == 0)
                    return -2;

                bool accepted = false;
                while(sz--){
                    string client_req_username = group_list[i].req_list.front();
                    if(client_req_username == to_accept_user_name){
                        group_list[i].req_list.pop();
                        group_list[i].in_group_mem.insert(client_req_username);
                        accepted = true;
                    }
                    group_list[i].req_list.pop();
                    group_list[i].req_list.push(client_req_username);
                }

                if(accepted)
                    return 1;
                return -3; // no such user
            }
            else{
                return -1; // client requestion not member of this group 
            }
        }
    }

    return 0; // no such group id exists
}