#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>
#include <errno.h>

#define PORT 4242
#define ADDR "localhost"
#define PREF_MULTICAST_ADDR "ff12::"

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
        char buf2[len];
        recu = 0;
        while(recu!=len) {
            int rcv = recv(sock, buf2+recu, sizeof(buf2)-recu, 0);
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
                    int envoye = send(partie[i], buf2+env, sizeof(buf2)-env, 0);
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

int new_udp(int port) {
    int sock_fd = socket(PF_INET6, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        perror("création socket serveur udp échouée");
        exit(1);
    }

    struct sockaddr_in6 servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin6_family = AF_INET6;
    inet_pton(AF_INET6, ADDR, &servaddr.sin6_addr);
    servaddr.sin6_port = htons(port);

    if((bind(sock_fd, (struct sockaddr *)&servaddr, sizeof(struct sockaddr_in)))<0) {
        perror("echec bind");
        exit(1);
    }

    return sock_fd;
}

int new_mdiff(int port, char* address) {
    int sock_fd = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        perror("création socket serveur udp échouée");
        exit(1);
    }

    struct sockaddr_in6 servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin6_family = AF_INET6;
    inet_pton(AF_INET6, address, &servaddr.sin6_addr);
    servaddr.sin6_port = htons(port);

    /*int ifindex = if_nametoindex("eth0");
    if(ifindex == 0) {
        perror("if_nametoindex");
    }*/

    int ifindex = 0;
    if(setsockopt(sock_fd, IPPROTO_IPV6, IPV6_MULTICAST_IF, &ifindex, sizeof(ifindex)))
        perror("erreur initialisation de l’interface locale");

    return sock_fd;
}

char* new_adress_mdiff(int i){
    char suf_add_mdiff[4];
    snprintf(suf_add_mdiff, sizeof(suf_add_mdiff), "%x", i);
    char add_mdiff[INET6_ADDRSTRLEN];
    snprintf(add_mdiff, sizeof(add_mdiff), "%s%s", PREF_MULTICAST_ADDR, suf_add_mdiff);
    return add_mdiff;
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
    int r = setsockopt(socket_serveur, IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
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

    bool* is_solo_en_cours = malloc(sizeof(bool));
    *is_solo_en_cours = true;
    bool* is_equipe_en_cours = malloc(sizeof(bool));
    *is_equipe_en_cours = true;

    // Serveurs UDP
    int port = 49152;
    int sock_udp_solo = new_udp(port);
    int port_UDP_solo = port;
    port+=1;
    int sock_udp_equipe = new_udp(port);
    int port_UDP_equipe = port;
    port+=1;

    // multidiff
    int cpt_mdiff = 0;
    char* adr_mdiff_solo = new_adress_mdiff(cpt_mdiff);
    int sock_mdiff_solo = new_mdiff(port, adr_mdiff_solo);
    cpt_mdiff+=1;
    port+=1;
    char* adr_mdiff_equipe = new_adress_mdiff(cpt_mdiff);
    int sock_mdiff_equipe = new_mdiff(port, adr_mdiff_equipe);
    cpt_mdiff+=1;
    
    

    while(1) {
        int* socket_client = malloc(sizeof(int));
        *(socket_client) = accept(socket_serveur, NULL, NULL);
        if (*(socket_client) == -1) {
            perror("création socket_client échouée");
            free(socket_client);
            continue;
        }

        char buf[2]; // 16 bits 2 octets
        int rcv = recv(*socket_client, buf, sizeof(buf), 0);
        if (rcv < 0) {
            perror("erreur recv");
            close(*socket_client);
            free(socket_client);
            continue;
        }

        // création des parties solo et equipes
        int codereq = 0; // -----------A ECRIRE ICI -------------------------
        int id_joueur;
        int id_equipe = 0;
        if(codereq==1){
            if(nbj_solo == 4) {
                port = (port!=65535) ? port+1 : 49152;
                sock_udp_solo = new_udp(port);

                partie_solo = malloc(4*sizeof(int));
                nbj_solo = 0;

                port = (port!=65535) ? port+1 : 49152;
                adr_mdiff_solo = new_adress_mdiff(cpt_mdiff);
                sock_mdiff_solo = new_mdiff(port, adr_mdiff_solo);
                cpt_mdiff+=1;
                
            }
            *(partie_solo+nbj_solo) = *(socket_client);
            id_joueur = nbj_solo;
            nbj_solo+=1;
        }
        else if(codereq==2){
            if(nbj_ekip == 4) {
                port = (port!=65535) ? port+1 : 49152;
                sock_udp_equipe = new_udp(port);

                partie_equipe = malloc(4*sizeof(int));
                nbj_ekip = 0;

                port = (port!=65535) ? port+1 : 49152;
                adr_mdiff_equipe = new_adress_mdiff(cpt_mdiff);
                sock_mdiff_equipe = new_mdiff(port, adr_mdiff_equipe);
                cpt_mdiff+=1;
            }
            *(partie_equipe+nbj_ekip) = *(socket_client);
            id_joueur = nbj_ekip;
            nbj_ekip+=1;
            id_equipe = (nbj_ekip<3) ? 0 : 1;
        }
        else {
            // erreur quasiment impossible
            continue;
        }

        // Envoi des infromations au client

        // socket client UDP
        struct sockaddr_in sock_fd_client;
        socklen_t taille = sizeof(sock_fd_client);
        /*while(1) {
          //  int rec = recvfrom(sock_fd,);
        }*/

        // Réception confirmation du joueur
        memset(buf, 0, sizeof(buf));
        rcv = recv(*socket_client, buf, sizeof(buf), 0);
        if (rcv < 0) {
            perror("erreur recv");
            close(*socket_client);
            free(socket_client);
            continue;
        }

        codereq = 0; // --------- A ECRIRE -----------
        if(codereq==3) {
            if(nbj_solo==4) {
                for(size_t i = 0; i<4; ++i) {
                    pthread_t thread;
                    struct tcp_thread_args mes_args = {
                        .partie = {partie_solo[0], partie_solo[1], partie_solo[2], partie_solo[3]},
                        .id_joueur = i,
                        .partie_en_cours = is_solo_en_cours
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
                for(size_t i = 0; i<4; ++i) {
                    pthread_t thread;
                    struct tcp_thread_args mes_args = {
                        .partie = {partie_equipe[0], partie_equipe[1], partie_equipe[2], partie_equipe[3]},
                        .id_joueur = i,
                        .partie_en_cours = is_equipe_en_cours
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