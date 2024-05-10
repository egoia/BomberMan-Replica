#include "clientTCP.h"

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
      exit(1);
    }

    //recherche connexion valide
    int* sock = malloc(sizeof(int));
    p = r;
    while(p != NULL){
      if((*sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) > 0){
        if(connect(*sock, p->ai_addr, p->ai_addrlen) == 0)
        break;
        close(*sock);
      } 
      p = p->ai_next;
    }   

    if (p == NULL) exit(1);  

    printf("Connecté\n");
    freeaddrinfo(r);

    char* buf = format_entete(codereq, 0, 0);
    int envoi = 0;
    while(envoi<2) {
      int env = send(*sock, buf+envoi, sizeof(buf)-envoi, 0);
      
      if(env == -1) {
        perror("Erreur send");
        close(*sock);
        free(sock);
        exit(1);
      }
      envoi+=env;
    }
    free(buf);
    printf("dasn tcp\n");
    char buf2[22];
    int recu = 0;
    while(recu < 22) {
      printf("dans le buf\n ");
      int rcv = recv(*sock, buf2+recu,22-recu, 0);
      printf("dans le buf %s",buf2);
      if (rcv < 0) {
          perror("erreur recv");
          close(*sock);
          free(sock);
          exit(1);
      }
      recu+=rcv;
    }
    printf("dasn tcp\n");
    struct adresse_mdiff res = deformat_adress_mdiff(buf2);

    return res;
}