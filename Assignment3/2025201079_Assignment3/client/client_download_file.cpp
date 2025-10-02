#include "../headers.h"
#include "global.h"
#include <openssl/sha.h>
#include <sys/stat.h>

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
bool isValidPath(const string &path){
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void displayFileInfo(const FileInfo &info) {
    cout << "--------------------------------------------" << endl;
    cout << "File Name    : " << info.file_name << endl;
    cout << "File SHA1    : " << info.file_sha1 << endl;
    cout << "File Size    : " << info.file_size << " bytes" << endl;
    cout << "Total Chunks : " << info.total_chunks << endl;

    // Owners
    cout << "Available From (" << info.owners.size() << "):" << endl;
    for (const auto &owner : info.owners) {
        cout << "  " << owner.first
             << " -> IP: " << owner.second.ip
             << " | Port: " << owner.second.port
             << " | Path: " << owner.second.file_path << endl;
    }

    // Chunk SHA hashes
    cout << "Chunk Hashes (" << info.piece_sha.size() << "):" << endl;
    for (size_t i = 0; i < info.piece_sha.size(); i++) {
        cout << "  [" << i << "] " << info.piece_sha[i].substr(0, 12) << "...";
        if ((i + 1) % 4 == 0) cout << endl; // 4 per line for readability
        else cout << " ";
    }
    cout << endl;
    cout << "--------------------------------------------" << endl;
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
FileInfo parseFileMetadata(string &meta_data) {
    FileInfo info;

    istringstream iss(meta_data);
    string token;

    // 1. Fixed fields first
    iss >> info.file_name;
    iss >> info.file_sha1;
    iss >> info.file_size;
    iss >> info.total_chunks;

    // 2. Owners
    size_t num_owners;
    iss >> num_owners;
    for (size_t i = 0; i < num_owners; i++) {
        string owner_name, ip, file_path;
        int port;
        iss >> owner_name >> ip >> port >> file_path;
        info.owners[owner_name] = {ip, port, file_path};
    }

    // 3. Piecewise SHA
    size_t num_piece_sha;
    iss >> num_piece_sha;
    info.piece_sha.resize(num_piece_sha);
    for (size_t i = 0; i < num_piece_sha; i++) {
        iss >> info.piece_sha[i];
    }

    return info;
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
bool downloadChunk(const string &server_ip, int server_port, const string &filepath, const string &filename, size_t chunk_number, vector<char> &chunk_data){
    //server_ip and port the one to which it will contact to get the files
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) { perror("socket"); return false; }

    sockaddr_in peer_addr{};
    peer_addr.sin_family = AF_INET;
    peer_addr.sin_port = htons(server_port);
    if(inet_pton(AF_INET, server_ip.c_str(), &peer_addr.sin_addr) <= 0){
        perror("Invalid IP given to open socket");
        close(sock_fd);
        return false;
    }

    if (connect(sock_fd, (sockaddr*)&peer_addr, sizeof(peer_addr)) < 0) {
        perror("Couldn't connect to server to fetch the file chunk"); 
        close(sock_fd); 
        return false;
    }

    // send request "<filepath> <filename> <chunk_number>\n"
    string request = filepath + " " + filename + " " + to_string(chunk_number);
    if (send(sock_fd, request.c_str(), request.size(), 0) != (ssize_t)request.size()) {
        perror("send failed");
        close(sock_fd);
        return false;
    }

    chunk_data.resize(CHUNK_SZ); // ensure space to read
    int n = read(sock_fd, chunk_data.data(), CHUNK_SZ);
    if (n <= 0) {
        perror("read failed or no data received");
        close(sock_fd);
        return false; 
    }
    chunk_data.resize(n); // shrink to actual received size

    close(sock_fd);
    return true;
}
