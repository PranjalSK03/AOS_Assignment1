#include "../headers.h"
#include "global.h"
#include <openssl/sha.h>
#include <sys/stat.h>

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
bool isValidPath(const string &path)
{
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void displayFileInfo(const FileInfo &info)
{
    cout << "--------------------------------------------" << endl;
    cout << "File Name    : " << info.file_name << endl;
    cout << "File SHA1    : " << info.file_sha1 << endl;
    cout << "File Size    : " << info.file_size << " bytes" << endl;
    cout << "Total Chunks : " << info.total_chunks << endl;

    // Owners
    cout << "Available From (" << info.owners.size() << "):" << endl;
    for (const auto &owner : info.owners)
    {
        cout << "  " << owner.first
             << " -> IP: " << owner.second.ip
             << " | Port: " << owner.second.port
             << " | Path: " << owner.second.file_path << endl;
    }

    // Chunk SHA hashes
    cout << "Chunk Hashes (" << info.piece_sha.size() << "):" << endl;
    for (size_t i = 0; i < info.piece_sha.size(); i++)
    {
        cout << "  [" << i << "] " << info.piece_sha[i].substr(0, 12) << "...";
        if ((i + 1) % 4 == 0)
            cout << endl; // 4 per line for readability
        else
            cout << " ";
    }
    cout << endl;
    cout << "--------------------------------------------" << endl;
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
FileInfo parseFileMetadata(string &meta_data)
{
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
    for (size_t i = 0; i < num_owners; i++)
    {
        string owner_name, ip, file_path;
        int port;
        iss >> owner_name >> ip >> port >> file_path;
        info.owners[owner_name] = {ip, port, file_path};
    }

    // 3. Piecewise SHA
    size_t num_piece_sha;
    iss >> num_piece_sha;
    info.piece_sha.resize(num_piece_sha);
    for (size_t i = 0; i < num_piece_sha; i++)
    {
        iss >> info.piece_sha[i];
    }

    return info;
}

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Verify SHA1 of data
bool verifySHA1(const vector<char> &data, const string &expected_sha)
{
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA_CTX sha_ctx;
    SHA1_Init(&sha_ctx);
    SHA1_Update(&sha_ctx, data.data(), data.size());
    SHA1_Final(hash, &sha_ctx);

    char buf[41];
    for (int i = 0; i < 20; i++)
        sprintf(buf + i * 2, "%02x", hash[i]);
    buf[40] = 0;

    return expected_sha == string(buf);
}

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Read exact number of bytes from socket
bool readFull(int sock_fd, char *buffer, size_t bytes_to_read)
{
    size_t total_read = 0;
    while (total_read < bytes_to_read)
    {
        ssize_t n = read(sock_fd, buffer + total_read, bytes_to_read - total_read);
        if (n <= 0)
            return false; // error or connection closed
        total_read += n;
    }
    return true;
}

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Download a single chunk from a given owner
bool downloadChunk(const string &server_ip, int server_port, const string &filepath, const string &filename,
                   size_t chunk_number, vector<char> &chunk_data, size_t chunk_size)
{

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0)
    {
        perror("socket");
        return false;
    }

    sockaddr_in peer_addr{};
    peer_addr.sin_family = AF_INET;
    peer_addr.sin_port = htons(server_port);
    if (inet_pton(AF_INET, server_ip.c_str(), &peer_addr.sin_addr) <= 0)
    {
        perror("Invalid IP given");
        close(sock_fd);
        return false;
    }

    if (connect(sock_fd, (sockaddr *)&peer_addr, sizeof(peer_addr)) < 0)
    {
        close(sock_fd);
        return false;
    }

    string request = filepath + " " + filename + " " + to_string(chunk_number);
    if (send(sock_fd, request.c_str(), request.size(), 0) != (ssize_t)request.size())
    {
        close(sock_fd);
        return false;
    }

    chunk_data.resize(chunk_size);
    if (!readFull(sock_fd, chunk_data.data(), chunk_size))
    {
        close(sock_fd);
        return false;
    }

    close(sock_fd);
    return true;
}

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Download full file with SHA validation and random owner selection per chunk
bool downloadFile(const FileInfo &file_info, const string &download_path)
{
    size_t total_chunks = file_info.total_chunks;
    vector<char> chunk_data;

    int fd = open(download_path.c_str(), O_CREAT | O_RDWR | O_TRUNC, 0666);
    if (fd < 0)
    {
        perror("open");
        return false;
    }

    // Random engine
    mt19937 rng(chrono::system_clock::now().time_since_epoch().count());

    for (size_t i = 0; i < total_chunks; i++)
    {
        size_t chunk_size = (CHUNK_SZ < file_info.file_size - i * CHUNK_SZ) ? CHUNK_SZ : file_info.file_size - i * CHUNK_SZ;
        chunk_data.resize(chunk_size);

        // Create a list of owners for this chunk
        vector<pair<string, OwnerDetails>> owners_vec(file_info.owners.begin(), file_info.owners.end());
        vector<bool> tried(owners_vec.size(), false);
        bool chunk_downloaded = false;

        while (!chunk_downloaded)
        {
            vector<size_t> remaining_indices;
            for (size_t idx = 0; idx < owners_vec.size(); idx++)
                if (!tried[idx])
                    remaining_indices.push_back(idx);

            if (remaining_indices.empty())
                break;

            size_t rnd_idx = remaining_indices[rng() % remaining_indices.size()];
            tried[rnd_idx] = true;

            const OwnerDetails &owner = owners_vec[rnd_idx].second;

            if (downloadChunk(owner.ip, owner.port, owner.file_path, file_info.file_name, i, chunk_data, chunk_size))
            {
                if (!verifySHA1(chunk_data, file_info.piece_sha[i]))
                {
                    lock_guard<mutex> lock(cout_mutex);
                    cout << "Chunk " << i << " SHA mismatch from " << owners_vec[rnd_idx].first << ", trying another owner.\n";
                    continue;
                }

                if (lseek(fd, i * CHUNK_SZ, SEEK_SET) < 0)
                {
                    perror("lseek failed");
                    close(fd);
                    unlink(download_path.c_str());
                    return false;
                }
                if (write(fd, chunk_data.data(), chunk_data.size()) != (ssize_t)chunk_data.size())
                {
                    perror("write failed");
                    close(fd);
                    unlink(download_path.c_str());
                    return false;
                }

                chunk_downloaded = true;
                lock_guard<mutex> lock(cout_mutex);
                cout << "Chunk " << i << " downloaded successfully, SHA: "
                     << file_info.piece_sha[i].substr(0, 12) << "...\n";
            }
        }

        if (!chunk_downloaded)
        {
            close(fd);
            lock_guard<mutex> lock(cout_mutex);
            cout << "Chunk " << i << " could not be downloaded from any owner. Retry download command.\n";
            unlink(download_path.c_str());
            return false;
        }
    }

    close(fd);

    // Verify full file SHA
    fd = open(download_path.c_str(), O_RDONLY);
    if (fd < 0)
    {
        perror("open");
        return false;
    }

    vector<char> full_data(file_info.file_size);
    if (read(fd, full_data.data(), file_info.file_size) != (ssize_t)file_info.file_size)
    {
        perror("read");
        close(fd);
        return false;
    }
    close(fd);

    if (!verifySHA1(full_data, file_info.file_sha1))
    {
        unlink(download_path.c_str());
        lock_guard<mutex> lock(cout_mutex);
        cout << "Full file SHA mismatch. File deleted. Retry download.\n";
        return false;
    }

    lock_guard<mutex> lock(cout_mutex);
    cout << "File downloaded and verified successfully: " << download_path << "\n";

    return true;
}