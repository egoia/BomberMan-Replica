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
    player->id=entete[1];
    player->eq=entete[2];
    
    connexion_udp(portUDP,addresse,b,player);
   // Envoi des données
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
    connexion_multicast(portMdiff,addresse,b,player);
    while (true)
    {
      /* code */
    }
    
    /*init_View();

    
    while (true) {
        refresh_game_affichage(b, l);
        usleep(30*1000);
    }
    free_board(b);

    curs_set(1); // Set the cursor to visible again
    endwin(); */
  
    free(player); free(l); free(b);

    return 0;
}
