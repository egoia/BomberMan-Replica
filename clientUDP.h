#ifndef CLIENTUDP_H  
#define CLIENTUDP_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
 #include <net/if.h>

#include "gameUpdate.h"
#include "type.h"
#include "formatage.h"

#define BUF_SIZE 1024
typedef struct {
    board* b;
    joueur* j;
    int sock_send;
    int nb_requete;
    int mode_jeu;
    struct sockaddr_in6 server_addr;
} dataSend;
        
typedef struct {
    board* b;
    joueur* j;
    int sock_recv;
    struct sockaddr_in6 server_addr;
} dataRecv;

// Function Prototypes
void *send_data(void *arg);
void *receive_data(void *arg);
char* message_action(int mode, int nb_requete, joueur* j, int a);
void update_game(char* buffer, board* b);
int action_Player(int a, board* b, joueur* j);
void connexion_udp(int port, char* addr, board* b, joueur* j);
struct sockaddr_in6 connexion_multicast(int port, char* addr, int* sock);
#endif