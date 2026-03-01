#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

void checkMatrix(const std::string& filename, size_t expectedRows, size_t expectedCols) {
    std::ifstream infile(filename);
    if (!infile) {
        std::cerr << "Error: Cannot open file " << filename << std::endl;
        return;
    }

    std::string line;
    size_t rowCount = 0;
    bool valid = true;

    while (std::getline(infile, line)) {
        std::istringstream iss(line);
        std::vector<double> row;
        double value;

        // Read all values in the row
        while (iss >> value) {
            row.push_back(value);
        }

        // Check the number of columns in the row
        if (row.size() != expectedCols) {
            std::cerr << "Error: Row " << rowCount + 1 << " has " << row.size()
                      << " columns (expected " << expectedCols << ")." << std::endl;
            valid = false;
        }

        rowCount++;
    }

    // Check the number of rows
    if (rowCount != expectedRows) {
        std::cerr << "Error: Matrix has " << rowCount << " rows (expected " << expectedRows << ")." << std::endl;
        valid = false;
    }

    if (valid) {
        std::cout << "Matrix validation successful: " << rowCount << " rows and " << expectedCols << " columns." << std::endl;
    } else {
        std::cerr << "Matrix validation failed." << std::endl;
    }
}

int main() {
    // Path to the matrix file
    std::string filename = "/Users/klausspohr/geant4/share/Geant4/examples/Proton12/E-vs-T-hist.dat";

    // Expected dimensions of the matrix
    size_t expectedRows = 200;
    size_t expectedCols = 180;

    // Check the matrix
    checkMatrix(filename, expectedRows, expectedCols);

    return 0;
}
