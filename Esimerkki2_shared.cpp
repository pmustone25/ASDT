/*
 Semaforit ja jaettu muisti: Toteuta laskuri, jota useampi lapsiprosessi kasvattaa. Suojaa
semaforilla.
*/

//Itse tehtävänä harjoituksena, esimerkin 1 pohjalta.

#include <iostream>
#include <sys/shm.h>
#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include <sys/wait.h>

const char* SEM_NAME = "/mySem";

// rakenne mitä halutaan käytettävän kaikissa prosesseissa
struct Shared {
    int counter;
};

int segment_id;
const int size = 1024; // varataan kilotavu jaettua muistia

int main() {

    segment_id = shmget(IPC_PRIVATE, size, S_IRUSR | S_IWUSR);
    Shared* memoryPointer {nullptr}; // pointer jolla osoitetaan muistiin parentissa
    memoryPointer = (Shared*) shmat (segment_id, NULL, 0); // annetaan jaettu muisti parentin käyttöön kiinnittämällä pointteri

    if (memoryPointer) memoryPointer->counter = 0;
    std::cout << "Laskurin arvo alussa: " << memoryPointer->counter << std::endl;

    sem_unlink(SEM_NAME);
    sem_t* sem = sem_open(SEM_NAME, O_CREAT | O_EXCL, 0666, 1);
    if (sem == SEM_FAILED) { perror("sem_open"); return 1; }
    // luodaan N kpl lapsiprosesseja, ne kasvattavat kukin laskuria 1000 kertaa suojatusti
    const int N = 5;
    const int INCREMENTS = 1000;
    for (int i = 0; i < N; ++i) {
        pid_t pid = fork();
        if (pid == -1) { perror("fork"); return 1; }
        if (pid == 0) {
            Shared* lapsiPointer {nullptr};
            lapsiPointer = (Shared*) shmat (segment_id, NULL, 0); //pointer jolla osoitetaan muistiin lapsessa
            if (lapsiPointer) {
            // Lapsi: kasvata laskuria
                for (int k = 0; k < INCREMENTS; ++k) {
                    sem_wait(sem);
                    lapsiPointer->counter++;
                    sem_post(sem);
                }
            }
            return 0;
        }
    }
    // odotetaan kaikkien lasten valmistuminen, järjestys voi olla mikä vain
    for (int i = 0; i < N; ++i) wait(nullptr);
    //tulostetaan jaetusta muistista loppuarvo
    std::cout << "Loppuarvo: " << memoryPointer->counter << std::endl << " Odotusarvo: " << N * INCREMENTS << std::endl;
    sem_close(sem);
    sem_unlink(SEM_NAME);
    // Otetaan jaettu muisti pois jaosta
    shmdt(memoryPointer);
    // Poistetaan jaettu muisti
    shmctl(segment_id, IPC_RMID, nullptr);
    return 0;
}


