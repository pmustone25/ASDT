/*
Putki + synkronointi: Vanhempi lähettää komentoja, lapsi palauttaa vastaukset toisen putken
kautta (request–response).
*/


//Kommunikointi: Vanhempi lähettää komennon lapselle, lapsi vastaa takaisin toisella putkella.
//Synkronointi: vanhempi odottaa vastausta ennen uutta komentoa.

#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cstring> //tekstinkäsittely

int main() {
    //putket määritellään näin
    int putki1[2]; // vanhempi -> lapsi PUTKI
    int putki2[2]; // lapsi -> vanhempi PUTKI
    //putket luodaan näin
    if (pipe(putki1) == -1 || pipe(putki2) == -1) { perror("pipe"); return 1; }

    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return 1; }

    if (pid == 0) {
        // Lapsi määrittelee putken käytön näin aloittaessa: vastaanottaja sulkee [1], lähettäjä sulkee [0]
        close(putki1[1]); close(putki2[0]);

        char buf[256]; //merkkipuskuri
        ssize_t n {0}; //long tyyppi mahdollistaa pitkät putket

        //silmukka tarkistaa että putkessa on komento (n>0) ja lukee sen luotuun merkkipuskuriin
        //lukija lukee putkesta: [0]
        //kirjoittaja kirjoittaa putkeen: [1] 
        while ((n = read (putki1[0], buf, sizeof(buf)-1 ) ) > 0) {

            //vain yksi tapa käsitellä tekstiä, on muitakin
            buf[n] = '\0'; //merkkijonon lopetusmerkin lisäys
            std::string cmd(buf); //tehdään merkkijono vertailua varten
            std::cout << "Lapsi: Komento saatu: " << cmd << std::endl;
            if (cmd == "exit") {
                std::string resp = "Lapsen vastaus: Kaikki komennot tehty. " + cmd;
                write(putki2[1], resp.c_str(), resp.size());
                break; //poistuu silmukasta koska viimeinen komento oli annettu
            }
            //jos komennot jatkuvat = merkitsemätön else-haara tässä
            std::string resp = "Lapsen vsataus: Komento tehty: " + cmd;
            write(putki2[1], resp.c_str(), resp.size());
        }
        // Lapsi määrittelee putken käytön näin lopetettaessa: käänteisesti siis
        close(putki1[0]); close(putki2[1]);
        return 0;
    } else {
        // Vanhempi määrittelee putken käytön juuri päinvastoin kuin lapsi
        close(putki1[0]); close(putki2[1]);
        //vain yksi tapa välittää komennot
        const char* cmds[] = {"one", "two", "three", "exit"};
        //yhtä komentoa kohti alla oleva silmukka
        for (auto cmd : cmds) {
            //kirjoita komento putkeen
            write(putki1[1], cmd, strlen(cmd));
            char buf[256];
            //tämä odottaa vastausta toiseta putkesta (eli write ei synronoi vaan read synkronoi)
            ssize_t n = read(putki2[0], buf, sizeof(buf)-1);
            if (n > 0) {
                buf[n] = '\0';
                std::cout << "Vanhempi sai vastauksen: " << buf << std::endl;
            }
        }
        close(putki1[1]); close(putki2[0]);
        //odotetaan että lapsi on poistunut
        wait(nullptr);
        std::cout << "Kaikki tehty. Lapsi poistunut." << std::endl;
    }
    return 0;
}

