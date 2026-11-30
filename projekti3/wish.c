#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/*Tässä ohjelmassa on hyödynetty seuraavia lähteitä: https://www.geeksforgeeks.org/c/making-linux-shell-c/*/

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

    char *line = NULL;
    size_t len = 0;

    while (1)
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

        /*Pilkotaan rivi */
        char *cursor = line;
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

        /*Jos tyhjä rivi, siirrytään seuraavaan*/
        if (arg_count == 0)
        {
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
                break;
            }
        }
        /*Tarkisetaan syöte "cd", jos chdir epäonnistuu, virhe.*/
        else if (strcmp(args[0], "cd") == 0)
        {
            if (chdir(args[1]) != 0)
            {
                print_error();
            }
        }
    }
}