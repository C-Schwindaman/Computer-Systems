#include <iostream>
#include <sstream> // for getline()
#include <cstring> // for strcmp()
#include <fstream> // for ifstream
#include <iomanip> // for setw(), setfill()

using namespace std;

// Structure to hold cache lines
struct CacheLine {
    bool valid = false;
    bool modified = false;
    int tag = 0;
    int data[8] = {0};    // 8-byte data block
};

// Variable declarations
int registers[16] = {0};    // Sixteen general purpose registers
int ram[65536] = {0};    // 65,536 bytes of RAM
CacheLine cache[8];    // Cache which contains eight lines
bool debugTag = false;

// Function declarations
void loadRAM(const string& filename);
void displayRegisters();
void displayCache();
void displayRAM();
void writeBack(int index);
void loadBlock(int addr, int index, int tag);
void processInstruction(string operation, char regChar, string addrStr);

int main(int argc, char* argv[]) {
    // Initialize variables
    string inputFile, ramFile;
    bool inputTag = false;
    bool ramTag = false;

    // Check for flags
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-input") == 0) {
            if (i + 1 < argc) {
                inputFile = argv[++i];
            }
            inputTag = true;
        } else if (strcmp(argv[i], "-ram") == 0) {
            if (i + 1 < argc) {
                ramFile = argv[++i];
            }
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

    cout << ramTag << "\n";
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
            ifstream in(inputFile);
            string op, regStr, addrStr;
            while (in >> op >> regStr >> addrStr) {
                processInstruction(op, regStr[0], addrStr);
            }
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
        cout << "[" << hex << i << "]: ";
        cout << (cache[i].valid ? '1' : '0') << ' ';
        cout << (cache[i].modified ? '1' : '0') << ' ';
        cout << setw(3) << setfill('0') << cache[i].tag;
        for (auto byte : cache[i].data) {
            cout << " " << setw(2) << setfill('0') << hex << (int)byte;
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

void writeBack(int index) {
    // Perform write back
    if (cache[index].valid && cache[index].modified) {
        int blockAddr = (cache[index].tag << 6) | (index << 3);
        for (int i = 0; i < 8; ++i) {
            ram[blockAddr + i] = cache[index].data[i];
        }
    }
}

void loadBlock(int addr, int index, int tag) {
    // Perform miss processing
    int blockAddr = addr & 0xFFF8;
    for (int i = 0; i < 8; ++i) {
        cache[index].data[i] = ram[blockAddr + i];
    }
    cache[index].tag = tag;
    cache[index].valid = true;
    cache[index].modified = false;
}

void processInstruction(string operation, char regChar, string addrStr) {
    // Initialize local variables
    int regNum = stoi(string(1, regChar), nullptr, 16);
    int address = stoi(addrStr, nullptr, 16);
    int tag = (address >> 6) & 0x3FF;
    int index = (address >> 3) & 0x7;
    int offset = address & 0x7;
    char result;
    int data;

    // Check if hit or miss
    if (cache[index].valid && cache[index].tag == tag) {
        result = 'H';
    } else {
        result = 'M';
        writeBack(index);
        loadBlock(address, index, tag);
    }

    // Check if load or store instruction
    if (operation == "LDR") {
        data = (cache[index].data[offset] << 8) | cache[index].data[offset + 1];
        registers[regNum] = data;
    } else {
        data = registers[regNum];
        cache[index].data[offset] = data >> 8;
        cache[index].data[offset + 1] = data & 0xFF;
        cache[index].modified = true;
    }

    // Display output
    cout << operation << ' ' << regChar << ' ' << addrStr << ' ';
    cout << setw(3) << setfill('0') << hex << tag << ' ';
    cout << hex << index << ' ' << offset << ' ' << result << ' ';
    cout << setw(4) << setfill('0') << data << '\n';

    // Display cache if in debug mode
    if (debugTag) {
        displayCache();
    }
}