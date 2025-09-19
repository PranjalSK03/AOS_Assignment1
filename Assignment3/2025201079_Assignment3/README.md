# P2P Tracker System

## 1. Introduction
This project implements a **peer-to-peer (P2P) tracker system** with client and tracker components.  
The trackers maintain metadata about users and groups, while clients interact with trackers to perform actions like user creation, login, group management, and file sharing metadata exchange.  

Two trackers operate in synchronization mode using a lightweight **SYNC protocol** to ensure live consistency. Clients are designed with **automatic failover**, reconnecting to alternative trackers if the current tracker goes offline.

---

## Directory Structure
```
.
├── headers.h                # Shared header file with structs and declarations
├── trackers_listen_info.txt # Tracker IP:Port pairs (one per line)
├── client/                  # Contains client-side code and Makefile
│   ├── client.cpp
|   ├── client_utility.cpp
|   ├── file_management.cpp
│   └── Makefile 
└── tracker/                 # Contains tracker-side code and Makefile
    ├── global.h
    ├── tracker.cpp
    ├── tracker_sync.cpp
    ├── tracker_menu.cpp
    ├── user_management.cpp
    ├── group_management.cpp
    ├── tracker_utility.cpp
    ├── file_management.cpp
    └── Makefile
```

---

## 2. How to Compile and Run

### Requirements
- Linux/Unix environment
- g++ compiler
- POSIX threads (pthreads)

### Compilation
Navigate into the respective directories and run `make`:

```bash
# Compile client
cd client
make

# Compile tracker
cd tracker
make
```

### Execution
1. Start trackers (requires `trackers_listen_info.txt` file containing IP and port pairs):

```bash
./tracker ../trackers_listen_info.txt 1
./tracker ../trackers_listen_info.txt 2
```

2. Start client:

```bash
./client <ip:port> ../trackers_listen_info.txt
```

---

## 3. Tracker Design

### 3.1 Global Variables & Metadata
- `active_clients (vector<int>)`: Tracks all connected client sockets.
- `peer_fd_out (int)`: Outgoing socket descriptor for peer tracker connection.
- `tracker_fd (int)`: Listening socket for incoming connections (clients or peer).
- `tracker_running (bool)`: Flag to gracefully terminate loops.
- **Mutexes** (`clients_mutex`, `users_mutex`, `group_mutex`): Protect shared structures.

### 3.2 Client Handling
- Each new connection spawns a dedicated thread (`clientHandler`):
  - Reads handshake (`HELLO_CLIENT` vs `HELLO_PEER`).
  - Pushes client sockets into `active_clients`.
  - Implements two-phase loop:
    - **Login Loop** – until a valid login occurs.
    - **Command Loop** – executes commands via `menuHandler`.
- A helper `cleanupClient()` removes sockets from `active_clients`, closes descriptors, and frees thread arguments.

### 3.3 Peer Synchronization
- Peer logic is implemented in `tracker_sync.cpp`:
  - `peerMonitor`: Background thread that continuously attempts connection to peer tracker using IP/port from `trackers_listen_info.txt`.
  - `peerHandler`: Reader thread spawned once a peer is connected. Continuously reads **SYNC messages** and updates metadata via `handleSync`.
  - `handleSync`: Dispatches synchronization commands to user/group management functions.

### 3.4 Shutdown & Console
- A dedicated `trackerConsole` thread reads from stdin. On `quit`, it:
  - Terminates tracker loop.
  - Sends `"SHUTDOWN"` to all active clients.
  - Closes peer and listening sockets.

---

## 4. Client Design

### 4.1 Connection & Failover
- The client reads all tracker addresses from `trackers_listen_info.txt`.
- It attempts to connect sequentially until success.
- On disconnect or tracker shutdown (`read <= 0` or `"SHUTDOWN"` message), the client automatically retries other trackers in **round-robin fashion**.
- Variable `current_tracker` indexes the currently active tracker.

### 4.2 Request–Reply Cycle
- User input is sent to the connected tracker.
- Tracker replies are printed on the client console.
- Commands include `create_user`, `login`, `logout`, `create_group`, `join_group`, etc.

### 4.3 Signal Handling
- A `SIGINT` handler ensures graceful exit:
  - Sends `"logout"` to tracker.
  - Closes socket before terminating.

---

## 5. User Management
Implemented in `user_management.cpp`:
- `unordered_map<string,string> user_auth_details`: Maps usernames → password.
- `unordered_map<string,Address> logged_in_users`: Tracks active sessions.

Functions:
- `createUser`: Creates user if not existing.
- `authUser`: Authenticates and inserts into logged_in_users.
- `logout`: Removes a user from logged-in map.

Locks:
- `users_mutex` for credentials.
- `login_mutex` for active sessions.

---

## 6. Group Management
Implemented in `group_management.cpp`:

### Data Structures
- `vector<Groups> group_list`
- Each `Groups` struct contains:
  - `string group_id`
  - `string owner` (creator username)
  - `queue<string> req_list` (join requests)
  - `unordered_set<string> in_group_mem` (current members)

### Functions
- `createGroup`: Initializes group with owner as first member.
- `joinGroup`: Pushes join request.
- `leaveGroup`: Handles ownership transfer or deletion.
- `listRequests`: Owner can view pending requests.
- `acceptRequest`: Moves user from request queue to members.

Locking:
- `group_mutex` ensures atomic updates to group_list.

---

## 7. Synchronization Strategy
- **SYNC Protocol**: All metadata-modifying commands send a SYNC message to peer tracker.  
  Example:
  ```
  SYNC create_group G1 a
  SYNC join_group G1 b
  ```
- **Live Updates Only**: No replay of old state after restart. Trackers only remain consistent while both are online.
- **Outgoing vs Incoming Peer**:
  - Outgoing (`peer_fd_out`) ensures one tracker always tries to connect.
  - Incoming peer sockets are accepted via normal `accept` loop.

---

## 8. Threads & Concurrency
- **Client Threads**: Each client gets one pthread to isolate blocking reads/writes.
- **Peer Monitor Thread**: Runs continuously to ensure reconnection with peer.
- **Peer Handler Threads**: Dedicated readers for peer sockets.
- **Console Thread**: Listens for quit command from administrator.

Mutex Usage:
- `users_mutex`: Protects authentication table.
- `login_mutex`: Protects logged-in sessions.
- `group_mutex`: Protects group metadata.
- `clients_mutex`: Protects active client list.

---

## 9. Conclusion & Design Justification
This implementation ensures a lightweight, fault-tolerant P2P tracker system by combining:
- Thread isolation (each client and peer handled independently).
- Mutex protection for concurrent metadata access.
- Live synchronization using SYNC messages to keep trackers consistent without heavy state replay.
- Failover logic on clients, allowing them to reconnect seamlessly when a tracker goes offline.

The design emphasizes simplicity and clarity: flat data structures (`unordered_map`, `vector`) and socket-based SYNC updates are used instead of complex persistent stores, ensuring maintainability and ease of extension.
