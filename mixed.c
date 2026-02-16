#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#define arrayNum 10
#define ArrSize 10
#define loopCount 10

typedef struct {
    int thread_id;
    int threadNum;
    pthread_mutex_t* mutexF;
    int arrPerThread;
} ThreadData;

int AscendingCheck(const void* varA, const void* varB) {
    int valA=*(const int*)varA;
    int valB=*(const int*)varB;
    return (valA>valB)-(valA<valB);
}

int DescendingCheck(const void* varA, const void* varB) {
    int valA=*(const int*)varA;
    int valB=*(const int*)varB;
    return (valA<valB)-(valA>valB);
}

// CPU workload
void processArr(int* arr, int size) {
    for (int i=0; i<size; i++) {
        // calculation
        int val=arr[i];
        for (int j=0; j<100; j++) {
            val=(val*17+13)%1000000007;
        }
        arr[i]=val%10000;
    }
}

void* processArrays(void* arg) {
    ThreadData* data=(ThreadData*)arg;
    int* buffer=malloc(ArrSize*sizeof(int));
    
    for (int iter=0; iter<loopCount; iter++) {
        pthread_mutex_lock(data->mutexF);
        
        // read file1 > sort ascending > write in file2
        FILE* input=fopen("file1.txt", "r");
        FILE* output=fopen("file2.txt", "w");
        
        if(input && output) {
            for(int i=0; i<arrayNum; i++) {

                for(int j=0; j<ArrSize; j++) {
                    fscanf(input, "%d", &buffer[j]);
                }
                
                // sort
                processArr(buffer, ArrSize);
                qsort(buffer, ArrSize, sizeof(int), AscendingCheck);
                
                for (int j = 0; j < ArrSize; j++) {
                    fprintf(output, "%d ", buffer[j]);
                }
                fprintf(output, "\n");
            }
            fclose(input);
            fclose(output);
        }
        
        // Read file2 > sort descending > write to file1 now
        input=fopen("file2.txt", "r");
        output=fopen("file1.txt", "w");
        
        if(input && output) {
            for(int i=0; i<arrayNum; i++) {
                
                for (int j=0; j<ArrSize; j++) {
                    fscanf(input, "%d", &buffer[j]);
                }
                
                processArr(buffer, ArrSize);
                qsort(buffer, ArrSize, sizeof(int), DescendingCheck);
                
                for (int j = 0; j < ArrSize; j++) {
                    fprintf(output, "%d ", buffer[j]);
                }
                fprintf(output, "\n");
            }
            fclose(input);
            fclose(output);
        }
        
        pthread_mutex_unlock(data->mutexF);
    }
    
    free(buffer);
    return NULL;
}

int main(int argc, char* argv[]) {
    if(argc!=2) {
        printf("Using : %s <threadNum>\n", argv[0]);
        return 1;
    }

    int threadNum=atoi(argv[1]);
    if (threadNum<=0) {
        printf("No. of threads must be positive in any case\n");
        return 1;
    }

    pthread_mutex_t mutexF;
    pthread_mutex_init(&mutexF, NULL);

    pthread_t* threads=malloc(threadNum*sizeof(pthread_t));
    ThreadData* threadD=malloc(threadNum*sizeof(ThreadData));

    // start time
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i=0; i<threadNum; i++) {
        threadD[i].thread_id=i;
        threadD[i].threadNum=threadNum;
        threadD[i].mutexF=&mutexF;
        threadD[i].arrPerThread=arrayNum/threadNum;
        pthread_create(&threads[i], NULL, processArrays, &threadD[i]);
    }

    for (int i=0; i<threadNum; i++) {
        pthread_join(threads[i], NULL);
    }

    // end time
    clock_gettime(CLOCK_MONOTONIC, &end);
    double timeSpend=(end.tv_sec-start.tv_sec) +
                       (end.tv_nsec-start.tv_nsec)/1e9;

    printf("Processed %d arrays of size %d for %d loopCount\n", 
           arrayNum, ArrSize, loopCount);
    printf("Total time taken: %.4f seconds\n", timeSpend);
    
    pthread_mutex_destroy(&mutexF);
    free(threads);
    free(threadD);
    return 0;
}