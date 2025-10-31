#include <iostream>
#include <pthread.h>
#include <semaphore.h>
#include <map>
#include <vector>
#include <fstream> // for ifstream, ofstream
#include <sstream> // for getline()
#include <iomanip> // for left, right, setw(), setprecision()

using namespace std;

// Structure to hold inventory items
struct InventoryItem {
    unsigned int productID;
    double price;
    unsigned int quantity;
    string description;
};

// Structure to hold orders
struct Order {
    unsigned int customerID;
    unsigned int productID;
    unsigned int quantity;
};

// Variable declarations
pthread_mutex_t mutex;
sem_t semEmpty, semFull;
map<unsigned int, InventoryItem> inventory;
vector<Order> buffer;
int bufferSize;
int in = 0;
int out = 0;

// Function declarations
void* producer(void* arg);
void* consumer(void* arg);
void writeInventory(const string& filename);

int main(int argc, char* argv[]) {
    // Set default producer and buffer size
    int numProducers = 1;
    bufferSize = 10;

    // Check for flags
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "-p") {
            if (i + 1 == argc) {
                cerr << "Error: Producer must be a value between 1 and 9\n";
                return 0;
            }
            string num = argv[++i];
            if (!isdigit(num[0])) {
                cerr << "Error: Producer must be a value between 1 and 9\n";
                return 0;
            }
            if (stoi(num) >= 1 && stoi(num) <= 9) {
                numProducers = stoi(num);
            } else {
                cerr << "Error: Producer must be a value between 1 and 9\n";
                return 0;
            }
        } else if (arg == "-b") {
            if (i + 1 == argc) {
                cerr << "Error: Buffer size must be a value between 1 and 30\n";
                return 0;
            }
            string num = argv[++i];
            if (!isdigit(num[0])) {
                cerr << "Error: Buffer size must be a value between 1 and 30\n";
                return 0;
            }
            if (stoi(num) >= 1 && stoi(num) <= 30) {
                bufferSize = stoi(num);
            } else {
                cerr << "Error: Buffer size must be a value between 1 and 30\n";
                return 0;
            }
        }
    }

    // Initialize shared resources
    buffer.resize(bufferSize);
    pthread_mutex_init(&mutex, nullptr);
    sem_init(&semEmpty, 0, bufferSize);
    sem_init(&semFull, 0, 0);

    // Check if inventory.old exists
    ifstream file("inventory.old");
    if (!file) {
        cerr << "Error: 'inventory.old' file does not exists\n";
        return 0;
    }

    // Read inventory.old file
    string line;
    while (getline(file, line)) {
        istringstream iss(line);
        InventoryItem item;
        iss >> item.productID >> item.price >> item.quantity;
        getline(iss, item.description);
        inventory[item.productID] = item;
    }

    // Create producer threads
    pthread_t producers[numProducers];
    int producerIDs[numProducers];
    for (int i = 0; i < numProducers; i++) {
        producerIDs[i] = i + 1;
        pthread_create(&producers[i], nullptr, producer, &producerIDs[i]);
    }

    // Create consumer thread
    pthread_t consumerThread;
    pthread_create(&consumerThread, nullptr, consumer, nullptr);

    for (int i = 0; i < numProducers; i++) {
        pthread_join(producers[i], nullptr);
    }

    // Tells consumer to stop
    pthread_mutex_lock(&mutex);
    buffer[in] = {0, 0, 0};
    in = (in + 1) % bufferSize;
    pthread_mutex_unlock(&mutex);
    sem_post(&semFull);

    pthread_join(consumerThread, nullptr);

    writeInventory("inventory.new");
    pthread_mutex_destroy(&mutex);
    sem_destroy(&semEmpty);
    sem_destroy(&semFull);
    return 0;
}

void* producer(void* arg) {
    // Get contents of orders file and convert to Order object
    int id = *(int*)arg;
    string filename = "orders" + to_string(id);
    ifstream file(filename);
    if (!file) {
        cerr << "Error: " + filename + " file does not exists. Proceeding without it...\n";
        pthread_exit(nullptr);
    }

    Order order;
    while (file >> order.customerID >> order.productID >> order.quantity) {
        sem_wait(&semEmpty);
        pthread_mutex_lock(&mutex);
        buffer[in] = order;
        in = (in + 1) % bufferSize;
        pthread_mutex_unlock(&mutex);
        sem_post(&semFull);
    }
    file.close();
    pthread_exit(nullptr);
}

void* consumer(void* arg) {
    // Create contents of log file from InventoryItems and Orders
    ofstream logFile("log");
    while (true) {
        sem_wait(&semFull);
        pthread_mutex_lock(&mutex);
        Order order = buffer[out];
        out = (out + 1) % bufferSize;
        pthread_mutex_unlock(&mutex);
        sem_post(&semEmpty);

        if (order.customerID == 0) break;

        // Determine if the order got filled
        string status;
        double totalPrice = 0.0;
        string description = inventory[order.productID].description;
        if (inventory.count(order.productID)) {
            totalPrice = order.quantity * inventory[order.productID].price;
        }

        if (inventory.count(order.productID) && inventory[order.productID].quantity >= order.quantity) {
            inventory[order.productID].quantity -= order.quantity;
            status = "FILLED";
        } else {
            status = "REJECTED";
        }

        if (description == "") {
            description = "<doesn't exist>";
        }

        logFile << setw(7) << right << setfill('0') << order.customerID << " ";
        logFile << setw(6) << left << setfill(' ') << order.productID << " ";
        logFile << setw(30) << description << " ";
        logFile << setw(5) << order.quantity << " ";
        logFile << "$" << setw(7) << fixed << setprecision(2) << totalPrice << " ";
        logFile << status << "\n";
    }
    logFile.close();
    pthread_exit(nullptr);
}

void writeInventory(const string& filename) {
    // Function to write inventory.new file
    ofstream file(filename);
    for (const auto& pair : inventory) {
        if (pair.second.productID != 0) {
            file << setw(6) << left << pair.second.productID << " ";
            file << setw(5) << fixed << setprecision(2) << pair.second.price << " ";
            file << setw(5) << pair.second.quantity << " ";
            file << setw(30) << pair.second.description << "\n";
        }
    }
}