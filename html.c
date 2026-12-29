#include <stdio.h>
#include "html.h"

void html_begin(FILE *fptr)
{
    fprintf(fptr, "<!DOCTYPE html>\n");
    fprintf(fptr, "<html>\n");
    fprintf(fptr, "<head>\n");
    fprintf(fptr, "<title>Source to HTML</title>\n");
    fprintf(fptr, "<link rel=\"stylesheet\" href=\"styles.css\">\n");
    fprintf(fptr, "</head>\n");
    fprintf(fptr, "<body>\n");
    fprintf(fptr, "<pre>\n");
}

void html_end(FILE *fptr)
{
    fprintf(fptr, "</pre>\n");
    fprintf(fptr, "</body>\n");
    fprintf(fptr, "</html>\n");
}

void print_html_text(FILE *fptr, char data[])
{
    int i = 0;

    while (data[i] != '\0')
    {
        switch (data[i])
        {
            case '<':
                fprintf(fptr, "&lt;");
                break;

            case '>':
                fprintf(fptr, "&gt;");
                break;

            case '&':
                fprintf(fptr, "&amp;");
                break;

            default:
                fputc(data[i], fptr);
        }

        i++;
    }
}

void source_to_html(FILE *fptr, Parser_Event *event)
{
    char *class_name = NULL;

    switch (event->type)
    {
        case P_EVENT_SINGLELINE_COMMENT:
        case P_EVENT_MULTILINE_COMMENT:
            class_name = "comment";
            break;

        case P_EVENT_PREPROCESSOR:
            class_name = "preprocessor";
            break;

        case P_EVENT_HEADER:
            class_name = "header";
            break;

        case P_EVENT_STRING:
            class_name = "string";
            break;

        case P_EVENT_CHARACTER:
            class_name = "character";
            break;

        case P_EVENT_KEYWORD:
            class_name = "keyword";
            break;

        case P_EVENT_IDENTIFIER:
            class_name = "identifier";
            break;

        case P_EVENT_NUMBER:
            class_name = "number";
            break;

        case P_EVENT_OPERATOR:
            class_name = "operator";
            break;

        case P_EVENT_WHITESPACE:
        case P_EVENT_SPECIAL_CHARACTER:
            print_html_text(fptr, event->data);
            return;

        case P_EVENT_EOF:
        case P_EVENT_NONE:
            return;
    }

    if (class_name != NULL)
    {
        fprintf(fptr, "<span class=\"%s\">", class_name);
        print_html_text(fptr, event->data);
        fprintf(fptr, "</span>");
    }
}