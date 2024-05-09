#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/in.h>
#include "gameUpdate.h"
#include "type.h"
#include "formatage.h"
#include "clientUDP.h"

typedef struct dataSend{
    board* b;
    joueur* j;
    int sock_send;
    int nb_requete;
    int mode_jeu;

    struct sockaddr_in6 server_addr;
} dataSend;
        
typedef struct dataRecv{
    board* b;
    joueur* j;
    int sock_recv;
   struct sockaddr_in6 server_addr;
} dataRecv;



void *send_data(void *arg) {
    dataSend *data = (dataSend *)arg;
    int sock = data->sock_send;
    struct sockaddr_in6 server_addr = data->server_addr;
    char buffer[BUF_SIZE];

    while (1) {
        ACTION a = control();
        int action = action_valide(a, data->b, data->j);
        if (action == -1) continue;
        char *buf = message_action(data->mode_jeu, data->nb_requete, data->j, action);
        if (buf == NULL) {
            fprintf(stderr, "Action message failed\n");
            break;
        }
        if (sendto(sock, buf, strlen(buf), 0, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            perror("sendto failed");
            free(buf);
            break;
        }
        free(buf);
        memset(buffer, 0, BUF_SIZE);
        data->nb_requete++;
        break;
    }
    return NULL;
}

void *receive_data(void *arg) {
    dataRecv *data = (dataRecv *)arg;
    int sock = data->sock_recv;
    struct sockaddr_in6 client_addr = data->server_addr;
    char buffer[BUF_SIZE];
    socklen_t addr_len = sizeof(client_addr);

    while (1) {
        int len = recvfrom(sock, buffer, BUF_SIZE, 0, (struct sockaddr*)&client_addr, &addr_len);
        if (len < 0) {
            perror("recvfrom failed");
            break;
        }
        update_game(buffer, data->b);
    }
    return NULL;
}
char message_action(int mode,int nb_requete,joueur* j,int a){
    return format_action(mode,j->id,j->eq,nb_requete,a);
     
}
void update_game(char* buffer,board* b){
    deformat_fullgrid(buffer,b);
}

int action_valide(ACTION a, board * b,joueur * j){
    int val;
    int xd = 0;
    int yd = 0;
    switch (a) {
        case LEFT:    
            xd = -1; yd = 0;val=3; break;
        case RIGHT:
            xd = 1; yd = 0; val=1;break;
        case UP:
            xd = 0; yd = -1; val=0; break;
        case DOWN:
            xd = 0; yd = 1; val=2;break;
        case DROP_BOMB :
        
        for (int i = 0; i < 2; i++) {
            if (j->listeBombe[i].status == 0) { // Bombe disponible pour être posée
                j->listeBombe[i].status = 1; // Bombe en cours
                j->listeBombe[i].position.x = j->posJ.x;
                j->listeBombe[i].position.y = j->posJ.y;
                j->listeBombe[i].time_left = 100; 
                set_grid(b, j->posJ.x, j->posJ.y, 4); // Affiche la bombe sur la grille

                break;
            }
        }   
            return -1;
        case QUIT:
            return -2;
        default: break;
    }
    
    int newX = j->posJ.x + xd;
    int newY = j->posJ.y + yd;

    // On verifie si le joueur est dans les limites du terrain
    if (newX >= 0 && newX < b->w && newY >= 0 && newY < b->h) {
        int gridValue = get_grid(b, newX, newY);
        //on verifie si il y a un mur ou une bombe 
        if (gridValue != 1 && gridValue != 2 && gridValue != 4) {
            j->posJ.x = newX;
            j->posJ.y = newY;
            return val;
        }
        else return -1;
    }
    else return -1;
}

void connexion_udp(int port,char* addr,board* b,joueur* j){
            
     int sockSend = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sockSend < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in6 local_addr1;
    memset(&local_addr1, 0, sizeof(local_addr1));
    local_addr1.sin6_family = AF_INET6;
    local_addr1.sin6_addr = in6addr_any;
    local_addr1.sin6_port = htons(port);
    inet_pton(AF_INET6, addr, &local_addr1.sin6_addr);
    if (bind(sockSend, (struct sockaddr*)&local_addr1, sizeof(local_addr1)) < 0) {
        perror("erreur failed");
        close(sockSend);
        exit(EXIT_FAILURE);
    }

    dataSend *dataS = malloc(sizeof(dataSend));
    if (dataS == NULL) {
        perror("Malloc failed");
        close(sockSend);
        exit(EXIT_FAILURE);
    }
    dataS->b = b;
    dataS->j = j;
    dataS->sock_send = sockSend;
    dataS->server_addr = local_addr1;
    dataS->mode_jeu = 0;
    dataS->nb_requete = 0;

    pthread_t send_thread;
    if (pthread_create(&send_thread, NULL, send_data, dataS) != 0) {
        perror("Thread creation failed");
        close(sockSend);
        free(dataS);
        exit(EXIT_FAILURE);
    }

    pthread_join(send_thread, NULL);
    close(sockSend);
    free(dataS);

}
void connexion_multicast(int port,char* addr,board * b,joueur* j){
    int sockRecv = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sockRecv < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in6 local_addr;
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin6_family = AF_INET6;
    local_addr.sin6_addr = in6addr_any;
    local_addr.sin6_port = htons(port);

    if(bind(sockRecv, (struct sockaddr*)&local_addr, sizeof(local_addr))) {
        perror("erreur bind");
        close(sockRecv);
    }

    struct ipv6_mreq group;
    inet_pton (AF_INET6, addr, &group.ipv6mr_multiaddr.s6_addr);
    group.ipv6mr_interface = if_nametoindex("eth0");
    if(setsockopt(sockRecv, IPPROTO_IPV6, IPV6_JOIN_GROUP, &group, sizeof(group))<0){
        perror("erreur abonnement groupe");
        close(sockRecv);
    }

    dataRecv* dataR=malloc(sizeof(dataRecv));
    if (dataR == NULL) {
        perror("Malloc failed");
        close(sockRecv);
        exit(EXIT_FAILURE);
    }
    dataR->b=b;
    dataR->j=j;
    dataR->sock_recv=sockRecv;
    dataR->server_addr=local_addr;

    pthread_t recv;
    if (pthread_create(&recv, NULL, receive_data, dataR) != 0) {
        perror("Thread creation failed");
        close(sockRecv);
        free(dataR);
        exit(EXIT_FAILURE);
    }

    pthread_join(recv,NULL);

    close(sockRecv);
    free(dataR);
}