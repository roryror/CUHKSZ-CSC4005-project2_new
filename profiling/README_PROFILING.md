# Performance Profiling Results

This directory contains profiling results using `perf`, `valgrind --tool=cachegrind`, and other profiling tools.

## Profiling Commands

### Using perf

#### Basic statistics
```bash
cd /nfsmnt/122090154/project2_new/build
perf stat -o ../profiling/naive_perf_stat.txt ./src/naive ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task1_restrict_perf_stat.txt ./src/fma_restrict ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task2_perf_stat.txt ./src/const_ptr_decl ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task3_transpose_perf_stat.txt ./src/transpose ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task3_loop_interchange_perf_stat.txt ./src/loop_interchange ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task4_tiling_transpose_perf_stat.txt ./src/tiling_transpose 64 ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task4_tiling_loop_perf_stat.txt ./src/tiling_loop_interchange 128 ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task5_perf_stat.txt ./src/autovec 256 ../matrices/matrix5.txt ../matrices/matrix6.txt
perf stat -o ../profiling/task6_perf_stat.txt ./src/openmp 32 256 ../matrices/matrix5.txt ../matrices/matrix6.txt
```

#### Detailed record and report
```bash
cd /nfsmnt/122090154/project2_new/build
perf record -o ../profiling/naive_perf.data ./src/naive ../matrices/matrix5.txt ../matrices/matrix6.txt
perf report -i ../profiling/naive_perf.data > ../profiling/naive_perf_report.txt

perf record -o ../profiling/task1_restrict_perf.data ./src/fma_restrict ../matrices/matrix5.txt ../matrices/matrix6.txt
perf report -i ../profiling/task1_restrict_perf.data > ../profiling/task1_restrict_perf_report.txt

perf record -o ../profiling/task6_perf.data ./src/openmp 32 256 ../matrices/matrix5.txt ../matrices/matrix6.txt
perf report -i ../profiling/task6_perf.data > ../profiling/task6_perf_report.txt
```

#### Cache and memory analysis
```bash
cd /nfsmnt/122090154/project2_new/build
perf stat -e cache-references,cache-misses,L1-dcache-loads,L1-dcache-load-misses,LLC-loads,LLC-load-misses \
    -o ../profiling/naive_cache_stat.txt ./src/naive ../matrices/matrix5.txt ../matrices/matrix6.txt

perf stat -e cache-references,cache-misses,L1-dcache-loads,L1-dcache-load-misses,LLC-loads,LLC-load-misses \
    -o ../profiling/task3_loop_interchange_cache_stat.txt ./src/loop_interchange ../matrices/matrix5.txt ../matrices/matrix6.txt

perf stat -e cache-references,cache-misses,L1-dcache-loads,L1-dcache-load-misses,LLC-loads,LLC-load-misses \
    -o ../profiling/task6_cache_stat.txt ./src/openmp 32 256 ../matrices/matrix5.txt ../matrices/matrix6.txt
```

### Using valgrind --tool=cachegrind

```bash
cd /nfsmnt/122090154/project2_new/build
valgrind --tool=cachegrind --cachegrind-out-file=../profiling/naive_cachegrind.out \
    ./src/naive ../matrices/matrix5.txt ../matrices/matrix6.txt
cg_annotate ../profiling/naive_cachegrind.out > ../profiling/naive_cachegrind_annotate.txt

valgrind --tool=cachegrind --cachegrind-out-file=../profiling/task3_loop_interchange_cachegrind.out \
    ./src/loop_interchange ../matrices/matrix5.txt ../matrices/matrix6.txt
cg_annotate ../profiling/task3_loop_interchange_cachegrind.out > ../profiling/task3_loop_interchange_cachegrind_annotate.txt

valgrind --tool=cachegrind --cachegrind-out-file=../profiling/task6_cachegrind.out \
    ./src/openmp 32 256 ../matrices/matrix5.txt ../matrices/matrix6.txt
cg_annotate ../profiling/task6_cachegrind.out > ../profiling/task6_cachegrind_annotate.txt
```

## File Structure

```
profiling/
├── README_PROFILING.md              # This file
├── *_perf_stat.txt                  # perf stat output
├── *_perf.data                      # perf record binary data
├── *_perf_report.txt                # perf report text output
├── *_cache_stat.txt                 # Cache-specific perf stat
├── *_cachegrind.out                 # cachegrind output
└── *_cachegrind_annotate.txt        # Annotated cachegrind results
```

## Notes

- Run profiling commands after compilation is complete
- Profiling may significantly slow down execution - use smaller matrices if needed for quick tests
- For detailed analysis, use larger matrices (1024x1024 or 2048x2048)
- Save all raw profiling outputs for submission as required

