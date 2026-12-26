# Distributed Computing

Code from my Distributed Computing module, mainly the assessment. The assessment takes a matrix and runs three operations on it in order: a transpose, a 3x3 neighbour sum for each cell, and a matrix multiplication of the result by itself. The files show it going from the sequential starting version to the final parallel version.

## 📘 Included Files

01_assessment_sequential_start.cpp – The starting assessment code (assesment.cpp), with the three operations running sequentially

02_assessment_parallel_draft.cpp – Earlier parallel draft, splitting each operation into chunks across a thread pool using flattened matrices

03_assessment_final_submission.cpp – Final assessment submission, using one shared thread pool, std::future to wait for the chunks, and raw pointers for speed

04_timing_harness_main.cpp – Template main that runs the operations 10 times and prints each time and the average in ms, plus the random matrix generator and file reader

05_barrier_mutex_condition_variable.cpp – Barrier class from the template, using a mutex and condition variable so threads wait for each other

## 🛠 Built With

C++

STL Threads

Thread Pool (progschj/ThreadPool)

std::future

Mutex and Condition Variable

std::chrono
