#include <ncurses.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "type.h"
#include "board.h"
void explode_bomb(struct board* jeu,struct bombe* bombe);

ACTION control(/*line* l*/) {
    int c;
    int prev_c = ERR;
    // We consume all similar consecutive key presses
    while ((c = getch()) != ERR) { // getch returns the first key press in the queue
        if (prev_c != ERR && prev_c != c) {
            ungetch(c); // put 'c' back in the queue
            break;
        }
        prev_c = c;
    }
    ACTION a = NONE;
    switch (prev_c) {
        case ERR: break;
        case KEY_LEFT:
            a = LEFT; break;
        case KEY_RIGHT:
            a = RIGHT; break;
        case KEY_UP:
            a = UP; break;
        case KEY_DOWN:
            a = DOWN; break;
        case 'a':
            a = DROP_BOMB; break;
        case 'e':
            a = CANCEL; break;
        case 'q':
            a = QUIT; break;
        /*case KEY_BACKSPACE:
            if (l->cursor > 0) l->cursor--;
            break;
        default:
            if (prev_c >= ' ' && prev_c <= '~' && l->cursor < TEXT_SIZE)
                l->data[(l->cursor)++] = prev_c;
            break;*/
    }
    return a;
}

//maj du jeu dans le serveur
bool perform_action(board* b, joueur* player, ACTION a) {
    
    if(get_grid(b,player->posJ.x,player->posJ.y)==5){
        player->status=-1;
        return true;
    }

    int xd = 0;
    int yd = 0;
    switch (a) {
        case LEFT:
            
            xd = -1; yd = 0; break;
        case RIGHT:
            xd = 1; yd = 0; break;
        case UP:
            xd = 0; yd = -1; break;
        case DOWN:
            xd = 0; yd = 1; break;
        case DROP_BOMB :
        
        for (int i = 0; i < 2; i++) {
            if (player->listeBombe[i].status == 0) { // Bombe disponible pour être posée
                player->listeBombe[i].status = 1; // Bombe en cours
                player->listeBombe[i].position.x = player->posJ.x;
                player->listeBombe[i].position.y = player->posJ.y;
                player->listeBombe[i].time_left = 100; 
                set_grid(b, player->posJ.x, player->posJ.y, 3); // Affiche la bombe sur la grille

                break;
            }
        }   
            return false;
        case QUIT:
            return true;
        default: break;
    }
    
    int newX = player->posJ.x + xd;
    int newY = player->posJ.y + yd;

    //On verifie si le joueurs est dans les limites du terrain
    if (newX >= 0 && newX < b->w && newY >= 0 && newY < b->h) {
        int gridValue = get_grid(b, newX, newY);
        //on verifie si il y a un mur ou une bombe 
        if (gridValue != 1 && gridValue != 2 && gridValue != 4) {
            /*if(get_grid(b, player->posJ.x, player->posJ.y)!=4){
            set_grid(b, player->posJ.x, player->posJ.y, 0); // Marquer la nouvelle position
            }*/
            player->posJ.x = newX;
            player->posJ.y = newY;
            //if(get_grid(b, player->posJ.x, player->posJ.y)!=4){
                //set_grid(b, player->posJ.x, player->posJ.y, 3); // Marquer la nouvelle position
            //}
            
        }
    }
    return false;
}

void update_bomb_player(struct joueur* player,struct board* jeu) {
    for (int i = 0; i < 2; i++) {
        if(player->listeBombe[i].status==1){
            if (player->listeBombe[i].time_left > 0) {
                player->listeBombe[i].time_left--;
                if (player->listeBombe[i].time_left == 0) {
                    explode_bomb(jeu, &player->listeBombe [i]);
                }
            }
        }
    }
}

void explode_bomb(struct board* jeu, struct bombe* bombe) {
    int x = bombe->position.x;
    int y = bombe->position.y;
    bombe->status = 0;  

    // Haut
    for (int i = 0; i < 3; i++) {
        if (y - i < 0 || get_grid(jeu, x, y - i) == 1) break;
        set_grid(jeu, x, y - i, 4);
    }

    // Bas
    for (int i = 0; i < 3; i++) {
        if (y + i >= jeu->h || get_grid(jeu, x, y + i) == 1) break;
        set_grid(jeu, x, y + i, 4);
        
    }

    // Gauche
    for (int i = 0; i < 3; i++) {
        if (x - i < 0 || get_grid(jeu, x - i, y) == 1) break;
        set_grid(jeu, x - i, y, 4);
       
    }

    // Droite
    for (int i = 0; i < 3; i++) {
        if (x + i >= jeu->w || get_grid(jeu, x + i, y) == 1) break;
        set_grid(jeu, x + i, y, 4);
       
    }

    // Diagonales
    if (x + 1 < jeu->w && y + 1 < jeu->h && get_grid(jeu, x + 1, y + 1) != 2) {
        set_grid(jeu, x + 1, y + 1, 4);
       
    }
    if (x - 1 >= 0 && y - 1 >= 0 && get_grid(jeu, x - 1, y - 1) != 1) {
        set_grid(jeu, x - 1, y - 1, 4);
      
    }
    if (x + 1 < jeu->w && y - 1 >= 0 && get_grid(jeu, x + 1, y - 1) != 1) {
        set_grid(jeu, x + 1, y - 1, 4);
    }
    if (x - 1 >= 0 && y + 1 < jeu->h && get_grid(jeu, x - 1, y + 1) != 1) {
        set_grid(jeu, x - 1, y + 1, 4);
      
    }
    
}

void playerDead(joueur* player,board * jeu){
    if(get_grid(jeu,player->posJ.x,player->posJ.y)==4){
        player->status=-1;
    }
}