#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#define MAX_MACHINES 30
#define LOG_FILE "log.txt"

// Structure for a hot dog
typedef struct {
    int hot_dog_id;
    char making_machine_id[10];
} HotDog;

// Circular buffer structure
typedef struct {
    HotDog *buffer;
    int capacity;
    int size;
    int front;
    int rear;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} HotDogPool;

// Global variables
HotDogPool pool;
int N;  // Number of hot dogs to make
int S;  // Number of slots in pool
int M;  // Number of making machines
int P;  // Number of packing machines

int hot_dogs_made = 0;
int hot_dogs_packed = 0;
int next_hot_dog_id = 1;

pthread_mutex_t log_mutex;
pthread_mutex_t counter_mutex;
pthread_mutex_t made_counter_mutex;
pthread_mutex_t packed_counter_mutex;

int made_count[MAX_MACHINES + 1] = {0};  // Index 0 unused, 1-M for making machines
int packed_count[MAX_MACHINES + 1] = {0}; // Index 0 unused, 1-P for packing machines

// Work simulation function
void do_work(int n) {
    for (int i = 0; i < n; i++) {
        long m = 300000000L;
        while (m > 0) m--;
    }
}

// Initialize the hot dog pool
void init_pool(HotDogPool *p, int capacity) {
    p->buffer = (HotDog *)malloc(capacity * sizeof(HotDog));
    p->capacity = capacity;
    p->size = 0;
    p->front = 0;
    p->rear = 0;
    pthread_mutex_init(&p->mutex, NULL);
    pthread_cond_init(&p->not_full, NULL);
    pthread_cond_init(&p->not_empty, NULL);
}

// Add hot dog to pool (making machine calls this)
void add_to_pool(HotDogPool *p, HotDog hotdog) {
    pthread_mutex_lock(&p->mutex);
    
    // Wait until there's space in the pool
    while (p->size >= p->capacity) {
        pthread_cond_wait(&p->not_full, &p->mutex);
    }
    
    // Add hot dog to the rear
    p->buffer[p->rear] = hotdog;
    p->rear = (p->rear + 1) % p->capacity;
    p->size++;
    
    pthread_cond_signal(&p->not_empty);
    pthread_mutex_unlock(&p->mutex);
}

// Remove hot dog from pool (packing machine calls this)
HotDog remove_from_pool(HotDogPool *p) {
    pthread_mutex_lock(&p->mutex);
    
    // Wait until there's a hot dog in the pool
    while (p->size == 0) {
        pthread_cond_wait(&p->not_empty, &p->mutex);
    }
    
    // Remove hot dog from the front
    HotDog hotdog = p->buffer[p->front];
    p->front = (p->front + 1) % p->capacity;
    p->size--;
    
    pthread_cond_signal(&p->not_full);
    pthread_mutex_unlock(&p->mutex);
    
    return hotdog;
}

// Write to log file (thread-safe)
void write_log(const char *message) {
    pthread_mutex_lock(&log_mutex);
    FILE *fp = fopen(LOG_FILE, "a");
    if (fp) {
        fprintf(fp, "%s\n", message);
        fclose(fp);
    }
    pthread_mutex_unlock(&log_mutex);
}

// Making machine thread function
void *making_machine(void *arg) {
    int machine_id = *(int *)arg;
    char machine_id_str[10];
    sprintf(machine_id_str, "m%d", machine_id);
    
    while (1) {
        // Check if we've made enough hot dogs
        pthread_mutex_lock(&counter_mutex);
        if (hot_dogs_made >= N) {
            pthread_mutex_unlock(&counter_mutex);
            break;
        }
        int current_id = next_hot_dog_id++;
        hot_dogs_made++;
        pthread_mutex_unlock(&counter_mutex);
        
        // Make hot dog (4 units of time)
        do_work(4);
        
        // Create hot dog
        HotDog hotdog;
        hotdog.hot_dog_id = current_id;
        strcpy(hotdog.making_machine_id, machine_id_str);
        
        // Send to pool (1 unit of time)
        do_work(1);
        
        // Add to pool
        add_to_pool(&pool, hotdog);
        
        // Log the action
        char log_msg[100];
        sprintf(log_msg, "%s puts %d", machine_id_str, current_id);
        write_log(log_msg);
        
        // Update made count
        pthread_mutex_lock(&made_counter_mutex);
        made_count[machine_id]++;
        pthread_mutex_unlock(&made_counter_mutex);
    }
    
    return NULL;
}

