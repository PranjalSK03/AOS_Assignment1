#include "../headers.h"
#include <openssl/sha.h>
#include <sys/stat.h>


int openFile(const char* file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//computer SHA1 of the file
string computeFileSHA1(int fd){

    SHA_CTX sha_ctx;
    SHA1_Init(&sha_ctx);

    const size_t BUF_SIZE = 8192;
    vector<unsigned char> buffer(BUF_SIZE);

    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer.data(), BUF_SIZE)) > 0) {
        SHA1_Update(&sha_ctx, buffer.data(), bytes_read);
    }

    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1_Final(hash, &sha_ctx);

     // converting hash to hex
    ostringstream oss;
    for (int i = 0; i < SHA_DIGEST_LENGTH; i++){ 
        oss << hex << setw(2) << setfill('0') << (int)hash[i];
    }

    return oss.str();
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// return vector of SHA1 hex strings, one per chunk
vector<string> computeChunkSHA1(int fd, off_t file_size) {
    vector<string> chunk_hashes;
    off_t offset = 0;
    int chunk_index = 0;

    while (offset < file_size) {
        size_t this_chunk = min((off_t)CHUNK_SZ, file_size - offset);
        vector<unsigned char> buffer(this_chunk);

        ssize_t bytes_read = pread(fd, buffer.data(), this_chunk, offset);
        if (bytes_read <= 0) break;

        // compute SHA1 for this chunk
        unsigned char hash[SHA_DIGEST_LENGTH];
        SHA1(buffer.data(), bytes_read, hash);

        ostringstream oss;
        for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
            oss << hex << setw(2) << setfill('0') << (int)hash[i];
        }

        chunk_hashes.push_back(oss.str());
        offset += bytes_read;
        chunk_index++;
    }

    return chunk_hashes;
}


// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//to get the file size
off_t getFileSize(int fd) {
    struct stat st;
    if (fstat(fd, &st) == -1) {
        perror("fstat failed");
        return -1;
    }
    return st.st_size; // returns size in bytes
}

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//to upload the file sending the modified command
string upload_file_send(string &group_id, string &file_path){

    int fd = openFile(file_path.c_str(), 1, 0, 0);
    if (fd < 0) {
        perror("openFile failed");
        return "error upload";
    }

    string file_name = "";
    string dir_path = file_path; // copy of original (will contain file path without file name)

    for (int i = file_path.length() - 1; i >= 0; i--) {
        if (file_path[i] == '/' || file_path[i] == '\\') {
            dir_path = file_path.substr(0, i); // directory path without trailing slash
            break;
        }
        file_name = file_path[i] + file_name;
    }

    string file_sha = computeFileSHA1(fd);

    off_t file_size_int = getFileSize(fd);
    string file_size = to_string(file_size_int);

    long long num_chunks = (file_size_int + CHUNK_SZ - 1) / CHUNK_SZ;
    string no_of_chunks = to_string(num_chunks);


    // compute per-chunk SHA1
    vector<string> chunk_hashes = computeChunkSHA1(fd, file_size_int);

    closeFile(fd);

    // serialize chunk hashes space separated
    string chunk_hashes_serialized;
    for (auto &hash : chunk_hashes) {
        chunk_hashes_serialized += hash + " ";
    }

    return "upload_file " + group_id + " " + file_name + " " + dir_path + " " + file_sha + " " + file_size + " " + no_of_chunks + " " + chunk_hashes_serialized;
}
