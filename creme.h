#ifndef _CREME_H_
#define _CREME_H_

void* serveur_udp(void *p);

void commande(char octet1,char* message,char* pseudo);

extern volatile int server_running;

void* serveur_tcp(void *rep);
void demandeListe(char *pseudo);
void demandeFichier(char *pseudo, char *nomfic);

#endif