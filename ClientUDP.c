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
#include "chat.h"



void *send_data(void *arg) {
    dataSend *data = (dataSend *)arg;
    int sock = data->sock_send;
    struct sockaddr_in6 server_addr = data->server_addr;
    memset(data->text->data,0,TEXT_SIZE);
    joueur* j = data->j;
    int codereq = (data->is_equipe) ? 6 : 5;
    while (1) {
        pthread_mutex_lock(data->verrou);
        if(!(*(data->partie_en_cours))){
                    fprintf(stderr,"terminé\n");

            break;
        }
        pthread_mutex_unlock(data->verrou);
        int a = control(data->text);
        if (a == -1) continue;
        if(a==6&&data->text->cursor>0){
            int envoie=0;
            char buf[data->text->cursor+10];
            memset(buf,0,data->text->cursor+10);
            sprintf(buf,"Joueur %d: %s",data->j->id,data->text->data);
            if(codereq==6) codereq = 8;
            else codereq = 7;
            char* bufChat=format_tchat(codereq,j->id,j->eq,data->text->cursor+10,buf);
            int size=data->text->cursor+3+10;
            while(envoie<size) {
                int env = send(data->sockTCP, bufChat+envoie, size-envoie, 0);
                if(env == -1) {
                    perror("Erreur send");
                    close(data->sockTCP);
                    free(data->partie_en_cours);
                    free(data->j);
                    close(sock);
                    free(data);
                    exit(1);
                }
                envoie+=env;
            }
            free(bufChat);
            add_message(data->chat,buf);
            memset(data->text->data,0,data->text->cursor);
            data->text->cursor=0;
        }
        else{
            
            char* message = format_action(codereq, j->id, j->eq, data->nb_requete, a);
            int sent = sendto(sock, message, 4, 0, (struct sockaddr*)&server_addr, sizeof(server_addr));
            if (sent < 0) {
                perror("sendto failed");
                break;
            } 

            data->nb_requete = (data->nb_requete + 1) % 65536;
            free(message);
        }
    } 
    free(data->partie_en_cours);
    free(data->j);
    close(sock);
    free(data);
    return NULL;
}

void *receive_data(void *arg) {
    dataRecv *data = (dataRecv *)arg;
    int sock = data->sock_recv;
    struct sockaddr_in6 client_addr = data->server_addr;
    char buffer[1024];
    socklen_t addr_len = sizeof(client_addr);

    while (1) {
        int len = recvfrom(sock, buffer, 1024, 0, (struct sockaddr*)&client_addr, &addr_len);
        if (len < 0) {
            perror("recvfrom failed");
            break;
        }
        update_game(buffer, data->b);
        
    }
    return NULL;
}
char* message_action(int mode,int nb_requete,joueur* j,int a){
    return format_action(mode,j->id,j->eq,nb_requete,a);
     
}
void update_game(char* buffer,board* b){
    /*int* tab = malloc(5*sizeof(int));
    memcpy(tab, deformat_entete(buffer), 3*sizeof(int));
    if(tab[0]==11){

        deformat_fullgrid(buffer,b);
    }
    else deformat_partialgrid(buffer,b);*/
}

int action_Player(int a, board * b,joueur * j){
    int val;
    int xd = 0;
    int yd = 0;
   
    switch (a) {
        case 3:    
            xd = -1; yd = 0;val=3; break;
        case 1:
            xd = 1; yd = 0; val=1;break;
        case 0:
            xd = 0; yd = -1; val=0; break;
        case 2:
            xd = 0; yd = 1; val=2;break;
        case 4 :
        
        for (int i = 0; i < 2; i++) {
            if (j->listeBombe[i].status == 0) { // Bombe disponible pour être posée
                j->listeBombe[i].status = 1; // Bombe en cours
                j->listeBombe[i].position.x = j->posJ.x;
                j->listeBombe[i].position.y = j->posJ.y;
                j->listeBombe[i].time_left = 100; 
                set_grid(b, j->posJ.x, j->posJ.y, 4); // Affiche la bombe sur la grille
                return 4;
            }
        }   
            return -1;
        case 5 : return 5;
        case -1:
            return -2;
        default: return -1;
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

void connexion_udp(int sockTCP,int port,char* addr,joueur* j,line * text, int codereq, bool* partie_en_cours, pthread_mutex_t* verrou,Chat* chat){
    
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

    dataSend *dataS = malloc(sizeof(dataSend));
    if (dataS == NULL) {
        perror("Malloc failed");
        close(sockSend);
        exit(EXIT_FAILURE);
    }
    dataS->j = j;
    dataS->sock_send = sockSend;
    dataS->server_addr = local_addr1;
    dataS->is_equipe = (codereq==2);
    dataS->nb_requete = 0;
    dataS->partie_en_cours = partie_en_cours;
    dataS->verrou = verrou;
    dataS->text=text;
    dataS->sockTCP=sockTCP;
    dataS->chat=chat;

    pthread_t send_thread;
    
    if (pthread_create(&send_thread, NULL, send_data, dataS) != 0) {
        perror("Thread creation failed");
        close(sockSend);
        free(dataS);
        exit(EXIT_FAILURE);
    }

}
struct sockaddr_in6 connexion_multicast(int port,char* addr,int * sock){
    *sock = socket(AF_INET6, SOCK_DGRAM, 0);
    if (*sock < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    int ok = 1;
    if(setsockopt(*sock, SOL_SOCKET, SO_REUSEADDR, &ok, sizeof(ok)) < 0) {
        perror("echec de SO_REUSEADDR");
        close(*sock);
        exit(1);
    }

    struct sockaddr_in6 local_addr;
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin6_family = AF_INET6;
    local_addr.sin6_addr = in6addr_any;
    local_addr.sin6_port = htons(port);
    
    int r = bind(*sock, (struct sockaddr *) &local_addr, sizeof(local_addr));
    if (r < 0) {
        perror("erreur bind mdiff");
        exit(2);
    }
    struct ipv6_mreq group;
    memset(&group, 0, sizeof(group));
    inet_pton (AF_INET6, addr, &group.ipv6mr_multiaddr.s6_addr);
    group.ipv6mr_interface = if_nametoindex("eth0");
    if(setsockopt(*sock, IPPROTO_IPV6, IPV6_JOIN_GROUP, &group, sizeof(group))<0){
        perror("erreur abonnement groupe");
        close(*sock);
    }
    return local_addr;

}