#include "../headers.h"

//utility
void tokenizeIpPort(char* ip_port, string &ip, int &port);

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

    string tracker_ip;
    int tracker_port;
    bool connection_estd = false;
    int client_sock_fd;

    // trying to connect to tracker
    while(tracker_info_file >> tracker_ip >> tracker_port){

        client_sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (client_sock_fd < 0) {
            perror("socket creation failed");
            return 1;
        }

        struct sockaddr_in tracker_sock_addr;
        memset(&tracker_sock_addr, 0, sizeof(tracker_sock_addr));
        tracker_sock_addr.sin_family = AF_INET;
        tracker_sock_addr.sin_port = htons(tracker_port);

        if(inet_pton(AF_INET, tracker_ip.c_str(), &tracker_sock_addr.sin_addr) <= 0){
            perror("Invalid tracker IP provided\n");
            close(client_sock_fd);
            continue;  // try next tracker
        }

        if(connect(client_sock_fd, (struct sockaddr*)&tracker_sock_addr, sizeof(tracker_sock_addr)) == 0){
            cout << "successfully connection_estd to the tracker ----> " << tracker_ip << ":"<<tracker_port<<endl;
            connection_estd = true;
            break;
        } 
        cout<<"failed to connect to tracker ----> "<<tracker_ip<<":"<<tracker_port<<endl;
        close(client_sock_fd); //close the socket if not successful
    }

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
        char buffer[1024];
        int n = read(client_sock_fd, buffer, sizeof(buffer) - 1);
        if (n <= 0) {
            cout << "Tracker not online ..... \n";
            break;
        }
        buffer[n] = '\0';
        cout << "Recieved from the tracker ---> " << buffer << endl;
    }

    close(client_sock_fd);
    return 0;
}