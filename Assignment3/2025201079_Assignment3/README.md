# P2P File Sharing System with Dual Tracker Synchronization

A peer-to-peer file sharing system with synchronized dual trackers, supporting user authentication, group management, and chunk-based file transfers with SHA1 integrity verification.

## 🚀 Compilation & Execution

### Prerequisites
```bash
sudo apt-get install build-essential libssl-dev
```

### Build & Run
```bash
# Build both components
cd tracker && make && cd ../client && make && cd ..

# Terminal 1: Start Tracker 1
cd tracker && ./tracker trackers_listen_info.txt 1

# Terminal 2: Start Tracker 2  
cd tracker && ./tracker trackers_listen_info.txt 2

# Terminal 3: Start Client
cd client && ./client 127.0.0.1 9001 trackers_listen_info.txt
```

## 📋 Commands Reference

### User Management
- `create_user <user_id> <password> <ip> <port>` - Register new user
- `login <user_id> <password>` - Authenticate user
- `logout` / `quit` - End session

### Group Management
- `create_group <group_id>` - Create new group (become owner)
- `join_group <group_id>` - Request to join group
- `leave_group <group_id>` - Leave group
- `list_groups` - Show all groups
- `list_requests <group_id>` - [Owner] Show pending requests
- `accept_request <group_id> <user_id>` - [Owner] Accept join request

### File Sharing
- `upload_file <group_id> <file_path>` - Upload file to group
- `download_file <group_id> <filename> <destination_path>` - Download file
- `list_files <group_id>` - Show group files
- `stop_share <group_id> <filename>` - Stop sharing file

## 🏗️ Architectural Overview

### System Components
- **Tracker**: Manages users, groups, file metadata, and peer lists with synchronization support
- **Client**: P2P file sharing with background server for chunk serving  
- **Sync Protocol**: Real-time state synchronization between trackers

### Architecture Diagram
```
┌─────────────────┐    ┌─────────────────┐
│   Tracker 1     │◄──►│   Tracker 2     │
│ (127.0.0.1:8000)│    │ (127.0.0.1:8001)│
└─────────────────┘    └─────────────────┘
         ▲                       ▲
         │        Failover       │
         ▼                       ▼
┌─────────────────┐    ┌─────────────────┐
│    Client A     │◄──►│    Client B     │
│ (Download/Share)│    │ (Download/Share)│
└─────────────────┘    └─────────────────┘
```

### Key Features
- **Dual Tracker Redundancy**: Automatic failover between synchronized trackers
- **P2P File Transfer**: Direct client-to-client chunk transfers (512KB chunks)
- **SHA1 Integrity**: File and chunk-level verification
- **Auto-peer Registration**: Clients become peers after successful downloads
- **Load Balancing**: Round-robin peer selection distributes network load

### File Transfer Flow
1. Upload: File → SHA1 calculation → 512KB chunks → Peer registration
2. Download: Request → Peer list → Random Round-robin selection → Chunk download → Verification

## 🛠️ Data Structures & Rationale

### Core Data Structures
```cpp
// User Management - O(1) lookup with thread safety
unordered_map<string, pair<string, ServerAddress>> user_auth_details;
unordered_map<string, Address> logged_in_users;
mutex user_mutex;

// Group Management - Hybrid design for optimal operations
struct Groups {
    string group_id, owner;
    unordered_set<string> req_list;      // O(1) membership lookup
    unordered_set<string> in_group_mem;  // O(1) member verification
};
unordered_map<string, Groups> groups_table;

// File Metadata - Supports chunk-based transfer and load balancing
struct FileInfo {
    string filename, file_path, sha1_hash;
    size_t file_size;
    vector<string> chunk_hashes;  // 512KB chunk verification
    vector<Address> peers;        // Available peer addresses
};
unordered_map<string, unordered_map<string, FileInfo>> files_table;
```

**Design Rationale**: Hash maps provide O(1) access, nested maps optimize file lookup within groups, mutexes ensure thread safety, chunk-based metadata enables parallel downloads.

## 🔄 Key Algorithms

### 1. Dual Tracker Synchronization
```cpp
void forward_to_peer_tracker(const string& command) {
    string sync_command = "SYNC " + command;
    send_to_peer_tracker(sync_command);
}
```
**Purpose**: Maintains state consistency between trackers without infinite forwarding loops.

