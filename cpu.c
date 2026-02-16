
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

#define MatrixSize 500
#define ChunkSize 50

typedef struct { 
    int threadCount;
    int thread_id;
    double (*matrixOne)[MatrixSize];
    double (*matrixTwo)[MatrixSize];
    double (*res)[MatrixSize];
} ThreadData;

double multiplyFun(double varA, double varB) {
    // doing calculation
    double res=varA*varB;
    for (int i=0; i<5; i++) {
        res=res*0.999999+(varA+varB)*0.000001;
        res=res/(1.000001)+(varA-varB)*0.000001;
    }
    return(res);
}

void* muliplyMat(void* arg) {
    ThreadData* data=(ThreadData*)arg;
    int chunkPerThread=(MatrixSize/ChunkSize)/data->threadCount;
    int startB=data->thread_id*chunkPerThread;
    int endB=(data->thread_id==data->threadCount-1) ? 
                   (MatrixSize/ChunkSize):startB+chunkPerThread;

    // Processing each block of matrices
    for (int iBlock=startB; iBlock < endB; iBlock++) {
        for (int jBlock=0; jBlock<MatrixSize/ChunkSize; jBlock++) {
            for (int kBlock=0; kBlock<MatrixSize/ChunkSize; kBlock++) {
                // handling block 1 by 1
                for (int i=iBlock*ChunkSize; i<(iBlock+1)*ChunkSize; i++) {
                    for (int j=jBlock*ChunkSize; j<(jBlock+1)*ChunkSize; j++) {
                        double sum=0;
                        for (int k=kBlock*ChunkSize; k<(kBlock+1)*ChunkSize; k++) {
                            sum+=multiplyFun(data->matrixOne[i][k], data->matrixTwo[k][j]);
                        }
                        data->res[i][j]+=sum;
                    }
                }
            }
        }
    }
    return(NULL);
}

int main(int argc, char* argv[]) {
    if(argc!=2){
        printf("Usage %s <threadCount>\n", argv[0]);
        return 1;
    }

    int threadCount=atoi(argv[1]);
    if(threadCount<=0){
        printf("No. of threads must be positive in any case\n");
        return(1);
    }

    // allocating matrices
    double (*matrixOne)[MatrixSize]=malloc(MatrixSize*MatrixSize*sizeof(double));
    double (*matrixTwo)[MatrixSize]=malloc(MatrixSize*MatrixSize*sizeof(double));
    double (*res)[MatrixSize]=malloc(MatrixSize*MatrixSize*sizeof(double));

    // Initializing some value to matrices
    for (int i=0; i<MatrixSize; i++) {
        for (int j=0; j<MatrixSize; j++) {
            matrixOne[i][j]=(i+j)*0.1;
            matrixTwo[i][j]=(i-j)*0.2;
            res[i][j]=0;
        }
    }

    // Initializing thread arrays
    pthread_t* threads=malloc(threadCount*sizeof(pthread_t));
    ThreadData* thread_data=malloc(threadCount*sizeof(ThreadData));

    // Recording start time
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Creating threads
    for(int i=0; i<threadCount; i++) {
        thread_data[i].thread_id=i;
        thread_data[i].threadCount=threadCount;
        thread_data[i].matrixOne=matrixOne;
        thread_data[i].matrixTwo=matrixTwo;
        thread_data[i].res=res;
        pthread_create(&threads[i], NULL, muliplyMat, &thread_data[i]);
    }

    // Joining threads
    for(int i=0; i<threadCount; i++) {
        pthread_join(threads[i], NULL);
    }

    // Recording end time here
    clock_gettime(CLOCK_MONOTONIC, &end);
    double timeSpend=(end.tv_sec-start.tv_sec) +
                       (end.tv_nsec-start.tv_nsec)/1e9;

    // check sum for verifying fir every thread countb in case of any incinsitency
    double checkSum=0;
    for(int i=0; i<MatrixSize; i++){
        for(int j=0; j<MatrixSize; j++){
            checkSum+=res[i][j];
        }
    }

    printf("Matrix size is: %dx%d\n", MatrixSize, MatrixSize);
    printf("checkSum for verification: %.2f\n", checkSum);
    printf("Total Time taken: %.4f seconds\n", timeSpend);

    // Cleaningup to handle memory bound properly
    free(matrixOne);
    free(matrixTwo);
    free(res);
    free(threads);
    free(thread_data);
    return 0;
}