#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>

#define PORT 4242
#define ADDR "localhost"

struct tcp_thread_args {
    int partie[4];
    int id_joueur;
    bool *partie_en_cours;
};

void *communication_tcp(void *args) {
    struct tcp_thread_args *mes_args = (struct tcp_thread_args *)args;

    int* partie = mes_args->partie;
    int id = mes_args->id_joueur;
    int sock = mes_args->partie[id];
    bool* partie_en_cours = mes_args->partie_en_cours;

    while(*partie_en_cours) {
        char buf[3];
        int recu = 0;
        while(recu!=3) {
            int rcv = recv(sock, buf+recu, sizeof(buf)-recu, 0);
            if (rcv < 0) {
                perror("erreur recv");
                continue;
            }
            recu+=rcv;
        }

        int len = 0; // --- deformatage de len----
        len = len * sizeof(char);
        char buf[len];
        recu = 0;
        while(recu!=len) {
            int rcv = recv(sock, buf+recu, sizeof(buf)-recu, 0);
            if (rcv < 0) {
                perror("erreur recv");
                continue;
            }
            recu+=rcv;
        }
        for(size_t i = 0; i<4; ++i) {
            if (i!=id) {
                int env = 0;
                while(env<len) {
                    int envoye = send(partie[i], buf+env, sizeof(buf)-env, 0);
                    if (envoye < 0) {
                        perror("erreur send");
                        continue;
                    }
                    env+=envoye;
                }
            }
        }
    }

    // on envoie le msg "partie terminée" formaté au client
    //int s = send();

    return NULL;
}

int main(int argc, char** argv) {
    // Création socket serveur
    int socket_serveur = socket(PF_INET6, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        perror("création socket_serveur échouée");
        exit(1);
    }

    // serveur polymorphe 
    int no = 0;
    int r = setsocketopt(socket_serveur, IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
    if (r < 0) {
        perror("échec de setsockopt");
        exit(1);
    }

    // Création adresse du destinataire
    struct sockaddr_in6 address_sock;
    memset(&address_sock, 0, sizeof(address_sock));
    address_sock.sin6_family = AF_INET6;
    address_sock.sin6_port = htons(atoi(argv[1]));
    address_sock.sin6_addr = in6addr_any;

    // on lie la socket au port
    r = bind(socket_serveur, (struct sockaddr *) &address_sock, sizeof(address_sock));
    if (r < 0) {
        perror("erreur bind");
        exit(2);
    }

    // le serveur est prêt à écouter les connexions 
    r = listen(socket_serveur, 0);
    if (r < 0) {
        perror("erreur listen");
        exit(1);
    }

    // Création socket client
    int* partie_solo = malloc(4*sizeof(int));
    int nbj_solo = 0;

    int* partie_equipe = malloc(4*sizeof(int));
    int nbj_ekip = 0;

    bool* partie_solo_en_cours = malloc(sizeof(bool));
    *partie_solo_en_cours = true;
    bool* partie_equipe_en_cours = malloc(sizeof(bool));
    *partie_equipe_en_cours = true;

    while(1) {
        int* socket_client = malloc(sizeof(int));
        *(socket_client) = accept(socket_serveur, NULL, NULL);
        if (socket_client == -1) {
            perror("création socket_client échouée");
            free(socket_client);
            continue;
        }

        char buf[2]; // 16 bits 2 octets
        int rcv = recv(*socket_client, buf, sizeof(buf), 0);
        if (rcv < 0) {
            perror("erreur recv");
            close(socket_client);
            free(socket_client);
            continue;
        }

        // création des parties solo et equipes
        int codereq = 0; // -----------A ECRIRE ICI -------------------------
        int id_joueur;
        int id_equipe = 0;
        if(codereq==1){
            if(nbj_solo == 4) {
                partie_solo = malloc(4*sizeof(int));
                nbj_solo = 0;
            }
            *(partie_solo+nbj_solo) = socket_client;
            id_joueur = nbj_solo;
            nbj_solo+=1;
        }
        else if(codereq==2){
            if(nbj_ekip == 4) {
                partie_equipe = malloc(4*sizeof(int));
                nbj_ekip = 0;
            }
            *(partie_equipe+nbj_ekip) = socket_client;
            id_joueur = nbj_ekip;
            nbj_ekip+=1;
            id_equipe = (nbj_ekip<3) ? 0 : 1;
        }
        else {
            // erreur quasiment impossible
            continue;
        }

        // Envoi des infromations au client

        // Réception confirmation du joueur
        memset(buf, 0, sizeof(buf));
        rcv = recv(*socket_client, buf, sizeof(buf), 0);
        if (rcv < 0) {
            perror("erreur recv");
            close(socket_client);
            free(socket_client);
            continue;
        }

        codereq = 0; // --------- A ECRIRE -----------
        if(codereq==3) {
            if(nbj_solo==4) {
                // udp
                for(size_t i = 0; i<4; ++i) {
                    pthread_t thread;
                    struct tcp_thread_args mes_args = {
                        partie_solo,
                        i,
                        partie_solo_en_cours
                    };
                    if(pthread_create(&thread, NULL, communication_tcp, (void *)&mes_args)){
                        perror("pthread_create");
                        continue;
                    }
                }
            }
        }
        else if(codereq==4) {
            if(nbj_ekip==4) {
                // udp
                for(size_t i = 0; i<4; ++i) {
                    pthread_t thread;
                    struct tcp_thread_args mes_args = {
                        partie_equipe,
                        i,
                        partie_equipe_en_cours
                    };
                    if(pthread_create(&thread, NULL, communication_tcp, (void *)&mes_args)){
                        perror("pthread_create");
                        continue;
                    }
                }
            }
        }

    }

    close(socket_serveur);
    

    return 0;
}