// Packing machine thread function
void *packing_machine(void *arg) {
    int machine_id = *(int *)arg;
    char machine_id_str[10];
    sprintf(machine_id_str, "p%d", machine_id);
    
    while (1) {
        // Reserve a slot atomically (check and increment if we can pack)
        pthread_mutex_lock(&counter_mutex);
        if (hot_dogs_packed >= N) {
            pthread_mutex_unlock(&counter_mutex);
            break;
        }
        hot_dogs_packed++;
        pthread_mutex_unlock(&counter_mutex);
        
        // Take hot dog from pool (1 unit of time)
        do_work(1);
        HotDog hotdog = remove_from_pool(&pool);
        
        // Pack hot dog (2 units of time)
        do_work(2);
        
        // Log the action
        char log_msg[100];
        sprintf(log_msg, "%s gets %d from %s", machine_id_str, hotdog.hot_dog_id, hotdog.making_machine_id);
        write_log(log_msg);
        
        // Update packed count
        pthread_mutex_lock(&packed_counter_mutex);
        packed_count[machine_id]++;
        pthread_mutex_unlock(&packed_counter_mutex);
    }
    
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <N> <S> <M> <P>\n", argv[0]);
        fprintf(stderr, "  N: number of hot dogs to make\n");
        fprintf(stderr, "  S: number of slots in hot dog pool\n");
        fprintf(stderr, "  M: number of making machines\n");
        fprintf(stderr, "  P: number of packing machines\n");
        return 1;
    }
    
    N = atoi(argv[1]);
    S = atoi(argv[2]);
    M = atoi(argv[3]);
    P = atoi(argv[4]);
    
    if (M < 1 || M > MAX_MACHINES || P < 1 || P > MAX_MACHINES) {
        fprintf(stderr, "Error: M and P must be between 1 and %d\n", MAX_MACHINES);
        return 1;
    }
    
    if (S >= N) {
        fprintf(stderr, "Error: S must be less than N\n");
        return 1;
    }
    
    // Initialize log file
    FILE *fp = fopen(LOG_FILE, "w");
    if (fp) {
        fprintf(fp, "order:%d\n", N);
        fprintf(fp, "capacity:%d\n", S);
        fprintf(fp, "making machines:%d\n", M);
        fprintf(fp, "packing machines:%d\n", P);
        fprintf(fp, "-----\n");
        fclose(fp);
    }
    
    // Initialize mutexes and condition variables
    pthread_mutex_init(&log_mutex, NULL);
    pthread_mutex_init(&counter_mutex, NULL);
    pthread_mutex_init(&made_counter_mutex, NULL);
    pthread_mutex_init(&packed_counter_mutex, NULL);
    
    // Initialize pool
    init_pool(&pool, S);
    
    // Create making machine threads
    pthread_t making_threads[MAX_MACHINES];
    int making_ids[MAX_MACHINES];
    for (int i = 0; i < M; i++) {
        making_ids[i] = i + 1;
        pthread_create(&making_threads[i], NULL, making_machine, &making_ids[i]);
    }
    
    // Create packing machine threads
    pthread_t packing_threads[MAX_MACHINES];
    int packing_ids[MAX_MACHINES];
    for (int i = 0; i < P; i++) {
        packing_ids[i] = i + 1;
        pthread_create(&packing_threads[i], NULL, packing_machine, &packing_ids[i]);
    }
    
    // Wait for all making machines to finish
    for (int i = 0; i < M; i++) {
        pthread_join(making_threads[i], NULL);
    }
    
    // Wait for all packing machines to finish
    for (int i = 0; i < P; i++) {
        pthread_join(packing_threads[i], NULL);
    }
    
    // Write summary to log file
    fp = fopen(LOG_FILE, "a");
    if (fp) {
        fprintf(fp, "-----\n");
        fprintf(fp, "summary:\n");
        for (int i = 1; i <= M; i++) {
            fprintf(fp, "m%d made %d\n", i, made_count[i]);
        }
        for (int i = 1; i <= P; i++) {
            fprintf(fp, "p%d packed %d\n", i, packed_count[i]);
        }
        fclose(fp);
    }
    
    // Cleanup
    free(pool.buffer);
    pthread_mutex_destroy(&pool.mutex);
    pthread_cond_destroy(&pool.not_full);
    pthread_cond_destroy(&pool.not_empty);
    pthread_mutex_destroy(&log_mutex);
    pthread_mutex_destroy(&counter_mutex);
    pthread_mutex_destroy(&made_counter_mutex);
    pthread_mutex_destroy(&packed_counter_mutex);
    
    return 0;
}

