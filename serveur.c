#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>
#include <errno.h>
#include "board.h"
#include "gameUpdate.h"
#include "gameView.h"   
#include <time.h>
#include "formatage.h"

#define PORT 4242
#define ADDR "localhost"
#define PREF_MULTICAST_ADDR "ff12::"
#define FREQ 20

struct tcp_thread_args {
    int partie[4];
    int id_joueur;
    bool *partie_en_cours;
    pthread_mutex_t* mutex;
    pthread_mutex_t* mutex_tchat;
    int* nb_fini;
}tcp_thread_args;

struct game_args{
    board* plateau;
    int socket_mdiff;
    joueur* joueurs;
    struct sockaddr_in6 addr_mdiff;
    bool* inGame;
    pthread_mutex_t* mutex;
    action* actions;
    bool is_partie_equipe;
}game_args;

struct recv_args{
    action* actions;
    int sock_udp;
    joueur* joueurs;
    pthread_mutex_t* mutex;
    bool* partie_en_cours;
}recv_args;

case_t* changements(board* old, board* new, int* nb){
    size_t taille = 0;
    for(int x = 0; x<old->w; x++){
        for(int y = 0; y<old->h; y++){
            if(get_grid(old,x,y)!=get_grid(new,x,y)){
                taille++;
            }
        }
    }
    struct case_t* first_tab = malloc(taille*sizeof(case_t));
    int cpt = 0;
    for(int x = 0; x<old->w; x++){
        for(int y = 0; y<old->h; y++){
            if(get_grid(old,x,y)!=get_grid(new,x,y)){
                (*(first_tab+cpt)).position.x=x;
                (*(first_tab+cpt)).position.y=y;
                (*(first_tab+cpt)).valeur=get_grid(new,x,y);
                cpt++;
            }
        }
    }
    *(nb) = taille;
    return first_tab;
}

void* action_request(void* args){

    struct recv_args* mes_args = (struct recv_args*)(args);
    action* actions = mes_args->actions;
    int sock_udp = mes_args->sock_udp;
    pthread_mutex_t* mutex = mes_args->mutex;
    bool* partie_en_cours = mes_args->partie_en_cours;
    joueur* joueurs = mes_args->joueurs;

    while(1){

        for(size_t i = 0; i<4; ++i) {
            clock_t last_act = joueurs[i].afk;
            clock_t now = clock();
            int seconds_afk = (now-last_act) / CLOCKS_PER_SEC;
            if(seconds_afk>=60) {
                joueurs[i].status = -1;
            }
        }

        pthread_mutex_lock(mutex);
        if(!(*partie_en_cours))break;
        pthread_mutex_unlock(mutex);
        //recevoir les demandes des joueurs
        char buf[4];
        int rcv = recvfrom(sock_udp, buf, sizeof(buf), MSG_DONTWAIT,NULL,NULL);
        if (rcv < 0) {
            if(errno == EAGAIN || errno == EWOULDBLOCK) {
                // il n'y a rien a lire
                continue;
            }
            perror("erreur recv demandes d'action");
            continue;
        }
        int* mess = deformat_action(buf);
        int id_joueur = mess[1];
        joueurs[id_joueur].afk = clock();
        action act;
        if(mess[4]==4){
            pthread_mutex_lock(mutex);
            if((*(actions+id_joueur*2+1)).code==-1 || (*(actions+id_joueur*2+1)).num<mess[3] || ((*(actions+id_joueur*2+1)).num>60000 && mess[3]<1000)){
                act.code=4;
                act.num=mess[3];
                *(actions+mess[1]*2+1)=act;
            }
            pthread_mutex_unlock(mutex);
        }
        else{
            pthread_mutex_lock(mutex);
            if((*(actions+id_joueur*2)).code==-1 || (*(actions+id_joueur*2)).num<mess[3] || ((*(actions+id_joueur*2)).num>60000 && mess[3]<1000)){
                act.code=mess[4];
                act.num=mess[3];
                *(actions+mess[1]*2)=act;
            }
            pthread_mutex_unlock(mutex);
        }
        fprintf(stderr, "AFFICHAGE 2222 (ligne 132)\n");
        free(mess);
        fprintf(stderr, "AFFICHAGE 3333 (ligne 134)\n");
    }
    close(sock_udp);
    fprintf(stderr, "AFFICHAGE 4444 (ligne 137)\n");
    //free(mes_args);
    fprintf(stderr, "AFFICHAGE 5555 (ligne 139)\n");
    return NULL;
}

