#!/bin/bash
#SBATCH -o ./results/sbatch_matmul_%j.txt
#SBATCH -p Debug
#SBATCH -J Project2_Results
#SBATCH --nodes=1
#SBATCH --ntasks-per-node=32
#SBATCH --gres=gpu:1

# Submit this script to run and save all results
# Usage: sbatch src/scripts/sbatch_save_results.sh [1024|2048]

cd /nfsmnt/122090154/project2_new
./src/scripts/run_and_save_results.sh ${1:-1024}

