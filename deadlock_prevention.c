#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

// Two table locks - must ALWAYS be acquired in this fixed order:
//   STEP 1: student_lock    STEP 2: exam_lock
pthread_mutex_t student_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t exam_lock    = PTHREAD_MUTEX_INITIALIZER;

void *update_records(void *arg) {
    int id = *(int *)arg;
    free(arg);

    printf("[Thread %d] Requesting student_lock (Step 1)...\n", id);
    pthread_mutex_lock(&student_lock);
    printf("[Thread %d] student_lock acquired.\n", id);
    sleep(1);

    printf("[Thread %d] Requesting exam_lock (Step 2)...\n", id);
    pthread_mutex_lock(&exam_lock);
    printf("[Thread %d] exam_lock acquired. Updating both tables...\n", id);
    sleep(1);

    pthread_mutex_unlock(&exam_lock);
    printf("[Thread %d] exam_lock released.\n", id);
    pthread_mutex_unlock(&student_lock);
    printf("[Thread %d] student_lock released. Done.\n\n", id);

    return NULL;
}

int main() {
    pthread_t t1, t2;
    printf("\n=== NEMIS - DEADLOCK PREVENTION (Lock Ordering) ===\n");
    printf("Rule: ALL threads must always acquire student_lock BEFORE exam_lock.\n");
    printf("This removes circular waiting. Deadlock becomes impossible.\n\n");

    int *id1 = malloc(sizeof(int)); *id1 = 1;
    int *id2 = malloc(sizeof(int)); *id2 = 2;

    pthread_create(&t1, NULL, update_records, id1);
    pthread_create(&t2, NULL, update_records, id2);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Both threads done. No deadlock. Lock ordering enforced.\n");
    pthread_mutex_destroy(&student_lock);
    pthread_mutex_destroy(&exam_lock);
    return 0;
}
