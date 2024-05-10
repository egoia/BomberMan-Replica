SERVEUR_TARGET = serveur 
CLIENT_TARGET = client

CC = gcc

CFLAGS = -Wall

NCURSE=-lncurses
CLIENT_SRCS = mainClient.c clientTCP.c formatage.c gameView.c gameUpdate.c board.c ClientUDP.c 
SERVEUR_SRCS = serveurTCP.c formatage.c gameView.c gameUpdate.c board.c


#client: $(CLIENT_TARGET) 
#serveur: $(SERVEUR_TARGET)

all : $(CLIENT_TARGET) $(SERVEUR_TARGET)

$(CLIENT_TARGET) : $(CLIENT_SRCS)
	$(CC) $(CFLAGS) -o $(CLIENT_TARGET) $(CLIENT_SRCS) $(NCURSE)

$(SERVEUR_TARGET) : $(SERVEUR_SRCS)
	$(CC) $(CFLAGS) -o $(SERVEUR_TARGET) $(SERVEUR_SRCS) $(NCURSE)

clean : 
	rm -f $(CLIENT_TARGET) $(SERVEUR_TARGET)