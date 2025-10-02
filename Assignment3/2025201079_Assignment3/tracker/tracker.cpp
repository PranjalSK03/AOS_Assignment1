#include "../headers.h"
#include "global.h"

// global variable for tracker and peet maintanence
bool tracker_running = true;
int tracker_fd = -1; // socket for clients & peers
int peer_fd_out = -1; // outgoing socket to peer
vector<int> active_clients; //active client maintained
mutex clients_mutex;

thread_local string user_name;

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//in tracker_utility.cpp
int checkValidIntegerAndConvert(const char* str, const char* type);
vector<string> tokenize(string& str);

//in user_mangagment.cpp
bool createUser(string &user_name, string &password, string &server_ip, int server_port);
int authUser(string &user_name, string &password, string ip, int port);
bool logout(string &user_name);

//in group_management.cpp
bool createGroup(string &grp_id, string &user_name);
bool joinGroup(string &grp_id, string &user_name);
int leaveGroup(string &grp_id, string &user_name);
int acceptRequest(string &grp_id, string &to_accept_user_name, string &owner_user_name);

//in tracker_sync.cpp
void* peerMonitor(void* arg);
void handleSync(vector<string> &tokens);
void* peerHandler(void* arg);

// in file_management.cpp
int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

//menu program in tracker_menu.cpp
string menuHandler(vector<string> &command, string &username);

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void shutdownTracker(){
    if (!tracker_running) return;

    tracker_running = false;
    cout << "Shutting down tracker gracefully...\n";

    // close listening socket
    if (tracker_fd != -1) {
        shutdown(tracker_fd, SHUT_RDWR);
        close(tracker_fd);
        tracker_fd = -1;
    }

    // notifying and closing all active clients
    {
        lock_guard<mutex> lock(clients_mutex);
        for(int fd : active_clients){
            string msg = "SHUTDOWN";
            write(fd, msg.c_str(), msg.size());
            close(fd);
        }
        active_clients.clear();
    }

    if(peer_fd_out != -1){//socket out to peer closed
        close(peer_fd_out);
        peer_fd_out = -1;
    }
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// handling the  "quit" command from console
void* trackerConsole(void* arg) {
    while(true) {
        string cmd;
        if(!getline(cin, cmd)) 
            continue;

        if (cmd == "quit") {
            shutdownTracker();
            break;
        }
    }
    return NULL;
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//clean up the client requested to be removed
void cleanupClient(ThreadArgs* args) {
    {
        lock_guard<mutex> lock(clients_mutex);
        active_clients.erase(
            remove(active_clients.begin(), active_clients.end(), args->client_fd),
            active_clients.end()
        );
    }
    close(args->client_fd);
    delete args;
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Updated clientHandler to handle both peers & clients
void* clientHandler(void* arg){
    ThreadArgs* args = (ThreadArgs*)arg;

    // read first handshake message to determine if client or peer
    char buffer[2048];
    memset(buffer, 0, sizeof(buffer));
    int units_read = read(args->client_fd, buffer, sizeof(buffer)-1);
    if(units_read <= 0){
        close(args->client_fd);
        delete args;
        return NULL;
    }
    buffer[units_read] = '\0';
    string handshake(buffer);

    // deciding connection type by using initial request
    bool is_peer = false;
    if(handshake == "HELLO_PEER\n"){
        // if peer request comes in
        is_peer = true;
        peer_fd_out = args->client_fd; // store outgoing peer socket
        cout << "Peer tracker connected (incoming/outgoing)\n";
        pthread_t tid;
        int* fd_ptr = new int(peer_fd_out);
        pthread_create(&tid, NULL, peerHandler, (void*)fd_ptr);
        pthread_detach(tid);
        delete args; 
        return NULL;
    } 
    else if(handshake == "HELLO_CLIENT\n"){
        // normal clients
        lock_guard<mutex> lock(clients_mutex);
        active_clients.push_back(args->client_fd);
    } 
    else{
        cleanupClient(args);
        return NULL;
    }

    
    bool login_loop = true;

    while(1){
        while(login_loop){

            string command;

            //reading till newline not encountered
            while (true) {

                memset(buffer, 0, sizeof(buffer));

                int units_read = read(args->client_fd, buffer, sizeof(buffer) - 1);
                if (units_read <= 0) {
                    cout << "Client disconnected\n";
                    cleanupClient(args);
                    return NULL;
                }

                buffer[units_read] = '\0';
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

            vector<string> tokenized_command = tokenize(command);

            if (!tokenized_command.empty() && tokenized_command[0] == "SYNC") {
                handleSync(tokenized_command);
                continue;
            }

            string reply;
            if(tokenized_command[0] == "create_user"){
                if(tokenized_command.size() > 5)
                    reply = "too many parameters for command : create_user";
                else if(tokenized_command.size() < 5)
                    reply = "too few parameters for command : create_user";
                else if(createUser(tokenized_command[1], tokenized_command[2], tokenized_command[3], stoi(tokenized_command[4]))){
                    reply = "User created successfully";
                    if (peer_fd_out != -1) {
                        string msg = "SYNC " + tokenized_command[0] + " " + tokenized_command[1] + " " + tokenized_command[2] + " " + tokenized_command[3] + " " + tokenized_command[4] + "\n";
                        write(peer_fd_out, msg.c_str(), msg.size());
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
                    else if(rep_type == -2)
                        reply = "such user already logged in can't log in again";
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

        while(true){
            string command;

            //reading till newline not encountered
            while (true) {

                memset(buffer, 0, sizeof(buffer));

                int units_read = read(args->client_fd, buffer, sizeof(buffer) - 1);
                if (units_read <= 0) {
                    cout << "Client disconnected\n";
                    cleanupClient(args);
                    return NULL;
                }

                buffer[units_read] = '\0';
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
            vector<string> tokenized_command = tokenize(command);

            if (!tokenized_command.empty() && tokenized_command[0] == "SYNC") {
                handleSync(tokenized_command);
                continue;
            }

            string reply = menuHandler(tokenized_command, user_name);
            int unit_written = write(args->client_fd, reply.c_str(), reply.size());
            if(unit_written == -1){
                perror("failed to send the reply to the user");
            }
            if(user_name == ""){
                login_loop = true;
                break;
            }
        }
    }


    cleanupClient(args);
    return NULL;
}

// =============================================================================================================
// MAIN
int main(int argc, char* argv[]){

    if(argc != 3){
        cout<<"Usage: ./tracker <tracker_info_file> <line_no>\n";
        return 1;
    }

    signal(SIGINT, SIG_IGN);

    int entry_no = checkValidIntegerAndConvert(argv[2], "line no. in file for (ip + port) to listen from");

    //reading ip an port
    int fd = openFile(argv[1], 1, 0, 0);
    if(fd < 0){
        perror("Error: could not open tracker info file");
        return 1;
    }

    string my_ip;
    int my_port = 0;
    string file_ip;
    int file_port;
    int current_line = 0;
    vector<pair<string,int>> all_trackers;

    const int buf_size = 1024;
    char buffer[buf_size];
    string leftover; // for lines split across reads
    ssize_t bytes_read;

    while((bytes_read = read(fd, buffer, buf_size)) > 0){
        leftover.append(buffer, bytes_read);
        size_t pos;
        while((pos = leftover.find('\n')) != string::npos){
            string line = leftover.substr(0, pos);
            leftover.erase(0, pos + 1);
            
            // parse line into ip and port
            istringstream iss(line);
            if(!(iss >> file_ip >> file_port)) {
                cerr << "Invalid line format: " << line << "\n";
                continue;
            }
            current_line++;
            all_trackers.push_back({file_ip, file_port});
            if(current_line == entry_no){
                my_ip = file_ip;
                my_port = file_port;
            }
        }
    }

    if(bytes_read < 0){
        perror("Error reading file");
        close(fd);
        return 1;
    }

    // handle last line if no '\n' at EOF
    if(!leftover.empty()){
        istringstream iss(leftover);
        if(iss >> file_ip >> file_port){
            current_line++;
            all_trackers.push_back({file_ip, file_port});
            if(current_line == entry_no){
                my_ip = file_ip;
                my_port = file_port;
            }
        }
    }

    closeFile(fd);
    //file reading ends

    if(my_ip.empty() || my_port == 0){
        cerr << "Invalid tracker info or entry number\n";
        return 1;
    }

    cout<<"Tracker will listen on ---> "<<my_ip<<" : "<<my_port<<endl;

    // Socket to listen to clients and peers
    tracker_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(tracker_fd < 0){
        perror("tracker socket creation failed");
        return 1;
    }

    int opt = 1;
    if(setsockopt(tracker_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
        perror("setsockopt failed");
        return 1;
    }

    sockaddr_in tracker_addr{};
    tracker_addr.sin_family = AF_INET;
    tracker_addr.sin_port = htons(my_port);
    if(inet_pton(AF_INET, my_ip.c_str(), &tracker_addr.sin_addr) <= 0){
        perror("Invalid tracker IP");
        return 1;
    }

    if(bind(tracker_fd, (struct sockaddr*)&tracker_addr, sizeof(tracker_addr)) < 0){
        perror("bind failed for tracker socket");
        return 1;
    }

    if(listen(tracker_fd, 5) < 0){
        perror("listen failed for tracker socket");
        return 1;
    }

    cout<<"Tracker started listening PEER on "<<my_ip<<":"<<my_port<<"\n";

    // Console thread
    pthread_t console_tid;
    pthread_create(&console_tid, NULL, trackerConsole, NULL);
    pthread_detach(console_tid);


    for(auto &trk : all_trackers){
        if(trk.first != my_ip || trk.second != my_port){
            string* peer_args = new string[2]{trk.first, to_string(trk.second)};
            pthread_t peer_tid;
            pthread_create(&peer_tid, NULL, peerMonitor, (void*)peer_args);
            pthread_detach(peer_tid);
            break; // only one peer for simplicity
        }
    }
    

    // Accept client and peer connections
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    while(tracker_running){
        int client_sock_fd = accept(tracker_fd, (struct sockaddr*)&client_addr, &client_len);
        if(!tracker_running) break;

        if(client_sock_fd < 0){
            if(tracker_running)
                perror("accept failed for socket");
            break;
        }

        char client_ip[INET_ADDRSTRLEN];
        int client_port;
        if(inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN) == NULL){
            perror("unable to get IP");
        } else {
            client_port = ntohs(client_addr.sin_port);
            cout << "New connection from " << client_ip << ":" << client_port << endl;
        }

        pthread_t tid;
        ThreadArgs* args = new ThreadArgs{client_sock_fd, client_ip, client_port};
        pthread_create(&tid, NULL, clientHandler, (void*)args);
        pthread_detach(tid);
    }

    shutdownTracker();
    return 0;
}
