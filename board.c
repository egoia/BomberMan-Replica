#include "type.h"

#include <ncurses.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "board.h"

void setup_board(board* board) {
    int lines; int columns;
    getmaxyx(stdscr,lines,columns);
    board->h = lines - 2 - 1; // 2 rows reserved for border, 1 row for chat
    board->w = columns - 2; // 2 columns reserved for border
    board->grid = calloc((board->w)*(board->h),sizeof(char));
    srand(time(NULL)); // Initialise le générateur de nombres aléatoires
    for(int i =0;i<board->w;i++){
        for(int j =0;j<board->h;j++){
            int random_number = rand() % 10;
            if(random_number==1)
                set_grid(board,i,j,1);
            else{
                set_grid(board,i,j,2);
            }
        }

    }
    set_grid(board,0,0,0);
    set_grid(board,1,0,0);
    set_grid(board,0,1,0);
    set_grid(board,2,0,0);
    set_grid(board,0,2,0);
    set_grid(board,3,0,0);
    set_grid(board,0,3,0);

}

void free_board(board* board) {
    free(board->grid);
}

int get_grid(board* b, int x, int y) {
    return b->grid[y*b->w + x];
}

void set_grid(board* b, int x, int y, int v) {
    b->grid[y*b->w + x] = v;
}