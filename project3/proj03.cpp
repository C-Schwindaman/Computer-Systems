#include <iostream>
#include <fstream>
#include <queue>
#include <sstream>

using namespace std;

// Struct to hold process information
struct Process {
    int pid;
    int priority;
    queue<string> instructions;
    int blocked_cycles;
};

// Compare the priorities of two processes
struct ComparePriority {
    bool operator()(const Process* a, const Process* b) {
        return a->priority < b->priority;
    }
};

// Variable declarations
int clockCycle = 0;
int cyclesSinceLastInterrupt = 0;
Process* runningProcess = nullptr;
priority_queue<Process*, vector<Process*>, ComparePriority> readyQueue;
queue<Process*> blockedQueue;
ofstream logFile("LOG.txt");

// Function declarations
void simulate(int numProcesses);
void loadProcesses(int numProcesses);
void scheduleNextProcess();
void logEvent(const string& event);
void handleBlockedProcesses();
void executeInstruction();

int main(int argc, char* argv[]) {
    // Validate input
    if (argc != 2) {
        cerr << "Invalid Input Error: ./proj03 N, where N is a number between 1 and 9\n";
        return 0;
    }
    string input = argv[1];
    for (char ch : input) {
        if (!isdigit(ch)) {
            cerr << "Invalid Input Error: ./proj03 N, where N is a number between 1 and 9\n";
            return 0;
        }
        if ((stoi(argv[1]) > 9) || (stoi(argv[1]) < 1)) {
            cerr << "Invalid Input Error: ./proj03 N, where N is a number between 1 and 9\n";
            return 0;
        }
    }

    int numProcesses = stoi(argv[1]);
    simulate(numProcesses);
    logFile.close();
    return 0;
}

void simulate(int numProcesses) {
    // Simulate with the number of processes
    loadProcesses(numProcesses);
    scheduleNextProcess();
    while (runningProcess || !readyQueue.empty() || !blockedQueue.empty()) {
        handleBlockedProcesses();
        executeInstruction();

        // Simulates a timer interrupt with an interval of 5 clock cycles
        if (++cyclesSinceLastInterrupt >= 5) {
            if (runningProcess) {
                logEvent("Hardware Interrupt: Timer interval");
                logEvent("Process " + to_string(runningProcess->pid) + ": Running -> Ready");
                readyQueue.push(runningProcess);
                runningProcess = nullptr;
            }
        }

        if (!runningProcess) {
            scheduleNextProcess();
        }
        ++clockCycle;
    }
}

void loadProcesses(int numProcesses) {
    // Load process files and turn into process objects
    for (int i = 1; i <= numProcesses; ++i) {
        string filename = "process" + to_string(i);
        ifstream file(filename);
        if (!file) {
            cerr << "Error: Could not open " << filename << ". Continuing without it...\n";
            continue;
        }
        Process* process = new Process;
        process->pid = i;
        file >> process->priority;
        string line;
        getline(file, line);
        while (getline(file, line)) {
            process->instructions.push(line);
        }
        process->blocked_cycles = 0;
        readyQueue.push(process);
    }
}

void scheduleNextProcess() {
    // Get next process from queue and move to running state
    if (!readyQueue.empty()) {
        runningProcess = readyQueue.top();
        readyQueue.pop();
        logEvent("Process " + to_string(runningProcess->pid) + ": Ready -> Running");
        cyclesSinceLastInterrupt = 0;
    }
}


void logEvent(const string& event) {
    // Log event into file
    logFile << "[Time " << clockCycle << "] " << event << "\n";
}

void handleBlockedProcesses() {
    // Move process out of blocked queue if it is ready
    int size = blockedQueue.size();
    for (int i = 0; i < size; ++i) {
        Process* process = blockedQueue.front();
        blockedQueue.pop();
        if (--process->blocked_cycles <= 0) {
            logEvent("Process " + to_string(process->pid) + ": Blocked -> Ready");
            readyQueue.push(process);
        } else {
            blockedQueue.push(process);
        }
    }
}

void executeInstruction() {
    // Execute process and move to next state
    if (!runningProcess) {
        return;
    }
    if (runningProcess->instructions.empty()) {
        logEvent("Process " + to_string(runningProcess->pid) + ": Running -> Halted");
        delete runningProcess;
        runningProcess = nullptr;
        return;
    }
    string instruction = runningProcess->instructions.front();
    runningProcess->instructions.pop();

    // Execute system call
    if (instruction.find("SYS_CALL") == 0) {
        stringstream ss(instruction);
        string cmd, type;
        int blockTime;
        ss >> cmd >> type >> blockTime;
        if (type == "TERMINATE" || type == "ERROR") {
            if (type == "ERROR") {
                logEvent("Software Interrupt: " + instruction.substr(instruction.find("ERROR")));
            } else {
                logEvent("Software Interrupt: " + type);
            }
            logEvent("Process " + to_string(runningProcess->pid) + ": Running -> Halted");
            delete runningProcess;
            runningProcess = nullptr;
        } else {
            logEvent("Software Interrupt: " + type + " " + to_string(blockTime));
            logEvent("Process " + to_string(runningProcess->pid) + ": Running -> Blocked");
            runningProcess->blocked_cycles = blockTime;
            blockedQueue.push(runningProcess);
            runningProcess = nullptr;
        }
    }
}