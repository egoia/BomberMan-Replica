// Build with -lncurses option

#include <ncurses.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "type.h"
#include "gameUpdate.h"
#include "gameView.h"
#include "clientTCP.h"
#include "formatage.h"
#include "clientUDP.h"

int main(int argc, char* argv[])
{   
    if(argc < 4) {
      printf("ERREUR : format attendu :\n./client [address] [port] [mode]\n");
      return 1;
    }
    char* port = argv[2];
    char* hostname = argv[1];
    char* codereq = argv[3];
    int* sock = malloc(sizeof(int));
    //Connexion TCP
    struct adresse_mdiff addr=socket_client(port,hostname,atoi(codereq),sock);

    int portUDP=addr.portUDP;
    int portMdiff=addr.portmdiff;
    char* addresse=addr.adresse;
    int* entete=addr.entete;

   
    board* b = malloc(sizeof(board));;
    line* l = malloc(sizeof(line));

    l->cursor = 0;
  
    joueur* player=malloc(sizeof(joueur));

    pos p ;
    p.x = 0; p.y = 0;
    player->posJ=p;
    printf("pos : %d %d\n",player->posJ.x,player->posJ.y);
    player->id=entete[1];
    player->eq=entete[2];
    init_View();
    int* sockMult=malloc(sizeof(int));
    struct sockaddr_in6 client_addr=connexion_multicast(portMdiff,addresse,sockMult);
    // Envoi des données connexion reussi
    char* buf = format_entete(atoi(codereq)+2, player->id,player->eq);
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
    //recevoir le premier message (initialisatioon de la grille)
    //connexion udp pour l'envoie de message
    connexion_udp(portUDP,addresse,b,player);
    //init_View();
    
    char buffer[BUF_SIZE];
    socklen_t addr_len = sizeof(client_addr);
    //mise ajour de la grille
    while (true) {
        int len = recvfrom(*sock, buffer, BUF_SIZE, 0, (struct sockaddr*)&client_addr, &addr_len);
        if (len < 0) {
            perror("recvfrom failed");
            break;
        }
        update_game(buffer, b);
        
        refresh_game_affichage(b, l);
        usleep(30*1000);
    }
    free_board(b);

    curs_set(1); // Set the cursor to visible again
    endwin(); 
  
    free(player); free(l); free(b);

    return 0;
}

