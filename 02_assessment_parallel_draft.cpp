// Assessment - earlier parallel draft (MatrixOperationsTemplate/MatrixOperations.cpp)
// Same three operations, now split into chunks across a thread pool, using flattened matrices.
// A new thread pool is created inside each operation.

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
void operation1(int dim, std::vector<std::vector<double>>* srcMatrix, std::vector<double>* dstMatrix);
void operation2(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix);
void operation3(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix);


//INDEX = (row x dim) + col

void matrixOperationsInit(std::vector<std::vector<double>>* srcMatrix, std::vector<std::vector<double>>* dstMatrix)
{
    int dim = srcMatrix->size();

    std::vector<double> op1Matrix(dim * dim, 0);
    std::vector<double> op2Matrix(dim * dim, 0);
    std::vector<double> op3Matrix(dim * dim, 0);

    operation1(dim, srcMatrix, &op1Matrix);
    operation2(dim, &op1Matrix, &op2Matrix);
    operation3(dim, &op2Matrix, &op3Matrix);

    for (int i = 0; i < dim * dim; i++)
    {
        dstMatrix->at(i / dim).at(i % dim) = op3Matrix.at(i);
    }

    /*
    fileWrite("srcMatrix.txt", srcMatrix);
    fileWrite(dim, "op1Matrix.txt", &op1Matrix);
    fileWrite(dim, "op2Matrix.txt", &op2Matrix);
    fileWrite(dim, "op3Matrix.txt", &op3Matrix);
    fileWrite("dstMatrix.txt", dstMatrix);
    */
}

void op1Worker(int dim, std::vector<std::vector<double>>* src, std::vector<double>* dst, int start, int end) {
    for (int x = start; x < end; x++) {
        int i = (x / dim);
        int j = (x % dim);
        dst->at(j * dim + i) = src->at(i).at(j);
    }
}

void op2Worker(int dim, std::vector<double>* src, std::vector<double>* dst, int start, int end) {
    for (int i = start; i < end; i++) {
        double sum = 0;
        int row = i / dim;
        int col = i % dim;

        for (int x = 0; x < 9; x++) {
            int rowN = row + (x / 3) - 1;
            int colN = col + (x % 3) - 1;

            if (rowN > -1 && rowN < dim && colN > -1 && colN < dim) {
                sum += src->at(rowN * dim + colN);
            }
        }
        dst->at(i) = sum;
    }
}

void op3Worker(int dim, std::vector<double>* src, std::vector<double>* dst, int startRow, int endRow) {
    for (int i = startRow; i < endRow; i++) {
        for (int j = 0; j < dim; j++) {
            double tempSum = 0;
            for (int x = 0; x < dim; x++) {
                tempSum += src->at(i * dim + x) * src->at(x * dim + j);
            }
            dst->at(i * dim + j) = tempSum;
        }
    }
}

void operation1(int dim, std::vector<std::vector<double>>* srcMatrix, std::vector<double>* dstMatrix)
{
    ThreadPool pool(std::thread::hardware_concurrency());
    std::vector<std::future<void>> results;
    int totalElements = dim * dim;
    int chunkSize = totalElements / std::thread::hardware_concurrency();

    for (int i = 0; i < std::thread::hardware_concurrency(); i++) {
        int start = i * chunkSize;
        int end = (i == std::thread::hardware_concurrency() - 1) ? totalElements : (i + 1) * chunkSize;
        results.emplace_back(pool.enqueue(op1Worker, dim, srcMatrix, dstMatrix, start, end));
    }
    for (auto&& res : results) res.get();
}

void operation2(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix)
{
    ThreadPool pool(std::thread::hardware_concurrency());
    std::vector<std::future<void>> results;
    int totalElements = dim * dim;
    int chunkSize = totalElements / std::thread::hardware_concurrency();

    for (int i = 0; i < std::thread::hardware_concurrency(); i++) {
        int start = i * chunkSize;
        int end = (i == std::thread::hardware_concurrency() - 1) ? totalElements : (i + 1) * chunkSize;
        results.emplace_back(pool.enqueue(op2Worker, dim, srcMatrix, dstMatrix, start, end));
    }
    for (auto&& res : results) res.get();
}

void operation3(int dim, std::vector<double>* srcMatrix, std::vector<double>* dstMatrix)
{
    ThreadPool pool(std::thread::hardware_concurrency());
    std::vector<std::future<void>> results;
    int chunkSize = dim / std::thread::hardware_concurrency();

    for (int i = 0; i < std::thread::hardware_concurrency(); i++) {
        int startRow = i * chunkSize;
        int endRow = (i == std::thread::hardware_concurrency() - 1) ? dim : (i + 1) * chunkSize;
        results.emplace_back(pool.enqueue(op3Worker, dim, srcMatrix, dstMatrix, startRow, endRow));
    }
    for (auto&& res : results) res.get();
}
