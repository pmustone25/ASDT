#include <iostream>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sched.h>
using namespace std;
int shared_data = 0;      // jaettu resurssi
int reader_count = 0;     // kuinka monta readeria lukee parhaillaan

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t write_lock = PTHREAD_MUTEX_INITIALIZER;

void* reader(void* arg) {
    int id = *((int*)arg);

    for (int i = 0; i < 3; i++) {
        // Reader yrittää mennä lukemaan
        pthread_mutex_lock(&mutex);
        reader_count++;
        if (reader_count == 1) {
            // Ensimmäinen reader lukitsee kirjoittajan
            pthread_mutex_lock(&write_lock);
        }
        pthread_mutex_unlock(&mutex);

        // Lukeminen
        cout << "Reader: " << id << " Arvo: " << shared_data << endl;
        sleep(5);

        // Poistutaan lukemasta
        pthread_mutex_lock(&mutex);
        reader_count--;
        if (reader_count == 0) {
            // Viimeinen reader vapauttaa kirjoittajan
            pthread_mutex_unlock(&write_lock);
        }
        pthread_mutex_unlock(&mutex);

        sleep(5); // tauko
    }
    return nullptr;
}

void* writer(void* arg) {
    int id = *((int*)arg);

    for (int i = 0; i < 3; i++) {
        // Writer tarvitsee eksklusiivisen pääsyn
        pthread_mutex_lock(&write_lock);

        shared_data++;
        cout << "Writer: " << id << " Arvo: " << shared_data << endl;

        pthread_mutex_unlock(&write_lock);

        sleep(5); // tauko
    }
    return nullptr;
}

int main() {
    pthread_t r1, r2, w1;
    pthread_attr_t r_attr, w_attr;
    struct sched_param r_param, w_param;

    int id1 = 1, id2 = 2, wid = 1;

    // Alustetaan attribuutit
    pthread_attr_init(&r_attr);
    pthread_attr_init(&w_attr);

    // Käytetään FIFO-aikataulua (vaatii yleensä root-oikeudet)
    pthread_attr_setschedpolicy(&r_attr, SCHED_FIFO);
    pthread_attr_setschedpolicy(&w_attr, SCHED_FIFO);

    // Asetetaan prioriteetit: Writer korkeampi
    r_param.sched_priority = 80;
    w_param.sched_priority = 20;

    pthread_attr_setschedparam(&r_attr, &r_param);
    pthread_attr_setschedparam(&w_attr, &w_param);

    pthread_attr_setinheritsched(&r_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setinheritsched(&w_attr, PTHREAD_EXPLICIT_SCHED);

    // Luodaan säikeet
    pthread_create(&r1, &r_attr, reader, &id1);
    pthread_create(&r2, &r_attr, reader, &id2);
    pthread_create(&w1, &w_attr, writer, &wid);

    // Odotetaan säikeiden valmistumista
    pthread_join(r1, NULL);
    pthread_join(r2, NULL);
    pthread_join(w1, NULL);

    pthread_mutex_destroy(&mutex);
    pthread_mutex_destroy(&write_lock);

    return 0;
}
