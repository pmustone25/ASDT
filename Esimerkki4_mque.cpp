/*
Viestijono (msgget, msgsnd, msgrcv): Useampi prosessi lähettää viestejä, yksi prosessi toimii
palvelimena.
*/

//Harjoituksena synkronointi viestein:
//Muokkaa niin että useampi prosessi lähettää viestejä joita yksi vastaanottaa. Vastaanotaaja lähettää kuittauksen jota lähettäjä odottaa.

#include <iostream>
#include <mqueue.h> //viestijono määrittelyt
#include <fcntl.h>
#include <sys/stat.h>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>

const char* MQ_NAME = "/myQue";

int main() {
    //viestijonon attribuutit
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = 128;
    attr.mq_curmsgs = 0;

    mq_unlink(MQ_NAME);

    //perustetaan viestijono
    mqd_t mq = mq_open(MQ_NAME, O_CREAT | O_RDWR, 0666, &attr);
    if (mq == (mqd_t)-1) { perror("mq_open"); return 1; }

    //luodaan lapsiprosessi
    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return 1; }

    if (pid == 0) {
        // Lapsi vastaanottaa kaikkia viestejä (palvelin/reititin)
        char buf[129];
        ssize_t n;
        for (int i = 0; i < 3; ++i) {
            //viestin vastaanotto
            n = mq_receive(mq, buf, 128, nullptr); //palauttaa viestin koon
            if (n >= 0) {
                buf[n] = '\0';
                std::cout << "Lapsi sai viestin: " << buf << std::endl;
            }
        }
        mq_close(mq);
        return 0;
    } else {
        // Vanhempi lähettää viestejä jonoon
        mq_send(mq, "msg1", strlen("msg1"), 0);
        mq_send(mq, "msg2", strlen("msg2"), 0);
        mq_send(mq, "msg3", strlen("msg3"), 0);
        // Vanhempi odottaa että lapsi valmistuu eli on poistunut
        wait(nullptr);
        mq_close(mq);
        mq_unlink(MQ_NAME);
    }
    return 0;
}


//Kääntäminen:
//-pthread -lrt