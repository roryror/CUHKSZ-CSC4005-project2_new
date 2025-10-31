//
// Created by Yang Yufan on 2023/10/07.
// Email: yufanyang1@link.cuhk.edu.cn
//
// Modified by Liu Yuxuan on 2025/10/12
// Email: yuxuanliu1@link.cuhk.edu.cn
//
// OpenMp + AutoVec + Reordering Matrix Multiplication
//

#include <stdexcept>
#include <chrono>
#include <algorithm>
#include <omp.h>
#include "matrix.hpp"

/**
 * Matmul with Loop Re-ordering, Serving as the utility function for blocks
 * With GCC auto-vectorization pragmas (no OpenMP here - called from parallel region)
 */
void matrix_multiply_loop_reorder(const Matrix& matrix1, const Matrix& matrix2,
                                  MAT_DATATYPE* __restrict__ result_data)
{
    if (matrix1.getCols() != matrix2.getRows())
    {
        throw std::invalid_argument(
            "Matrix dimensions are not compatible for multiplication.");
    }

    size_t M = matrix1.getRows(), K = matrix1.getCols(), N = matrix2.getCols();

    /**
     * Refer to previous tasks
     * Task 1-2: Pointer declarations with restrict and const
     * Task 3: Loop interchange (i-k-j order)
     * Task 5: Add vectorization pragmas
     */
    const MAT_DATATYPE* const mat1_data = matrix1.getDataConst();
    const MAT_DATATYPE* const mat2_data = matrix2.getDataConst();
    
    // Loop interchange with vectorization pragmas
    for (size_t i = 0; i < M; ++i)
    {
        for (size_t k = 0; k < K; ++k)
        {
            const MAT_DATATYPE mat1_val = mat1_data[i * K + k];
            
            // Vectorize the inner j loop
            #pragma GCC ivdep
            #pragma GCC vector always
            #pragma GCC unroll 4
            for (size_t j = 0; j < N; ++j)
            {
                const size_t result_idx = i * N + j;
                result_data[result_idx] += mat1_val * mat2_data[k * N + j];
            }
        }
    }
}

/**
 * Multi-Threaded Matmul
 */
Matrix matrix_multiply_openmp(const Matrix& matrix1, const Matrix& matrix2,
                              int num_threads, size_t block_size)
{
    if (matrix1.getCols() != matrix2.getRows())
    {
        throw std::invalid_argument(
            "Matrix dimensions are not compatible for multiplication.");
    }

    size_t M = matrix1.getRows(), K = matrix1.getCols(), N = matrix2.getCols();
    std::cout << "M = " << M << ", N = " << N << ", K = " << K << std::endl;

    Matrix result(M, N);

    /**
     * TODO: build upon previous tasks
     * Based on Task 5 (tiling + auto-vectorization), with OpenMP multi-threading
     */
    
    // Set number of OpenMP threads
    omp_set_num_threads(num_threads);
    
    // Parallelize the outer i loop - each thread processes different i blocks
    // Each thread works on different (i,j) blocks, so no race condition
    #pragma omp parallel for collapse(2) shared(matrix1, matrix2, result, block_size)
    for (size_t i = 0; i < M; i += block_size)
    {
        for (size_t j = 0; j < N; j += block_size)
        {
            const size_t i_block_size = std::min(block_size, M - i);
            const size_t j_block_size = std::min(block_size, N - j);
            
            // Allocate block matrices (each thread has its own)
            Matrix mat1_block(block_size, block_size);
            Matrix mat2_block(block_size, block_size);
            Matrix result_block(block_size, block_size);
            
            // Initialize result block to zero
            for (size_t bi = 0; bi < i_block_size; ++bi)
            {
                #pragma GCC ivdep
                #pragma GCC vector always
                for (size_t bj = 0; bj < j_block_size; ++bj)
                {
                    result_block(bi, bj) = 0.0;
                }
            }
            
            // Accumulate result from all k blocks
            for (size_t k = 0; k < K; k += block_size)
            {
                const size_t k_block_size = std::min(block_size, K - k);
                
                // Load blocks from original matrices
                matrix1.getBlock(mat1_block.getData(), i, k, block_size);
                matrix2.getBlock(mat2_block.getData(), k, j, block_size);
                
                // Create temporary matrices with actual block sizes
                Matrix mat1_block_temp(i_block_size, k_block_size);
                Matrix mat2_block_temp(k_block_size, j_block_size);
                
                // Copy loaded data to temporary matrices (with vectorization)
                for (size_t bi = 0; bi < i_block_size; ++bi)
                {
                    #pragma GCC ivdep
                    #pragma GCC vector always
                    for (size_t bk = 0; bk < k_block_size; ++bk)
                    {
                        mat1_block_temp(bi, bk) = mat1_block(bi, bk);
                    }
                }
                for (size_t bk = 0; bk < k_block_size; ++bk)
                {
                    #pragma GCC ivdep
                    #pragma GCC vector always
                    for (size_t bj = 0; bj < j_block_size; ++bj)
                    {
                        mat2_block_temp(bk, bj) = mat2_block(bk, bj);
                    }
                }
                
                // Perform block multiplication using loop reorder with vectorization
                matrix_multiply_loop_reorder(mat1_block_temp, mat2_block_temp, result_block.getData());
            }
            
            // Store result block back to result matrix
            // No critical section needed: each thread writes to different (i,j) block
            result.setBlock(result_block.getData(), i, j, block_size);
        }
    }

    return result;
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        throw std::invalid_argument(
            "Invalid argument, should be: ./executable thread_num block_size"
            "/path/to/matrix1 /path/to/matrix2\n");
    }

    const int num_threads = std::atoi(argv[1]);
    const size_t block_size = static_cast<size_t>(std::atoi(argv[2]));
    const std::string matrix1_path = argv[3];
    const std::string matrix2_path = argv[4];

    Matrix matrix1 = Matrix::loadFromFile(matrix1_path);
    Matrix matrix2 = Matrix::loadFromFile(matrix2_path);

    auto start_time = std::chrono::high_resolution_clock::now();

    Matrix result =
        matrix_multiply_openmp(matrix1, matrix2, num_threads, block_size);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto elapsed_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        end_time - start_time);

    Matrix ground_truth = Matrix::getResultMatrix(matrix1_path, matrix2_path);
    std::cout << "Verification: "
              << ((Matrix::isIdentical(result, ground_truth)) ? "Passed"
                                                              : "Failed")
              << std::endl;
    std::cout << "Execution Time: " << elapsed_time.count() << " milliseconds"
              << std::endl;
    return 0;
}