void* game_serv(void* args){

    struct game_args* mes_args = (struct game_args*)(args);

    struct board* plateau = mes_args->plateau;
    struct joueur* joueurs = mes_args->joueurs;
    bool is_partie_equipe = mes_args->is_partie_equipe;
    
    struct board* delay_board = malloc(sizeof(board));
    delay_board->grid = malloc(plateau->h*plateau->w);
    memcpy(delay_board->grid, plateau->grid, plateau->h*plateau->w);
    delay_board->h=plateau->h;
    delay_board->w=plateau->w;
    //actions des joueurs
    //le dernier mouvement demandé par le joueur id est stocké à actions[id*2] et sa derniere demande de bombe à actions[id*2+1]
    struct action* actions = mes_args->actions;
    clock_t current_time;
    clock_t time_at_freq=clock();
    clock_t time_at_sec=clock()-CLOCKS_PER_SEC; // soustraction pour que la boucle envoie le plateau entier dès la première itération
    int num = 0;

    while(1){
        int nb_morts=0;
        for(int i = 0; i<4; i++){//verifier si tous les joueurs sont KO
            if((*(joueurs+i)).status==-1) nb_morts++;
        }

        if(is_partie_equipe){
            if(nb_morts>=2) {
                if((( (*(joueurs+0)).status==-1 ) && ( (*(joueurs+1)).status==-1 ))
                   || (( (*(joueurs+2)).status==-1 ) && ( (*(joueurs+3)).status==-1 ))) {
                    pthread_mutex_lock(mes_args->mutex);
                    *(mes_args->inGame)=false;
                    pthread_mutex_unlock(mes_args->mutex);
                    break; 
                }
            }
        }
        else {
            if(nb_morts>=3){
                pthread_mutex_lock(mes_args->mutex);
                *(mes_args->inGame)=false;
                pthread_mutex_unlock(mes_args->mutex);
                break;
            }
        }
        current_time=clock();
        int freq_time_diff = (int)(current_time - time_at_freq) / CLOCKS_PER_SEC *1000;
        int sec_time_diff = (int)(current_time - time_at_sec) / CLOCKS_PER_SEC *1000;

        if(freq_time_diff>=FREQ){
            //enlever zone de danger
            update_dangerzone(delay_board);
            
            //update les bombes
            for(int i=0; i<4; i++){
                pthread_mutex_lock(mes_args->mutex);
                update_bomb_player((joueurs+i), delay_board, freq_time_diff);
                pthread_mutex_unlock(mes_args->mutex);
            }

            //est ce que des gens sont morts
            for(int i=0; i<4; i++){
                pthread_mutex_lock(mes_args->mutex);
                playerDead((joueurs+i), delay_board);
                pthread_mutex_unlock(mes_args->mutex);
            }
            
            //traiter les derniere demandes des joueurs
            for(int i=0; i<4; i++){
                for(int j = 0; j<2; j++){
                    pthread_mutex_lock(mes_args->mutex);
                    if((*(joueurs+i)).status!=-1){
                        if((*(actions+i*2+j)).code!=-1){
                            perform_action(delay_board, (joueurs+i), *(actions+i*2+j));
                            (actions+i*2+j)->code=-1;
                        }
                    }
                    pthread_mutex_unlock(mes_args->mutex);
                }
            }
            
            //send partial board
            int* nb = malloc(sizeof(int));
            *nb = -1;
            case_t* changes = changements(plateau,delay_board,nb);
            char* message = format_partialgrid(12,0,0,num,*nb,changes);
            num = (num + 1)%65536;
            int taille_partial_grid = 5+3*(*nb);
            int envoye = sendto(mes_args->socket_mdiff, message, taille_partial_grid, 0, (struct sockaddr *)&(mes_args->addr_mdiff), sizeof((mes_args->addr_mdiff)));
            if (envoye < 0) {
                perror("erreur send partial grid");
                break;
            }
            free(changes);
            free(message);
            free(nb);
            //plateau = delayboard
            memcpy(plateau->grid,delay_board->grid, plateau->h*plateau->w);

            time_at_freq= clock();
        }

        if(sec_time_diff>=1000){
            //send complete board
            char* message = format_fullgrid(11,0,0,num,plateau);
            num = (num + 1)%65536;
            int taille = plateau->h*(plateau->w)+6;
            
            int envoye = sendto(mes_args->socket_mdiff, message, taille, 0, (struct sockaddr *)&(mes_args->addr_mdiff), sizeof((mes_args->addr_mdiff)));
            if (envoye < 0) {
                perror("erreur send fullgrid ");
                break;
            }

            free(message);
            time_at_sec = clock();
        }
    }
    
    //free
    free(joueurs);
    free(actions);
    free_board(plateau);
    free_board(delay_board);
    free(delay_board);
    free(plateau);
    free(mes_args);
    fprintf(stderr, "AFFICHAGE 11111\n");

    return NULL;
}

