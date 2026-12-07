/* fire-mutex.c - PREVIEW of next week's idea (not required by the lab):
 * the same four threads, but the read-add-write is done while holding a lock,
 * so only one thread at a time can be inside it.
 * Build: gcc -Wall -Wextra -pthread -o fire-mutex fire-mutex.c
 */
#include <stdio.h>
#include <pthread.h>

#define N 1000000
#define NTHREADS 4

long counter = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void *work(void *arg) {
    (void)arg;
    for (int i = 0; i < N; i++) {
        pthread_mutex_lock(&lock);
        counter++;              /* now a critical section */
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(void) {
    pthread_t t[NTHREADS];
    for (long i = 0; i < NTHREADS; i++)
        pthread_create(&t[i], NULL, work, (void *)(i + 1));
    for (int i = 0; i < NTHREADS; i++)
        pthread_join(t[i], NULL);
    printf("expected: %d\n", NTHREADS * N);
    printf("counter: %ld (no lost updates)\n", counter);
    return 0;
}
