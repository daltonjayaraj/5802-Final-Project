#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <math.h>

//here is the compare and swap algo for the sequential code.    
void compare_and_swap(int *arr, int i, int j, int direction) {
    if (direction == (arr[i] > arr[j])) {
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}



//here i decided to do some sequential code... 
void bitonic_merge(int *arr, int low, int count, int direction) {
    if (count > 1) {
        int k = count / 2;
        for (int i = low; i < low + k; i++) {
            compare_and_swap(arr, i, i + k, direction);
        }
        bitonic_merge(arr, low, k, direction);
        bitonic_merge(arr, low + k, k, direction);
    }
}




//here is the recursive bitonic sort function
void bitonic_sort_recursive(int *arr, int low, int count, int direction) {
    if (count > 1) {
        int k = count / 2;
        bitonic_sort_recursive(arr, low, k, 1);
        bitonic_sort_recursive(arr, low + k, k, 0);
        bitonic_merge(arr, low, count, direction);
    }
}

//here is the main bitonic sort function
void bitonic_sort(int *arr, int n) {
    bitonic_sort_recursive(arr, 0, n, 1);
}

//this is the function to get the current time
double get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec * 1e-6;
}



//this function will check if the array is sorted
int is_sorted(int *arr, int n) {
    for (int i = 0; i < n - 1; i++) {
        if (arr[i] > arr[i + 1]) return 0;
    }
    return 1;
}



//it will initialize the array with random values
void initialize_array(int *arr, int n) {
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 10000;
    }
}








//main function
int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <array_size_power_of_2>\n", argv[0]);
        return 1;
    }
    //gets the size of the array from command line argument
    int power = atoi(argv[1]);
    int n = 1 << power;
    
    printf("Sequential Bitonic Sort\n");
    printf("Array size: 2^%d = %d\n", power, n);
    //allocating memory for the array
    int *arr = (int*)malloc(n * sizeof(int));
    if (!arr) {
        printf("Memory allocation failed\n");
        return 1;
    }
    
    srand(42);
    initialize_array(arr, n);
    //measuring the execution time
    double start_time = get_time();
    bitonic_sort(arr, n);
    double end_time = get_time();
    
    double elapsed_time = end_time - start_time;
    
    if (is_sorted(arr, n)) {
        printf("Sorting verified: SUCCESS\n");
    } else {
        printf("Sorting verified: FAILED\n");
    }
    
    printf("Execution time: %.6f seconds\n", elapsed_time); // time with the formating .6f
    
    free(arr);
    return 0;
}
