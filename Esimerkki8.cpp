/*
Barrier-synkronointi: Kaikki säikeet odottavat kunnes viimeinenkin on valmis ennen jatkoa.
*/

//Opetellaan: special keissi massasynkronointiin

#include <iostream>
#include <pthread.h>
#include <unistd.h>

const int N = 4;

//määrittely massasynkronoinnille
pthread_barrier_t barrier;

//vain joku threadi
void* worker(void* arg) {
    int id = *((int*)arg);
    std::cout << "Thread " << id << " Vaihe 1" << std::endl;
    sleep(1+id%2); // luodaan eri ajoituksia 
    std::cout << "Thread " << id << " Odotetaan muita.." << std::endl;
    pthread_barrier_wait(&barrier);
    std::cout << "Thread " << id << " Kaikki paikalla" << std::endl;
    return nullptr;
}

int main() {
    pthread_barrier_init(&barrier, nullptr, N);
    pthread_t threads[N]; // tehdään id taulukko threadeille
    int ids[N];
    for (int i = 0; i < N; ++i) {
        ids[i] = i;
        pthread_create(&threads[i], nullptr, worker, &ids[i]);
    }
    //odotetaan että kaikki säikeet valmiit
    for (int i = 0; i < N; ++i) pthread_join(threads[i], nullptr);
    pthread_barrier_destroy(&barrier);
    return 0;
}
