/* fire4.c - Part 2: the same race with FOUR threads (still no lock).
 * Build: gcc -Wall -Wextra -pthread -o fire4 fire4.c   Run: ./fire4
 */
#include <stdio.h>
#include <pthread.h>

#define N 1000000
#define NTHREADS 4

long counter = 0;               /* one variable, shared by all four threads */

void *work(void *arg) {
    long id = (long)arg;
    printf("thread %ld sees counter = %ld\n", id, counter);
    for (int i = 0; i < N; i++)
        counter++;              /* NOT atomic: read, add, write */
    return NULL;
}

int main(void) {
    pthread_t t[NTHREADS];
    for (long i = 0; i < NTHREADS; i++)
        pthread_create(&t[i], NULL, work, (void *)(i + 1));
    for (int i = 0; i < NTHREADS; i++)
        pthread_join(t[i], NULL);
    printf("expected: %d\n", NTHREADS * N);
    printf("counter: %ld (lost updates: %ld)\n", counter,
           (long)NTHREADS * N - counter);
    return 0;
}
