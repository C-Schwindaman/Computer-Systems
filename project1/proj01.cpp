// A program that calculates address and memory size given a hexadecimal address

#include <iostream>
#include <string>
#include <cmath>

int main(int argc, char *argv[])
{
    // Validating that input is not empty
    if (argc == 1) {
        std::cerr << "Error: No hexadecimal address provided.\n";
        return 1;
    }

    // Validating that input is not greater than one address
    if (argc > 2) {
        std::cerr << "Error: Only one hexadecimal address expected.\n";
        return 1;
    }

    std::string userInput;
    userInput = argv[1];

    // Validating that input is not empty
    if (userInput == "") {
        std::cerr << "Error: No hexadecimal address provided.\n";
        return 1;
    }

    // Validating each character is hexadecimal
    for (char c : userInput) {
        if (!std::isxdigit(c)) {
            std::cerr << "Error: Invalid hexadecimal address provided.\n";
            return 1;
        }
    }

    // Formula for address and memory size
    double addressSize = userInput.length() * 4;
    double memorySize = pow(2, addressSize);

    std::cout << std::fixed;
    std::cout.precision(0);
    std::cout << "Address Size: " << addressSize << " bits\n";
    std::cout << "Memory Size: " << memorySize << " bytes\n";
    return 1;
}
