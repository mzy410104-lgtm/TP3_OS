#include "gescom.h"
#include "creme.h"
#include <pthread.h>

#define NBMAXC 10

pthread_t server_thread;
pthread_t server_tcp_thread; 
int server_is_running = 0;
char my_pseudo[50] = "";


char *Mots[MAXMS];
int NMots = 0;

static ComInt TabComint[NBMAXC];
static int NbComInt = 0;


/*Free le Mots*/
void freeMots(){
    for (int i = 0; i < NMots; i++){
        free(Mots[i]);
        Mots[i] = NULL;
    }
    NMots = 0;
}

int Sortie(int n,char *P[]){
    write_history(".biceps_history");
    exit(0);
}

int do_cd(int n,char *P[]){
    char *path;
    if (n < 2) path = getenv("HOME");
    else path = P[1];
    if (chdir(path) != 0) perror("cd");
    return 1;
}

int do_pwd(int n,char *P[]){
    char cwd[1024];
    if (getcwd(cwd,sizeof(cwd)) != NULL) printf("%s\n",cwd);
    else perror("pwd");
    return 1;
}

int do_ver(int n,char *P[]){
    printf("biceps version 1.0\n");
    return 1;
}

int do_beuip(int n, char *P[]) {
    if (n < 2) return 1;

    if (strcmp(P[1], "start") == 0 && n >= 3) {
        if (!server_is_running) {
            extern volatile int server_running;
            server_running = 1;
            strcpy(my_pseudo, P[2]);
            pthread_create(&server_thread, NULL, serveur_udp, my_pseudo);
            pthread_create(&server_tcp_thread, NULL, serveur_tcp, "reppub");
            server_is_running = 1;
        }
    } else if (strcmp(P[1], "stop") == 0) {
        if (server_is_running) {
            extern volatile int server_running;
            commande('0', NULL, my_pseudo);
            server_running = 0; 
            pthread_join(server_thread, NULL); 
            pthread_join(server_tcp_thread, NULL);
            server_is_running = 0;
        }
    } else if (strcmp(P[1], "list") == 0) {
        if (server_is_running) commande('3', NULL, NULL);
    } else if (strcmp(P[1], "message") == 0 && n >= 4) {
        if (!server_is_running) return 1;
        char msg_complet[1024] = "";
        for (int i = 3; i < n; i++) {
            strcat(msg_complet, P[i]);
            if (i < n - 1) strcat(msg_complet, " ");
        }
        if (strcmp(P[2], "all") == 0) commande('5', msg_complet, NULL);
        else commande('4', msg_complet, P[2]);
    } 

    else if (strcmp(P[1], "ls") == 0 && n >= 3) {
        if (server_is_running) demandeListe(P[2]);
    } else if (strcmp(P[1], "get") == 0 && n >= 4) {
        if (server_is_running) demandeFichier(P[2], P[3]);
    }
    
    return 1;
}

void ajouteCom(char *nom,int( *f)(int,char**)){
    if (NbComInt < NBMAXC){
        TabComint[NbComInt].nom = nom;
        TabComint[NbComInt].fonction = f;
        NbComInt ++;
    } else {
        fprintf(stderr,"Error : le tableau de commande interne est pleine");
        exit(1);
    }
}

void majCommand(void){
    ajouteCom("exit",Sortie);
    ajouteCom("cd",do_cd);
    ajouteCom("pwd",do_pwd);
    ajouteCom("ver",do_ver);
    ajouteCom("beuip", do_beuip);
}

int execComInt(int N,char *P[]){
    for (int i = 0; i < NbComInt; i++){
        if (strcmp(P[0],TabComint[i].nom) == 0){
            TabComint[i].fonction(N,P);
            return 1;
        }
    }
    return 0;
}

int execComext(char **P){
    int pid,status;
    pid = fork();
    if (pid == 0){
        execvp(P[0],P);
        perror(P[0]);
        exit(1);
    } else if (pid > 0){
        waitpid(pid,&status,0);
    } else {
        perror("fork");
    }
    return 0;
}

char *copyString(char *s){
    if (s == NULL) return NULL;
    char *copy = malloc(strlen(s) + 1);
    if (copy) strcpy(copy,s);
    return copy;
}

int analyseCom(char *s){
    char *token;
    char *delimiter = " \t\n";
    NMots = 0;
    while ((token = strsep(&s,delimiter)) != NULL){
        if (*token != '\0'){
            if (NMots < (MAXMS -1)){
                Mots[NMots++] = token;
            }
        }
    }
    Mots[NMots] = NULL;
    return NMots;
}

char *make_prompt(){
  char hostname[256];
  char *user = getenv("USER");
  if(gethostname(hostname,sizeof(hostname))!= 0){
    strcpy(hostname,"unknown");
  }
  char symbol = (getuid() == 0) ? '#' : '$';
  char *prompt = malloc(strlen(hostname) + strlen(user) + 5);
  if (prompt != 0){
    sprintf(prompt,"%s@%s %c ",user,hostname,symbol);
  }
  return prompt;
}