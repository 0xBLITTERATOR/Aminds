/* PROTOTYPE (R0542 Gate 0, scratch): D12.1's compare with b.ne against b.hi, in the K image's S field state (pub < replayed): how often does the worker leave its wfe? */
#include <stdint.h>
#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <stdatomic.h>
static _Alignas(128) volatile uint64_t pub = 5;
static _Alignas(128) volatile uint64_t replayed = 7;   /* an S field replayed inline on core 0: replayed > pub */
static _Atomic int quit; static volatile uint64_t runs, wakes;
static void *worker_ne(void *a) {
  (void)a;
  for (;;) {
    uint64_t x1, x2;
    if (atomic_load(&quit)) return NULL;
    __asm__ volatile("ldar %0, [%1]" : "=r"(x2) : "r"(&replayed) : "memory");
    __asm__ volatile("ldaxr %0, [%1]" : "=r"(x1) : "r"(&pub) : "memory");
    if (x1 != x2) { runs++; continue; }                 /* b.ne run: the C function returns at once (r >= p) and the loop goes round */
    __asm__ volatile("wfe"); wakes++;
  }
}
static void *worker_hi(void *a) {
  (void)a;
  for (;;) {
    uint64_t x1, x2;
    if (atomic_load(&quit)) return NULL;
    __asm__ volatile("ldar %0, [%1]" : "=r"(x2) : "r"(&replayed) : "memory");
    __asm__ volatile("ldaxr %0, [%1]" : "=r"(x1) : "r"(&pub) : "memory");
    if (x1 > x2) { runs++; continue; }                  /* b.hi run: only when pub > replayed */
    __asm__ volatile("wfe"); wakes++;
  }
}
int main(void) {
  void *(*fn[2])(void *) = { worker_ne, worker_hi }; const char *nm[2] = { "b.ne", "b.hi" };
  for (int k = 0; k < 2; k++) {
    pthread_t t; struct timespec ts = { 0, 200 * 1000 * 1000 }; runs = wakes = 0; atomic_store(&quit, 0);
    pthread_create(&t, NULL, fn[k], NULL); nanosleep(&ts, NULL); atomic_store(&quit, 1);
    __asm__ volatile("sev"); pthread_join(t, NULL);
    printf("%s: in 200 ms with pub < replayed: worker left wfe %llu times, called the C function %llu times\n", nm[k], (unsigned long long)wakes, (unsigned long long)runs);
  }
  return 0;
}
