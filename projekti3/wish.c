#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
}