void *communication_tcp(void *args) {

    struct tcp_thread_args *mes_args = (struct tcp_thread_args *)args;
    int* partie = mes_args->partie;
    int id = mes_args->id_joueur;
    int sock = mes_args->partie[id];
    bool* partie_en_cours = mes_args->partie_en_cours;
    pthread_mutex_t* mutex = mes_args->mutex;
    pthread_mutex_t* mutex_tchat = mes_args->mutex_tchat;
    int* nb_fini = mes_args->nb_fini;
    
    while(1) {
        pthread_mutex_lock(mutex);
        if(!*partie_en_cours){
            break;
        }
        pthread_mutex_unlock(mutex);
        char* buf = malloc(3);
        int recu = 0;
        while(recu!=3) {
            pthread_mutex_lock(mutex_tchat);
            int rcv = recv(sock, buf+recu, sizeof(buf)-recu, MSG_DONTWAIT);
            pthread_mutex_unlock(mutex_tchat);
            if (rcv < 0) {
                if(errno == EAGAIN || errno == EWOULDBLOCK) {
                    // il n'y a rien a lire
                    break;
                }
                perror("erreur recv tchat entete");
                break;
            }
            else if(rcv==0){//au cas ou ya pas de message
                break;
            }
            recu+=rcv;
        }
        if(recu==0){
            continue;
        }


        int* msg_deformate = deformat_entete_tchat(buf);
        free(buf);
        int len = msg_deformate[3];
        char* buf2 = malloc(len);
        recu = 0;
        while(recu!=len) {
            pthread_mutex_lock(mutex_tchat);
            int rcv = recv(sock, buf2+recu, sizeof(buf2)-recu, 0);
            pthread_mutex_unlock(mutex_tchat);
            if (rcv < 0) {
                perror("erreur recv tchat ");
                continue;
            }
            recu+=rcv;
        }

        char* message = format_tchat(msg_deformate[0], msg_deformate[1], msg_deformate[2], len, buf2);
        free(buf2);
        for(size_t i = 0; i<4; ++i) {
            if (i!=id) {
                int env = 0;
                pthread_mutex_lock(mutex_tchat);
                while(env<len) {
                    int envoye = send(partie[i], message+env, sizeof(message)-env, 0);
                    if (envoye < 0) {
                        perror("erreur send");
                        continue;
                    }
                    env+=envoye;
                }
                pthread_mutex_unlock(mutex_tchat);
            }
        }               
        
        free(message);
        free(msg_deformate);
    }

    // on envoie le msg "partie terminée" formaté au client
    int env = 0;
    int eq = (id>1) ? 1 : 0;
    char* buf = format_entete(15,id,eq);
    pthread_mutex_lock(mutex_tchat);
    while(env<2) {//MUTEX
        int envoye = send(sock, buf+env, sizeof(buf)-env, 0);
        if (envoye < 0) {
            perror("erreur send");
            continue;
        }
        env+=envoye;
    }
    fprintf(stderr, "AFFICHAGE 6666 (ligne 368)\n");
    free(buf);
    fprintf(stderr, "AFFICHAGE 7777 (ligne 370)\n");
    pthread_mutex_unlock(mutex_tchat);
    fprintf(stderr, "AFFICHAGE 8888 (ligne 372)\n");
    free(partie);
    fprintf(stderr, "AFFICHAGE 9999 (ligne 374)\n");
    pthread_mutex_lock(mutex_tchat);
    *(nb_fini)+=1;
    if(*nb_fini==4){
        pthread_mutex_destroy(mutex);
        fprintf(stderr, "AFFICHAGE 10101010 (ligne 379)\n");
        free(mutex);
        fprintf(stderr, "AFFICHAGE ONZE (ligne 381)\n");
        pthread_mutex_destroy(mutex_tchat);
        fprintf(stderr, "AFFICHAGE 121212 (ligne 383)\n");
        free(mutex_tchat);
        fprintf(stderr, "AFFICHAGE 131313 (ligne 385)\n");
        free(nb_fini);    
        fprintf(stderr, "AFFICHAGE 141414 (ligne 387)\n");
        free(partie_en_cours);
        fprintf(stderr, "AFFICHAGE 151515 (ligne 389)\n");
    }
    pthread_mutex_unlock(mutex_tchat);
    fprintf(stderr, "AFFICHAGE 161616 (ligne 392)\n");
    free(mes_args);
    fprintf(stderr, "AFFICHAGE 171717 (ligne 394)\n");

    return NULL;
}

