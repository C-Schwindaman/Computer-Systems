#include <iostream>
#include <fcntl.h>  // For O_RDONLY, O_WRONLY, O_CREAT, O_APPEND, O_TRUNC
#include <unistd.h>  // For open(), close()
#include <vector>
#include <sys/stat.h>  // For stat()

int main(int argc, char* argv[]) {
    // Check for valid input
    if (argc < 3) {
        std::cerr << "Error: Exactly two file names must be provided\n";
        return 0;
    }

    // Set default flags
    int bufferSize = 64;
    bool appendMode = false;
    bool truncateMode = false;

    // Check for flags
    std::vector<std::string> files;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg[0] == '-') {
            if (arg == "-b") {
                if (i + 1 >= argc) {
                    std::cerr << "Error: -b option requires a numeric buffer size argument\n";
                    return 0;
                }
                std::string arg2 = argv[++i];
                for (char ch : arg2) {
                    if (!isdigit(ch)){
                        std::cerr << "Error: -b option requires a numeric buffer size argument\n";
                        return 0;
                    }
                }
                bufferSize = std::stoi(arg2);
                if (bufferSize <= 0) {
                    std::cerr << "Error: Buffer size must be greater than 0\n";
                    return 0;
                }
            } else if (arg == "-a") {
                appendMode = true;
            } else if (arg == "-t") {
                truncateMode = true;
            } else {
                std::cerr << "Error: Unknown option -" << arg << "\n";
                return 0;
            }
        } else {
            files.push_back(arg);
        }
    }

    // Check if two files were given
    if (files.size() != 2) {
        std::cerr << "Error: Exactly two file names must be provided\n";
        return 0;
    }

    std::string sourceFile = files[0];
    std::string destFile = files[1];

    // Open source file in read only
    int sourceFD = open(sourceFile.c_str(), O_RDONLY);
    if (sourceFD < 0) {
        std::cerr << "Error: Failed to open source file\n";
        return 0;
    }

    // Check if the destination file exists
    struct stat destStat;
    bool destExists = (stat(destFile.c_str(), &destStat) == 0);

    if (destExists && !appendMode && !truncateMode) {
        close(sourceFD);
        std::cerr << "Error: Destination file exists, but no -a or -t option was provided\n";
        return 0;
    }

    // Open destination file in write only, adding any extra flags
    int destFlags = O_WRONLY | O_CREAT;
    if (appendMode) {
        destFlags |= O_APPEND;
    } else if (truncateMode) {
        destFlags |= O_TRUNC;
    }

    if (appendMode && truncateMode) {
        std::cout << "Error: -a and -t can't be used in the same input. Proceeding with just -a.\n";
    }

    int destFD = open(destFile.c_str(), destFlags, S_IRUSR | S_IWUSR);
    if (destFD < 0) {
        close(sourceFD);
        std::cerr << "Error: Failed to open destination file\n";
        return 0;
    }

    // Read source file and write to destination file
    char *buffer = new char[bufferSize];
    ssize_t bytesRead;
    ssize_t bytesWritten;

    while ((bytesRead = read(sourceFD, buffer, bufferSize)) > 0) {
        bytesWritten = write(destFD, buffer, bytesRead);
        if (bytesWritten < 0) {
            delete[] buffer;
            close(sourceFD);
            close(destFD);
            std::cerr << "Error: Failed to write to destination file\n";
            return 0;
        }
    }

    if (bytesRead < 0) {
        delete[] buffer;
        close(sourceFD);
        close(destFD);
        std::cerr << "Error: Failed to read from source file\n";
        return 0;
    }

    // Close filed
    delete[] buffer;
    close(sourceFD);
    close(destFD);

    std::cout << "File copy successful\n";
    return 0;
}
