#include "../headers.h"
#include "global.h"

// variable needed intalized
bool tracker_running = true;
int tracker_fd = -1;//to store socket fd of tracker
vector<int> active_clients;
mutex clients_mutex;

int peer_tracker_fd = -1;// socket for syncing with the other tracker
bool is_primary_tracker = false; 

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//in tracker_utility.cpp
int checkValidIntegerAndConvert(const char* str, const char* type);
vector<string> tokenize(string& str);

//in user_mangagment
bool createUser(string &user_name, string &password);
int authUser(string &user_name, string &password, string ip, int port);
bool logout(string &user_name);

//in group_management
bool createGroup(string &grp_id, string &user_name);
bool joinGroup(string &grp_id, string &user_name);
int leaveGroup(string &grp_id, string &user_name);
int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name);

//menu program in tracker_menu.cpp
string menuHandler(vector<string> &command, string &username);


//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void shutdownTracker(){
    if (!tracker_running) return; // prevent double shutdown

    tracker_running = false;

    cout << "Shutting down tracker gracefully...\n";

    // close listening socket
    if (tracker_fd != -1) {
        shutdown(tracker_fd, SHUT_RDWR);
        close(tracker_fd);
        tracker_fd = -1;
    }

    // notify and close all active clients
    {
        lock_guard<mutex> lock(clients_mutex);
        for(int fd : active_clients){
            string msg = "Tracker has shutdown ..... \n";
            write(fd, msg.c_str(), msg.size());
            close(fd);
        }
        active_clients.clear();
    }

}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