int new_udp(int port) {
    int sock_fd = socket(PF_INET6, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        perror("création socket serveur udp échouée");
        exit(1);
    }

    struct sockaddr_in6 servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin6_family = AF_INET6;
    inet_pton(AF_INET6, ADDR, &servaddr.sin6_addr);
    servaddr.sin6_port = htons(port);

    if((bind(sock_fd, (struct sockaddr *)&servaddr, sizeof(servaddr)))<0) {
        perror("echec bind");
        exit(1);
    }

    return sock_fd;
}

int new_mdiff(int port, char* address, struct sockaddr_in6* servaddr) {
    int sock_fd = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        perror("création socket serveur udp échouée");
        exit(1);
    }
    
    memset(servaddr, 0, sizeof(*servaddr));
    servaddr->sin6_family = AF_INET6;
    servaddr->sin6_port = htons(port);
    inet_pton(AF_INET6, address, &servaddr->sin6_addr);

    /*int ifindex = if_nametoindex("eth0");
    if(ifindex == 0) {
        perror("if_nametoindex");
    }*/

    int ifindex = 0;
    if(setsockopt(sock_fd, IPPROTO_IPV6, IPV6_MULTICAST_IF, &ifindex, sizeof(ifindex)))
        perror("erreur initialisation de l’interface locale");

    return sock_fd;
}

char* new_adress_mdiff(int i){
    char suf_add_mdiff[4];
    snprintf(suf_add_mdiff, sizeof(suf_add_mdiff), "%x", i);

    char* add_mdiff = malloc(INET6_ADDRSTRLEN);
    snprintf(add_mdiff, INET6_ADDRSTRLEN, "%s%s", PREF_MULTICAST_ADDR, suf_add_mdiff);
    return add_mdiff;
}

