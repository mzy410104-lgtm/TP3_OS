#include "creme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <sys/select.h>
#include <strings.h>
#include <signal.h>

#define PORT 9998

#define BCAST_IP "192.168.88.255"
#define LPSEUDO 23


struct elt {
    char nom[LPSEUDO + 1];
    char adip[16];
    struct elt *next;
};

struct elt *liste_users = NULL;
volatile int server_running = 1;
int global_sid = -1; 
pthread_mutex_t t_mutex = PTHREAD_MUTEX_INITIALIZER;


void ajouteElt(char *pseudo, char *adip) {
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users, *p = NULL;
    while (c) {
        if (strcmp(c->adip, adip) == 0) {
            strncpy(c->nom, pseudo, LPSEUDO); c->nom[LPSEUDO] = '\0';
            pthread_mutex_unlock(&t_mutex); return;
        }
        c = c->next;
    }
    struct elt *n = malloc(sizeof(struct elt)); c = liste_users;
    strncpy(n->nom, pseudo, LPSEUDO); n->nom[LPSEUDO] = '\0';
    strncpy(n->adip, adip, 15); n->adip[15] = '\0';
    while (c && strcasecmp(c->nom, pseudo) < 0) { p = c; c = c->next; }
    n->next = c; if (p) p->next = n; else liste_users = n;
    pthread_mutex_unlock(&t_mutex);
}


void supprimeElt(char *adip) {
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users, *p = NULL;
    while (c) {
        if (strcmp(c->adip, adip) == 0) {
            if (p) p->next = c->next; else liste_users = c->next;
            free(c); break;
        }
        p = c; c = c->next;
    }
    pthread_mutex_unlock(&t_mutex);
}


void listeElts() {
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users;
    while (c) {
        printf("%s : %s\n", c->adip, c->nom);
        c = c->next;
    }
    fflush(stdout);
    pthread_mutex_unlock(&t_mutex);
}


void vider_liste() {
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users, *tmp;
    while (c) { tmp = c; c = c->next; free(tmp); }
    liste_users = NULL;
    pthread_mutex_unlock(&t_mutex);
}

void handle_udp_c1(int sid, struct sockaddr_in c, char *p, const char *me) {
    if (strcmp(p, me) == 0) return;
    ajouteElt(p, inet_ntoa(c.sin_addr));
    char msg[1024]; sprintf(msg, "2BEUIP%s", me);
    c.sin_port = htons(PORT);
    sendto(sid, msg, strlen(msg), 0, (struct sockaddr*)&c, sizeof(c));
}

void handle_udp_c9(struct in_addr ip, char *p) {
    char sender[50] = "Inconnu";
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users;
    while(c) {
        if(strcmp(c->adip, inet_ntoa(ip))==0) { strcpy(sender, c->nom); break; }
        c = c->next;
    }
    pthread_mutex_unlock(&t_mutex);
    printf("\r\n[Message de %s]: %s\n", sender, p); fflush(stdout); 
}

void route_udp(char code, char *p, int sid, struct sockaddr_in c, const char *me) {
    if (code == '1') handle_udp_c1(sid, c, p, me);
    else if (code == '2') ajouteElt(p, inet_ntoa(c.sin_addr));
    else if (code == '9') handle_udp_c9(c.sin_addr, p);
    else if (code == '0') supprimeElt(inet_ntoa(c.sin_addr));
}

