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
#include "chat.h"
struct chatRecv{
  int *sockTCP;
  bool *partie_en_cours;
  Chat * chat;
  int equipe;
}chatRecv;

pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;


void* thread_chat(void* arg){
  struct chatRecv *data = (struct chatRecv *)arg;
  int* sock = data->sockTCP;
  while (1) {
      pthread_mutex_lock(&verrou);
      if(!(*(data->partie_en_cours))){
            pthread_mutex_unlock(&verrou);
          break;
      }
      pthread_mutex_unlock(&verrou);
      int recu = 0;
      char* entete=malloc(3*sizeof(char));
      memset(entete,0,3);
      while(recu<3){
        int rcv=recv(*sock,entete+recu,3-recu,0);
        if (rcv < 0) {
                perror("erreur recv tchat ");
                continue;
        }
        recu+=rcv;
      }
      recu=0;
      
      int * enteteChat=deformat_entete_tchat(entete);
      int len=enteteChat[3];
      if(enteteChat[0]==13||enteteChat[0]==14){   
        char* message=malloc(len*sizeof(char));
        memset(message,0,len);
        while(recu<len){      
          int rcv=recv(*sock,message+recu,len-recu,0);
          if (rcv < 0) {
                  perror("erreur recv tchat ");
                  continue;
          }       
          recu+=rcv;
        }
        if(enteteChat[0]==13){
              char buf[len+11];
              memset(buf,0,len+11);
              sprintf(buf,"Joueur %d : %s",enteteChat[1],message);
              add_message(data->chat,buf);
        }
        else{

          if(entete[2]==data->equipe){
              char buf[len+11];
              memset(buf,0,len+11);

              sprintf(buf,"Joueur %d : %s",enteteChat[1],message);
              add_message(data->chat,buf);
          }
        }
        free(message);
        free(entete);
        free(enteteChat);
      }
      else if(entete[0]==15){
        *(data->partie_en_cours)=false;
        afficher_joueurGagnant(entete[1]);
        free(entete);
      }
      else if(entete[0]==16){
        *(data->partie_en_cours)=false;
        afficher_EquipeGagnante(entete[2]);
        free(entete);
      }
  

      
  } 
  free(data->partie_en_cours);
  free(data->chat);
  close(*sock);
  free(sock);
  free(data);
  return NULL;
}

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

    joueur* player=malloc(sizeof(joueur));

    pos p ;
    p.x = 0; p.y = 0;
    player->posJ=p;
    player->id=entete[1];
    player->eq=entete[2];
    board* b = malloc(sizeof(board));
    bool* partie_en_cours = malloc(sizeof(bool));
    *(partie_en_cours) = true;
    line* textSend = malloc(sizeof(line));
    textSend->cursor = 0;
    memset(textSend->data,0,TEXT_SIZE);
    
    Chat* chat=malloc(sizeof(Chat));
    init_chat(chat);
    pthread_t recvChat_thread;
    struct chatRecv* allChat=malloc(sizeof(struct chatRecv));
    allChat->sockTCP=sock;
    allChat->partie_en_cours=partie_en_cours;
    allChat->chat=chat;
    allChat->equipe=player->eq;
    if (pthread_create(&recvChat_thread, NULL, thread_chat, allChat) != 0) {
        perror("Thread creation failed");
        close(*sock);
        free(b);
        free(partie_en_cours);
        free(textSend);
        free(chat);
        free(allChat);
        exit(EXIT_FAILURE);
    }
  
    int* sockMult=malloc(sizeof(int));
    struct sockaddr_in6 client_addr=connexion_multicast(portMdiff,addresse,sockMult);
    //connexion udp pour l'envoie de message

    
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
    
    deformat_fullgrid_2(bufMessage, b);
    pthread_mutex_lock(&verrou);
    init_View();
    pthread_mutex_unlock(&verrou);
    connexion_udp(*sock,portUDP,addresse,player,textSend,codereq,partie_en_cours,&verrou,chat);
  
    pthread_mutex_lock(&verrou);
    refresh_game_affichage(b, textSend,chat,atoi(argv[3]));
    pthread_mutex_unlock(&verrou);
    socklen_t addr_len = sizeof(client_addr);

    //mise ajour de la grille
    while (true) {
        if(!(*(partie_en_cours))){
          break;
      }
        memset(bufMessage, 0, size);
        int len = recvfrom(*sockMult, bufMessage, size, MSG_DONTWAIT , (struct sockaddr*)&client_addr, &addr_len);
        if (len < 0) {
            //perror("recvfrom failed");
            continue;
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

          pthread_mutex_lock(&verrou);
          refresh_game_affichage(b, textSend,chat,atoi(argv[3]));
          pthread_mutex_unlock(&verrou);
    }
    free_board(b);
    pthread_mutex_lock(&verrou);
    curs_set(1); // Set the cursor to visible again
    endwin(); 
    pthread_mutex_unlock(&verrou);
  
    free(player); free(textSend); free(b);free(chat);

    return 0;
}

