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
    int recu=0;
    char bufEntete[2];
    memset(bufEntete, 0, 2);
    char bufPartialGrid[3];
    memset(bufPartialGrid, 0, 3);
    while(true){
      while(recu<2){
        int recv=recvfrom(*sockMult,bufEntete+recu,2-recu,0,NULL,NULL);
        if(recv<0){
          perror("recv");
          exit(1);
        }
        recu+=recv;
      }
      
      recu=0;
      int * enteteGrid=deformat_entete(bufEntete);
      int codereqGrid=enteteGrid[0];
      if(codereqGrid==11)break;

      while(recu<3){
        int recv=recvfrom(*sockMult,bufPartialGrid+recu,3-recu,0,NULL,NULL);
        if(recv<0){
          perror("recv");
          exit(1);
        }
        recu+=recv;
      }

      recu=0;
      int * tab=deformat_partialgrid_1(bufPartialGrid);
      int nb=tab[2];
      char buff[3*nb];
      memset(buff, 0, 3*nb);
      while(recu<3*nb){
        int recv=recvfrom(*sockMult,buff+recu,(3*nb)-recu,0,NULL,NULL);
        if(recv<0){
          perror("recv");
          exit(1);
        }
        recu+=recv;
      }
      free(enteteGrid);
      free(tab);
    }
  
    free(buf);
    int num_requete;
    int count=0;
    setup_board(b);
    int size = 4+(b->w)*(b->h);
    char bufGrille[size];
    memset(bufGrille, 0, size);
    while(count<size){
      int recv=recvfrom(*sockMult,bufGrille+count,size-count,0,NULL,NULL);
        if(recv<0){
          perror("recv");
          exit(1);
        }
        count+=recv;
    }
    count=0;
    int* deformat_grille = deformat_fullgrid_1(bufGrille);
    num_requete = deformat_grille[0];
    free(deformat_grille);
    deformat_fullgrid_2(bufGrille, b);

    init_View();
    connexion_udp(portUDP,addresse,player,codereq,partie_en_cours,&verrou);
    refresh_game_affichage(b, l);
    
    socklen_t addr_len = sizeof(client_addr);
    //mise ajour de la grille
    while (true) {
        char buf_entete[2];
        memset(buf_entete, 0, 2);
        int r = 0;
        while(r<2) {
          int len = recvfrom(*sockMult, buf_entete+r, 2-r, 0, (struct sockaddr*)&client_addr, &addr_len);
          if (len < 0) {
              perror("recvfrom failed");
              break;
          }
          r+=len;
        }

        int* entete = deformat_entete(buf_entete);
        if(entete[0]==11) {
          char buf_grille[size];
          memset(buf_grille, 0, size);
          int lu = 0;
          while(lu<size) {
            int len = recvfrom(*sockMult, buf_grille+lu, size-lu, 0, (struct sockaddr*)&client_addr, &addr_len);
            if (len < 0) {
                perror("recvfrom failed");
                break;
            }
            lu+=len;
          }
          
          int* tmp2 = deformat_fullgrid_1(buf_grille);
          int tmp = tmp2[0];
          

          if(tmp>num_requete || (num_requete > 60000 && tmp < 1000)) {
            num_requete = tmp;
            deformat_fullgrid_2(buf_grille,b);
          }
          free(tmp2);


        }

        else if(entete[0]==12) {
          char buf_grille[4];
          memset(buf_grille, 0, 4);
          int r = 0;
          while(r<4) {
            int len = recvfrom(*sockMult, buf_grille+r, 4-r, 0, (struct sockaddr*)&client_addr, &addr_len);
            if (len < 0) {
                perror("recvfrom failed");
                break;
            }
            r+=len;
          }

          int* tmp2 = deformat_partialgrid_1(buf_grille);
          int tmp = tmp2[0];
          int nb_cases = tmp2[1];
          free(tmp2);

          r = 0;
          char buf_cases[nb_cases*3];
          memset(buf_cases, 0, nb_cases*3);
          while(r<nb_cases*3) {
            int len = recvfrom(*sockMult, buf_cases+r, nb_cases*3-r, 0, (struct sockaddr*)&client_addr, &addr_len);
            if (len < 0) {
                perror("recvfrom failed");
                break;
            }
            r+=len;
          }

          if(tmp>num_requete || (num_requete > 60000 && tmp < 1000)) {
            num_requete = tmp;
            deformat_partialgrid_2(buf_cases,b,nb_cases);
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

