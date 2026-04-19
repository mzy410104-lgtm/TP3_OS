#include "gescom.h"

int main(int N,char *P[]){
    signal(SIGINT,SIG_IGN);
    read_history(".biceps_history");
    char *line;
    char *prompt;
    majCommand();

    while (1){
        prompt = make_prompt();
        line = readline(prompt);
        free(prompt);

        /* Si le EOF (Ctrl + D) */
        if (line == NULL){
            printf("\nSortie par EOF(Ctrl + D)\n");
            break; 
        }

        /* Si le command n'est pas null */
        if (strlen(line) >0){
            add_history(line);
            char *ptr = line;
            char *command_segment;

            while ((command_segment = strsep(&ptr,";")) != NULL){
                if (*command_segment == '\0') continue;                  
                int count = analyseCom(command_segment);
                if (count > 0){
                    if (!execComInt(count,Mots)){
                        execComext(Mots);
                    }
                }
            }
        }
        free(line);
    }

    extern int server_is_running;
    if (server_is_running) {
        char *fake_args[] = {"beuip", "stop"};
        do_beuip(2, fake_args);
    }

    write_history(".biceps_history");
    clear_history(); 

    return 0;
}