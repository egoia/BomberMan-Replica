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

int main(int argc, char* argv[])
{   
    //connexion TCP
    if(argc < 3) {
      printf("ERREUR : format attendu :\n./mainClient [address] [port] [mode]");
      return 1;
    }
    char port = argv[2];
    char hostname = argv[1];
    char codereq = argv[3];

    board* b = malloc(sizeof(board));;
    line* l = malloc(sizeof(line));
    l->cursor = 0;
    joueur* player=malloc(sizeof(joueur));

    pos p ;
    p.x = 0; p.y = 0;
    player->posJ=p;

    init_View();
    
    while (true) {
        updateGameStatus();
        refresh_game_affichage(b, l);
        ACTION a = control(l);
        //update_bomb_player(player,b); // Mettre à jour le statut des bombes coté serveur 
        if (perform_action(b, player, a)) break;   
        usleep(30*1000); // 30 ms par cycle
    }
    free_board(b);

    curs_set(1); // Set the cursor to visible again
    endwin(); /* End curses mode */

    free(player); free(l); free(b);

    return 0;
}
