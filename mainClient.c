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

pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

int main(int argc, char* argv[])
{   
    if(argc < 4) {
      printf("ERREUR : format attendu :\n./client [address] [port] [mode]\n");
      return 1;
    }
    char* port = argv[2];
    char* hostname = argv[1];
    int codereq = atoi(argv[3]);
    int* sock = malloc(sizeof(int));
    //Connexion TCP
    struct adresse_mdiff addr=socket_client(port,hostname,codereq,sock);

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
    int* sockMult=malloc(sizeof(int));
    struct sockaddr_in6 client_addr=connexion_multicast(portMdiff,addresse,sockMult);
    //connexion udp pour l'envoie de message
    bool* partie_en_cours = malloc(sizeof(bool));
    *(partie_en_cours) = true;
    
    // Envoi des données connexion reussi
    char* buf = format_entete(codereq+2, player->id,player->eq);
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
    //on attends de recevoir la première grille complète

    setup_board(b);
    int size = 6+(b->w)*(b->h);
    char bufMessage[size];

    while(true){
      memset(bufMessage, 0, size);
      
      int recv=recvfrom(*sockMult,bufMessage,size,0,NULL,NULL);
      if(recv<0){
        perror("recv");
        exit(1);
      }
      
      int * enteteGrid=deformat_entete(bufMessage);
      int codereqGrid=enteteGrid[0];
      if(codereqGrid==11){
        free(enteteGrid);
        break;
      }
      free(enteteGrid);
    }
  
    free(buf);
    int num_requete;
    int count=0;

    count=0;
    
    deformat_fullgrid_2(bufMessage, b);

    init_View();
    connexion_udp(portUDP,addresse,player,codereq,partie_en_cours,&verrou);
    refresh_game_affichage(b, l);
    
    socklen_t addr_len = sizeof(client_addr);

    //mise ajour de la grille
    while (true) {
        memset(bufMessage, 0, size);
        int len = recvfrom(*sockMult, bufMessage, size, 0, (struct sockaddr*)&client_addr, &addr_len);
        if (len < 0) {
            perror("recvfrom failed");
            break;
        }

        int* entete = deformat_entete(bufMessage);
        if(entete[0]==11) {
          
          int* tmp2 = deformat_fullgrid_1(bufMessage);
          int tmp = tmp2[0];

          if(tmp>num_requete || (num_requete > 60000 && tmp < 1000)) {
            num_requete = tmp;
            deformat_fullgrid_2(bufMessage,b);
          }
          free(tmp2);

        }

        else if(entete[0]==12) {

          int* tmp2 = deformat_partialgrid_1(bufMessage);
          int tmp = tmp2[0];
          int nb_cases = tmp2[1];
          free(tmp2);

          if(tmp>num_requete || (num_requete > 60000 && tmp < 1000)) {
            num_requete = tmp;
            deformat_partialgrid_2(bufMessage,b,nb_cases);
          }

        }

        refresh_game_affichage(b, l);
    }
    free_board(b);

    curs_set(1); // Set the cursor to visible again
    endwin(); 
  
    free(player); free(l); free(b);

    return 0;
}

