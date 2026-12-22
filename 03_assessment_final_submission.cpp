// Assessment - final submission (Distributed_SN_23665465/MatrixOperations.cpp)  <-- main assessment file
// Parallel matrix operations using one shared thread pool and std::future to wait for each chunk.
// Uses flattened matrices and raw pointers for speed. See the comments in the code for the changes made.

#include <vector>
#include <stdexcept>
#include <thread>
#include <iostream>
#include <iomanip>
#include <future>
#include <string>
#include <fstream>
#include <algorithm>
#include <cmath>

// ---- ThreadPool.h (progschj/ThreadPool, provided with the module) ----
//this library is taken from https://github.com/progschj/ThreadPool

#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <vector>
#include <queue>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>
#include <type_traits> // Required for invoke_result/result_of

// Handle versioning and the deprecation of result_of
#if __cplusplus >= 201703L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
    // C++17 and later
template<typename F, typename... Args>
using task_return_type = std::invoke_result_t<F, Args...>;
#elif __cplusplus >= 201103L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201103L)
    // C++11 and C++14
template<typename F, typename... Args>
using task_return_type = typename std::result_of<F(Args...)>::type;
#else
#error "This library requires at least C++11."
#endif

class ThreadPool {
public:
    ThreadPool(size_t);

    // Updated to use our version-agnostic type alias
    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args)
        -> std::future<task_return_type<F, Args...>>;

    ~ThreadPool();
private:
    // need to keep track of threads so we can join them
    std::vector< std::thread > workers;
    // the task queue
    std::queue< std::function<void()> > tasks;

    // synchronization
    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
};

// the constructor just launches some amount of workers
inline ThreadPool::ThreadPool(size_t threads)
    : stop(false)
{
    for (size_t i = 0; i < threads; ++i)
        workers.emplace_back(
            [this]
            {
                for (;;)
                {
                    std::function<void()> task;

                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        this->condition.wait(lock,
                            [this] { return this->stop || !this->tasks.empty(); });
                        if (this->stop && this->tasks.empty())
                            return;
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    }

                    task();
                }
            }
        );
}

// add new work item to the pool
template<class F, class... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args)
->std::future<task_return_type<F, Args...>>
{
    using return_type = task_return_type<F, Args...>;

    auto task = std::make_shared< std::packaged_task<return_type()> >(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> res = task->get_future();
    {
        std::unique_lock<std::mutex> lock(queue_mutex);

        // don't allow enqueueing after stopping the pool
        if (stop)
            throw std::runtime_error("enqueue on stopped ThreadPool");

        tasks.emplace([task]() { (*task)(); });
    }
    condition.notify_one();
    return res;
}

// the destructor joins all threads
inline ThreadPool::~ThreadPool()
{
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
    }
    condition.notify_all();
    for (std::thread& worker : workers)
        worker.join();
}

#endif

// ---- From FileWrite.h ----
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

// ---- From MatrixOperations.h ----
void matrixOperationsInit(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix);
void operation1(int dim, std::vector<std::vector<double>>* srcMatrix, std::vector<double>* dstMatrix, ThreadPool& pool);
void operation2(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix, ThreadPool& pool);
void operation3(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix, ThreadPool& pool);

// Worker declarations 
void op1Worker(int dim, std::vector<std::vector<double>>* src, std::vector<double>* dst, int start, int end);
void op2Worker(int dim, std::vector<double>* src, std::vector<double>* dst, int start, int end);
void op3Worker(int dim, std::vector<double>* src, std::vector<double>* dst, int startRow, int endRow);


//INDEX = (row x dim) + col

ThreadPool pool(std::thread::hardware_concurrency()); //Initialising threadpool

void matrixOperationsInit(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix)
{

    int dim = srcMatrix->size();
    int length = dim * dim;

    //Removed static as was causing the 10x bug (found minimal + - time change)
    std::vector<double> op1Matrix(length);
    std::vector<double> op2Matrix(length);
    std::vector<double> op3Matrix(length, 0);

    //Operations run IN ORDER
    operation1(dim, srcMatrix, &op1Matrix, pool);
    operation2(dim, &op1Matrix, &op2Matrix, pool);
    operation3(dim, &op2Matrix, &op3Matrix, pool);
    
    //Looping through each index in destination matrix and adding from flattened multiplication matrix
    for (int i = 0; i < dim; i++)
    {
        for (int j = 0; j < dim; j++)
        {
            (*dstMatrix)[i][j] = op3Matrix[i * dim + j];
        }
    }
    
    //FILE WRITING COMMENTED OUT FOR SEEING EFFICIENCY
    /*
    fileWrite("srcMatrix.txt", srcMatrix);
    fileWrite(dim, "op1Matrix.txt", &op1Matrix);
    fileWrite(dim, "op2Matrix.txt", &op2Matrix);
    fileWrite(dim, "op3Matrix.txt", &op3Matrix);
    fileWrite("dstMatrix.txt", dstMatrix);
    */
}

