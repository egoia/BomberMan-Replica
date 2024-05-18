#ifndef GAMEVIEW_H  
#define GAMEVIEW_H
#include "type.h"

void update_input_line(line *send);
void refresh_game_affichage(board* b, line* send,Chat* chat);
void init_View();

#endif