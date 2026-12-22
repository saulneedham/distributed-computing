// Assessment - starting point (asses/assesment.cpp)
// Sequential version of the matrix operations: transpose, 3x3 neighbour sum, then a copy.
// Kept as it was written, including the hardcoded 4s in operation1 and operation2.
// Local headers swapped for their contents/declarations so this file compiles on its own.

#include <vector>
#include <stdexcept>
#include <thread>
#include <iostream>
#include <iomanip>
#include <string>
#include <fstream>
#include <algorithm>
#include <cmath>

// ---- From FileWrite.h (writes the matrices out to text files) ----
#include <string>
#include <vector>
#include <fstream>
#include <iomanip>
#include <algorithm>

template <class type> int getMaxDigitCount(const std::vector<std::vector<type>>* srcMatrix);

// Template class allows for many type of values in teh source matrix.
// Any type of value supported by std::ofstream is allowed, including int and double
// In general this is a method to avoid conding the same function multiple times where
// the only change is the type of a parameter
template <class type>
void fileWrite(const std::string filename, const std::vector<std::vector<type>>* srcMatrix)
{
    // Open file to write
    std::ofstream file(filename);

    // Write matrix size
    file << srcMatrix->size() << std::endl;

    int maxDigitCount = getMaxDigitCount(srcMatrix);

    // Write matrix
    // looping through all the rows
    for (int i = 0; i < srcMatrix->size(); i++)
    {
        // Looping through all the elemtns in the row
        for (int j = 0; j < srcMatrix->at(i).size(); j++)
        {
            // Printing the value to the file with a fixed width of two digits, so the matrix shows nicely in the text file
            file << std::fixed << std::setw(maxDigitCount) << std::setprecision(0) << srcMatrix->at(i).at(j) << " ";
        }
        // At the end of each row insert a new line
        file << std::endl;
    }

    // Close the file
    file.close();
}

template <class type>
void fileWrite(int dim, const std::string filename, const std::vector<type>* srcVector)
{
    std::ofstream file(filename);
    file << dim << std::endl;

    type maxValue = *std::max_element(srcVector->begin(), srcVector->end());
    int maxDigitCount = maxValue != 0 ? (int)log10(std::abs((double)maxValue)) + 1 : 1;

    for (int i = 0; i < dim; i++) {
        for (int j = 0; j < dim; j++) {
            file << std::fixed << std::setw(maxDigitCount + 1)
                << std::setprecision(0) << srcVector->at(i * dim + j) << " ";
        }
        file << std::endl;
    }
    file.close();
}

template <class type>
int getMaxDigitCount(const std::vector<std::vector<type>>* srcMatrix)
{
    // Identify the maximum value in the first row
    type maxValue = *std::max_element(srcMatrix->at(0).begin(), srcMatrix->at(0).end());

    // Loop through all the rows in the matrix and find the maximum value
    for (int i = 1; i < srcMatrix->size(); i++)
    {
        type maxRowValue = *std::max_element(srcMatrix->at(i).begin(), srcMatrix->at(i).end());
        if (maxRowValue > maxValue)
            maxValue = maxRowValue;
    }

    return maxValue != 0 ? (int)log10(std::abs((double)maxValue)) + 1 : 1;
}

void matrixOperationsInit(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix);
void operation1(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix);
void operation2(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix);
void operation3(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix);


void matrixOperationsInit(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix)
{
    int dim = srcMatrix->size();

    std::vector<std::vector<double>> op1Matrix(dim);
    std::vector<std::vector<double>> op2Matrix(dim);
    std::vector<std::vector<double>> op3Matrix(dim);

    int cpuCount = std::thread::hardware_concurrency();

    for (int i = 0; i < dim; i++)
    {
        op1Matrix[i].resize(dim);
        op2Matrix[i].resize(dim);
        op3Matrix[i].resize(dim);
    }

    operation1(srcMatrix, &op1Matrix);
    operation2(&op1Matrix, &op2Matrix);
    operation3(&op2Matrix, &op3Matrix);

    for (int i = 0; i < dim; i++)
    {
        dstMatrix->at(i).resize(dim);
        for (int j = 0; j < dim; j++)
        {
            dstMatrix->at(i).at(j) = op3Matrix.at(i).at(j);
        }
    }

    fileWrite("srcMatrix.txt", srcMatrix);
    fileWrite("op1Matrix.txt", &op1Matrix);
    fileWrite("op2Matrix.txt", &op2Matrix);
    fileWrite("op3Matrix.txt", &op3Matrix);
    fileWrite("dstMatrix.txt", dstMatrix);
}

void operation1(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix)
{
    /*for (int i = 0; i < srcMatrix->size(); i++)
        for (int j = 0; j < srcMatrix->at(i).size(); j++)
            dstMatrix->at(j).at(i) = srcMatrix->at(i).at(j);
    */

    for (int x = 0; x < srcMatrix->size() * srcMatrix->size(); x++) { // for each cell in matrix

        int i = (x / 4);
        int j = (x % 4);

        dstMatrix->at(j).at(i) = srcMatrix->at(i).at(j);
    }
}

void operation2(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix)
{
    for (int i = 0; i < srcMatrix->size(); i++)
        for (int j = 0; j < srcMatrix->at(i).size(); j++)
            dstMatrix->at(i).at(j) = srcMatrix->at(i).at(j);

    for (int i = 0; i < srcMatrix->size(); i++)
        for (int j = 0; j < srcMatrix->at(i).size(); j++) {

            for (int x = 0; x < 9; x++) { // 0-8

                int offShift1 = (x / 3) - 1; //-1,0,1
                int offShift2 = (x % 3) - 1; //-1,0,1

                if (i + offShift1 > -1 and i + offShift1 < 4 and j + offShift2 > -1 and j + offShift2 < 4) {
                    dstMatrix->at(i + offShift1).at(j + offShift2) += srcMatrix->at(i).at(j);
                }
            }
        }


}

void operation3(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix)
{
    for (int i = 0; i < srcMatrix->size(); i++)
        for (int j = 0; j < srcMatrix->at(i).size(); j++)
            dstMatrix->at(i).at(j) = srcMatrix->at(i).at(j);
}
