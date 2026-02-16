#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

#define Buffer 8192
#define cyclesNum 1000


typedef struct{
    int threadId;
    int cycles;
    pthread_mutex_t *mutex; //for file access
} IOThreadParams;

// IO cycle, read and write
void cycleIO(int tid, int cycle, pthread_mutex_t *mutex) {
    
    const char *srcF=(cycle%2==0) ? "input.txt" : "output.txt";
    const char *destF=(cycle%2==0) ? "output.txt" : "input.txt";

    // allocating buffers for reading
    char *readBuffer=malloc(Buffer);
    if(!readBuffer){
        perror("Failed to alloc readBuffer");
        return;
    }
    memset(readBuffer, 0, Buffer);

    pthread_mutex_lock(mutex);

    // opening src for read
    FILE *src=fopen(srcF, "r");
    if(src==NULL){
        fprintf(stderr, "Thread %d: Not able to open %s for read stuff\n", tid, srcF);
        pthread_mutex_unlock(mutex);
        free(readBuffer);
        return;
    }
    size_t nRead=fread(readBuffer, 1, Buffer-1, src);
    readBuffer[nRead]='\0';
    fclose(src);

    char *newContent=malloc(Buffer*2);
    if (!newContent) {
        perror("Failed to alloc newContent on readiing");
        pthread_mutex_unlock(mutex);
        free(readBuffer);
        return;
    }
    memset(newContent, 0, Buffer*2);
    snprintf(newContent, Buffer*2, "Iter Cycle %d: %s", cycle, readBuffer);

    // opeing Output file for writing new stuff
    FILE *dst=fopen(destF, "w");
    if(dst==NULL){
        fprintf(stderr, "Thread %d: Not able to open %s for write stuff\n", tid, destF);
        pthread_mutex_unlock(mutex);
        free(readBuffer);
        free(newContent);
        return;
    }
    fwrite(newContent, 1, strlen(newContent), dst);
    fclose(dst);
    pthread_mutex_unlock(mutex);
    free(readBuffer);
    free(newContent);

    // delay for I/O latency.
    usleep(5000);
}

void *io_thread_func(void *arg) {
    IOThreadParams *params=(IOThreadParams *) arg;
    for (int i=0; i<params->cycles; i++) {
        cycleIO(params->threadId, i, params->mutex);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if(argc!=2) {
        fprintf(stderr, "Using: %s <num_threads>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    int numThreads=atoi(argv[1]);
    if(numThreads<=0) {
        fprintf(stderr, "No. of threads must be positive.\n");
        return EXIT_FAILURE;
    }
    
    FILE *fptr=fopen("input.txt", "w");
    if (fptr==NULL) {
        perror("Issue creating input.txt");
        return EXIT_FAILURE;
    }
    
    const char *loremIpsum = "Lorem Ipsum is simply dummy text of the printing and typesetting industry. Lorem Ipsum has been the industry's standard dummy text ever since the 1500s, when an unknown printer took a galley of type and scrambled it to make a type specimen book. It has survived not only five centuries, but also the leap into electronic typesetting, remaining essentially unchanged. It was popularised in the 1960s with the release of Letraset sheets containing Lorem Ipsum passages, and more recently with desktop publishing software like Aldus PageMaker including versions of Lorem Ipsum.It is a long established fact that a reader will be distracted by the readable content of a page when looking at its layout. The point of using Lorem Ipsum is that it has a more-or-less normal distribution of letters, as opposed to using 'Content here, content here', making it look like readable English. Many desktop publishing packages and web page editors now use Lorem Ipsum as their default model text, and a search for 'lorem ipsum' will uncover many web sites still in their infancy. Various versions have evolved over the years, sometimes by accident, sometimes on purpose (injected humour and the like).";
    fprintf(fptr, "%s\n", loremIpsum);
    fclose(fptr);
    
    fptr=fopen("output.txt", "w");
    if (fptr!=NULL) {
        fclose(fptr);
    }
    
    pthread_mutex_t ioMutex;
    pthread_mutex_init(&ioMutex, NULL);
    
    pthread_t *threads=malloc(numThreads*sizeof(pthread_t));
    IOThreadParams *params=malloc(numThreads*sizeof(IOThreadParams));
    if (!threads || !params) {
        perror("Memory allocation issue");
        return EXIT_FAILURE;
    }
    
    int baseCycles=cyclesNum/numThreads;
    int extraCycles=cyclesNum%numThreads;
    
    // start time
    struct timespec tStart, tEnd;
    clock_gettime(CLOCK_MONOTONIC, &tStart);
    
    for (int i=0; i<numThreads; i++) {
        params[i].threadId=i;
        params[i].cycles=baseCycles+(i < extraCycles ? 1 : 0);
        params[i].mutex=&ioMutex;
        pthread_create(&threads[i], NULL, io_thread_func, &params[i]);
    }
    
    for (int i = 0; i < numThreads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    // complete time.
    clock_gettime(CLOCK_MONOTONIC, &tEnd);
    double elapsed=(tEnd.tv_sec-tStart.tv_sec)+(tEnd.tv_nsec-tStart.tv_nsec)/1e9;
    printf("Completed %d total cycles for %d threads\n", cyclesNum, numThreads);
    printf("Total time taken: %.4f seconds\n", elapsed);
    
    pthread_mutex_destroy(&ioMutex);
    free(threads);
    free(params);
    return EXIT_SUCCESS;
}
