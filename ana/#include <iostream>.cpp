#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>

int main() {
    // Input ASCII file
    std::string inputFile = "/Users/klausspohr/geant4/share/Geant4/examples/Proton12/MatrixTest.dat";
    // Output binary file
    std::string outputFile = "/Users/klausspohr/geant4/share/Geant4/examples/Proton12/MatrixTest.bin";

    std::ifstream inFile(inputFile);
    if (!inFile) {
        std::cerr << "Error: Cannot open input file " << inputFile << std::endl;
        return 1;
    }

    std::ofstream outFile(outputFile, std::ios::binary);
    if (!outFile) {
        std::cerr << "Error: Cannot open output file " << outputFile << std::endl;
        return 1;
    }

    std::string line;
    while (std::getline(inFile, line)) {
        std::istringstream iss(line);
        std::vector<unsigned long> row;
        unsigned long value;

        // Read each value in the row
        while (iss >> value) {
            row.push_back(value);
        }

        // Write the row to the binary file
        outFile.write(reinterpret_cast<const char*>(row.data()), row.size() * sizeof(unsigned long));
    }

    inFile.close();
    outFile.close();

    std::cout << "Conversion to binary completed: " << outputFile << std::endl;
    return 0;
}
