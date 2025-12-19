#include <stdio.h> // printf and some file operations
#include <stdlib.h> // this assists with malloc and free 
#include <cuda_runtime.h> // for cuda runtimme
#include <time.h> // for timing
#include <math.h> // some math functions

#define THREADS_PER_BLOCK 256 // so we can define the number of thread of each block

// expotent math 
__device__ int power(int base, int exp) { 
    int result = 1;
    for (int i = 0; i < exp; i++) {
        result *= base;
    }
    return result;
}
// swapping the integers here
__device__ void swap(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

// here is the bitonic sort 
__global__ void bitonicSort(int *arr, int size, int step, int stage) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x; //what we learned in class.
    unsigned int seq_length = power(2, step);
    unsigned int N = seq_length / power(2, stage - 1);
    unsigned int offset = N / 2; // how far to compare
    int do_work = (idx % N) < offset;
    int going_up = (idx / seq_length) % 2 == 0; // check direction

    if (idx < size && do_work && (idx + offset) < size) {
        if (going_up) {
            if (arr[idx] > arr[idx + offset])
                swap(arr + idx, arr + idx + offset);
        }
        else {
            if (arr[idx] < arr[idx + offset])
                swap(arr + idx, arr + idx + offset);
        }
    }
}
void bitonic_sort_gpu(int *d_arr, int n) {
    // calculating number of steps log2(n)
    int num_steps = (int)ceil(log((double)n) / log(2.0));
    int blocks = (n + THREADS_PER_BLOCK - 1) / THREADS_PER_BLOCK;
    int threads = THREADS_PER_BLOCK;
    
    // here is nested loops for bitonic sort stages
    for (int step = 1; step <= num_steps; step++) {
        for (int stage = 1; stage <= step; stage++) {
            bitonicSort<<<blocks, threads>>>(d_arr, n, step, stage);
            cudaError_t err = cudaGetLastError();
            if (err != cudaSuccess) {
                printf("CUDA kernel error: %s\n", cudaGetErrorString(err));
            }
            cudaDeviceSynchronize();
        }
    }
}


// checking if array is sorted
int is_sorted(int *arr, int n) {

    for (int i = 0; i < n - 1; i++) {
        if (arr[i] > arr[i + 1]) return 0; // not sorted
    }
    return 1; // if it is sorted
}

//  random numbers in array
void initialize_array(int *arr, int n) {


    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 10000; // random between 0-9999
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <array_size_power_of_2>\n", argv[0]);
        return 1;
    }
    
    int power = atoi(argv[1]);
    int n = 1 << power; // calculate array size
    
    printf("Parallel Bitonic Sort (GPU - CUDA)\n");

    printf("Array size: 2^%d = %d\n", power, n);
    


    // allocate host memory
    int *host_array = (int*)malloc(n * sizeof(int));
    if (!host_array) {
        printf("Host memory allocation failed\n");
        return 1;
    }
    
    srand(42); // seed for random
    initialize_array(host_array, n);
    
    // allocate gpu memory
    int *device_array;
    cudaMalloc(&device_array, n * sizeof(int));
    
    // timing the gpu sorting when I was looking around I saw a cuda method but did not understand how to implement it so I decidd to stick with something more familiar. 
    clock_t start = clock();
    cudaMemcpy(device_array, host_array, n * sizeof(int), cudaMemcpyHostToDevice);
    bitonic_sort_gpu(device_array, n);
    cudaMemcpy(host_array, device_array, n * sizeof(int), cudaMemcpyDeviceToHost);
    cudaDeviceSynchronize();
    clock_t end = clock();

    
    double elapsed_time = (double)(end - start) / CLOCKS_PER_SEC;
    


    if (is_sorted(host_array, n)) {
        printf("Sorting verified: SUCCESS\n");
    } else {
        printf("Sorting verified: FAILED\n");
    }
    
    printf("Execution time: %.6f seconds\n", elapsed_time);
    

    // writing results to csv file
    FILE *fp = fopen("results/gpu_results.csv", "a");
    if (fp) {
        fprintf(fp, "%d,%.6f\n", power, elapsed_time); // the d and 6f are for formatting
        fclose(fp);
    }

    
    // freeing up the memory
    cudaFree(device_array);
    free(host_array);
    return 0;
}
