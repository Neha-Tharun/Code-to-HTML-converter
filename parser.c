
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "parser.h"

static Parser_Event event;
static Parser_State state = P_STATE_IDLE;
static int line_start = 1;
static int expect_header = 0;

static Parser_Event *set_parser_event(Parser_Event_Type type,
                                      char data[], int length)
{
    if (length >= MAX)
        length = MAX - 1;

    event.type = type;
    event.length = length;

    memcpy(event.data, data, length);
    event.data[length] = '\0';

    return &event;
}

int is_keyword(char token[])
{
    char *keywords[] = {
        "auto", "break", "case", "char", "const",
        "continue", "default", "do", "double", "else",
        "enum", "extern", "float", "for", "goto",
        "if", "int", "long", "register", "return",
        "short", "signed", "sizeof", "static", "struct",
        "switch", "typedef", "union", "unsigned", "void",
        "volatile", "while"
    };

    int count = sizeof(keywords) / sizeof(keywords[0]);

    for (int i = 0; i < count; i++)
    {
        if (strcmp(token, keywords[i]) == 0)
            return 1;
    }

    return 0;
}

int is_number(char token[])
{
    int i = 0;
    int dot_count = 0;

    if (token[0] == '0' &&
        (token[1] == 'x' || token[1] == 'X'))
    {
        i = 2;

        if (token[i] == '\0')
            return 0;

        while (token[i] != '\0')
        {
            if (!isxdigit((unsigned char)token[i]))
                return 0;

            i++;
        }

        return 1;
    }

    while (token[i] != '\0')
    {
        if (token[i] == '.')
        {
            dot_count++;

            if (dot_count > 1)
                return 0;
        }
        else if (!isdigit((unsigned char)token[i]))
        {
            return 0;
        }

        i++;
    }

    return i > 0;
}