// handle "quit" command from console
void* trackerConsole(void* arg) {
    while (true) {
        string cmd;
        if (!getline(cin, cmd)) continue;

        if (cmd == "quit") {
            shutdownTracker();
            break; // exit thread
        }
    }
    return nullptr;
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Thread to handle updates coming from the peer tracker
void* peerSyncHandler(void* arg) {
    char buffer[2048];
    while (tracker_running && peer_tracker_fd != -1) {
        memset(buffer, 0, sizeof(buffer));
        int n = read(peer_tracker_fd, buffer, sizeof(buffer) - 1);
        if (n <= 0) break;

        buffer[n] = '\0';
        string msg(buffer);
        vector<string> tokens = tokenize(msg);

        //replicating the commands
        if(tokens[0] == "SYNC" && tokens[1] == "create_user") {
            string user = tokens[2];
            string pass = tokens[3];
            createUser(user, pass);
        }
        else if(tokens[0] == "SYNC" && tokens[1] == "logout"){
            string user = tokens[2];
            logout(user);
        }
        else if(tokens[0] == "SYNC" && tokens[1] == "create_group"){
            string gid = tokens[2];
            string owner = tokens[3];
            createGroup(gid, owner); // reuse your existing function
        }
        else if(tokens[0] == "SYNC" && tokens[1] == "join_group"){
            string gid = tokens[2];
            string user = tokens[3];
            joinGroup(gid, user);
        }
        else if(tokens[0] == "SYNC" && tokens[1] == "leave_group"){
            string gid = tokens[2];
            string user = tokens[3];
            leaveGroup(gid, user);
        }
        else if(tokens[0] == "SYNC" && tokens[1] == "accept_request"){
            string gid = tokens[2];
            string to_accept_user = tokens[3];
            string owner_user = tokens[4];
            acceptRequest(gid, to_accept_user, owner_user);
        }
        // add SYNC_LOGIN, SYNC_JOIN_GROUP, etc.
    }

    return NULL;
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//to handle each a client thread
void* clientHandler(void* arg) {
    
    ThreadArgs* args = (ThreadArgs*)arg;

    //storing the active client sock fd
    {
        lock_guard<mutex> lock(clients_mutex);
        active_clients.push_back(args->client_fd);
    }

    char buffer[2048];
    string user_name;// to store the user name after login

    bool login_loop = true;

    while(login_loop){

        memset(buffer, 0, sizeof(buffer));
        int units_read = read(args->client_fd, buffer, sizeof(buffer)-1);
        if (units_read <= 0) {
            cout << "Client disconnected\n";
            close(args->client_fd);
            return NULL;
        }
        buffer[units_read] = '\0';

        string command(buffer);
        vector<string> tokenized_command = tokenize(command);

        string reply;

        if(tokenized_command[0] == "create_user"){
            if(tokenized_command.size() > 3)
                reply = "too many parameters for command : create_user";
            else if(tokenized_command.size() < 3)
                reply = "too few parameters for command : create_user";
            else if(createUser(tokenized_command[1], tokenized_command[2])){
                reply = "User created successfully";

                //as user created tell the peer tracker
                if (peer_tracker_fd != -1) {
                    string msg = "SYNC " + tokenized_command[0] + " " + tokenized_command[1] + " " + tokenized_command[2];
                    if (write(peer_tracker_fd, msg.c_str(), msg.size()) == -1) {
                        close(peer_tracker_fd);
                        peer_tracker_fd = -1;
                    }
                }
            }
            else
                reply = "User Already exists";
            
        }

        else if(tokenized_command[0] == "login"){
            if(tokenized_command.size() > 3)
                reply = "too many parameters for command : create_user";
            else if(tokenized_command.size() < 3)
                reply = "too few parameters for command : create_user";
            else {
                int rep_type = authUser(tokenized_command[1], tokenized_command[2], args->client_ip, args->client_port);
                if(rep_type == 1){
                    user_name = tokenized_command[1];
                    reply = "login successful";
                    login_loop = false;
                }
                else if(rep_type == -2){
                    reply = "such user already logged in can't log in again";
                }
                else if(rep_type == 0)
                    reply = "login failed : incorrect credentials";
                else
                    reply = "you entry for logging in doesn't exists (create username and password)";
            }
        }

        else{
            reply = "command invalid !!! You are not logged in (Log in first)";
        }
        
        int unit_written = write(args->client_fd, reply.c_str(), reply.size());
        if(unit_written == -1){
            perror("failed to send the reply to the user");
        }

    }

    while (true){

        memset(buffer, 0, sizeof(buffer));
        int units_read = read(args->client_fd, buffer, sizeof(buffer)-1);
        if (units_read <= 0) {
            cout << "Client " << args->client_ip << ":"<< args->client_port <<" disconnected\n";
            close(args->client_fd);
            return NULL;
        }
        buffer[units_read] = '\0';

        string command(buffer);
        vector<string> tokenized_command = tokenize(command);

        string reply = menuHandler(tokenized_command, user_name);
        
        int unit_written = write(args->client_fd, reply.c_str(), reply.size());
        if(unit_written == -1){
            perror("failed to send the reply to the user");
        }
    }

    //clean exit
    //deletingg the active client sock fd
    {
        lock_guard<mutex> lock(clients_mutex);
        active_clients.erase(
            remove(active_clients.begin(), active_clients.end(), args->client_fd),
            active_clients.end()
        );
    }

    close(args->client_fd);
    delete args;
    return NULL;
}
 
// =============================================================================================================
//MAIN BEGINS HERE
int main(int argc, char* argv[]){

    if(argc > 3){
        cout<<"excess parameters passed to run tracker : format -> ./tracker <file with socket to listen> <line_no>"<<endl;
        return 1;
    }
    if(argc < 3){
        cout<<"too less parameters passed to run tracker : format -> ./tracker <file with socket to listen> <line_no>"<<endl;
        return 1;
    }

    signal(SIGINT, SIG_IGN);

    ifstream tracker_info_file(argv[1]);
    if(!tracker_info_file) {
        perror("Error: could not open tracker info file to read\n");
        return 1;
    }

    int entry_no = checkValidIntegerAndConvert(argv[2], "line no. in file for (ip + port) to listen from");

    string ip1, ip2;
    int port1, port2;
    tracker_info_file >> ip1 >> port1;
    tracker_info_file >> ip2 >> port2;
    tracker_info_file.close();

    // deciding if the if primary or secondary tracker
    if(entry_no == 1)
        is_primary_tracker = true;

    string ip = (entry_no == 1 ? ip1 : ip2);
    int port_no = (entry_no == 1 ? port1 : port2);

    for (int i = 0; i < entry_no; i++) {
        if (!(tracker_info_file >> ip >> port_no)) {
            perror("Could not read entry from file\n");
            return 1;
        }
    }

    tracker_info_file.close();

    cout<<"Tracker will listen on ---> "<<ip<<" : "<<port_no<<endl;


    //socket creation starts to listen to client ---------------------------------------------------------------------

    tracker_fd = socket(AF_INET, SOCK_STREAM, 0);//create and intialize socket
    if (tracker_fd == -1) {
        perror("socket failed to be created !!!!\n");
        return 1;
    }

    struct sockaddr_in tracker_sock_addr;//a structure containing socket address for internet details
    memset(&tracker_sock_addr, 0, sizeof(tracker_sock_addr)); //initalizing all fields of structure to 0
    tracker_sock_addr.sin_family = AF_INET;
    tracker_sock_addr.sin_port = htons(port_no);//network byte order (big endian) - port always stoered so

    //this is done to so to convert string ip to binary ip so OS understands it and to fill the sin_addr field too
    if (inet_pton(AF_INET, ip.c_str(), &tracker_sock_addr.sin_addr) <= 0){
        perror("Invalid IP address given .... exiting\n");
        return 1;
    }

    // the binding of socket to the ip + port (making the tracker own this ip and port)
    if (bind(tracker_fd, (struct sockaddr*)&tracker_sock_addr, sizeof(tracker_sock_addr)) < 0) {
        perror("socket bind process has failed !!!\n");
        return 1;
    }

    // Step 4: Listen to the port
    if (listen(tracker_fd, 3) < 0) {
        perror("failed to listen to the port\n");
        return 1;
    }

    cout << "Tracker "<< entry_no<<" has started listening on ---> "<<ip<<":"<<port_no<<endl;

    // Setup peer tracker connection ----------------------------------------------------------------------------
    if (is_primary_tracker) {
        // Primary: accept connection from backup
        struct sockaddr_in peer_addr;
        socklen_t peer_len = sizeof(peer_addr);
        peer_tracker_fd = accept(tracker_fd, (struct sockaddr*)&peer_addr, &peer_len);
        cout << "Peer tracker connected as backup\n";
    } 
    else{
        // Secondary: connect to primary
        peer_tracker_fd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in primary_addr;
        memset(&primary_addr, 0, sizeof(primary_addr));
        primary_addr.sin_family = AF_INET;
        primary_addr.sin_port = htons(port1);
        inet_pton(AF_INET, ip1.c_str(), &primary_addr.sin_addr);

        while (connect(peer_tracker_fd, (struct sockaddr*)&primary_addr, sizeof(primary_addr)) < 0) {
            cout << "Retrying connection to primary tracker...\n";
            sleep(1);
        }
        cout << "Connected to primary tracker\n";
    }

    // Start peer sync thread
    if (peer_tracker_fd != -1) {
        pthread_t sync_tid;
        pthread_create(&sync_tid, NULL, peerSyncHandler, NULL);
        pthread_detach(sync_tid);
    }

    // start console thread -------------------------------------------------------------------------------
    //made as if quit typed then to do a cleanful exit
    pthread_t console_tid;
    pthread_create(&console_tid, NULL, trackerConsole, NULL);
    pthread_detach(console_tid);


    // start action on the client threads -----------------------------------------------------------------
    struct sockaddr_in client_sock_addr;
    socklen_t client_len = sizeof(client_sock_addr);

    while (tracker_running) {
        int client_sock_fd = accept(tracker_fd, (struct sockaddr*)&client_sock_addr, &client_len);

        if (!tracker_running) break; // exit loop if shutting down

        if (client_sock_fd < 0) {
            if (tracker_running) {
                perror("failed to accept the request of client .... exiting\n");
            }
            break;
        }

        char client_ip[INET_ADDRSTRLEN];
        int client_port;
        if (inet_ntop(AF_INET, &client_sock_addr.sin_addr, client_ip, INET_ADDRSTRLEN) == NULL) {
            perror("unable to get the client ip details");
        } else {
            client_port = ntohs(client_sock_addr.sin_port);
            cout << "Client connected from " << client_ip << ":" << client_port << endl;
        }

        pthread_t tid;
        ThreadArgs* args = new ThreadArgs{client_sock_fd, client_ip, client_port};
        pthread_create(&tid, NULL, clientHandler, (void*)args);
        pthread_detach(tid);
    }

    
    close(tracker_fd);

    return 0;
}