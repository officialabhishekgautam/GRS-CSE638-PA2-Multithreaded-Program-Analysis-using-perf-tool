
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

#define arraySize 10000000  // 10 million elements
#define loopTimes 100

typedef struct {
    int thread_id;
    int threadCount;
    long* mainArr;
    long sum;
} ThreadData;

void* processArr(void* arg) {
    ThreadData* data=(ThreadData*)arg;
    int chunkSize=arraySize/data->threadCount;
    int start=data->thread_id*chunkSize;
    int end=(data->thread_id==data->threadCount - 1) ? 
              arraySize : start + chunkSize;
    
    long tempSum = 0;
    
    // traversing array and differnt pattern
    for (int iter=0; iter<loopTimes; iter++) {
        
        for (int i=start; i<end; i++) {
            tempSum+=data->mainArr[i]*3;
            data->mainArr[i]=tempSum%100;
        }
        
        for (int i=end-1; i>=start; i--) {
            tempSum+=data->mainArr[i]*7;
            data->mainArr[i]=tempSum%100;
        }
        
        // accesing in random patters
        for (int i=0; i<1000; i++) {
            int Index=start+(rand()%(end-start));
            tempSum+=data->mainArr[Index];
            data->mainArr[Index]=tempSum%100;
        }
    }
    
    data->sum=tempSum;
    return(NULL);
}

int main(int argc, char* argv[]) {
    if(argc!=2) {
        printf("Using %s <threadCount>\n", argv[0]);
        return(1);
    }

    int threadCount=atoi(argv[1]);
    if (threadCount<=0) {
        printf("No. of threads must be positive in any case\n");
        return(1);
    }

    // Allocating the main array
    long* mainArr=malloc(arraySize*sizeof(long));
    for (int i=0; i<arraySize; i++) {
        mainArr[i]=i%100;
    }

    // Initializing thread arrays here
    pthread_t* threads=malloc(threadCount*sizeof(pthread_t));
    ThreadData* threadD=malloc(threadCount * sizeof(ThreadData));

    // start
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i=0; i<threadCount; i++) {
        threadD[i].thread_id=i;
        threadD[i].threadCount=threadCount;
        threadD[i].mainArr=mainArr;
        threadD[i].sum=0;
        pthread_create(&threads[i], NULL, processArr, &threadD[i]);
    }

    long sumTotal=0;
    for (int i=0; i<threadCount; i++) {
        pthread_join(threads[i], NULL);
        sumTotal+=threadD[i].sum;
    }

    // end
    clock_gettime(CLOCK_MONOTONIC, &end);
    double timeSpend=(end.tv_sec-start.tv_sec) +
                       (end.tv_nsec-start.tv_nsec)/1e9;

    printf("Final checksum is: %ld\n", sumTotal);
    printf("Total Time taken is: %.4f seconds\n", timeSpend);

    free(mainArr);
    free(threads);
    free(threadD);
    return 0;
}