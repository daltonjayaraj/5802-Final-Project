#include <stdio.h>
#include <stdlib.h>
#include <pthread.h> // for threading
#include <time.h> // for timing

// structure to pass arguments to threads
typedef struct {
    int *array_to_sort;
    int start_index;
    int num_elements;
    int sort_direction; // 1 for ascending, 0 for descending
    int current_depth;
    int max_thread_depth;
} thread_args_t;



// swap if needed based on direction
void compare_and_swap(int *array_to_sort, int index_i, int index_j, int sort_direction) {
    // here we checking if the direction match with comparison result if they match then we need to swap the values around
    if (sort_direction == (array_to_sort[index_i] > array_to_sort[index_j])) {
        int temp_value = array_to_sort[index_i]; 
        array_to_sort[index_i] = array_to_sort[index_j]; 
        array_to_sort[index_j] = temp_value; 
    }
}




// merge bitonic sequence sequentially
void bitonic_merge_seq(int *array_to_sort, int start_index, int num_elements, int sort_direction) {
    if (num_elements > 1) { // only merge if we have more than one element otherwise nothing to merge
        int half_size = num_elements / 2; // divide by 2 to get the half because bitonic needs pairs then loop through first half and compare with second half elements
        for (int loop_index = start_index; loop_index < start_index + half_size; loop_index++) {
            // comparing element with its partner which is halfsize away from it
            compare_and_swap(array_to_sort, loop_index, loop_index + half_size, sort_direction);
        }
        // here i recursively merge the two halves that we just compared
        bitonic_merge_seq(array_to_sort, start_index, half_size, sort_direction);
        bitonic_merge_seq(array_to_sort, start_index + half_size, half_size, sort_direction);
    }
}




// sequential bitonic sort for smaller chunks
void bitonic_sort_seq(int *array_to_sort, int start_index, int num_elements, int sort_direction) {
    if (num_elements > 1) { // need more than 1 element to sort the split in half
        int half_size = num_elements / 2; 
        // sort first half in ascending order 
        bitonic_sort_seq(array_to_sort, start_index, half_size, 1);
        // sort second half in backwards order
        bitonic_sort_seq(array_to_sort, start_index + half_size, half_size, 0);
        // now we can merge them
        bitonic_merge_seq(array_to_sort, start_index, num_elements, sort_direction);
    }
}

// here is the function for the parallel sort 
void* bitonic_sort_thread(void *arguments) {
    // casting the void pointer back to our struct type so we can use it
    thread_args_t *thread_arguments = (thread_args_t*)arguments;
    
    if (thread_arguments->num_elements > 1) { // cant sort if only one or zero elements
        int half_size = thread_arguments->num_elements / 2; // divide by 2 for splitting
        

        // create threads if we haven't reached max depth this is important because we dont want to create too many threads which slow things down
        if (thread_arguments->current_depth < thread_arguments->max_thread_depth) {
            pthread_t thread1, thread2; // declaring two thread variables to hold our thread then setting up arguments for first thread - it will sort first half ascending
            thread_args_t thread1_args = {thread_arguments->array_to_sort, thread_arguments->start_index, half_size, 1, thread_arguments->current_depth + 1, thread_arguments->max_thread_depth};
            // setting up arguments for second thread so it will sort second half descending
            thread_args_t thread2_args = {thread_arguments->array_to_sort, thread_arguments->start_index + half_size, half_size, 0, thread_arguments->current_depth + 1, thread_arguments->max_thread_depth};

            // creating the first thread and passing it our function and arguments
            pthread_create(&thread1, NULL, bitonic_sort_thread, &thread1_args);
            pthread_create(&thread2, NULL, bitonic_sort_thread, &thread2_args);// second
            
            // wait for first thread 
            pthread_join(thread1, NULL);
            pthread_join(thread2, NULL);

        } else {
            // if max depth then just do sequential sorting instead of making more threads because that would be inefficient based on what ive looked up
            bitonic_sort_seq(thread_arguments->array_to_sort, thread_arguments->start_index, half_size, 1);
            bitonic_sort_seq(thread_arguments->array_to_sort, thread_arguments->start_index + half_size, half_size, 0);
        }
        
        // after both halves are sorted then merge them together
        bitonic_merge_seq(thread_arguments->array_to_sort, thread_arguments->start_index, thread_arguments->num_elements, thread_arguments->sort_direction);
    }
    
    return NULL; 
}



void bitonic_sort_parallel(int *array_to_sort, int array_size, int num_threads) {
    // calculate max depth based on number of threads we need to figure out how deep the recursion can go with threads
    int max_thread_depth = 0;
    int temp_threads = num_threads; // copy num_threads so we dont modify original then we keep dividing by 2 until we reach 1 to count how many levels we can parallelize
    while (temp_threads > 1) {
        max_thread_depth++; // increment counter
        temp_threads /= 2; 
    }
    
    // setup initial arguments
    thread_args_t initial_args = {array_to_sort, 0, array_size, 1, 0, max_thread_depth};
    // calling our thread function
    bitonic_sort_thread(&initial_args);
}



int is_sorted(int *array_to_check, int array_size) {
    // go through each element and check if its less than or equal to next one
    for (int i = 0; i < array_size - 1; i++) { // if current element is bigger than next one then array is not sorted
        if (array_to_check[i] > array_to_check[i + 1]) return 0; // 0 means false
    }
    return 1; 
}



void initialize_array(int *array_to_init, int array_size) {
    // filling array with random numbers
    for (int i = 0; i < array_size; i++) {
        array_to_init[i] = rand() % 10000;
    }
}








int main(int argc, char *argv[]) {
    // check
    if (argc != 3) {
        printf("Usage: %s <array_size_power_of_2> <num_threads>\n", argv[0]);
        return 1; 
    }
    
    // string to integers
    int power_of_two = atoi(argv[1]); // the power
    int number_of_threads = atoi(argv[2]); //  thread count
    int total_array_size = 1 << power_of_two; // bit shift left is same as 2nd power which we also learned in digital logic
    
    // printing 
    printf("Parallel Bitonic Sort (CPU - Pthreads)\n");
    printf("Array size: 2^%d = %d\n", power_of_two, total_array_size);
    printf("Number of threads: %d\n", number_of_threads);
    
    // allocate memory 
    int *my_array = (int*)malloc(total_array_size * sizeof(int));
    if (!my_array) { // checking for issues
        printf("Memory allocation failed\n");
        return 1;
    }
    
    srand(42); // same seed for consistency 
    initialize_array(my_array, total_array_size); // fill array
    
    // timing the parallel sort
    clock_t start_clock = clock(); 
    bitonic_sort_parallel(my_array, total_array_size, number_of_threads); 
    clock_t end_clock = clock(); 
    
    // calculate time
    double elapsed_time = (double)(end_clock - start_clock) / CLOCKS_PER_SEC;
    
    // checking if it is prooperly sorted
    if (is_sorted(my_array, total_array_size)) {
        printf("Sorting verified: SUCCESS\n");
    } else {
        printf("Sorting verified: FAILED\n");
    }
    
    // printugn time
    printf("Execution time: %.6f seconds\n", elapsed_time);
    


    
    free(my_array); // freeing the memory
    return 0; 
}
