// Build with -lncurses option

#include <ncurses.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TEXT_SIZE 255

typedef enum ACTION { NONE, UP, DOWN, LEFT, RIGHT, QUIT } ACTION;

typedef struct board {
    char* grid;
    int w;
    int h;
} board;

typedef struct line {
    char data[TEXT_SIZE];
    int cursor;
} line;

typedef struct pos {
    int x;
    int y;
} pos;

#define WIDTH 16
#define HEIGHT 16
int get_grid(board* b, int x, int y) {
    return b->grid[y*b->w + x];
}

void set_grid(board* b, int x, int y, int v) {
    b->grid[y*b->w + x] = v;
}
void setup_board(board* board) {
    /*int lines; int columns;
    getmaxyx(stdscr,lines,columns);*/
    board->h = HEIGHT; // 2 rows reserved for border, 1 row for chat
    board->w =  WIDTH; // 2 columns reserved for border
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
    int w = board ->w;
    int h = board->h;

    //top left
    set_grid(board,0,0,5);
    set_grid(board,1,0,0);
    set_grid(board,0,1,0);
    set_grid(board,2,0,0);
    set_grid(board,0,2,0);
    set_grid(board,3,0,0);
    set_grid(board,0,3,0);

    //top right
    set_grid(board,w-1,0,5+2);
    set_grid(board,w-2,0,0);
    set_grid(board,w-1,1,0);
    set_grid(board,w-3,0,0);
    set_grid(board,w-1,2,0);
    set_grid(board,w-4,0,0);
    set_grid(board,w-1,3,0);
    
    //bottom left
    set_grid(board,0,h-1,5+1);
    set_grid(board,1,h-1,0);
    set_grid(board,0,h-2,0);
    set_grid(board,2,h-1,0);
    set_grid(board,0,h-3,0);
    set_grid(board,3,h-1,0);
    set_grid(board,0,h-4,0);

    //bottom right
    set_grid(board,w-1,h-1,5+3);
    set_grid(board,w-2,h-1,0);
    set_grid(board,w-1,h-2,0);
    set_grid(board,w-3,h-1,0);
    set_grid(board,w-1,h-3,0);
    set_grid(board,w-4,h-1,0);
    set_grid(board,w-1,h-4,0);

}

void free_board(board* board) {
    free(board->grid);
}



void refresh_game(board* b, line* l) {
    // Update grid
    int x,y;
    for (y = 0; y < b->h; y++) {
        for (x = 0; x < b->w; x++) {
            char c;
            switch (get_grid(b,x,y)) {
                 case 0:
                    c = ' ';//Pas de mur
                    break;

                case 1:
                    c = 'X';//Mur Indestructible
                    break;
                case 2 :
                    c = '#';//Mur destructible
                    break;

                case 3 : 
                    c = '*';//Bombe             
                    break;
                case 4 : 
                    c = '?';//Zone de danger
                    break;
                case 5 :
                    c = 'O'; //Joueur
                    
                    set_grid(b,x,y,0);
                    break;
                default:
                    c = '?';
                    break;
            }
            mvaddch(y+1,x+1,c);
        }
    }
    for (x = 0; x < b->w+2; x++) {
        mvaddch(0, x, '-');
        mvaddch(b->h+1, x, '-');
    }
    for (y = 0; y < b->h+2; y++) {
        mvaddch(y, 0, '|');
        mvaddch(y, b->w+1, '|');
    }
    // Update chat text
    attron(COLOR_PAIR(1)); // Enable custom color 1
    attron(A_BOLD); // Enable bold
    for (x = 0; x < b->w+2; x++) {
        if (x >= TEXT_SIZE || x >= l->cursor)
            mvaddch(b->h+2, x, ' ');
        else
            mvaddch(b->h+2, x, l->data[x]);
    }
    attroff(A_BOLD); // Disable bold
    attroff(COLOR_PAIR(1)); // Disable custom color 1
    refresh(); // Apply the changes to the terminal
}

ACTION control(line* l) {
    int c;
    int prev_c = ERR;
    // We consume all similar consecutive key presses
    while ((c = getch()) != ERR) { // getch returns the first key press in the queue
        if (prev_c != ERR ) {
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
        case '~':
            a = QUIT; break;
        case KEY_BACKSPACE:
            if (l->cursor > 0) l->cursor--;
            break;
        default:
            if (prev_c >= ' ' && prev_c <= '~' && l->cursor < TEXT_SIZE)
                l->data[(l->cursor)++] = prev_c;
            break;
    }
    return a;
}

bool perform_action(board* b, pos* p, ACTION a) {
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
        case QUIT:
            return true;
        default: break;
    }
    p->x += xd; p->y += yd;
    p->x = (p->x + b->w)%b->w;
    p->y = (p->y + b->h)%b->h;
    set_grid(b,p->x,p->y,1);
    return false;
}

char* format_fullgrid(board* plateau){
    char* mess = malloc(6 + (plateau->h * plateau->w));
    memset(mess, 0, 6 + (plateau->h * plateau->w) );

    uint8_t hauteur = plateau->h;
    memcpy(mess+4, &hauteur, sizeof(uint8_t));
       
    uint8_t largeur = plateau->w;
    memcpy(mess+5, &largeur, sizeof(uint8_t));

    int i=0;
    for(int y = 0; y<hauteur; y++){
        for(int x = 0; x<largeur; x++){
            uint8_t la_case = get_grid(plateau,x,y);
            memcpy(mess+6+i, &la_case, sizeof(uint8_t));
            fprintf(stderr, "APRES FORMAT : x : %d y : %d la case : %d\n", x, y, la_case);
            i++;
        }
    }

    return mess;
}

int main()
{
    board* b = malloc(sizeof(board));;
    line* l = malloc(sizeof(line));
    l->cursor = 0;
    pos* p = malloc(sizeof(pos));
    p->x = 0; p->y = 0;
    setup_board(b);
format_fullgrid(b);
    // NOTE: All ncurses operations (getch, mvaddch, refresh, etc.) must be done on the same thread.
    initscr(); /* Start curses mode */
    //raw(); /* Disable line buffering */
    intrflush(stdscr, FALSE); /* No need to flush when intr key is pressed */
    keypad(stdscr, TRUE); /* Required in order to get events from keyboard */
    nodelay(stdscr, TRUE); /* Make getch non-blocking */
    //noecho(); /* Don't echo() while we do getch (we will manually print characters when relevant) */
    //curs_set(0); // Set the cursor to invisible
    //start_color(); // Enable colors
    //init_pair(1, COLOR_YELLOW, COLOR_BLACK); // Define a new color style (text is yellow, background is black)
    
   /* setup_board(b);
    while (true) {
        ACTION a = control(l);
        if (perform_action(b, p, a)) break;
        refresh_game(b,l);
        usleep(30*1000);
    }

    setup_board(b);
    while (true) {
        ACTION a = control(l);
        if (perform_action(b, p, a)) break;
        //refresh_game(b,l);
        usleep(30*1000);
    }
    free_board(b);*/

    curs_set(1); // Set the cursor to visible again
    endwin(); /* End curses mode */

    free(p); free(l); free(b);

    return 0;
}
