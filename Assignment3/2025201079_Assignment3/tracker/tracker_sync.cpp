#include "../headers.h"
#include "global.h"

//in tracker_utility.cpp
vector<string> tokenize(string& str);

//in tracker.cpp
void* clientHandler(void* arg);
void* peerHandler(void* arg);

//in user_mangagment
bool createUser(string &user_name, string &password, string &server_ip, int server_port);
int authUser(string &user_name, string &password, string ip, int port);
bool logout(string &user_name);

//in group_management
bool createGroup(string &grp_id, string &user_name);
bool joinGroup(string &grp_id, string &user_name);
int leaveGroup(string &grp_id, string &user_name);
int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name);
void viewGroupDetails(string &group_id);

//in tracker_file_management
int upload_file(string &username, string &group_id, string &file_name, string &file_path, string &file_sha, string &file_size, string &no_of_chunks, vector<string> &piece_sha);
int stopShareFile(string &username, string &group_id, string &file_name);


//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Thread to handle updates coming from the peer tracker
void handleSync(vector<string> &tokens){
    if (tokens.size() < 2) return;

    if (tokens[1] == "create_user") {
        if(tokens.size() != 6){
            cout<<"create_user not done correctly\n";
            return;
        }
        
        createUser(tokens[2], tokens[3], tokens[4], stoi(tokens[5]));
        cout<<"create_user done \n";
    }
    else if (tokens[1] == "logout") {
        if(tokens.size() != 3){
            cout<<"logout not done correctly \n";
            return;
        }
        
        logout(tokens[2]);
        cout<<"logout done \n";
    }
    else if (tokens[1] == "create_group") {
        if(tokens.size() != 4){
            cout<<"create_group not done correctly \n";
            return;
        }
        if(createGroup(tokens[2], tokens[3]))
            cout<<"create_group done \n";
        else
            cout<<"error creating the group \n";
    }
    else if (tokens[1] == "join_group") {
        if(tokens.size() != 4){
            cout<<"join_group not done correctly \n";
            return;
        }
        if(joinGroup(tokens[2], tokens[3]))
            cout<<"join_group done \n";
        else    
            cout<<"can't execute join group";
    }
    else if (tokens[1] == "leave_group") {
        if(tokens.size() != 4){
            cout<<"leave_group not done correctly \n";
            return;
        }
        
        leaveGroup(tokens[2], tokens[3]);
        cout<<"leave_group done \n";
    }
    else if (tokens[1] == "accept_request") {
        if(tokens.size() != 5){
            cout<<"accept_request not done correctly \n";
            return;
        }
        int res = acceptRequest(tokens[2], tokens[3], tokens[4]);
        if(res == 1){
            cout << "accepted the user \n";
        }
        else if(res == -1){
            cout <<  "you are not the owner (command invalid)  \n";
        }
        else if(res == -2){
            cout <<  "no requets to accept from  \n";
        }
        else if(res == -3){
            cout <<  "no such user to accept exists  \n";
        }
        else
            cout <<  "this group id don't exists  \n";
    }
    else if(tokens[1] == "show_group_details"){
        if(tokens.size() != 3)
            cout << "show_group_details not implemented carefully \n";

        cout<<"here are group details"<<endl;
        
        viewGroupDetails(tokens[2]);
        
    }
    else if (tokens[1] == "upload_file"){
        if(tokens.size() < 9){
            cout<<"upload_file not done correctly \n";
        }
        vector<string> piece_sha;
        for(int i = 9; i<tokens.size(); i++){
            piece_sha.push_back(tokens[i]);
        }

        upload_file(tokens[2], tokens[3], tokens[4], tokens[5], tokens[6], tokens[7], tokens[8], piece_sha);
        cout<<"upload_file done \n";
    }

    else if (tokens[1] == "stop_share"){
        if(tokens.size() != 5)
            cout << "show_group_details not implemented correctly \n";

        if(stopShareFile(tokens[2], tokens[3], tokens[4]) == 1){
            cout<<"successfully stopShare \n";
        }
    }

    else{
        cout<<"nothing executed \n";
    }
        
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void* peerHandler(void* arg){
    int fd = *(int*)arg;
    delete (int*)arg; // cleanup

    char buffer[2048];
    while (tracker_running) {

        string command;

        while(true){
            memset(buffer, 0, sizeof(buffer));
            int n = read(fd, buffer, sizeof(buffer)-1);
            if (n <= 0) {
                cout << "Peer tracker disconnected (reader thread)\n";
                close(fd);
                if (fd == peer_fd_out) 
                    peer_fd_out = -1;
                return NULL;
            }
            buffer[n] = '\0';
            command.append(buffer);

            if (command.find('\n') != string::npos) {
                // trim newline(s) from end
                while (!command.empty() && 
                    (command.back() == '\n' || command.back() == '\r')) {
                    command.pop_back();
                }
                break;
            }
        }
        
        vector<string> tokens = tokenize(command);

        if (!tokens.empty() && tokens[0] == "SYNC") {
            handleSync(tokens);
        }
    }
    return NULL;
}

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// thread to monitor and reconnect to peer tracker
void* peerMonitor(void* arg){
    string peer_ip = ((string*)arg)[0];
    int peer_port = stoi(((string*)arg)[1]);

    while (tracker_running) {
        if (peer_fd_out == -1) {
            cout << "Peer tracker offline. Retrying connection...\n";

            int fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd < 0) {
                perror("socket creation failed for peer");
                sleep(2);
                continue;
            }

            sockaddr_in peer_addr{};
            peer_addr.sin_family = AF_INET;
            peer_addr.sin_port = htons(peer_port);

            if(inet_pton(AF_INET, peer_ip.c_str(), &peer_addr.sin_addr) <= 0) {
                perror("Invalid peer IP");
                close(fd);
                sleep(2);
                continue;
            }

            if(connect(fd, (sockaddr*)&peer_addr, sizeof(peer_addr)) == 0) {
                peer_fd_out = fd;
                cout << "Connected to peer tracker at " 
                     << peer_ip << ":" << peer_port << endl;

                // send handshake
                const char* handshake = "HELLO_PEER\n";
                if (send(peer_fd_out, handshake, strlen(handshake), 0) != (int)strlen(handshake)) {
                    perror("Failed to send HELLO_PEER");
                    close(peer_fd_out);
                    peer_fd_out = -1;
                    sleep(2);
                    continue;
                }

                // spawn reader thread for this peer
                int* fd_ptr = new int(peer_fd_out);
                pthread_t tid;
                pthread_create(&tid, NULL, peerHandler, fd_ptr);
                pthread_detach(tid);

            } else {
                close(fd);
                sleep(4); // wait before retry
            }
        }
        sleep(2); // check periodically
    }

    return NULL;
}