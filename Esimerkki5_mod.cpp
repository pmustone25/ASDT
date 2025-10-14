/*
 Tuottaja–kuluttaja (pthread + mutex + cond): Yksi säie tuottaa, toinen kuluttaa. Käytä puskuria
ja condition variablea
*/
//Opetellaan: Tuottaja–kuluttaja malli threadeillä


#include <iostream>
#include <queue> //tämä eri kuin mque!
#include <pthread.h> //thread määrittelyt
#include <unistd.h>

std::queue<int> q; //lukujono
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
bool finished = false; //lopetuslippu

//tuottajasäie, voisi olla myös ikuinen silmukka
void* producer(void* arg) {
    //yksi säie tuottaa 10 elementtiä
    for (int i = 1; i <= 10; ++i) {
        //kriittisen alueen suojaus säikeessä tällä lukolla
        //  vain yksi säie kerrallaan saa olla kriittisellä alueella joka viittaa samaan mutexiin (tässä &mutex)
        pthread_mutex_lock(&mutex);
        //kriittinen alue
        q.push(i);
        std::cout << "Produced: " << i << std::endl;

        //synkronointia/signalointia varten - kerrotaan että on tuotettu elementti kuluttajille jotka ovat sitä odottaneet
        pthread_cond_signal(&cond);

        //vapautetaan kriittiselle alueelle pääsy muille säikeille
        pthread_mutex_unlock(&mutex);
        sleep(1);
    }
    // jälleen kriittiselle alueelle
    pthread_mutex_lock(&mutex);
    finished = true;

    //???
    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&mutex);
    return nullptr;
}

//kuluttajasäie, ikuinen silmukka
void* consumer(void* arg) {
    while (true) {
        //kriittiselle alueelle
        pthread_mutex_lock(&mutex);
        while (q.empty() && !finished) pthread_cond_wait(&cond, &mutex); //odottaa kulutetavaa
        if (!q.empty()) {
            //vain yksi tapa käsitellä FIFO puskuria
            int v = q.front(); q.pop();
            //vapautetaan kriittiselle alueelle pääsy
            pthread_mutex_unlock(&mutex);
            std::cout << "Consumed: " << v << std::endl;
        } else if (finished) { //tuotanto lopetettu - poistu kulutussilmukasta
            pthread_mutex_unlock(&mutex);
            break;
        } else { //jatka silmukkaa, tuotantoa ei ole vielä lopetettu
            pthread_mutex_unlock(&mutex);
        }
    }
    return nullptr;
}

int main() {

    //määritellään threadit, pääthread Main jää odottamaan niiden valmistumista
    pthread_t p, c;
    pthread_create(&p, nullptr, producer, nullptr);
    pthread_create(&c, nullptr, consumer, nullptr);
    pthread_join(p, nullptr);
    pthread_join(c, nullptr);
    return 0;
}
