#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "formatage.h"

struct adresse_mdiff socket_client(char* port, char* address, int codereq) { 
    //initialiser et remplir les structures de addrinfo
    struct addrinfo hints, *p, *r;
    int ret;    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;
     
    //appel a getaddrinfo
    if ((ret = getaddrinfo(address, port, &hints, &r)) != 0){
      fprintf(stderr, "erreur getaddrinfo : %s\n", gai_strerror(ret));
      return -1;
    }   
    
    size_t *addrlen = sizeof(struct sockaddr_in6);

    //recherche connexion valide
    int* sock = malloc(sizeof(int));
    p = r;
    while(p != NULL){
      if((*sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) > 0){
        if(connect(sock, p->ai_addr, p->ai_addrlen) == 0)
        break;
        close(*sock);
      } 
      p = p->ai_next;
    }   

    if (p == NULL) return -2;  

    printf("Connecté\n");
    freeaddrinfo(r);

    char* buf = format_entete(codereq, -1, -1);
    int env = send(sock, buf, sizeof(buf), 0);
    if(env == -1) {
      perror("Erreur send");
      close(*sock);
      free(sock);
      exit(1);
    }
    free(buf);

    char* buf2[22];
    int recu = 0;
    while(recu < 22) {
      int rcv = recv(sock, buf2+recu, sizeof(buf2)-recu, 0);
      if (rcv < 0) {
          perror("erreur recv");
          close(*sock);
          free(sock);
          exit(1);
      }
      recu+=rcv;
    }
    struct adresse_mdiff res = deformat_adress_mdiff(buf2);

    return res;
}

int main(int argc, char* argv[]) {
    if(argc < 3) {
      printf("ERREUR : format attendu :\n./client [address] [port] [mode]");
      return 1;
    }
    char port = argv[2];
    char hostname = argv[1];
    char codereq = argv[3];
    

    // 1 connexion tcp du début
    // 2 envoyer un msg pour dire que je veux rejoindre 
    // une partie (et quel type) en utilisant formatage
    // 3 recevoir adresse et port pour connecter
    // 4 faire en sorte qu'il s'y connecte
    // voir avec romain fonction pour le chat
    // pour envoi d'un msg (fusionner code avec romain)

}