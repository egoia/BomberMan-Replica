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

    fprintf(stderr,"add mdiff: %s\n", addresse);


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
    //init_View();
    int* sockMult=malloc(sizeof(int));
    struct sockaddr_in6 client_addr=connexion_multicast(portMdiff,addresse,sockMult);
    // Envoi des données connexion reussi
    char* buf = format_entete(atoi(codereq)+2, player->id,player->eq);
    int envoi = 0;
    fprintf(stderr,"iciav\n");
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
    char bufPartialGrid[3];
    fprintf(stderr,"attends\n");
    while(true){
      fprintf(stderr,"lo\n");
      while(recu<2){
        fprintf(stderr,"lo2\n");
        int recv=recvfrom(*sockMult,bufEntete+recu,2-recu,0,NULL,NULL);
        if(recv<0){
          perror("recv");
          exit(1);
        }
        recu+=recv;
      }
      fprintf(stderr, "DEBUG 1\n");
      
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
      fprintf(stderr, "DEBUG 2\n");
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
    char bufInfoGrille[4];
    fprintf(stderr, "DEBUG 3\n");
    while(count<4){
      int recv=recvfrom(*sockMult,bufInfoGrille+recu,4-count,0,NULL,NULL);
        if(recv<0){
          perror("recv");
          exit(1);
        }
        count+=recv;
    }
    count=0;
    int* infoGrille=deformat_fullgrid_1(bufInfoGrille);
    num_requete=infoGrille[0];
    int hauteur=infoGrille[1];
    int largeur=infoGrille[2];
    setup_board(b);
    int taille=hauteur*largeur;
    char grille[taille];
    fprintf(stderr, "DEBUG 4\n");
    while(count<taille){
      int recv=recvfrom(*sockMult,grille+recu,taille-count,0,NULL,NULL);
        if(recv<0){
          perror("recv");
          exit(1);
        }
        count+=recv;
    }
  fprintf(stderr,"recu grille\n");
    init_View();
    refresh_game_affichage(b, l);
    //connexion udp pour l'envoie de message
    connexion_udp(portUDP,addresse,b,player);
    
    
    char buffer[BUF_SIZE];
    socklen_t addr_len = sizeof(client_addr);
    //mise ajour de la grille
    while (true) {
      fprintf(stderr, "DEBUG 5\n");

        int len = recvfrom(*sock, buffer, BUF_SIZE, 0, (struct sockaddr*)&client_addr, &addr_len);
        
        if (len < 0) {
            perror("recvfrom failed");
            break;
        }
        update_game(buffer, b);
        fprintf(stderr,"iciboucle 3\n");
        refresh_game_affichage(b, l);
         fprintf(stderr,"iciboucle 4\n");
        usleep(30*1000);
    }
    free_board(b);

    curs_set(1); // Set the cursor to visible again
    endwin(); 
  
    free(player); free(l); free(b);

    return 0;
}

