#include <iostream>
#include <array>
#include <sstream> // for getline()
#include <cstring> // for strcmp()
#include <fstream> // for ifstream
#include <iomanip> // for setw(), setfill()

using namespace std;

// Structure to hold cache lines
struct CacheLine {
    bool valid = false;
    bool modified = false;
    unsigned short tag = 0;
    array<unsigned char, 8> data = {0};    // 8-byte data block
};

// Variable declarations
array<unsigned short, 16> registers = {0};    // Sixteen general purpose registers
array<unsigned char, 65536> ram = {0};    // 65,536 bytes of RAM
array<CacheLine, 8> cache;    // Cache which contains eight lines

// Function declarations
void loadRAM(const string& filename);
void displayRegisters();
void displayCache();
void displayRAM();
void processInput(const string& filename, bool debugTag);
void processInstruction(const string& operation, int reg, int address, bool debugTag);

int main(int argc, char* argv[]) {
    // Initialize variables
    string inputFile = "", ramFile = "";
    bool inputTag = false;
    bool ramTag = false;
    bool debugTag = false;

    // Check for flags
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-input") == 0 && i + 1 < argc) {
            inputFile = argv[++i];
            inputTag = true;
        } else if (strcmp(argv[i], "-ram") == 0 && i + 1 < argc) {
            ramFile = argv[++i];
            ramTag = true;
        } else if (strcmp(argv[i], "-debug") == 0) {
            debugTag = true;
        }
    }

    // No "-input" flag
    if (!inputTag) {
        cerr << "Error: Input file not specified\n";
        return 0;
    }

    // "-ram" flag
    if (ramTag) {
        if (!ramFile.empty()) {
            loadRAM(ramFile);
        } else {
            cerr << "Error: Could not open RAM file\n";
            return 0;
        }
    }

    // "-debug" flag
    if (debugTag) {
        displayRegisters();
        displayCache();
        displayRAM();
    }

    // "-input" flag
    if (inputTag) {
        if (!inputFile.empty()) {
            processInput(inputFile, debugTag);
        } else {
            cerr << "Error: Could not open input file\n";
            return 0;
        }
    }

    cout << "\n";
    displayRegisters();
    displayCache();
    displayRAM();

    return 0;
}

void loadRAM(const string& filename) {
    // Load the initial contents of RAM
    ifstream file(filename);
    string line;
    while (getline(file, line)) {
        istringstream ss(line);
        int address;
        ss >> hex >> address;
        for (int i = 0; i < 16; ++i) {
            int value;
            ss >> hex >> value;
            ram[address + i] = value;
        }
    }
}

void displayRegisters() {
    // Display the contents of all sixteen registers
    for (int i = 0; i < 16; ++i) {
        if (i % 4 == 0 && i != 0) {
            cout << "\n";
        }
        cout << "R" << hex << i << ": " << setw(4) << setfill('0') << registers[i] << "   ";
    }
    cout << "\n\n";
}

void displayCache() {
    // Display the data cache with the appropriate column headers
    cout << "     V M Tag  0  1  2  3  4  5  6  7\n";
    cout << "-------------------------------------\n";
    for (int i = 0; i < 8; ++i) {
        cout << "[" << i << "]: " << cache[i].valid << " " << cache[i].modified << " ";
        cout << setw(3) << setfill('0') << hex << cache[i].tag << " ";
        for (auto byte : cache[i].data) {
            cout << setw(2) << setfill('0') << hex << (int)byte << " ";
        }
        cout << "\n";
    }
    cout << "\n";
}

void displayRAM() {
    // Display the 128 bytes of RAM
    for (int i = 0; i < 128; i += 16) {
        cout << setw(4) << setfill('0') << hex << i << ": ";
        for (int j = 0; j < 16; ++j) {
            cout << setw(2) << setfill('0') << hex << (int)ram[i + j] << " ";
        }
        cout << "\n";
    }
    cout << "\n";
}

void processInput(const string& filename, bool debugTag) {
    // Process each line of the instructions
    ifstream file(filename);
    string line;
    while (getline(file, line)) {
        istringstream ss(line);
        string operation;
        int reg, address;
        ss >> operation >> hex >> reg >> hex >> address;
        processInstruction(operation, reg, address, debugTag);
    }
}

void processInstruction(const string& operation, int reg, int address, bool debugTag) {
    // Get the first 10 bits for tag
    int tag = (address >> 6) & 0x3FF;
    // Get the next 3 bits for cache line
    int cacheLine = (address >> 3) & 0x7;
    // Get the last 3 bits for byte offset
    int byteOffset = address & 0x7;

    cout << operation << " " << hex << reg << " " << setw(4) << setfill('0') << address << " ";
    cout << setw(3) << setfill('0') << tag << " " << cacheLine << " " << byteOffset << "\n";

    // "-debug" tag
    if (debugTag) {
        displayCache();
    }
}