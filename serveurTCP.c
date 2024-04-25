#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PORT 4242
#define ADDR "localhost"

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
    while(1) {
        int* partie_en_attente = malloc(4);
        int i = 0;
        while(i!=3) {
            
            int socket_client = accept(socket_serveur, NULL, NULL);
            if (socket_client == -1) {
                perror("création socket_client échouée");
                continue;
            }
            *(partie_en_attente+i) = socket_client;

            char buf[2]; // 16 bits 2 octets
            int rcv = recv(socket_client, buf, sizeof(buf), 0);
            if (rcv < 0) {
                perror("erreur recv");
                continue;
            }

            i+=1;
        }
    }

    struct sockaddr_in6 adrclient;
    memset(&adrclient, 0, sizeof(adrclient));
    socklen_t size = sizeof(adrclient);
    int socket_client = accept(socket_serveur, (struct sockaddr *) &adrclient, &size);
    if (socket_client == -1) {
        perror("création socket_client échouée");
        exit(1);
    }

    close(socket_serveur);
    close(socket_client);

    return 0;
}