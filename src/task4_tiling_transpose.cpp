//
// Created by Liu Yuxuan on 2025/10/12.
// Email: yufanyang1@link.cuhk.edu.cn
//
// Tiling MatMul with Transposition
//

#include <stdexcept>
#include <chrono>
#include <algorithm>
#include "matrix.hpp"

/**
 * Matmul with Matrix Transposition, Serving as the utility function for blocks
 */
void matrix_multiply_transpose(const Matrix& matrix1, const Matrix& matrix2,
                               MAT_DATATYPE* __restrict__ result_data)
{
    if (matrix1.getCols() != matrix2.getRows())
    {
        throw std::invalid_argument(
            "Matrix dimensions are not compatible for multiplication.");
    }

    size_t M = matrix1.getRows(), K = matrix1.getCols(), N = matrix2.getCols();

    /**
     * Refer Task 3: Matrix Transposition
     * This function computes result += matrix1 * matrix2 using transpose method
     */
    // Pointer declarations
    const MAT_DATATYPE* const mat1_data = matrix1.getDataConst();
    
    // Create transpose of matrix2
    Matrix matrix2_transpose(N, K);
    const MAT_DATATYPE* const mat2_data = matrix2.getDataConst();
    MAT_DATATYPE* __restrict__ mat2_transpose_data = matrix2_transpose.getData();
    
    // Perform transpose
    for (size_t k = 0; k < K; ++k)
    {
        for (size_t j = 0; j < N; ++j)
        {
            mat2_transpose_data[j * K + k] = mat2_data[k * N + j];
        }
    }
    
    const MAT_DATATYPE* const mat2_transpose_data_const = matrix2_transpose.getDataConst();
    
    // Matrix multiplication with transposed matrix2
    for (size_t i = 0; i < M; ++i)
    {
        for (size_t j = 0; j < N; ++j)
        {
            const size_t result_idx = i * N + j;
            for (size_t k = 0; k < K; ++k)
            {
                result_data[result_idx] += mat1_data[i * K + k] * mat2_transpose_data_const[j * K + k];
            }
        }
    }
}

/**
 * Tiled Matmul with Tiling
 * @param block_size: 32, 64, 128, etc
 * @param matrix1
 * @param matrix2
 * @return result matrix for verification
 */
Matrix matrix_multiply_tiling(const Matrix& matrix1, const Matrix& matrix2,
                              size_t block_size = 64)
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
     * TODO: tiled matmul
     * Divide matrices into blocks and perform multiplication block by block
     */
    
    // Allocate block matrices (fixed size for simplicity, handle boundaries carefully)
    Matrix mat1_block(block_size, block_size);
    Matrix mat2_block(block_size, block_size);
    Matrix result_block(block_size, block_size);
    
    // Outer loops: iterate over blocks
    for (size_t i = 0; i < M; i += block_size)
    {
        const size_t i_block_size = std::min(block_size, M - i);
        
        for (size_t j = 0; j < N; j += block_size)
        {
            const size_t j_block_size = std::min(block_size, N - j);
            
            // Initialize result block to zero (for this i,j block)
            for (size_t bi = 0; bi < i_block_size; ++bi)
            {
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
                
                // Copy loaded data to temporary matrices
                for (size_t bi = 0; bi < i_block_size; ++bi)
                {
                    for (size_t bk = 0; bk < k_block_size; ++bk)
                    {
                        mat1_block_temp(bi, bk) = mat1_block(bi, bk);
                    }
                }
                for (size_t bk = 0; bk < k_block_size; ++bk)
                {
                    for (size_t bj = 0; bj < j_block_size; ++bj)
                    {
                        mat2_block_temp(bk, bj) = mat2_block(bk, bj);
                    }
                }
                
                // Perform block multiplication (result_block += mat1_block_temp * mat2_block_temp)
                matrix_multiply_transpose(mat1_block_temp, mat2_block_temp, result_block.getData());
            }
            
            // Store result block back to result matrix
            result.setBlock(result_block.getData(), i, j, block_size);
        }
    }

    return result;
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        throw std::invalid_argument(
            "Invalid argument, should be: ./executable block_size"
            "/path/to/matrix1 /path/to/matrix2\n");
    }

    const size_t block_size = static_cast<size_t>(std::atoi(argv[1]));
    const std::string matrix1_path = argv[2];
    const std::string matrix2_path = argv[3];

    Matrix matrix1 = Matrix::loadFromFile(matrix1_path);
    Matrix matrix2 = Matrix::loadFromFile(matrix2_path);

    auto start_time = std::chrono::high_resolution_clock::now();

    Matrix result = matrix_multiply_tiling(matrix1, matrix2, block_size);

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
