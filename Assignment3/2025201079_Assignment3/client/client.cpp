#include "../headers.h"
#include "global.h"

//global variabels 
bool connection_estd = false;
int client_sock_fd = -1;
int current_tracker = -1; // to track which tracker is currently active
int buff_size = 2048;
mutex cout_mutex;
bool is_already_command = false;

string client_ip; // for server 
int client_port; // for server

string to_download_file_path;
FileInfo download_file_data;

unordered_map<string, int> is_downloaded;


//from utility
void tokenizeIpPort(char* ip_port, string &ip, int &port);
vector<string> tokenize(string& str);
int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

//from clien_upload_file.cpp
string upload_file_send(string &group_id, string &filepath);

//from client_server.cpp
void startFileServer();

//from client_download.cpp
FileInfo parseFileMetadata(string &meta_data);
void displayFileInfo(const FileInfo &info); 
bool isValidPath(const string &path);
bool downloadFileConcurrent(const FileInfo &info, const string &download_path, int user_thread_count);


// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void handle_sigint(int sig) {
    if(client_sock_fd != -1){
        string logout_cmd = "logout";
        send(client_sock_fd, logout_cmd.c_str(), logout_cmd.size(), 0);
        close(client_sock_fd);
    }
    cout << "\nClient cleanely exiting due to Ctrl+C\n";
    exit(0);
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// helper function to connect to a tracker
int connectToTracker(const string &tracker_ip, int tracker_port) {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket creation failed");
        return -1;
    }

    struct sockaddr_in tracker_sock_addr;
    memset(&tracker_sock_addr, 0, sizeof(tracker_sock_addr));
    tracker_sock_addr.sin_family = AF_INET;
    tracker_sock_addr.sin_port = htons(tracker_port);

    if (inet_pton(AF_INET, tracker_ip.c_str(), &tracker_sock_addr.sin_addr) <= 0) {
        perror("Invalid tracker IP provided");
        close(sock_fd);
        return -1;
    }

    if (connect(sock_fd, (struct sockaddr*)&tracker_sock_addr, sizeof(tracker_sock_addr)) == 0) {
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "successfully connected to tracker ----> " << tracker_ip << ":" << tracker_port << endl;
        }
        const char* handshake = "HELLO_CLIENT\n";
        int sent_bytes = send(sock_fd, handshake, strlen(handshake), 0);
        if (sent_bytes != (int)strlen(handshake)) {
            perror("Failed to send HELLO_CLIENT handshake");
            close(sock_fd);
            return -1;
        }

        return sock_fd;
    }

    cout << "failed to connect to tracker ----> " << tracker_ip << ":" << tracker_port << endl;
    close(sock_fd);
    return -1;
}


