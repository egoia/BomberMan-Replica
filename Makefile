SERVEUR_TARGET = serveur 
CLIENT_TARGET = CLIENT_TARGET

CC = gcc

CFLAGS = -Wall

CLIENT_SRCS = mainClient.c clientTCP.c formatage.c
SERVEUR_SRCS = serveurTCP.c clientUDP.c formatage.c gameView.c gameUpdate.c board.c


all: $(CLIENT_TARGET) $(SERVEUR_TARGET)

$(CLIENT_TARGET) : $(CLIENT_SRCS)
	$(CC) $(CFLAGS) -o $(CLIENT_TARGET) $(CLIENT_SRCS)

$(SERVEUR_TARGET) : $(SERVEUR_SRCS)
	$(CC) $(CFLAGS) -o $(SERVEUR_TARGET) $(SERVEUR_SRCS)

ckean : 
	rm -f $(CLIENT_TARGET) $(SERVEUR_TARGET)