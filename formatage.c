#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>

#define BYTE_TO_BINARY_PATTERN "%c%c%c%c%c%c%c%c"
#define BYTE_TO_BINARY(byte)                                                   \
  ((byte)&0x80 ? '1' : '0'), ((byte)&0x40 ? '1' : '0'),            \
    ((byte)&0x20 ? '1' : '0'), ((byte)&0x10 ? '1' : '0'),        \
    ((byte)&0x08 ? '1' : '0'), ((byte)&0x04 ? '1' : '0'),        \
    ((byte)&0x02 ? '1' : '0'), ((byte)&0x01 ? '1' : '0')

    /*    printf(" "BYTE_TO_BINARY_PATTERN" "BYTE_TO_BINARY_PATTERN"\n",
           BYTE_TO_BINARY(entete>>8), BYTE_TO_BINARY(entete));*/

struct adresse_mdiff{
    int entete[3];
    int portUDP;
    int portmdiff;
    char adresse[16];
};

char* format_entete(uint16_t code_req, uint16_t id, uint16_t eq){
    uint16_t entete = 0;
    entete|=code_req; //0110 0011 1110 1010    1110 1010 0000 0000  |  0000 0000 0110 0011  = 1110 1010 0110 0011
    entete|=(id<<13); // 0000 0000 0000 0011 ->  0110 0000 0000 0000
    entete|=(eq<<15); // 0000 0000 0000 0001 -> 0000 0001 0000 0000 ->>>> 1000 0000 0000 0000 

    entete = htons(entete);
    char* message = malloc(2);
    memset(message, 0, 2);
    memcpy(message, &entete, sizeof(uint16_t));
    return message;
}

int* deformat_entete(char* message){
    uint16_t entete;
    memcpy(&entete, message, sizeof(uint16_t));
    entete = ntohs(entete);
    int* tab = malloc(3);
    //on recupere les 13 premiers bits du message
    uint16_t code_req = (entete<<3);
    tab[0]=(code_req>>3);
    //on recupere les bits 13 à 14
    uint16_t id = (entete>>13);
    tab[1] = id & 0x3;
    //on recup le dernier bit
    uint16_t eq = (entete>>15);
    tab[2]=eq;


    return tab;
}

void affiche_hexa(char* message){
    for(int i=0;i<strlen(message);i++){
        printf("%02X",message[i]);
    }
}

char* format_action(uint16_t code_req, uint16_t id, uint16_t eq, uint16_t num, uint16_t action){
    char* mess = malloc(4);
    memset(mess, 0, 4);

    char* entete = format_entete(code_req,id,eq);
    memcpy(mess, entete, sizeof(uint16_t));
    free(entete);

    uint16_t suite = 0;
    suite |= num;
    suite |= (action<<13);
    suite = htons(suite);

    memcpy(mess+2, &suite, sizeof(uint16_t));
    return mess;
}

int* deformat_action(char* message){
    int* tab = malloc(5*sizeof(int));
    memcpy(tab, deformat_entete(message), 3*sizeof(int));

    uint16_t action;
    memcpy(&action, message+2,sizeof(uint16_t));
    action = ntohs(action);

    uint16_t num = (action<<3);
    tab[3] = (num>>3);
    uint16_t act = (action>>13);
    tab[4] = act;

    return tab;
}

char* format_tchat(uint16_t code_req, uint16_t id, uint16_t eq, uint8_t len, char* data){
    char* mess = malloc(3+len);
    memset(mess, 0, 3+len);

    char* entete = format_entete(code_req,id,eq);
    memcpy(mess, entete, sizeof(uint16_t));
    free(entete);

    memcpy(mess+2, &len,sizeof(uint8_t));

    memcpy(mess+3, data, len);

    return mess;
}

int* deformat_entete_tchat(char* message){
    int* tab = malloc(5*sizeof(int));
    memcpy(tab, deformat_entete(message), 3*sizeof(int));

    memcpy(tab+3, &message[2], sizeof(uint8_t));

    return tab;
}

char* format_adress_mdiff(uint16_t code_req, uint16_t id, uint16_t eq, uint16_t portUDP, uint16_t portmdiff, char* adresse){
    char* mess = malloc(22);
    memset(mess, 0, 22);

    char* entete = format_entete(code_req,id,eq);
    memcpy(mess, entete, sizeof(uint16_t));
    free(entete);
    
    portUDP = htons(portUDP);
    memcpy(mess+2, &portUDP,sizeof(uint16_t));

    portmdiff = htons(portmdiff);
    memcpy(mess+4, &portmdiff, sizeof(uint16_t));


    memcpy(mess+6, adresse, strlen(adresse));

    return mess;
}

struct adresse_mdiff deformat_adress_mdiff(char* message){
    struct adresse_mdiff addr;
    addr.portUDP=0;
    addr.portmdiff=0;

    memcpy(addr.entete, deformat_entete(message), 3*sizeof(int));

    uint16_t portUDP;
    memcpy(&portUDP, message+2,sizeof(uint16_t));
    portUDP = ntohs(portUDP);
    memcpy(&addr.portUDP, &portUDP, sizeof(uint16_t));

    uint16_t portmdiff;
    memcpy(&portmdiff, message+4,sizeof(uint16_t));
    portmdiff = ntohs(portmdiff);
    memcpy(&addr.portmdiff, &portmdiff, sizeof(uint16_t));

    memcpy(addr.adresse, message+6,16);

    return addr;
}

char* format_fullgrid(uint16_t code_req, uint16_t id, uint16_t eq, uint16_t num, uint8_t** changements){
    char* mess = malloc(22);
    memset(mess, 0, 22);

    char* entete = format_entete(code_req,id,eq);
    memcpy(mess, entete, sizeof(uint16_t));
    free(entete);

    num = htons(num);
    memcpy(mess+2, &portUDP,sizeof(uint16_t));

    portmdiff = htons(portmdiff);
    memcpy(mess+4, &portmdiff, sizeof(uint16_t));

    struct in6_addr addr;
    inet_pton(AF_INET6, adresse, &addr);// il faut big endianiser ladresse
    memcpy(mess+6, addr.s6_addr, 16);

    return mess;
}






int main(){
    char* hihi = "fd27::1";
    char* lala=format_adress_mdiff(13,3,0,1580, 8041, hihi );
    for(int i=0;i<3;i++){
        printf("%02X\n",(unsigned char)lala[i]);
    }
    struct adresse_mdiff hehe=deformat_adress_mdiff(lala);
    printf("%d %d %d %d %d %s",hehe.entete[0], hehe.entete[1], hehe.entete[2], hehe.portUDP, hehe.portmdiff, hehe.adresse);
}