Parser_Event *get_parser_event(FILE *fptr)
{
    char data[MAX];
    int ch, next;
    int i = 0;

    ch = fgetc(fptr);

    if (ch == EOF)
        return set_parser_event(P_EVENT_EOF, "", 0);

    /* Preprocessor directive */
    if (line_start && ch == '#')
    {
        data[i++] = ch;

        while ((ch = fgetc(fptr)) != EOF &&
               (isalpha((unsigned char)ch) || ch == '_'))
        {
            if (i < MAX - 1)
                data[i++] = ch;
        }

        if (ch != EOF)
            ungetc(ch, fptr);

        data[i] = '\0';

        expect_header = (strcmp(data, "#include") == 0);
        line_start = 0;

        return set_parser_event(P_EVENT_PREPROCESSOR, data, i);
    }

    /* Whitespace */
    if (isspace((unsigned char)ch))
    {
        data[0] = ch;

        if (ch == '\n')
        {
            line_start = 1;
            expect_header = 0;
        }

        return set_parser_event(P_EVENT_WHITESPACE, data, 1);
    }

    /* Header file */
    if (expect_header && (ch == '<' || ch == '"'))
    {
        int closing = (ch == '<') ? '>' : '"';

        data[i++] = ch;

        while ((ch = fgetc(fptr)) != EOF)
        {
            if (i < MAX - 1)
                data[i++] = ch;

            if (ch == closing)
                break;
        }

        expect_header = 0;
        line_start = 0;

        return set_parser_event(P_EVENT_HEADER, data, i);
    }

    expect_header = 0;
    line_start = 0;

    /* Comments and division operator */
    if (ch == '/')
    {
        next = fgetc(fptr);

        /* Single-line comment */
        if (next == '/')
        {
            state = P_STATE_SINGLELINE_COMMENT;

            data[i++] = '/';
            data[i++] = '/';

            while ((ch = fgetc(fptr)) != EOF && ch != '\n')
            {
                if (i < MAX - 1)
                    data[i++] = ch;
            }

            if (ch == '\n')
                ungetc(ch, fptr);

            state = P_STATE_IDLE;

            return set_parser_event(
                P_EVENT_SINGLELINE_COMMENT, data, i);
        }

        /* Multi-line comment */
        if (next == '*')
        {
            state = P_STATE_MULTILINE_COMMENT;

            data[i++] = '/';
            data[i++] = '*';

            int previous = 0;

            while ((ch = fgetc(fptr)) != EOF)
            {
                if (i < MAX - 1)
                    data[i++] = ch;

                if (previous == '*' && ch == '/')
                    break;

                previous = ch;
            }

            state = P_STATE_IDLE;

            return set_parser_event(
                P_EVENT_MULTILINE_COMMENT, data, i);
        }

        /* Division assignment operator */
        if (next == '=')
        {
            data[0] = '/';
            data[1] = '=';

            return set_parser_event(P_EVENT_OPERATOR, data, 2);
        }

        /* Division operator */
        if (next != EOF)
            ungetc(next, fptr);

        data[0] = '/';

        return set_parser_event(P_EVENT_OPERATOR, data, 1);
    }

    /* String literal */
    if (ch == '"')
    {
        state = P_STATE_STRING;

        data[i++] = ch;

        while ((ch = fgetc(fptr)) != EOF)
        {
            if (i < MAX - 1)
                data[i++] = ch;

            if (ch == '\\')
            {
                ch = fgetc(fptr);

                if (ch == EOF)
                    break;

                if (i < MAX - 1)
                    data[i++] = ch;
            }
            else if (ch == '"')
            {
                break;
            }
        }

        state = P_STATE_IDLE;

        return set_parser_event(P_EVENT_STRING, data, i);
    }

    /* Character literal */
    if (ch == '\'')
    {
        state = P_STATE_CHARACTER;

        data[i++] = ch;

        while ((ch = fgetc(fptr)) != EOF)
        {
            if (i < MAX - 1)
                data[i++] = ch;

            if (ch == '\\')
            {
                ch = fgetc(fptr);

                if (ch == EOF)
                    break;

                if (i < MAX - 1)
                    data[i++] = ch;
            }
            else if (ch == '\'')
            {
                break;
            }
        }

        state = P_STATE_IDLE;

        return set_parser_event(P_EVENT_CHARACTER, data, i);
    }

    /* Keywords, identifiers and numbers */
    if (isalnum((unsigned char)ch) || ch == '_')
    {
        data[i++] = ch;

        while ((ch = fgetc(fptr)) != EOF &&
               (isalnum((unsigned char)ch) || ch == '_'))
        {
            if (i < MAX - 1)
                data[i++] = ch;
        }

        if (ch == '.' && isdigit((unsigned char)data[0]))
        {
            if (i < MAX - 1)
                data[i++] = ch;

            while ((ch = fgetc(fptr)) != EOF &&
                   isdigit((unsigned char)ch))
            {
                if (i < MAX - 1)
                    data[i++] = ch;
            }
        }

        if (ch != EOF)
            ungetc(ch, fptr);

        data[i] = '\0';

        if (is_keyword(data))
            return set_parser_event(P_EVENT_KEYWORD, data, i);

        if (is_number(data))
            return set_parser_event(P_EVENT_NUMBER, data, i);

        return set_parser_event(P_EVENT_IDENTIFIER, data, i);
    }

    /* Operators */
    if (strchr("+-*=<>%!&|", ch) != NULL)
    {
        data[0] = ch;
        i = 1;

        next = fgetc(fptr);

        if (next == '=' ||
            (next == ch && (ch == '+' || ch == '-' ||
                            ch == '&' || ch == '|')))
        {
            data[i++] = next;
        }
        else if (next != EOF)
        {
            ungetc(next, fptr);
        }

        return set_parser_event(P_EVENT_OPERATOR, data, i);
    }

    /* Special characters */
    data[0] = ch;

    return set_parser_event(P_EVENT_SPECIAL_CHARACTER, data, 1);
}
