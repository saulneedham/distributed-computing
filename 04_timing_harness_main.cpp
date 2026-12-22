// Timing harness from the assessment template (MatrixOperationsTemplate/Main.cpp)
// Makes a random matrix, runs matrixOperationsInit 10 times, and prints each time and the average in ms.
// RandomMatrixGenerator.cpp and FileRead.cpp are included at the bottom. Link with 03_assessment_final_submission.cpp.

#include <iostream>
#include <vector>
#include <cstdlib>
#include <chrono>
#include <string>
#include <limits>
#include <ios>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <climits>

// Declarations
std::vector<std::vector<double>> randomMatrixGenerator(int dimension);
std::vector<std::vector<double>> fileRead(const std::string FileName);
void matrixOperationsInit(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix);


int main()
{
    // Declare matrix size parameter
    int dim = 0;
    std::string readFromFileInput;
    std::string input;

    std::vector<std::vector<double>> srcMatrix;

    // Asks the user the size of a random matrix
    // At the end of this block the srcMatrix variable will contain the matrix to be used in the operations
    // And the dim variable will contain the size of the matrix
    {
        std::string input;

        // Ask user for matrix size
        do {
            dim = 0;
            input = ""; // Reset input string for each iteration

            std::cout << "Enter matrix size greater than 0: ";
            std::cin >> input;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Ignore any leftover characters in the input buffer

            // Check if the input is a valid integer
            try
            {
                dim = std::stoi(input);
            }
            catch (std::invalid_argument&)
            {
                std::cout << "Invalid input. Please enter a positive integer." << std::endl;
                continue; // Skip to the next iteration of the loop
            }
            catch (std::out_of_range&)
            {
                std::cout << "Input is out of range. Please enter a positive integer smaller than " << INT_MAX << "." << std::endl;
                continue; // Skip to the next iteration of the loop
            }

            // Check if the input is a positive integer
            if (dim <= 0)
            {
                std::cout << "Invalid input. Please enter a positive integer." << std::endl;
            }

        } while (dim <= 0); // Ensure the input is a positive integer

        // Generate a random matrix of the specified size
        srcMatrix = randomMatrixGenerator(dim); //generate random matrix
    }

    // Print out matrix size for user knowledge
    std::cout << "Matrix size: " << dim << std::endl;

    // Declare final matrix to store data after computations
    std::vector<std::vector<double>> finalMatrix;

    // Declare a vector to store time intervals from measurements
    std::vector<double> timeIntervals;

    // Repeat the operations 10 times to get an averaged execution time
    for (int i = 0; i < 10; i++)
    {
        // Clear and reinitialise the final matrix to ensure it is empty before each iteration
        finalMatrix.clear();
        finalMatrix.resize(dim); // Resize the final matrix to the same size as the source matrix
        for (int j = 0; j < dim; j++)
        {
            finalMatrix[j].resize(dim); // Resize each row of the final matrix to the same size as the source matrix
        }

        // Print the iteration count
        std::cout << "Iteration: " << i + 1 << std::endl;

        // Start the chronometer to measure execution time
        std::chrono::time_point<std::chrono::high_resolution_clock> start = std::chrono::high_resolution_clock::now();

        // Perform the operations
        matrixOperationsInit(&srcMatrix, &finalMatrix);

        // Stop the chronometer at the end of the operations to capture the execution time
        std::chrono::time_point<std::chrono::high_resolution_clock> stop = std::chrono::high_resolution_clock::now();

        // The execution time is computed as final time minus start time
        double interval = (std::chrono::duration<double, std::milli>(stop - start)).count();

        // The time interval is queued in a vector to allow for the computation of an average
        timeIntervals.push_back(interval);
    }

    // Compute the average of the time intervals measured earlier
    // Set a cumulative variable to 0 to sum all the intervals
    double sum = 0;

    // Loop through all the intervals in the vector and sum them in the cumulative variable above
    for (int i = 0; i < timeIntervals.size(); i++)
    {
        std::cout << timeIntervals[i] << " ms" << std::endl;
        sum += timeIntervals[i];
    }

    // Print the average value of all the intervales
    std::cout << "Average: " << sum / timeIntervals.size() << " ms" << std::endl;

    // Terminate execution without errors
    return 0;
}

// ---- From RandomMatrixGenerator.cpp ----
#include <ctime>



std::vector<std::vector<double>> randomMatrixGenerator(int dimension)
{
    std::vector<std::vector<double>> srcMatrix(dimension);

    // Initialise random number generator
    srand((unsigned int)time(NULL));

    // Generate random data
    for (int i = 0; i < dimension; i++) {
        srcMatrix[i].resize(dimension);
        for (int j = 0; j < dimension; j++) {
            srcMatrix[i][j] = rand() % 10;
        }
    }

    return srcMatrix;
}

// ---- From FileRead.cpp ----
#include <fstream>
#include <iostream>



// Reading matrix from file
std::vector<std::vector<double>> fileRead(const std::string FileName)
{
    // Declare matrix
    std::vector<std::vector<double>> matrix;

    // Open file for reading
    std::ifstream file(FileName);

    // Check if file opened successfully
    if (!file.is_open())
    {
        std::cout << "Error opening file: " << FileName << std::endl;
        return matrix; // Return empty matrix if file cannot be opened
    }

    // Read matrix size from size
    int dim;
    file >> dim;

    // Initialise matrix as requested by the input parameter
    matrix.resize(dim);

    // Read matrix - if the parameter requires a smaller matrix than the one provided in the file
    // The matrix read is only a subportion of the whole file
    // Loop through all the rows in the destination matrix
    for (int i = 0; i < dim; i++)
    {
        int j;

        // Resize the matrix row, so that it is ready to accept values form file
        matrix[i].resize(dim);

        // Loop through each element in the row, reading the value from file
        for (j = 0; j < dim; j++)
        {
            double temp;

            //read value from file checking if the file is not at the end
            if (file.eof())
            {
                matrix.resize(0);

                std::cout << "Error: End of file reached before reading the entire matrix." << std::endl;

                break; // Exit the loop if end of file is reached
            }

            if (file >> temp)
            {
                // Convert the integer value to double and assign it to the matrix
                matrix[i][j] = temp;
            }
            else
            {
                matrix.resize(0);

                std::cout << "Error reading value from file." << std::endl;

                break; // Exit the loop if an error occurs while reading
            }
        }
    }

    // File close
    file.close();

    // Return the matrix read from file
    return matrix;
}
