#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

int student_grade = 0;
pthread_mutex_t grade_mutex = PTHREAD_MUTEX_INITIALIZER;

void *linux_server_update(void *arg) {
    printf("[Linux Server]   Requesting lock for Student 1001...\n");
    pthread_mutex_lock(&grade_mutex);
    printf("[Linux Server]   Lock acquired. Writing grade = 85...\n");
    sleep(1);
    student_grade = 85;
    printf("[Linux Server]   Grade = %d saved. Releasing lock.\n", student_grade);
    pthread_mutex_unlock(&grade_mutex);
    return NULL;
}

void *windows_server_update(void *arg) {
    printf("[Windows Server] Requesting lock for Student 1001...\n");
    pthread_mutex_lock(&grade_mutex);
    printf("[Windows Server] Lock acquired. Writing grade = 90...\n");
    sleep(1);
    student_grade = 90;
    printf("[Windows Server] Grade = %d saved. Releasing lock.\n", student_grade);
    pthread_mutex_unlock(&grade_mutex);
    return NULL;
}

int main() {
    pthread_t t1, t2;
    printf("\n=== NEMIS - MUTEX LOCK ===\n");
    printf("Without mutex: race condition causes wrong grade to be saved.\n");
    printf("With mutex   : only one server writes at a time.\n\n");

    pthread_create(&t1, NULL, linux_server_update,   NULL);
    pthread_create(&t2, NULL, windows_server_update, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("\nFinal grade in database: %d\n", student_grade);
    printf("Mutex prevented race condition successfully.\n");
    pthread_mutex_destroy(&grade_mutex);
    return 0;
}