int init_udp_socket() {
    int sid = socket(AF_INET, SOCK_DGRAM, 0), on = 1;
    setsockopt(sid, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
    struct sockaddr_in sAddr; memset(&sAddr, 0, sizeof(sAddr));
    sAddr.sin_family = AF_INET; sAddr.sin_addr.s_addr = INADDR_ANY; 
    sAddr.sin_port = htons(PORT);
    if (bind(sid, (struct sockaddr *)&sAddr, sizeof(sAddr)) < 0) return -1; 
    global_sid = sid; return sid;
}

void send_bcast(int sid, const char *code, const char *pseudo) {
    struct sockaddr_in bAddr; memset(&bAddr, 0, sizeof(bAddr));
    bAddr.sin_family = AF_INET; bAddr.sin_port = htons(PORT); 
    bAddr.sin_addr.s_addr = inet_addr(BCAST_IP);
    char msg[1024]; sprintf(msg, "%sBEUIP%s", code, pseudo);
    sendto(sid, msg, strlen(msg), 0, (struct sockaddr*)&bAddr, sizeof(bAddr));
}

void * serveur_udp(void * p) {
    const char *pseudo = (const char *)p;
    int sid = init_udp_socket(); 
    if (sid < 0) { server_running = 0; return NULL; }
    send_bcast(sid, "1", pseudo);
    char buf[1024]; struct sockaddr_in cAddr;
    while (server_running) {
        fd_set fds; FD_ZERO(&fds); FD_SET(sid, &fds);
        struct timeval tv = {0, 500000}; 
        if (select(sid + 1, &fds, NULL, NULL, &tv) > 0) {
            socklen_t len = sizeof(cAddr);
            int n = recvfrom(sid, buf, 1023, 0, (struct sockaddr *)&cAddr, &len);
            if (n >= 6 && !strncmp(buf + 1, "BEUIP", 5)) {
                buf[n] = '\0'; route_udp(buf[0], buf + 6, sid, cAddr, pseudo);
            }
        }
    }
    close(sid); global_sid = -1; return NULL;
}

void cmd_4_mp(char *msg, char *pseudo) {
    if (global_sid < 0) return; 
    char out[1024]; sprintf(out, "9BEUIP%s", msg);
    struct sockaddr_in tAddr; memset(&tAddr, 0, sizeof(tAddr));
    tAddr.sin_family = AF_INET; tAddr.sin_port = htons(PORT);
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users;
    while(c) {
        if(strcmp(c->nom, pseudo) == 0) {
            tAddr.sin_addr.s_addr = inet_addr(c->adip);
            sendto(global_sid, out, strlen(out), 0, (struct sockaddr*)&tAddr, sizeof(tAddr));
            break;
        }
        c = c->next;
    }
    pthread_mutex_unlock(&t_mutex);
}

void cmd_5_tous(char *msg) {
    if (global_sid < 0) return;
    char out[1024]; sprintf(out, "9BEUIP%s", msg);
    struct sockaddr_in tAddr; memset(&tAddr, 0, sizeof(tAddr));
    tAddr.sin_family = AF_INET; tAddr.sin_port = htons(PORT);
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users;
    while(c) {
        tAddr.sin_addr.s_addr = inet_addr(c->adip);
        sendto(global_sid, out, strlen(out), 0, (struct sockaddr*)&tAddr, sizeof(tAddr));
        c = c->next;
    }
    pthread_mutex_unlock(&t_mutex);
}

void cmd_0_stop(char *pseudo) {
    if (global_sid >= 0) send_bcast(global_sid, "0", pseudo);
    server_running = 0; 
    vider_liste(); 
}

void commande(char octet1, char * message, char * pseudo) {
    if (octet1 == '3') listeElts();
    else if (octet1 == '4') cmd_4_mp(message, pseudo);
    else if (octet1 == '5') cmd_5_tous(message);
    else if (octet1 == '0') cmd_0_stop(pseudo);
}

int get_ip_by_pseudo(char *pseudo, char *ip_dest) {
    int found = 0;
    pthread_mutex_lock(&t_mutex);
    struct elt *c = liste_users;
    while (c) {
        if (strcmp(c->nom, pseudo) == 0) {
            strcpy(ip_dest, c->adip);
            found = 1; break;
        }
        c = c->next;
    }
    pthread_mutex_unlock(&t_mutex);
    return found;
}

void envoiContenu(int fd, const char *rep) {
    char buf[512];
    int n = read(fd, buf, 511);
    if (n <= 0) return;
    buf[n] = '\0';

    if (buf[0] == 'L') { /* beuip ls */
        if (fork() == 0) {
            dup2(fd, 1); dup2(fd, 2); close(fd);
            execlp("ls", "ls", "-l", rep, NULL); 
            exit(1);
        }
    } else if (buf[0] == 'F') { /* beuip get */
        char *nl = strchr(buf, '\n'); if (nl) *nl = '\0';
        char path[1024]; snprintf(path, sizeof(path), "%s/%s", rep, buf + 1);
        if (fork() == 0) {
            dup2(fd, 1); dup2(fd, 2); close(fd);
            execlp("cat", "cat", path, NULL); 
            exit(1);
        }
    }
}

void * serveur_tcp(void * rep) {
    signal(SIGCHLD, SIG_IGN);
    int s = socket(AF_INET, SOCK_STREAM, 0), on = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    struct sockaddr_in sA; memset(&sA, 0, sizeof(sA));
    sA.sin_family = AF_INET; sA.sin_port = htons(PORT);
    bind(s, (struct sockaddr*)&sA, sizeof(sA));
    listen(s, 5);

    while (server_running) {
        fd_set fds; FD_ZERO(&fds); FD_SET(s, &fds);
        struct timeval tv = {0, 500000};
        if (select(s + 1, &fds, NULL, NULL, &tv) > 0) {
            int fd = accept(s, NULL, NULL);
            if (fd >= 0) { envoiContenu(fd, (const char *)rep); close(fd); }
        }
    }
    close(s); return NULL;
}

void demandeListe(char *pseudo) {
    char ip[16];
    if (!get_ip_by_pseudo(pseudo, ip)) { printf("Utilisateur introuvable.\n"); return; }
    
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in sA; memset(&sA, 0, sizeof(sA));
    sA.sin_family = AF_INET; sA.sin_port = htons(PORT); sA.sin_addr.s_addr = inet_addr(ip);
    
    if (connect(s, (struct sockaddr*)&sA, sizeof(sA)) == 0) {
        write(s, "L", 1);
        char buf[1024]; int n;
        printf("\n--- Fichiers de %s ---\n", pseudo);
        while ((n = read(s, buf, 1023)) > 0) { buf[n] = '\0'; printf("%s", buf); }
    } else perror("Erreur connexion TCP");
    close(s);
}

void demandeFichier(char *pseudo, char *nomfic) {
    char ip[16];
    if (!get_ip_by_pseudo(pseudo, ip)) { printf("Utilisateur introuvable.\n"); return; }
    
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in sA; memset(&sA, 0, sizeof(sA));
    sA.sin_family = AF_INET; sA.sin_port = htons(PORT); sA.sin_addr.s_addr = inet_addr(ip);
    
    if (connect(s, (struct sockaddr*)&sA, sizeof(sA)) == 0) {
        char req[512]; snprintf(req, sizeof(req), "F%s\n", nomfic);
        write(s, req, strlen(req));
        
        char path[512]; snprintf(path, sizeof(path), "reppub/%s", nomfic);
        FILE *f = fopen(path, "w");
        if (f) {
            char buf[1024]; int n;
            while ((n = read(s, buf, 1024)) > 0) fwrite(buf, 1, n, f);
            fclose(f); printf("Fichier téléchargé : %s\n", path);
        } else perror("Erreur fichier local");
    } else perror("Erreur connexion TCP");
    close(s);
}