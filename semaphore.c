#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

sem_t db_semaphore;

void *fetch_exam_result(void *arg) {
    int student_id = *(int *)arg;
    free(arg);
    printf("[Student %d] Requesting DB connection...\n", student_id);
    sem_wait(&db_semaphore);   // Blocks if 3 connections already active
    printf("[Student %d] Connection granted. Reading result...\n", student_id);
    sleep(1);
    printf("[Student %d] Done. Releasing connection.\n", student_id);
    sem_post(&db_semaphore);   // Free up slot for next waiting student
    return NULL;
}

int main() {
    int max_connections = 3;
    int total_students  = 6;
    printf("\n=== NEMIS - SEMAPHORE ===\n");
    printf("Max DB connections: %d | Students requesting: %d\n", max_connections, total_students);
    printf("Students 4,5,6 will WAIT until a slot is freed.\n\n");

    sem_init(&db_semaphore, 0, max_connections);

    pthread_t threads[10];
    for (int i = 0; i < total_students; i++) {
        int *sid = malloc(sizeof(int));
        *sid = 1001 + i;
        pthread_create(&threads[i], NULL, fetch_exam_result, sid);
    }
    for (int i = 0; i < total_students; i++) pthread_join(threads[i], NULL);

    printf("\nAll %d result requests done. No connection exhaustion.\n", total_students);
    sem_destroy(&db_semaphore);
    return 0;
}
