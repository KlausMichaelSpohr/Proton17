#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <string>
#include <cstdint>
#include <iomanip>
#include <algorithm>
#include <cstdlib>

// Metadata header for binary file
struct BinHeader {
    uint32_t nRows;
    uint32_t nCols;
    uint32_t dataType; // 2 = double (updated to reflect the new data type)
    uint32_t reserved; // for future use
};

void printUsage(const char* progName) {
    std::cout << "Usage: " << progName << " [input_ascii_file] [output_bin_file]\n"
              << "Default input: /Users/klausspohr/geant4/share/Geant4/examples/Proton12/E-vs-T-hist.dat\n"
              << "Default output: /Users/klausspohr/geant4/share/Geant4/examples/Proton12/E-vs-T-hist.bin\n";
}

// Helper: Trim whitespace from both ends of a string
inline std::string trim(const std::string& s) {
    auto start = s.find_first_not_of(" \t\r\n");
    auto end = s.find_last_not_of(" \t\r\n");
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

int main(int argc, char* argv[]) {
    // Default file paths
    std::string inputFile = "/Users/klausspohr/geant4/share/Geant4/examples/Proton12/E-vs-T-hist.dat";
    std::string outputFile = "/Users/klausspohr/geant4/share/Geant4/examples/Proton12/E-vs-T-hist.bin";
    const size_t nRows = 200;
    const size_t nCols = 180;

    // Parse command-line arguments
    if (argc > 1) inputFile = argv[1];
    if (argc > 2) outputFile = argv[2];
    if (argc > 3) {
        printUsage(argv[0]);
        return 1;
    }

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

    std::vector<double> matrix(nRows * nCols, 0.0); // Initialize matrix with zeros (now using double)

    size_t rowIndex = 0;
    std::string line;
    while (std::getline(inFile, line)) {
        if (line.empty() || line[0] == '#') continue; // Skip empty/comment lines

        std::istringstream iss(line);
        std::string field;
        size_t colIndex = 0;

        // --- Parse all columns (including the first one) ---
        while (std::getline(iss, field, '\t')) {
            field = trim(field);
            double value = 0.0;
            if (!field.empty()) {
                try {
                    value = std::stod(field); // Convert string to double
                } catch (const std::exception& e) {
                    std::cerr << "Error: Invalid value '" << field << "' in row " << rowIndex + 1
                              << ", column " << colIndex + 1 << std::endl;
                    return 1;
                }
            }

            // Store the value in the matrix
            if (colIndex < nCols) {
                matrix[rowIndex * nCols + colIndex] = value;
                colIndex++;
            } else {
                std::cerr << "Warning: Too many columns in row " << rowIndex + 1 << std::endl;
                break;
            }
        }

        if (colIndex != nCols) {
            std::cerr << "Error: Row " << rowIndex + 1 << " has " << colIndex
                      << " columns, expected " << nCols << std::endl;
            return 1;
        }

        // --- Display row number and first entry ---
        std::cout << "Row " << rowIndex + 1 << ": first entry = " << matrix[rowIndex * nCols] << "." << std::endl;

        rowIndex++;
        if (rowIndex >= nRows) break;
    }

    if (rowIndex != nRows) {
        std::cerr << "Error: File has " << rowIndex << " rows, expected " << nRows << std::endl;
        return 1;
    }

    // Write the entire matrix to the binary file
    outFile.write(reinterpret_cast<const char*>(matrix.data()), matrix.size() * sizeof(double));

    inFile.close();
    outFile.close();

    std::cout << "Conversion to binary completed: " << outputFile << std::endl;
    return 0;
}

