#include "../headers.h"
#include "global.h"

// variable needed intalized
bool tracker_running = true;
int tracker_fd = -1;
vector<int> active_clients;
mutex clients_mutex;


//in tracker_utility.cpp
int checkValidIntegerAndConvert(const char* str, const char* type);
vector<string> tokenize(string& str);

//in user_mangagment
bool createUser(string &user_name, string &password);
int authUser(string &user_name, string &password, string ip, int port);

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

    string ip;
    int port_no;

    for (int i = 0; i < entry_no; i++) {
        if (!(tracker_info_file >> ip >> port_no)) {
            perror("Could not read entry from file\n");
            return 1;
        }
    }

    tracker_info_file.close();

    cout<<"Tracker will listen on ---> "<<ip<<" : "<<port_no<<endl;


    //networking starts ---------------------------------------------------------------------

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


    // start console thread
    pthread_t console_tid;
    pthread_create(&console_tid, NULL, trackerConsole, NULL);
    pthread_detach(console_tid);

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