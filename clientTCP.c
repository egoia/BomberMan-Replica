#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main() {
    //initialiser et remplir les structures de addrinfo
    struct addrinfo hints, *p, *r;
    int ret;    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_V4MAPPED | AI_ALL;  
    //appel a getaddrinfo
    if ((ret = getaddrinfo(hostname, port, &hints, &r))){
      fprintf(stderr, "erreur getaddrinfo : %s\n", gai_strerror(ret));
      return -1;
    }   
    //recherche connexion valide
    int sock;
    p = r;
    while( p != NULL ){
      if((sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) > 0){
        if(connect(sock, p->ai_addr, p->ai_addrlen) == 0)
        break;
        printf("connexion impossible sur : %d %d\n", p->ai_addrlen, sizeof(struct sockaddr_in));
        close(sock);
      } 
      p = p->ai_next;
    }   
    if (p == NULL) return -2;   
    printf("Connecté\n");   
    close(sock);
    freeaddrinfo(r);
    return 0;

}