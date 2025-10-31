#include <iostream>
#include <cstring> // For strlen(), strncmp()
#include <unistd.h> // For close(), write()
#include <netdb.h> // For all socket operations

using namespace std;

int main(int argc, char* argv[]) {
    // Check command line input
    if (argc != 4) {
        cerr << "Invalid Input: Must contain host, port, and filename\n";
        return 0;
    }

    char* hostname = argv[1];
    int port = atoi(argv[2]);
    char* filename = argv[3];

    // Get server address
    hostent* server_address = gethostbyname(hostname);
    if (!server_address) {
        cerr << "Error: No such host\n";
        return 0;
    }

    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    // Create socket
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd < 0) {
        cerr << "Error: Unable to create socket\n";
        return 0;
    }

    // Connect to server
    if (connect(sd, (struct sockaddr *)&server, sizeof(server)) < 0) {
        cerr << "Error: Unable to connect\n";
        return 0;
    }

    // Send file name
    send(sd, filename, strlen(filename), 0);

    // Verify that server opened the file
    char response[8];
    int count = recv(sd, response, sizeof(response) - 1, 0);
    if (count <= 0) {
        cerr << "Error: Failed to receive response from server\n";
        close(sd);
        return 0;
    }

    if (strncmp(response, "FAILED", 6) == 0) {
        cerr << "Error: Server could not open the requested file\n";
        close(sd);
        return 0;
    } else if (strncmp(response, "OPEN", 4) == 0) {
        // Send confimation to server
        send(sd, "SEND", 4, 0);

        // Receive file content and write to output
        char buffer[64];
        int n;
        while ((n = recv(sd, buffer, sizeof(buffer), 0)) > 0) {
            write(1, buffer, n);
        }

        if (n < 0) {
            cerr << "Error: Failed to receive file data\n";
        }
    } else {
        cerr << "Error: Invalid response from server\n";
    }

    // Close socket
    close(sd);
    return 0;
}