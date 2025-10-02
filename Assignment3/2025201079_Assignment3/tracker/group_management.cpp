#include "../headers.h"
#include "global.h"

// struct Groups{
//     string group_id;
//     string owner; //stores username of the creator
//     unordered_set<string> req_list;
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

    unordered_set<string> r;
    unordered_set<string> s;
    s.insert(user_name);
    group_list.push_back({grp_id, user_name, r, s});

    return 1;
}

bool joinGroup(string &grp_id, string &user_name){

    lock_guard<mutex> lock(group_mutex);

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){
            group_list[i].req_list.insert(user_name);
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

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){

            if(group_list[i].owner == user_name){
                
                int sz = group_list[i].req_list.size();
                if(sz == 0)
                    return "No requests yet to show";
                for(auto ele : group_list[i].req_list){
                    string client_req = ele;
                    result += client_req;
                    result += "\n";
                }
                return result;
            }
            else{
                return "You are not authorized to ask for list of requests (not owner)";
            }
        }  
    }

    return "No such group exists";
 
}
    

int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name){

    lock_guard<mutex> lock(group_mutex);

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == grp_id){
            if(group_list[i].owner == owner_user_name){
                int sz = group_list[i].req_list.size();
                if(sz == 0)
                    return -2;

                if(group_list[i].req_list.find(to_accept_user_name) == group_list[i].req_list.end()){
                    return -3; // no such user
                }
                group_list[i].in_group_mem.insert(to_accept_user_name);
                group_list[i].req_list.erase(to_accept_user_name);
                return 1;//successfully group joined
            }
            else{
                return -1; // client requestion not member of this group 
            }
        }
    }

    return 0; // no such group id exists
}

void viewGroupDetails(string &group_id){

    for(int i = 0; i<group_list.size(); i++){
        if(group_list[i].group_id == group_id){
            cout<<group_list[i].group_id<<endl;
            cout<<group_list[i].owner<<endl;
            for(auto ele : group_list[i].req_list){
                cout<<ele<<",";
            }
            cout<<endl;
            for(auto ele : group_list[i].in_group_mem){
                cout<<ele<<",";
            }
            cout<<endl;
        }
    }
}