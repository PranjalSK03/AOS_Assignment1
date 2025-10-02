
#include "../headers.h"
#include "global.h"


int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//read the file chunk given
vector<char> readFileChunk(const string &filepath, size_t chunk_number, size_t chunk_size) {
    vector<char> buffer;
    buffer.resize(chunk_size);

    int fd = openFile(filepath.c_str(), 1, 0, 0);
    if (fd < 0) {
        buffer.clear();
        return buffer;
    }

    off_t offset = (off_t)chunk_number * chunk_size;
    if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
        {
            lock_guard<mutex> lock(cout_mutex);
            perror("lseek error to realocate file pointer to the desired location\n");
        }
        close(fd);
        buffer.clear();
        return buffer;
    }

    ssize_t bytesRead = read(fd, buffer.data(), chunk_size);
    if (bytesRead < 0) {
        {
            lock_guard<mutex> lock(cout_mutex);
            perror("read the file to fetch data unsuccessful\n");
        }
        buffer.clear();
    }
    else{
        buffer.resize(bytesRead); // trim in case of last chunk
    }

    closeFile(fd);
    return buffer;
}
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Thread to handle a single download request
void* handleDownloadRequest(void* arg) {
    int client_fd = *(int*)arg;
    delete (int*)arg;

    char buffer[2048];
    ssize_t n = read(client_fd, buffer, sizeof(buffer) - 1);
    if (n <= 0) {
        close(client_fd);
        return NULL;
    }
    buffer[n] = '\0';

    // Expected format: "<filepath> <filename> <chunk_number>"
    char filepath_c[1024], filename_c[256];
    size_t chunk_number;

    if (sscanf(buffer, "%1023s %255s %zu", filepath_c, filename_c, &chunk_number) != 3) {
        {
            lock_guard<mutex> lock(cout_mutex);
            cerr << "[Server] Invalid request format" << endl;
        }
        close(client_fd);
        return NULL;
    }

    string filepath(filepath_c);
    string filename(filename_c);

    cout<<filepath <<" --- "<<endl;
    cout<<filename <<" --- "<<endl;

    vector<char> data = readFileChunk(filepath + "/" + filename, chunk_number, CHUNK_SZ);
    if (data.empty()) {
        {
            lock_guard<mutex> lock(cout_mutex);
            cerr << "[Server] Failed to read chunk " << chunk_number << " for file " << filename << endl;
        }
        
        close(client_fd);
        return NULL;
    }

    if (write(client_fd, data.data(), data.size()) != (ssize_t)data.size()) {
        {
            lock_guard<mutex> lock(cout_mutex);
            cerr << "[Server] Failed to send chunk " << chunk_number << " for file " << filename << endl;
        }
        close(client_fd);
        return NULL;
    }

    // Success
    close(client_fd);
    return NULL;
}



// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Server function
void startFileServer(){
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0){ 
        perror("socket creation error"); return; 
    }

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(client_port);
    if(inet_pton(AF_INET, client_ip.c_str(), &serv_addr.sin_addr) <= 0){
        perror("Invalid IP given to open socket");
        close(sock_fd);
        return;
    }

    if (bind(sock_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("bind"); 
        close(sock_fd); 
        return;
    }

    if(listen(sock_fd, 5) < 0){
        perror("listen failed for client server socket");
        return;
    }
    {
        lock_guard<mutex> lock(cout_mutex);
        cout << "Client file server running on " << client_ip << ":" << client_port << endl;
    }

    //keep hearing incoming requests
    while (true) {
        sockaddr_in cli_addr{};
        socklen_t cli_len = sizeof(cli_addr);
        int client_fd = accept(sock_fd, (sockaddr*)&cli_addr, &cli_len);
        if (client_fd < 0) { 
            perror("error to accept a request accept"); 
            continue; 
        }

        int* pclient = new int(client_fd);
        // create a seperate thread to handle the request
        pthread_t tid;
        pthread_create(&tid, NULL, handleDownloadRequest, pclient);
        pthread_detach(tid);
    }

    close(sock_fd);
}