void op1Worker(int dim, std::vector<std::vector<double>>* src, std::vector<double>* dst, int start, int end) {
    double* dstPtr = dst->data(); //Used raw pointer for speed
    for (int x = start; x < end; x++) { 
        int i = (x / dim); //using div and modulus to turn into flattened matrix
        int j = (x % dim);
        dstPtr[j * dim + i] = (*src)[i][j]; //Transposing the matrix by swapping i and j position in index equation
    }
}

void op2Worker(int dim, std::vector<double>* src, std::vector<double>* dst, int start, int end) {
    double* srcPtr = src->data(); 
    double* dstPtr = dst->data();

    for (int i = start; i < end; i++) {
        double sum = 0;
        int row = i / dim; //row number by div
        int col = i % dim; //column number by modulus

        //9 -> 3x3 for each neighbour
        for (int x = 0; x < 9; x++) {
            int rowN = row + (x / 3) - 1; //adds -1,0,1
            int colN = col + (x % 3) - 1; //adds -1,0,1

            if (rowN > -1 && rowN < dim && colN > -1 && colN < dim) { //Checking neighbour within matrix boundary
                sum += srcPtr[rowN * dim + colN]; // Replaced .at() for speed
            }
        }
        dstPtr[i] = sum; //Adding total summation of neighbours
    }
}

void op3Worker(int dim, std::vector<double>* src, std::vector<double>* dst, int startRow, int endRow) {

    double* srcPtr = src->data();
    double* dstPtr = dst->data();

    for (int i = startRow; i < endRow; i++) {
        int iRow = i * dim; //Getting row number to add to

        //Swapped order of x and j so multi is only loaded once per row
        for (int x = 0; x < dim; x++) {
            double multi = srcPtr[iRow + x];
            for (int j = 0; j < dim; j++) {
                dstPtr[iRow + j] += multi * srcPtr[x * dim + j]; //Multiplying for every num in row and num in column
            }
        }
    }
}

void operation1(int dim, std::vector<std::vector<double>>* srcMatrix, std::vector<double>* dstMatrix, ThreadPool& pool)
{
    std::vector<std::future<void>> results;
    int totalElements = dim * dim;
    int numThreads = std::thread::hardware_concurrency();

    //Dividing workload into chunks based on number of CPU threads
    int chunkSize = totalElements / numThreads;

    for (int i = 0; i < numThreads; i++) {
        int start = i * chunkSize;
        //Giving the final thread any leftover work from the division
        int end = (i == numThreads - 1) ? totalElements : (i + 1) * chunkSize;

        //Enqueuing tasks to the pool
        results.push_back(pool.enqueue(op1Worker, dim, srcMatrix, dstMatrix, start, end));
    }
    //Waiting until worker threads have finished
    for (auto&& res : results) res.get();
}

//Same comments for op2 and op3
void operation2(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix, ThreadPool& pool)
{
    std::vector<std::future<void>> results;
    int totalElements = dim * dim;
    int numThreads = std::thread::hardware_concurrency();
    int chunkSize = totalElements / numThreads;

    for (int i = 0; i < numThreads; i++) {
        int start = i * chunkSize;
        int end = (i == numThreads - 1) ? totalElements : (i + 1) * chunkSize;
        results.push_back(pool.enqueue(op2Worker, dim, srcMatrix, dstMatrix, start, end));
    }
    for (auto&& res : results) res.get();
}

void operation3(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix, ThreadPool& pool)
{
    std::vector<std::future<void>> results;
    int numThreads = std::thread::hardware_concurrency();
    int chunkSize = dim / numThreads; //Chunking done by rows for multiplication

    for (int i = 0; i < numThreads; i++) {
        int startRow = i * chunkSize;
        int endRow = (i == numThreads - 1) ? dim : (i + 1) * chunkSize;
        results.push_back(pool.enqueue(op3Worker, dim, srcMatrix, dstMatrix, startRow, endRow));
    }
    for (auto&& res : results) res.get();
}
