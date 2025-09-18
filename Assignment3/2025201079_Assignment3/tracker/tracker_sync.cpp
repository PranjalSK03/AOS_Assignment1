#include "../headers.h"
#include "global.h"

//in tracker_utility.cpp
vector<string> tokenize(string& str);

//in tracker.cpp
void* clientHandler(void* arg);
void* peerHandler(void* arg);

//in user_mangagment
bool createUser(string &user_name, string &password);
int authUser(string &user_name, string &password, string ip, int port);
bool logout(string &user_name);

//in group_management
bool createGroup(string &grp_id, string &user_name);
bool joinGroup(string &grp_id, string &user_name);
int leaveGroup(string &grp_id, string &user_name);
int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name);


//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Thread to handle updates coming from the peer tracker
void handleSync(vector<string> &tokens){
    if (tokens.size() < 2) return;

    if (tokens[1] == "create_user" && tokens.size() == 4) {
        createUser(tokens[2], tokens[3]);
    }
    else if (tokens[1] == "logout" && tokens.size() == 3) {
        logout(tokens[2]);
    }
    else if (tokens[1] == "create_group" && tokens.size() == 4) {
        createGroup(tokens[2], tokens[3]);
    }
    else if (tokens[1] == "join_group" && tokens.size() == 4) {
        joinGroup(tokens[2], tokens[3]);
    }
    else if (tokens[1] == "leave_group" && tokens.size() == 4) {
        leaveGroup(tokens[2], tokens[3]);
    }
    else if (tokens[1] == "accept_request" && tokens.size() == 5) {
        acceptRequest(tokens[2], tokens[3], tokens[4]);
    }
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void* peerHandler(void* arg){
    int fd = *(int*)arg;
    delete (int*)arg; // cleanup

    char buffer[2048];
    while (tracker_running) {
        memset(buffer, 0, sizeof(buffer));
        int n = read(fd, buffer, sizeof(buffer)-1);
        if (n <= 0) {
            cout << "Peer tracker disconnected (reader thread)\n";
            close(fd);
            if (fd == peer_fd_out) peer_fd_out = -1; // mark offline
            return NULL;
        }
        buffer[n] = '\0';

        string command(buffer);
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

            if (inet_pton(AF_INET, peer_ip.c_str(), &peer_addr.sin_addr) <= 0) {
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
                const char* handshake = "HELLO_PEER";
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
                sleep(2); // wait before retry
            }
        }
        sleep(2); // check periodically
    }

    return NULL;
}

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// loop to always accept peer tracker connections (incoming)
void* peerAcceptLoop(void* arg) {
    int listen_fd = *(int*)arg;

    while (tracker_running) {
        int fd = accept(listen_fd, NULL, NULL);
        if (fd < 0) {
            if (tracker_running) perror("failed to accept peer tracker connection");
            continue;
        }

        cout << "Peer tracker connected (incoming)\n";

        // spawn reader thread for this peer
        int* fd_ptr = new int(fd);
        pthread_t tid;
        pthread_create(&tid, NULL, peerHandler, fd_ptr);
        pthread_detach(tid);
    }
    return NULL;
}