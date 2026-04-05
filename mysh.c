#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_TOKENS 30
char *tokens[MAX_TOKENS];
int tokenCount = 0;

int debug = 0;
char prompt[9] = "mysh";

typedef enum {
    ERROR,
    CORRECT,

    PRINT_DEBUG,
    SET_DEBUG,
    PRINT_PROMPT,
    SET_PROMPT,

} commandType;

int tokenize(char *line);
void printTokens(void);
void printCommand(void);
commandType parse(void);
void executeCommand(commandType r);

int main(void) {

    char line[128];
    char originalLine[128];
    bool interactive = isatty(STDIN_FILENO);

    while (true) {
        if (interactive) {
            printf("mysh> ");
            fflush(stdout);
        }

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        if (debug > 0) printf("Input line: '%s'\n", line);
        if (tokenize(line) == -1) {
            fprintf(stderr, "Error while tokenizing input\n");
            return 1;
        }
        if (debug > 0) printTokens();
        int r = parse();
        if (debug > 0) printCommand();
        if (r == ERROR) {
            fprintf(stderr, "Error while parsing input\n");
            return 1;
        } else executeCommand(r);
    }

    return 0;
}


int tokenize(char *line) {

    int i = 0;
    bool start = true;
    tokenCount = 0;

    while (line[i] != '\0') {

        if (tokenCount >= MAX_TOKENS) {
            fprintf(stderr, "Error: max token amount reached\n");
            return -1;
        }

        if (start && line[i] == '#') {
            line[i] = '\0';
            break;
        }

        if (start && line[i] == ' ') {
            i++;
            continue;
        } else if (start) {
            start = false;

            if (line[i] != '"') {
                tokens[tokenCount++] = &line[i];
            }
        }


        if (line[i] == '"') {
            tokens[tokenCount++] = &line[++i];

            bool quotesEnded = false;
            while (line[i] != '\0') {
                if (line[i] == '"') {
                    line[i++] = '\0';
                    quotesEnded = true;
                    break;
                }
                i++;
            }
            if (!quotesEnded) {
                fprintf(stderr, "Error: expected '\"'\n");
                return -1;
            }

            start = true;

        } else if (line[i] == ' ') {
            line[i] = '\0';
            start = true;
        }

        i++;
    }

    return 0;
}

void printTokens(void) {
    for (int i = 0; i < tokenCount; i++) {
        printf("Token %d: '%s'\n", i, tokens[i]);
    }
}

void printCommand(void) {
    if (tokenCount == 0) return;
    if (debug > 0) {
        if (strcmp(tokens[0], "debug") == 0) {
            printf("Executing builtin '%s' in ", tokens[0]);
            if (strcmp(tokens[tokenCount - 1], "&") == 0) {
                printf("background\n");
            } else {
                printf("foreground\n");
            }
        } else {
            printf("External command '");
            for (int i = 0; i < tokenCount; i++) {
                if (tokens[i][0] == '>' || tokens[i][0] == '<') continue;
                printf("%s", tokens[i]);
                if (i != tokenCount - 1 && !(tokens[i + 1][0] == '>' || tokens[i + 1][0] == '<')) printf(" ");
            }
            printf("'\n");
        }
    }
}

commandType parse(void) {
    if (tokenCount == 0) return CORRECT;

    bool inputRedirect = false;
    char *inputRedirect_arg;
    bool outputRedirect = false;
    char *outputRedirect_arg;

    if (strcmp(tokens[0], "debug") == 0) {
        if (tokenCount == 1) {
            return PRINT_DEBUG;
        } else if (tokenCount == 2 || tokenCount == 3 && strcmp(tokens[2], "&")) {
            return SET_DEBUG;
        } else return ERROR;
    } else if (strcmp(tokens[0], "prompt") == 0) {
        if (tokenCount == 1) {
            return PRINT_PROMPT;
        } else if (tokenCount == 2) {
            if (strlen(tokens[1]) > 8) return ERROR;
            return SET_PROMPT;
        } else return ERROR;
    }

    for (int i = 0; i < tokenCount; i++) {

        char c = tokens[i][0];
        if (c == '<') {
            inputRedirect = true;
            inputRedirect_arg = &tokens[i][1];
        } else if (c == '>') {
            outputRedirect = true;
            outputRedirect_arg = &tokens[i][1];
        }
    }

    if (inputRedirect) {
        printf("Input redirect: '%s'\n", inputRedirect_arg);
    }
    if (outputRedirect) {
        printf("Output redirect: '%s'\n", outputRedirect_arg);
    }
    if (strcmp(tokens[tokenCount - 1], "&") == 0) {
        printf("Background: 1\n");
    }

    return CORRECT;
}

void executeCommand(commandType r) {
    if (r == PRINT_DEBUG) {
        printf("%i\n", debug);
    } else if (r == SET_DEBUG) {
        debug = atoi(tokens[1]);
    } else if (r == PRINT_PROMPT) {
        printf("%s\n", prompt);
    } else if (r == SET_PROMPT) {
        strcpy(prompt, tokens[1]);
    }
}
