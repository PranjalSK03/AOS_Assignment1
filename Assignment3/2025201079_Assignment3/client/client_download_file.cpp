#include "../headers.h"
#include "global.h"
#include <openssl/sha.h>
#include <sys/stat.h>


mutex q_mutex, done_mutex;
condition_variable q_cv, done_cv;
queue<Task> task_queue;
atomic<size_t> completed_chunks(0);
size_t total_chunks = 0;
bool stop_all = false;


// close File Function
int openFile(const char *file_name, bool flag_read, bool flag_write, bool flag_append);
int closeFile(int file_desc);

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

// verify a single sha
bool verifySHA1(const vector<char> &data, const string &expected_sha)
{
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA_CTX ctx;
    SHA1_Init(&ctx);
    SHA1_Update(&ctx, data.data(), data.size());
    SHA1_Final(hash, &ctx);

    char buf[41];
    for (int i = 0; i < 20; i++)
        sprintf(buf + i * 2, "%02x", hash[i]);
    buf[40] = 0;
    return expected_sha == string(buf);
}

// to read full chunk but one at time as read at once might cause problem
bool readFull(int sock_fd, char *buffer, size_t size)
{
    size_t total = 0;
    while (total < size)
    {
        ssize_t n = read(sock_fd, buffer + total, size - total);
        if (n <= 0)
            return false;
        total += n;
    }
    return true;
}

// chunk download
bool downloadChunkFromOwner(const string &ip, int port, const string &filepath, const string &filename, size_t chunk_number, vector<char> &out, size_t chunk_size)
{
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0)
        return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0)
    {
        closeFile(sock_fd);
        return false;
    }

    if (connect(sock_fd, (sockaddr *)&addr, sizeof(addr)) < 0)
    {
        closeFile(sock_fd);
        return false;
    }

    string req = filepath + " " + filename + " " + to_string(chunk_number);
    if (send(sock_fd, req.c_str(), req.size(), 0) != (ssize_t)req.size())
    {
        closeFile(sock_fd);
        return false;
    }

    out.resize(chunk_size);
    if (!readFull(sock_fd, out.data(), chunk_size))
    {
        closeFile(sock_fd);
        return false;
    }

    closeFile(sock_fd);
    return true;
}