int main(int argc, char** argv) {
   // initscr();
    if(argc<2){
        fprintf(stderr,"Format incorrect\n");
        exit(1);
    }
    // Création socket serveur
    int socket_serveur = socket(PF_INET6, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        perror("création socket_serveur échouée");
        exit(1);
    }

    // serveur polymorphe 
    int no = 0;
    int r = setsockopt(socket_serveur, IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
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
    int* partie_solo = malloc(4*sizeof(int));
    int nbj_solo = 0;

    int* partie_equipe = malloc(4*sizeof(int));
    int nbj_ekip = 0;

    bool* is_solo_en_cours = malloc(sizeof(bool));
    *is_solo_en_cours = true;
    bool* is_equipe_en_cours = malloc(sizeof(bool));
    *is_equipe_en_cours = true;

    // Serveurs UDP
    int port = 49152;
    int sock_udp_solo = new_udp(port);
    int port_UDP_solo = port;
    port+=1;
    int sock_udp_equipe = new_udp(port);
    int port_UDP_equipe = port;
    port+=1;

    // multidiff
    int cpt_mdiff = 0;
    char* adr_mdiff_solo = new_adress_mdiff(cpt_mdiff);
    int port_mdiff_solo = port;
    struct sockaddr_in6 sock_adresse_mdiff_solo; 
    int sock_mdiff_solo = new_mdiff(port_mdiff_solo, adr_mdiff_solo, &sock_adresse_mdiff_solo);
    cpt_mdiff+=1;
    port+=1;

    char* adr_mdiff_equipe = new_adress_mdiff(cpt_mdiff);
    int port_mdiff_equipe = port;
    struct sockaddr_in6 sock_adresse_mdiff_equipe; 
    int sock_mdiff_equipe = new_mdiff(port_mdiff_equipe, adr_mdiff_equipe, &sock_adresse_mdiff_equipe);
    cpt_mdiff+=1;
    
    while(1) {
        
        int* socket_client = malloc(sizeof(int));
        
        *(socket_client) = accept(socket_serveur, NULL, NULL);

        if (*(socket_client) == -1) {
            perror("création socket_client échouée");
            free(socket_client);
            continue;
        }
        
        char* buf = malloc(2); // 16 bits 2 octets
        memset(buf, 0, 2);
        int rec = 0;
        while(rec<2){
            int rcv = recv(*socket_client, buf+rec, sizeof(buf)-rec, 0);
            if (rcv < 0) {
                perror("erreur recv integration partie");
                close(*socket_client);
                free(socket_client);
                continue;
            }
            rec+=rcv;
        }
        
        // création des parties solo et equipes
        int* entete = deformat_entete(buf);
        int codereq = entete[0]; 
        free(buf);
        free(entete);
        int id_joueur;
        int id_equipe = 0;
        if(codereq==1){ 
            if(nbj_solo == 4 ) {
                port = (port!=65535) ? port+1 : 49152;
                sock_udp_solo = new_udp(port);
                port_UDP_solo = port;

                partie_solo = malloc(4*sizeof(int));
                nbj_solo = 0;

                port = (port!=65535) ? port+1 : 49152;
                sock_mdiff_solo = new_mdiff(port, adr_mdiff_solo, &sock_adresse_mdiff_solo);
                port_mdiff_solo = port;
                cpt_mdiff+=1;
                
            }
            *(partie_solo+nbj_solo) = *(socket_client);
            id_joueur = nbj_solo;
            nbj_solo+=1;
                
            // Envoi des infromations au client 
            char* a_envoyer =  format_adress_mdiff(9, id_joueur, 0, port_UDP_solo, port_mdiff_solo, adr_mdiff_solo);
            int t = 22;
            int sent = 0;
            while (sent<t) {
                
                int envoi = send(*socket_client, a_envoyer+sent, t-sent, 0);
                if (envoi < 0) {
                    perror("Erreur send info au client");
                    continue;
                }
                sent+=envoi;
            }
             
        }
        else if(codereq==2){
            if(nbj_ekip == 4) {
                port = (port!=65535) ? port+1 : 49152;
                sock_udp_equipe = new_udp(port);
                port_UDP_equipe = port;

                partie_equipe = malloc(4*sizeof(int));
                nbj_ekip = 0;

                port = (port!=65535) ? port+1 : 49152;
                adr_mdiff_equipe = new_adress_mdiff(cpt_mdiff);
                sock_mdiff_equipe = new_mdiff(port, adr_mdiff_equipe, &sock_adresse_mdiff_equipe);
                port_mdiff_equipe = port;
                cpt_mdiff+=1;
            }
            *(partie_equipe+nbj_ekip) = *(socket_client);
            id_joueur = nbj_ekip;
            nbj_ekip+=1;
            id_equipe = (nbj_ekip<3) ? 0 : 1;

             // Envoi des infromations au client 
            char* a_envoyer =  format_adress_mdiff(10, id_joueur, id_equipe, port_UDP_equipe, port_mdiff_equipe, adr_mdiff_equipe);
            int t = sizeof(a_envoyer);
            int sent = 0;
            while (sent!=t) {
                int envoi = send(*socket_client, a_envoyer+sent, t-sent, 0);
                if (envoi < 0) {
                    perror("Erreur send info au client");
                    continue;
                }
                sent+=envoi;
            }
        }
        else {
            // erreur impossible
            continue;
        }

        // Réception confirmation du joueur
        char* buf_confirm = malloc(2);
        int rec2 = 0;

        while(rec2<2){
            
            int rcv = recv(*socket_client, buf_confirm+rec2, sizeof(buf_confirm)-rec2, 0);
            if (rcv < 0) {
                perror("erreur recv confirmation");
                close(*socket_client);
                free(socket_client);
                continue;
            }
            rec2+=rcv;
        }
                
        int* entete2 = deformat_entete(buf_confirm);
        codereq = entete2[0]; 
        free(buf_confirm);
        free(entete2);

        if(codereq==3) {
            
            if(nbj_solo==4) {
                
                pthread_mutex_t *mutex;
                mutex = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
                if(pthread_mutex_init(mutex, NULL)!=0){
                    perror("Initialisation de mutex");
                    exit(EXIT_FAILURE);
                }
                pthread_mutex_t *mutex_tchat;
                mutex_tchat = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
                if(pthread_mutex_init(mutex_tchat, NULL)!=0) {
                    perror("Initialisation de mutex_tchat");
                    exit(EXIT_FAILURE);
                }
                int* nb_fini = malloc(sizeof(int));
                *nb_fini = 0;
                for(size_t i = 0; i<4; ++i) {
                    pthread_t thread;
                    struct tcp_thread_args *mes_args = malloc(sizeof(struct tcp_thread_args));
                    if (mes_args == NULL) {
                        perror("Malloc failed for mes_args");
                        exit(EXIT_FAILURE);
                    }
                    for (int i = 0; i < 4; i++) {
                        mes_args->partie[i] = partie_solo[i];
                    }
                    mes_args->id_joueur = i;
                    mes_args->id_joueur = i;
                    mes_args->partie_en_cours = is_solo_en_cours;
                    mes_args->mutex = mutex;
                    mes_args->mutex_tchat = mutex_tchat;
                    mes_args->nb_fini = nb_fini;
                
                    if(pthread_create(&thread, NULL, communication_tcp, (void *)mes_args)){
                        perror("pthread_create");
                        continue;
                    }
                }

                struct board* plateau = malloc(sizeof(board));
                struct joueur* joueurs = setup_board(plateau);

                pthread_t thread1;

                struct game_args *partie_args = malloc(sizeof(struct game_args));
                
                partie_args->socket_mdiff = sock_mdiff_solo;
                partie_args->addr_mdiff = sock_adresse_mdiff_solo;
                partie_args->inGame = is_solo_en_cours;
                partie_args->mutex = mutex;
                partie_args->joueurs = joueurs;
                partie_args->plateau = plateau;
                action* actions = malloc(sizeof(action)*8);
                for(int i =0; i<8; i++){
                    (*(actions+i)).code=-1;
                }
                partie_args->actions = actions;

                if(pthread_create(&thread1, NULL, game_serv, (void *)partie_args)){
                    perror("pthread_create");
                    continue;
                }

                //thread reception données
                pthread_t thread2;
                struct recv_args *req_args = malloc(sizeof(struct game_args));
                
                req_args->sock_udp = sock_udp_solo;
                req_args->partie_en_cours = is_solo_en_cours;
                req_args->mutex = mutex;
                req_args->actions = actions;
                req_args->joueurs = joueurs;
                if(pthread_create(&thread2, NULL, action_request, (void *)req_args)){
                    perror("pthread_create");
                    continue;
                }
            }
        }
        else if(codereq==4) {
            if(nbj_ekip==4) {
                pthread_mutex_t *mutex;
                mutex = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
                if(pthread_mutex_init(mutex, NULL)!=0){
                    perror("Initialisation de mutex");
                    exit(EXIT_FAILURE);
                }
                pthread_mutex_t *mutex_tchat;
                mutex_tchat = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
                if(pthread_mutex_init(mutex_tchat, NULL)!=0) {
                    perror("Initialisation de mutex_tchat");
                    exit(EXIT_FAILURE);
                }
                int* nb_fini = malloc(sizeof(int));
                *nb_fini = 0;
                for(size_t i = 0; i<4; ++i) {
                    pthread_t thread;
                    struct tcp_thread_args *mes_args = malloc(sizeof(struct tcp_thread_args));
                    if (mes_args == NULL) {
                        perror("Malloc failed for mes_args");
                        exit(EXIT_FAILURE);
                    }
                    for (int i = 0; i < 4; i++) {
                        mes_args->partie[i] = partie_equipe[i];
                    }
                    mes_args->id_joueur = i;
                    mes_args->id_joueur = i;
                    mes_args->partie_en_cours = is_equipe_en_cours;
                    mes_args->mutex = mutex;
                    mes_args->mutex_tchat = mutex_tchat;
                    mes_args->nb_fini = nb_fini;
                
                    if(pthread_create(&thread, NULL, communication_tcp, (void *)mes_args)){
                        perror("pthread_create");
                        continue;
                    }
                }

                struct board* plateau = malloc(sizeof(board));
                struct joueur* joueurs = setup_board(plateau);

                pthread_t thread1;

                struct game_args *partie_args = malloc(sizeof(struct game_args));
                
                partie_args->socket_mdiff = sock_mdiff_equipe;
                partie_args->addr_mdiff = sock_adresse_mdiff_equipe;
                partie_args->inGame = is_equipe_en_cours;
                partie_args->mutex = mutex;
                partie_args->joueurs = joueurs;
                partie_args->plateau = plateau;
                action* actions = malloc(sizeof(action)*8);
                for(int i =0; i<8; i++){
                    (*(actions+i)).code=-1;
                }
                partie_args->actions = actions;

                if(pthread_create(&thread1, NULL, game_serv, (void *)partie_args)){
                    perror("pthread_create");
                    continue;
                }

                //thread reception données
                pthread_t thread2;
                struct recv_args *req_args = malloc(sizeof(struct game_args));
                
                req_args->sock_udp = sock_udp_equipe;
                req_args->partie_en_cours = is_equipe_en_cours;
                req_args->mutex = mutex;
                req_args->actions = actions;
                req_args->joueurs = joueurs;
                if(pthread_create(&thread2, NULL, action_request, (void *)req_args)){
                    perror("pthread_create");
                    continue;
                }
            }
        }
    }
    close(socket_serveur);
    return 0;
}