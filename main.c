#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "html.h"

int main(int argc, char *argv[])
{
    FILE *source_fp;
    FILE *dest_fp;
    Parser_Event *event;
    char output_file[200];

    if (argc != 2)
    {
        printf("Usage: ./a.out <source_file>\n");
        return 1;
    }

    source_fp = fopen(argv[1], "r");

    if (source_fp == NULL)
    {
        printf("Source file opening failed\n");
        return 1;
    }

    snprintf(output_file, sizeof(output_file), "%s.html", argv[1]);

    dest_fp = fopen(output_file, "w");

    if (dest_fp == NULL)
    {
        printf("Output file opening failed\n");
        fclose(source_fp);
        return 1;
    }

    html_begin(dest_fp);

    while (1)
    {
        event = get_parser_event(source_fp);

        if (event == NULL)
            break;

        if (event->type == P_EVENT_EOF)
            break;

        source_to_html(dest_fp, event);
    }

    html_end(dest_fp);

    fclose(source_fp);
    fclose(dest_fp);

    printf("HTML file generated successfully: %s\n", output_file);

    return 0;
}