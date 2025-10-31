#include <iostream>
#include <pthread.h>
#include <map>
#include <queue>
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
map<unsigned int, InventoryItem> inventory;
queue<Order> orders;

// Function declaration
void* producer(void* arg);
void* consumer(void* arg);
void writeInventory(const string& filename);

int main(int argc, char* argv[]) {
    // Validate input
    if (argc != 1) {
        cerr << "Error: Valid input only has executable './proj04'\n";
        return 0;
    }

    pthread_mutex_init(&mutex, nullptr);

    // Check if inventory.old exists
    const string filename = "inventory.old";
    ifstream file(filename);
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

    pthread_t producerThread;
    if (pthread_create(&producerThread, nullptr, producer, nullptr) != 0) {
        cerr << "Error: Unable to create producer thread\n";
        return 0;
    }
    pthread_join(producerThread, nullptr);

    pthread_t consumerThread;
    if (pthread_create(&consumerThread, nullptr, consumer, nullptr) != 0) {
        cerr << "Error: Unable to create consumer thread\n";
        return 0;
    }
    pthread_join(consumerThread, nullptr);

    writeInventory("inventory.new");
    pthread_mutex_destroy(&mutex);
    return 0;
}

void* producer(void* arg) {
    // Get contents of orders file and convert to Order object
    ifstream file("orders");
    if (!file) {
        cerr << "Error: 'orders' file does not exists. Proceeding without it...\n";
        pthread_exit(nullptr);
    }

    string line;
    while (getline(file, line)) {
        istringstream iss(line);
        Order order;
        iss >> order.customerID >> order.productID >> order.quantity;
        pthread_mutex_lock(&mutex);
        orders.push(order);
        pthread_mutex_unlock(&mutex);
    }
    pthread_exit(nullptr);
}

void* consumer(void* arg) {
    // Create contents of log file from InventoryItems and Orders
    ofstream logFile("log");
    while (!orders.empty()) {
        pthread_mutex_lock(&mutex);
        Order order = orders.front();
        orders.pop();
        pthread_mutex_unlock(&mutex);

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