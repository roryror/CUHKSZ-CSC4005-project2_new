#!/bin/bash
# Run all tasks and save results to results/ directory
# Usage: ./run_and_save_results.sh [1024|2048]
# Default: 1024 (matrix5x6)

MATRIX_SIZE=${1:-1024}

if [ "$MATRIX_SIZE" = "1024" ]; then
    MATRIX_A="matrices/matrix5.txt"
    MATRIX_B="matrices/matrix6.txt"
    OUTPUT_FILE="results/matmul_1024x1024_results.txt"
elif [ "$MATRIX_SIZE" = "2048" ]; then
    MATRIX_A="matrices/matrix7.txt"
    MATRIX_B="matrices/matrix8.txt"
    OUTPUT_FILE="results/matmul_2048x2048_results.txt"
else
    echo "Error: Matrix size must be 1024 or 2048"
    exit 1
fi

CURRENT_DIR=$(pwd)
REPEAT=3

# Create results directory if not exists
mkdir -p ${CURRENT_DIR}/results

# Redirect all output to file
exec > >(tee ${CURRENT_DIR}/${OUTPUT_FILE})
exec 2>&1

echo "========================================="
echo "Performance Testing Results"
echo "Matrix Size: ${MATRIX_SIZE}x${MATRIX_SIZE}"
echo "Date: $(date)"
echo "========================================="
echo ""

###########
## Naive ##
###########
echo "========================================="
echo "1. Naive MatMul (-O2)"
echo "========================================="
for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/naive ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
done
echo ""

#################
## Task 1: FMA ##
#################
echo "========================================="
echo "2. Task 1.1: FMA (__restrict__ ptr)"
echo "========================================="
for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/fma_restrict ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
done
echo ""

echo "========================================="
echo "3. Task 1.2: FMA (standalone var)"
echo "========================================="
for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/fma_standalone_var ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
done
echo ""

###########################
## Task 2: Constant Decl ##
###########################
echo "========================================="
echo "4. Task 2: Const Ptr Declaration"
echo "========================================="
for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/const_ptr_decl ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
done
echo ""

#############################
## Task 3: Memory Locality ##
#############################
echo "========================================="
echo "5. Task 3.1: Matrix Transposition"
echo "========================================="
for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/transpose ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
done
echo ""

echo "========================================="
echo "6. Task 3.2: Loop Interchange"
echo "========================================="
for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/loop_interchange ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
done
echo ""

####################
## Task 4: Tiling ##
####################
echo "========================================="
echo "7. Task 4.1: Tiling + Transpose"
echo "========================================="
for block_size in 32 64 128 256
do
  echo "BLOCK_SIZE: $block_size"
  for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/tiling_transpose $block_size ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
  done
  echo ""
done

echo "========================================="
echo "8. Task 4.2: Tiling + Loop Interchange"
echo "========================================="
for block_size in 32 64 128 256
do
  echo "BLOCK_SIZE: $block_size"
  for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/tiling_loop_interchange $block_size ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
  done
  echo ""
done

################################
## Task 5: Auto Vectorization ##
################################
echo "========================================="
echo "9. Task 5: Auto Vectorization"
echo "========================================="
for block_size in 64 128 256 512
do
  echo "BLOCK_SIZE: $block_size"
  for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/autovec $block_size ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
  done
  echo ""
done

####################
## Task 6: OpenMP ##
####################
echo "========================================="
echo "10. Task 6: OpenMP Multi-Threading"
echo "========================================="
BLOCK_SIZE=256  # Optimal block size from Task 5
for num_cores in 1 2 4 8 16 32
do
  echo "Number of cores: $num_cores, BLOCK_SIZE: $BLOCK_SIZE"
  for i in $(seq 1 $REPEAT); do
    echo "Iteration $i..."
    ${CURRENT_DIR}/build/src/openmp $num_cores $BLOCK_SIZE ${CURRENT_DIR}/${MATRIX_A} ${CURRENT_DIR}/${MATRIX_B}
  done
  echo ""
done

echo "========================================="
echo "Testing Complete!"
echo "Results saved to: ${OUTPUT_FILE}"
echo "========================================="

