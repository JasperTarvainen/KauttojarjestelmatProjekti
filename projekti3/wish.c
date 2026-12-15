#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

/*Tässä ohjelmassa on hyödynetty seuraavia lähteitä: https://www.geeksforgeeks.org/c/making-linux-shell-c/*/
/*https://www.geeksforgeeks.org/c/difference-fork-exec/, https://www.geeksforgeeks.org/c/fork-system-call/*/

/*Tässä ohjelmassa on käytetty myös seuraavia tekoälyjä: Claude AI & Google Gemini*/
/*Tekoälyjen käyttö ohjelmassa on merkattu erikseen, kohtiin joissa niitä on hyödynnetty*/
/*Tekoälyllä on luotu myös testi tiedostoja, ohjelman testaamista varten.*/

void print_error(void)
{
    char error_message[30] = "An error has occurred\n";
    write(STDERR_FILENO, error_message, strlen(error_message));
}

int main(int argc, char *argv[])
{
    FILE *input_stream = stdin;
    int is_active = 1; /*Vahtii ollaanko batch modessa*/
    if (argc > 2)
    {
        /*Jos enemmän kuin 1 syöte, niin error*/
        print_error();
        exit(1);
        /*Batch mode, lukee komennot batch tiedostosta */
    }
    else if (argc == 2)
    {
        input_stream = fopen(argv[1], "r");
        if (!input_stream)
        {
            print_error();
            exit(1);
        }
        is_active = 0; /*Batch mode*/
    }

    /* Alustetaan polut, oletus /bin */
    char *paths[128];
    int path_count = 1;
    paths[0] = strdup("/bin");

    char *line = NULL;
    size_t len = 0;
    int should_exit = 0;

    while (!should_exit)
    {
        /*Tulostetaan promt kun interactive modessa*/
        if (is_active)
        {
            printf("wish> ");
        }

        /*Luetaan rivi, getline palauttaa -1 kun tiedosto loppuu (EOF) */
        /*Tämä kohta tehty Google gemini*/
        if (getline(&line, &len, input_stream) == -1)
        {
            break;
        }

        /*Pilkotaan '&' merkkien kohdalta komennoiksi*/
        char *line_cursor = line;
        char *cmd_token;
        char *commands[128];
        int cmd_count = 0;

        while ((cmd_token = strsep(&line_cursor, "&")) != NULL && cmd_count < 128)
        {
            commands[cmd_count++] = cmd_token;
        }
        pid_t child_pids[128];
        int child_count = 0;

        /*Käsitellään ja ajetaan jokainen rivillä oleva komento*/
        for (int c = 0; c < cmd_count; c++)
        {
            char *current_cmd = commands[c];
            char *redirect_file = NULL;
            int has_redirection = 0;
            char *greater_pos = strchr(current_cmd, '>');

            if (greater_pos != NULL)
            {
                has_redirection = 1;

                /*Jos monta '>', virhe*/
                if (strchr(greater_pos + 1, '>') != NULL)
                {
                    print_error();
                    continue;
                }

                /*Pilkotaan rivi niin, että '>' vasen puoli komento ja oikea tiedosto*/
                *greater_pos = '\0';
                char *righ_side = greater_pos + 1;

                /*Pilkotaan oikea puoli*/
                char *right_cursor = righ_side;
                char *right_token;
                char *right_args[128];
                int right_count = 0;

                while ((right_token = strsep(&right_cursor, " \t\n\r")) != NULL)
                {
                    if (*right_token != '\0')
                    {
                        right_args[right_count++] = right_token;
                    }
                }

                if (right_count != 1)
                {
                    print_error();
                    continue;
                }
                redirect_file = right_args[0];
            }

            /*Pilkotaan rivi */
            char *cursor = current_cmd;
            char *token;
            char *args[64];
            int arg_count = 0;

            while ((token = strsep(&cursor, " \t\n\r")) != NULL)
            {
                if (*token != '\0')
                {
                    args[arg_count++] = token;
                }
            }
            args[arg_count] = NULL;

            /*Jos tyhjä rivi, siirrytään seuraavaan (tai jos pelkkä "> tiedosto" ilman komentoa) tai pelkkä '&'*/
            if (arg_count == 0)
            {
                if (has_redirection)
                {
                    print_error();
                }
                continue;
            }

            /*Tarkistetaan exit komento*/
            if (strcmp(args[0], "exit") == 0)
            {
                if (arg_count > 1)
                {
                    /*exit-komennolla ei argumentteja, virhe*/
                    print_error();
                }
                else
                {
                    should_exit = 1;
                    break;
                }
            }
            /*Tarkisetaan syöte "cd", jos chdir epäonnistuu, virhe.*/
            else if (strcmp(args[0], "cd") == 0)
            {
                if (chdir(args[1]) != 0 || arg_count != 2)
                {
                    print_error();
                }
            }
            /*Tarkistetaan syöte "path"*/
            else if (strcmp(args[0], "path") == 0)
            {
                /*Tyhjennetään muisti vanhoista poluista*/
                for (int i = 0; i < path_count; i++)
                {
                    free(paths[i]);
                    paths[i] = NULL;
                }
                path_count = 0;
                /*Tallenetaan uusi polku / polut*/
                for (int i = 1; i < arg_count; i++)
                {
                    paths[path_count++] = strdup(args[i]);
                }
            }
            /*Ulkoiset komennot, etsitään polusta ja suoritetaan frok + exec*/
            else
            {
                char *working_path = NULL;

                /*Käydään polut läpi*/
                /*Tämä for on toteutettu osittain Claude AI:llä*/
                for (int i = 0; i < path_count; i++)
                {
                    /*Otetaan muistia merkkijonolle: Polku + "/" + argumentti + "\0 "*/
                    size_t len_merkkijono = strlen(paths[i]) + 1 + strlen(args[0]) + 1;
                    char *malMerk = malloc(len_merkkijono);
                    if (!malMerk)
                    {
                        continue;
                    }
                    snprintf(malMerk, len_merkkijono, "%s/%s", paths[i], args[0]);

                    /*Tarkistetaan löytyykö tiedosto ja onnistuuko suorittaminen*/
                    if (access(malMerk, X_OK) == 0)
                    {
                        working_path = malMerk;
                        break;
                    }
                    free(malMerk);
                }

                /*Jos komentoa ei löydy, virhe*/
                if (working_path == NULL)
                {
                    print_error();
                    continue;
                }

                /*Luodaan child process ja suoritetaan komento*/
                pid_t pid = fork();
                if (pid < 0)
                {
                    print_error();
                }
                else if (pid == 0)
                {
                    /*Jos uudelleen ohjaus '>', niin ohjataan stdout ja stderr tiedostoon. Tämä tehty Gemini AI*/
                    if (redirect_file != NULL)
                    {
                        int fd = open(redirect_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                        if (fd < 0)
                        {
                            print_error();
                            exit(1);
                        }
                        dup2(fd, STDOUT_FILENO);
                        dup2(fd, STDERR_FILENO);
                        close(fd);
                    }

                    /*Korvataan execv:llä*/
                    execv(working_path, args);
                    /*Jos execv palautuu, virhe*/
                    print_error();
                    exit(1);
                }
                else
                {
                    child_pids[child_count++] = pid;
                }
                free(working_path);
            }
        }
        /*Odotetaan rinnakkaisten komentojen valmistumista*/
        for (int i = 0; i < child_count; i++)
        {
            waitpid(child_pids[i], NULL, 0);
        }
    }
    exit(0);
}