// ========================================================================================================
//MAIN starts here
int main(int argc, char *argv[]){

    if(argc > 3){
        cout<<"excess parameters passed to run client : format -> ./client <ip:port> <tracker info file>"<<endl;
        return 1;
    }
    if(argc < 3){
        cout<<"too less parameters passed to run tracker : format -> ./client <ip:port> <tracker info file>"<<endl;
        return 1;
    }

    //handle ctrl+C
    signal(SIGINT, handle_sigint);


    // the server port of the client
    tokenizeIpPort(argv[1], client_ip, client_port);// tokenize client ip:port (not used for connection here, but kept for completeness)
    pthread_t server_thread;
    int ret = pthread_create(&server_thread, nullptr, (void*(*)(void*))startFileServer, nullptr);
    if (ret != 0) {
        perror("Failed to start client file server thread\n");
    } 
    else {
        pthread_detach(server_thread);  // detach so it runs independently
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "[Server] Client file server started in background.\n";
        }
    }

    //tracker file ip and port detail file
    string tracker_file = argv[2];

    // open tracker file to read ip and ports of tracker
    int fd = openFile(tracker_file.c_str(), 1, 0 ,0);
    if (fd < 0) {
        perror("Error while opening the given tracker file");
        return 1;
    }

    vector<pair<string,int>> trackers;
    string leftover;
    const int buf_size = 1024;
    char buffer[buf_size];
    ssize_t bytes_read;

    while ((bytes_read = read(fd, buffer, buf_size)) > 0) {
        leftover.append(buffer, bytes_read);
        size_t pos;
        while ((pos = leftover.find('\n')) != string::npos) {
            string line = leftover.substr(0, pos);
            leftover.erase(0, pos + 1);

            // parse IP and port
            istringstream iss(line);
            string tracker_ip;
            int tracker_port;
            if (!(iss >> tracker_ip >> tracker_port)) {
                cerr << "Invalid line format: " << line << "\n";
                continue;
            }
            trackers.push_back({tracker_ip, tracker_port});
        }
    }

    if (bytes_read < 0) {
        perror("Error reading file");
        close(fd);
        return 1;
    }

    // handle last line if no '\n' at EOF
    if (!leftover.empty()) {
        istringstream iss(leftover);
        string tracker_ip;
        int tracker_port;
        if (iss >> tracker_ip >> tracker_port) {
            trackers.push_back({tracker_ip, tracker_port});
        }
    }

    closeFile(fd);
    //file reading ends here

    if(trackers.empty()){
        cout<<"No trackers available from "<<tracker_file<<endl;
        return 1;
    }


    // --------------------------------------------------------------------------------
    // try connecting to trackers in one by one
    for(size_t i=0; i<trackers.size(); i++){
        client_sock_fd = connectToTracker(trackers[i].first, trackers[i].second);
        if(client_sock_fd != -1){
            connection_estd = true;
            current_tracker = i;
            break;
        }
    }
    if (!connection_estd) {
        cout<<"No trackers available from "<<tracker_file<<endl;
        return 1;
    }

    string command;

    // ----------------------------------------------------------------------------------
    //req send and reply recieve
    while(1){
        buff_size = 2048;

        if(!is_already_command){
            command = "";
            cout<<"$> ";
            if(!getline(cin, command)){
                cout<<"\n";
                break;
            }
        }
        else{
            is_already_command = false;
        }
        

        if (command.empty()) 
            continue;

        if(command == "quit"){
            cout<<"exiting"<<endl;
            command = "logout";
            send(client_sock_fd, (command + "\n").c_str(), (command + "\n").size(), 0);
            break;
        }
        

        vector<string> command_tokens = tokenize(command);

        if(command_tokens[0] == "create_user"){
            command += " " + client_ip + " " + to_string(client_port);
        }

        else if(command_tokens[0] == "show_downloads"){
            if(is_downloaded.size() == 0){
                cout<<"no download yet"<<endl;
                continue;
            }
            for(auto &ele : is_downloaded){
                cout<<ele.first << ((ele.second == 0) ? "C" : (ele.second == 1) ? "D" : "F") << endl;
            }
            cout<<endl;
            continue;
        }
        
        //reform command for upload_file command
        else if(command_tokens[0] == "upload_file"){
            if(command_tokens.size() < 3 || command_tokens.size() > 3){
                cout << "Usage: upload_file <group_id> <file_path>\n";
                continue;
            }
            if((command = upload_file_send(command_tokens[1], command_tokens[2])) == "error upload"){
                cout << "could'nt execute the command" << endl;
                continue;
            }
        }

        //reform command for download_file command
        else if(command_tokens[0] == "download_file"){
            if(command_tokens.size() < 4 || command_tokens.size() > 4){
                cout << "Usage: download_file <group_id> <file_name> <download_file_path>\n";
                continue;
            }
            if(!isValidPath(command_tokens[3])){
                cout << "invalid path to download given";
                continue;
            }

            to_download_file_path = command_tokens[3];
            command_tokens.pop_back();

            command = command_tokens[0] + " " + command_tokens[1] + " " + command_tokens[2];
            cout<<"--> "<<command<<endl;
            buff_size = 524288; // 512 KB
            
        }

        // Send requests
        send(client_sock_fd, (command + "\n").c_str(), (command + "\n").size(), 0);

        // Receiving reply
        char buffer[buff_size];
        int n = read(client_sock_fd, buffer, sizeof(buffer) - 1);

        if (n <= 0) {
            cout << "Tracker "<< trackers[current_tracker].first << ":" << trackers[current_tracker].second <<" not online ..... \n";
            close(client_sock_fd);

            // --------------------------------------------------------------------------------
            // try reconnecting to other tracker
            bool reconnected = false;
            int no_of_trackers = trackers.size();
            for(int next = (current_tracker + 1) % no_of_trackers; next != current_tracker; next = (next + 1) % no_of_trackers){
                int new_fd = connectToTracker(trackers[next].first, trackers[next].second);
                if(new_fd != -1){
                    client_sock_fd = new_fd;
                    current_tracker = next;
                    reconnected = true;
                    break;
                }
                sleep(2); // wait before next retry
            }

            if(!reconnected){
                cout<<"No trackers to connect to ...\n";
                break;
            }
            // --------------------------------------------------------------------------------

            continue;
        }

        buffer[n] = '\0';
        if(command_tokens[0] != "download_file")
            cout << "Recieved from the tracker ---> " << buffer << endl;

        // action for downlaoding the file
        if(command_tokens[0] == "download_file"){
            string meta_data(buffer);
            if(meta_data == "\n"){
                cout << "Recieved from the tracker ---> " << "some error occured TRY AGAIN" << endl;
                continue;
            }

            download_file_data = parseFileMetadata(meta_data);
            displayFileInfo(download_file_data);

            string total_path = to_download_file_path + download_file_data.file_name;

            is_downloaded[download_file_data.file_name] = 0;// in progress

            if(downloadFileConcurrent(download_file_data, total_path, 4)){
                is_downloaded[download_file_data.file_name] = 1;// downloaded successfully
                cout<< "!!!!! FILE DOWNLOAD SUCCESS !!!!!"<<endl;
                command = "upload_file " + command_tokens[1] + " " + total_path; // use upload this file to the tracker
                is_already_command = true;
            }
            else{
                is_downloaded[download_file_data.file_name] = -1;// downloaded failed
                cout<< "error in file donwload so retry "<<endl;
            }
            continue;
        }

        //if message is shutdown try to reconnect
        if(string(buffer) == "SHUTDOWN"){
            cout << "Tracker "<< trackers[current_tracker].first << ":" << trackers[current_tracker].second <<" not online ..... \n";
            close(client_sock_fd);

            // --------------------------------------------------------------------------------
            // try reconnecting to other tracker
            bool reconnected = false;
            int no_of_trackers = trackers.size();
            for(int next = (current_tracker + 1) % no_of_trackers; next != current_tracker; next = (next + 1) % no_of_trackers){
                int new_fd = connectToTracker(trackers[next].first, trackers[next].second);
                if(new_fd != -1){
                    client_sock_fd = new_fd;
                    current_tracker = next;
                    reconnected = true;
                    break;
                }
                sleep(2); // wait before next retry
            }

            if(!reconnected){
                cout<<"No trackers to connect to ...\n";
                break;
            }
            // --------------------------------------------------------------------------------

            continue;
        }
    }

    if(client_sock_fd != -1)
        close(client_sock_fd);

    return 0;
}