// the worker thread working
void *workerFunc(void *arg)
{
    WorkerArg *wargs = (WorkerArg *)arg;

    while (true)
    {
        Task task;

        // fetch task
        {
            unique_lock<mutex> lock(q_mutex);
            q_cv.wait(lock, []
                      { return !task_queue.empty() || stop_all; });
            if (stop_all && task_queue.empty())
                break;
            if (!task_queue.empty())
            {
                task = task_queue.front();
                task_queue.pop();
            }
            else
                continue;
        }

        bool chunk_done = false;

        for (size_t try_idx = 0; try_idx < task.owners.size() && !chunk_done; try_idx++)
        {
            // pick random owner using Linux random
            int fd_rand = openFile("/dev/urandom", 1, 0, 0);
            if (fd_rand < 0)
                continue;
            unsigned int r;
            read(fd_rand, &r, sizeof(r));
            closeFile(fd_rand);
            string owner = task.owners[r % task.owners.size()];

            istringstream iss(owner);
            string ip, path;
            int port;
            iss >> ip >> port >> path;

            vector<char> data;
            if (!downloadChunkFromOwner(ip, port, path, task.filename, task.chunk_number, data, task.chunk_size))
                continue;

            // verify chunk SHA
            if (!verifySHA1(data, wargs->info->piece_sha[task.chunk_number]))
            {
                lock_guard<mutex> lock(cout_mutex);
                cerr << "[-] Chunk " << task.chunk_number << " SHA mismatch from " << ip << "\n";
                continue;
            }

            // write chunk
            off_t offset = (off_t)task.chunk_number * CHUNK_SZ;
            if (pwrite(wargs->fd, data.data(), data.size(), offset) != (ssize_t)data.size())
            {
                perror("pwrite failed");
                continue;
            }

            completed_chunks.fetch_add(1);
            chunk_done = true;
            lock_guard<mutex> lock(cout_mutex);
            cout << "[+] Chunk " << task.chunk_number << " done (" << completed_chunks.load() << "/" << total_chunks << ")\n";

            // notify main thread
            done_cv.notify_one();
        }

        if (!chunk_done)
        {
            lock_guard<mutex> lock(cout_mutex);
            cerr << "[-] Chunk " << task.chunk_number << " could not be downloaded from any owner\n";
            stop_all = true;
            q_cv.notify_all();
            done_cv.notify_all();
        }
    }

    return NULL;
}
// ==================== File Download Manager ====================
bool downloadFileConcurrent(const FileInfo &info, const string &download_path, int user_thread_count)
{
    total_chunks = info.total_chunks;
    completed_chunks.store(0);
    stop_all = false;

    int fd = openFile(download_path.c_str(), 0, 1, 0);
    if (fd < 0)
    {
        return false;
    }
    if (ftruncate(fd, info.file_size) < 0)
    {
        perror("ftruncate");
        closeFile(fd);
        return false;
    }

    // fill queue Randomly -------------------------------
    vector<Task> chunks;
    for (size_t i = 0; i < total_chunks; i++)
    {
        size_t chunk_size = (CHUNK_SZ < info.file_size - i * CHUNK_SZ) ? CHUNK_SZ : info.file_size - i * CHUNK_SZ;
        Task t;
        t.chunk_number = i;
        t.chunk_size = chunk_size;
        t.filename = info.file_name;
        for (auto &kv : info.owners)
        {
            ostringstream oss;
            oss << kv.second.ip << " " << kv.second.port << " " << kv.second.file_path;
            t.owners.push_back(oss.str());
        }
        chunks.push_back(t);
    }

    // shuffle chunks randomly
    {
        int fd_rand = openFile("/dev/urandom", 1, 0, 0);
        if (fd_rand >= 0)
        {
            unsigned int seed;
            read(fd_rand, &seed, sizeof(seed));
            closeFile(fd_rand);
            shuffle(chunks.begin(), chunks.end(), default_random_engine(seed));
        }
    }

    // push shuffled chunks to the queue
    {
        lock_guard<mutex> lock(q_mutex);
        for (auto &t : chunks)
            task_queue.push(t);
    }
    // ------------------------

    // start workers
    vector<pthread_t> threads(user_thread_count);
    WorkerArg arg{fd, &info};
    for (int i = 0; i < user_thread_count; i++)
        pthread_create(&threads[i], NULL, workerFunc, &arg);

    q_cv.notify_all();

    // wait for completion using condition variable
    {
        unique_lock<mutex> lock(done_mutex);
        done_cv.wait(lock, []{ 
            return completed_chunks.load() >= total_chunks || stop_all; 
        });
    }

    // stop workers
    {
        lock_guard<mutex> lock(q_mutex);
        stop_all = true;
    }
    q_cv.notify_all();
    done_cv.notify_all();

    for (auto &t : threads)
        pthread_join(t, NULL);

    closeFile(fd);

    if (completed_chunks.load() < total_chunks)
    {
        unlink(download_path.c_str());
        cerr << "File download failed. Partial file deleted.\n";
        return false;
    }

    // Verify full file SHA
    fd = openFile(download_path.c_str(), 1, 0, 0);
    if (fd < 0)
    {
        perror("open");
        return false;
    }
    vector<char> full_data(info.file_size);
    if (read(fd, full_data.data(), info.file_size) != (ssize_t)info.file_size)
    {
        perror("read");
        closeFile(fd);
        return false;
    }
    closeFile(fd);

    if (!verifySHA1(full_data, info.file_sha1))
    {
        unlink(download_path.c_str());
        cerr << "Full file SHA mismatch. File deleted.\n";
        return false;
    }

    cout << "File downloaded and verified successfully: " << download_path << "\n";
    return true;
}