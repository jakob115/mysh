
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_TOKENS 30
char *tokens[MAX_TOKENS];
int tokenCount = 0;

int debug = 0;

int tokenize(char *line);
void printTokens(void);
void printCommand(void);
int parse(void);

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
        strcpy(originalLine, line);

        if (debug > 0) printf("Input line: '%s'\n", originalLine);
        if (tokenize(line) == -1) {
            fprintf(stderr, "Error while tokenizing input\n");
            return 1;
        }
        if (debug > 0) printTokens();
        int r = parse();
        if (debug > 0) printCommand();
        if (r == -1) {
            fprintf(stderr, "Error while parsing input\n");
            return 1;
        } else if (r == -3) {
            printf("%i\n", debug);
        } else if (r == -2) {
            debug = 0;
        } else if (r != 0) {
            debug = r;
        }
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

int parse(void) {
    if (tokenCount == 0) return 0;

    bool inputRedirect = false;
    char *inputRedirect_arg;
    bool outputRedirect = false;
    char *outputRedirect_arg;
    bool debugCommand = false;
    bool debugChange = false;
    int newDebug = 0;
    bool showDebugStatus = false;

    for (int i = 0; i < tokenCount; i++) {

        if (debugCommand) {
            debugCommand = false;
            if (strcmp(tokens[i], "&") == 0) {
                showDebugStatus = true;
                continue;
            }
            debugChange = true;
            newDebug = atoi(tokens[i]);
            continue;
        }

        char c = tokens[i][0];
        if (c == '<') {
            inputRedirect = true;
            inputRedirect_arg = &tokens[i][1];
        } else if (c == '>') {
            outputRedirect = true;
            outputRedirect_arg = &tokens[i][1];
        } else if (strcmp(tokens[i], "debug") == 0) {
            debugCommand = true;
            if (i == tokenCount - 1) showDebugStatus = true;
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

    if (showDebugStatus) return -3;
    if (debugChange && !newDebug) return -2;      // debug = 0
    if (debugChange && newDebug) return newDebug; // debug = atoi(tokens[i])
    return 0;
}

