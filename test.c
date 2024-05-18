#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_MESSAGES 100
#define MAX_MESSAGE_LENGTH 256
#define TEXT_SIZE 100

typedef struct {
    char messages[MAX_MESSAGES][MAX_MESSAGE_LENGTH];
    int message_count;
} Chat;

typedef struct {
    char data[TEXT_SIZE];
    int cursor;
} line;

typedef struct {
    int w, h;
    int **grid;
} board;

void init_chat(Chat *chat) {
    chat->message_count = 0;
    for (int i = 0; i < MAX_MESSAGES; i++) {
        memset(chat->messages[i], 0, MAX_MESSAGE_LENGTH);
    }
}

void add_message(Chat *chat, const char *message) {
    if (chat->message_count < MAX_MESSAGES) {
        strncpy(chat->messages[chat->message_count], message, MAX_MESSAGE_LENGTH - 1);
        chat->message_count++;
    } else {
        // Scroll messages up when max is reached
        for (int i = 1; i < MAX_MESSAGES; i++) {
            strncpy(chat->messages[i - 1], chat->messages[i], MAX_MESSAGE_LENGTH - 1);
        }
        strncpy(chat->messages[MAX_MESSAGES - 1], message, MAX_MESSAGE_LENGTH - 1);
    }
}

int get_grid(board* b, int x, int y) {
    return b->grid[y][x];
}

void refresh_game_affichage(board* b, line* send, Chat* chat) {
    clear();

    // Update grid
    int x, y;
    for (y = 0; y < b->h; y++) {
        for (x = 0; x < b->w; x++) {
            char c;
            switch (get_grid(b, x, y)) {
                case 0:
                    c = ' '; // Pas de mur
                    break;
                case 1:
                    c = 'X'; // Mur Indestructible
                    break;
                case 2:
                    c = '#'; // Mur destructible
                    break;
                case 3:
                    c = '*'; // Bombe             
                    break;
                case 4:
                    c = '?'; // Zone de danger
                    break;
                case 5:
                case 6:
                case 7:
                case 8:
                    c = 'O'; // Joueur 
                    break;
                default:
                    c = '-';
                    break;
            }
            mvaddch(y + 1, x + 1, c);
        }
    }

    // Draw the border
    for (x = 0; x < b->w + 2; x++) {
        mvaddch(0, x, '-');
        mvaddch(b->h + 1, x, '-');
    }
    for (y = 0; y < b->h + 2; y++) {
        mvaddch(y, 0, '|');
        mvaddch(y, b->w + 1, '|');
    }

    // Update chat window
    int chat_start = b->h + 3;
    int chat_lines = LINES - chat_start - 3;
    int start_message = (chat->message_count > chat_lines) ? chat->message_count - chat_lines : 0;
    
    for (y = chat_start; y < chat_start + chat_lines; y++) {
        int msg_index = start_message + (y - chat_start);
        if (msg_index < chat->message_count) {
            mvprintw(y, 1, "%s", chat->messages[msg_index]);
        } else {
            break;
        }
    }

    // Update the input line
    mvprintw(LINES - 2, 1, "Message: %s", send->data);
    move(LINES - 2, 10 + send->cursor);

    refresh(); // Apply the changes to the terminal
}

int main() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    int width = 30, height = 10;
    board b = {width, height, NULL};
    b.grid = (int**) malloc(height * sizeof(int*));
    for (int i = 0; i < height; i++) {
        b.grid[i] = (int*) malloc(width * sizeof(int));
        for (int j = 0; j < width; j++) {
            b.grid[i][j] = rand() % 9; // Randomly initialize the grid
        }
    }

    Chat chat;
    init_chat(&chat);

    line send = {.data = "", .cursor = 0};

    add_message(&chat, "Welcome to the chat!");
    add_message(&chat, "Player1: Hello!");
    add_message(&chat, "Player2: Hi!");

    int ch;
    while ((ch = getch()) != 'q') {
        if (ch == '\n') {
            add_message(&chat, send.data);
            memset(send.data, 0, TEXT_SIZE);
            send.cursor = 0;
        } else if (ch == KEY_BACKSPACE || ch == 127) {
            if (send.cursor > 0) {
                send.cursor--;
                send.data[send.cursor] = '\0';
            }
        } else if (isprint(ch) && send.cursor < TEXT_SIZE - 1) {
            send.data[send.cursor++] = ch;
        }

        refresh_game_affichage(&b, &send, &chat);
    }

    endwin();

    for (int i = 0; i < height; i++) {
        free(b.grid[i]);
    }
    free(b.grid);

    return 0;
}