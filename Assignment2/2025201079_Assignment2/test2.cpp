#include <iostream>
#include <unistd.h> 

int main() {
    pid_t pid = getpid();
    std::cout << "Process PID: " << pid << std::endl;
    std::cout << "Sleeping for 30 seconds..." << std::endl;
    sleep(30);
    std::cout << "Woke up and exiting now." << std::endl;
    return 0;
}