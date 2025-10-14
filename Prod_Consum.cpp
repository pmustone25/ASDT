#include <iostream>
#include <pthread.h>
#include <unistd.h>
#include <sched.h>
using namespace std;
#define BUFFER_SIZE 5

int buffer[BUFFER_SIZE];
int count = 0;      // kuinka monta alkiota puskurissa
int in = 0;         // tuottajan indeksi
int out = 0;        // kuluttajan indeksi

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

void* producer(void* arg) {
    for (int i = 1; i <= 10; i++) {
        pthread_mutex_lock(&mutex);

        while (count == BUFFER_SIZE) {
            // puskuri täynnä, odotetaan
            pthread_cond_wait(&not_full, &mutex);
        }

        // lisätään tuote
        buffer[in] = i;
        cout << "Producer: " << i << endl;
        in = (in + 1) % BUFFER_SIZE;
        count++;

        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&mutex);

        sleep(1); // hidastetaan hieman
    }
    return nullptr;
}

void* consumer(void* arg) {
    for (int i = 1; i <= 10; i++) {
        pthread_mutex_lock(&mutex);

        while (count == 0) {
            // puskuri tyhjä, odotetaan
            pthread_cond_wait(&not_empty, &mutex);
        }

        // otetaan tuote
        int item = buffer[out];
        cout << "Consumer: " << item << endl;
        out = (out + 1) % BUFFER_SIZE;
        count--;

        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&mutex);

        sleep(1);
    }
    return nullptr;
}

int main() {
    pthread_t prod_thread, cons_thread;
    pthread_attr_t prod_attr, cons_attr;
    struct sched_param prod_param, cons_param;

    // Luodaan säieattribuutit
    pthread_attr_init(&prod_attr);
    pthread_attr_init(&cons_attr);

    // Asetetaan ajastuspolitiikaksi SCHED_FIFO (vaatii root-oikeudet yleensä)
    pthread_attr_setschedpolicy(&prod_attr, SCHED_FIFO);
    pthread_attr_setschedpolicy(&cons_attr, SCHED_FIFO);

    // Tuottajalle korkeampi prioriteetti
    prod_param.sched_priority = 20;
    cons_param.sched_priority = 80;

    pthread_attr_setschedparam(&prod_attr, &prod_param);
    pthread_attr_setschedparam(&cons_attr, &cons_param);

    pthread_attr_setinheritsched(&prod_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setinheritsched(&cons_attr, PTHREAD_EXPLICIT_SCHED);

    // Luodaan säikeet
    pthread_create(&prod_thread, &prod_attr, producer, NULL);
    pthread_create(&cons_thread, &cons_attr, consumer, NULL);

    // Odotetaan säikeiden valmistumista
    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_empty);
    pthread_cond_destroy(&not_full);

    return 0;
}