### 2. Concurrent Chunk Download Algorithm
```cpp
bool downloadFileConcurrent(const FileInfo &info, const string &download_path, int num_threads)
```
**Process**:
- File divided into 512KB chunks with individual SHA1 hashes
- Multi-threaded parallel downloads from multiple peers
- Round-robin peer selection for load balancing  
- Chunk-level integrity verification during download
- Automatic peer registration post-download

### 3. Load Balancing Algorithm
```cpp
Address select_next_peer(const vector<Address>& peers) {
    static int peer_index = 0;
    return peers[peer_index++ % peers.size()];  // Round-robin
}
```
**Purpose**: Even distribution of download load across available peers.

### 4. File Integrity Verification
```cpp
string computeFileSHA1(int fd);           // Entire file hash
vector<string> computeChunkSHA1(int fd);  // Individual chunk hashes
```
**Process**: SHA1 verification at both file and chunk level for data integrity.

## 🌐 Network Protocol Design

### Client-to-Tracker Protocol
**Message Format**: `<command> <arg1> <arg2> ... <argN>\n`

**Key Commands**:
- `create_user <user_id> <password> <ip> <port>` → `User created successfully` / `User already exists`
- `login <user_id> <password>` → `Login successful` / `Invalid credentials`
- `upload_file <group_id> <filename> <file_path>` → `File uploaded successfully`
- `download_file <group_id> <filename>` → `<peer_list>`

### Peer-to-Peer Protocol
**Request**: `<filename> <chunk_number>\n`
**Response**: `<chunk_size>\n<chunk_data>`

### Tracker Synchronization Protocol
**Format**: `SYNC <original_command> <args>\n`
**Example**: `SYNC create_group study_group alice`

## 🔧 Implementation Assumptions

### Network Assumptions
- Reliable TCP connections, local network deployment
- No NAT traversal or dynamic discovery required
- Synchronous command processing per connection

### Security Assumptions  
- Plaintext passwords (assignment requirement)
- Trusted network environment, no encryption
- Basic authentication without advanced security measures

### Scalability Assumptions
- Thread-per-connection model (~100 user limit)
- In-memory state storage, single-machine deployment
- Fixed 512KB chunk size optimized for local networks

### Fault Tolerance Assumptions
- Dual tracker system (no multi-tracker consensus)
- Client-side retry logic for failed operations
- No partial state recovery after crashes

## ✅ Implemented Features

### Core P2P Functionality
- ✅ User registration/authentication with session management
- ✅ Group creation and membership management with owner privileges
- ✅ File upload with SHA1 verification and metadata storage
- ✅ Chunk-based download with concurrent transfers (512KB chunks)
- ✅ Automatic peer registration after successful downloads
- ✅ Peer-to-peer chunk serving with load balancing

### Dual Tracker System
- ✅ Real-time state synchronization between trackers
- ✅ Automatic client failover capability
- ✅ Consistent state maintenance across tracker instances

### Advanced Features
- ✅ Multi-threaded concurrency with thread-safe operations
- ✅ Round-robin load balancing for peer selection
- ✅ File and chunk integrity verification using SHA1
- ✅ Group owner privilege management and access control

## 📌 Limitations

### Current Constraints
- Plaintext password storage (assignment requirement)
- Thread-per-connection scalability limit (~100 users)
- No NAT traversal support, requires manual network configuration
- Dual tracker only (no distributed consensus algorithm)
- Fixed 512KB chunks, basic round-robin load balancing
- No encryption for data in transit or at rest
- Tracker data not persists

## 🧪 Testing Procedures

### Unit Tests
```bash
# User Management
create_user alice pass123 127.0.0.1 9001 → "User created successfully"
login alice pass123 → "Login successful"

# Group Operations  
create_group study_group → "Group created successfully"
join_group study_group → "Join request sent to owner"
accept_request study_group bob → "Request accepted"
```

### Integration Tests
```bash
# File Transfer Workflow
upload_file group1 test.txt /path/test.txt → SHA1 calculated, peer registered
download_file group1 test.txt /download/test.txt → Chunk verification, integrity check
```

### Stress Tests
```bash
# Concurrent Downloads
# Multiple clients downloading same file simultaneously
# Verify load balancing and integrity

# Failover Testing  
# Kill primary tracker during operations
# Verify automatic failover to backup tracker
```

### Configuration Files
**trackers_listen_info.txt Format**:
```
127.0.0.1 8000
127.0.0.1 8001
```
Line 1: Primary tracker address, Line 2: Backup tracker address

---

**Author**: 2025201079  
**Course**: Advanced Operating Systems  
**Assignment**: P2P File Sharing System
