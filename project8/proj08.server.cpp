#include <iostream>
#include <fstream> // For ifstream()
#include <unistd.h> // For gethostname(), close()
#include <cstring> // For strncmp()
#include <netdb.h> // For all socket operations

using namespace std;

int main() {
    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(0);
    server.sin_addr.s_addr = INADDR_ANY;

    // Test socket creation
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd == -1) {
        cerr << "Socket creation failed\n";
        return 0;
    }

    // Test socket bind
    if (bind(sd, (struct sockaddr *)&server, sizeof(server)) == -1) {
        cerr << "Bind failed\n";
        return 0;
    }
    
    // Display the host name and port number
    socklen_t len = sizeof(server);
    getsockname(sd, (struct sockaddr *)&server, &len);
    char hostname[256];
    gethostname(hostname, sizeof(hostname));
    cout << hostname << " " << ntohs(server.sin_port) << "\n";

    // Backlog of 5 requests
    listen(sd, 5);

    // Test socket creation
    int sd2 = accept(sd, nullptr, nullptr);
    if (sd2 == -1) {
        cerr << "Accept failed\n";
        return 0;
    }

    // Receive filename and open file
    char filename[4096];
    recv(sd2, filename, sizeof(filename), 0);
    ifstream file(filename);
    if (!file.is_open()) {
        send(sd2, "FAILED", 6, 0);
        close(sd2);
        close(sd);
        return 0;
    }
    send(sd2, "OPEN", 4, 0);

    // Check confirmation from client
    char confirm[5];
    recv(sd2, confirm, sizeof(confirm), 0);
    if (strncmp(confirm, "SEND", 4) != 0) {
        cerr << "Expected SEND, got something else\n";
        close(sd2);
        close(sd);
        return 0;
    }

    // Send file with 64 byte buffer
    char buffer[64];
    while (file.read(buffer, 64) || file.gcount() > 0) {
        send(sd2, buffer, file.gcount(), 0);
    }

    // Close file and sockets
    file.close();
    close(sd2);
    close(sd);
    return 0;
} 