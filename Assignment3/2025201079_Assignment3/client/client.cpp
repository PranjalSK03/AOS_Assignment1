#include "../headers.h"

//utility
void tokenizeIpPort(char* ip_port, string &ip, int &port);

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
        cout << "successfully connected to tracker ----> " << tracker_ip << ":" << tracker_port << endl;

        // +++ Added: send handshake to identify as client +++
        const char* handshake = "HELLO_CLIENT";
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

    string client_ip;
    int client_port;

    tokenizeIpPort(argv[1], client_ip, client_port);// tokenize client ip:port (not used for connection here, but kept for completeness)
    string tracker_file = argv[2];

    // Open tracker file
    ifstream tracker_info_file(tracker_file);
    if (!tracker_info_file) {
        perror("Error while opening the given tracker file\n");
        return 1;
    }

    // -------------------------------------------------------------------------------
    // store all trackers instead of just trying once
    vector<pair<string,int>> trackers;
    string tracker_ip;
    int tracker_port;
    while(tracker_info_file >> tracker_ip >> tracker_port){
        trackers.push_back({tracker_ip, tracker_port});
    }
    tracker_info_file.close();

    if(trackers.empty()){
        cout<<"No trackers available from "<<tracker_file<<endl;
        return 1;
    }
    // ---------------------------------------------------------------------------------

    bool connection_estd = false;
    int client_sock_fd = -1;
    int current_tracker = -1; // to track which tracker is currently active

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
    // ----------------------------------------------------------------------------------

    if (!connection_estd) {
        cout<<"No trackers available from "<<tracker_file<<endl;
        return 1;
    }


    //req send and reply recieve
    while(1){
        string command;
        cout<<"$> ";
        getline(cin, command);

        if(command == "quit"){
            cout<<"exiting"<<endl;
            break;
        }

        // Send requests
        send(client_sock_fd, command.c_str(), command.size(), 0);

        // Receiving reply
        char buffer[2048];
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
        cout << "Recieved from the tracker ---> " << buffer << endl;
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
