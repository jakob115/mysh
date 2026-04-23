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
int exitStatus = 0;

typedef enum {
    EMPTY,
    UNKNOWN_COMMAND,
    FALSE_INPUT, // not error, change exit status

    OUTPUT_DEBUG,
    SET_DEBUG,
    OUTPUT_PROMPT,
    SET_PROMPT,
    OUTPUT_STATUS,
    EXIT_WITH_NEW_STATUS,
    EXIT_WITH_PREV_STATUS,
    PRINT,
    ECHO,
    LEN,
    SUM,
    CALC,
    BASENAME,
    DIRNAME,
    DIRCH_PATH,
    DIRCH_ROOT,
    DIRWD_BASE,
    DIRWD_FULL,
    DIRMK,
    DIRRM,
    DIRLS,

} CommandType;

int tokenize(char *line);
void printTokens(void);
void printCommand(CommandType type);

CommandType parseDebug(void);
CommandType parsePrompt(void);
CommandType parseStatus(void);
CommandType parseExit(void);
CommandType parsePrint(void);
CommandType parseEcho(void);
CommandType parseLen(void);
CommandType parseSum(void);
CommandType parseCalc(void);
CommandType parseBasename(void);
CommandType parseDirname(void);
CommandType parseDirch(void);
CommandType parseDirwd(void);
CommandType parseDirmk(void);
CommandType parseDirrm(void);
CommandType parseDirls(void);

CommandType parse(void);

void executeCommand(CommandType type);

int main(void) {

    char line[128];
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

        CommandType r = parse();

        if (debug > 0) printCommand(r);

        executeCommand(r);
    }

    return exitStatus;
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

    return exitStatus;
}

void printTokens(void) {
    for (int i = 0; i < tokenCount; i++) {
        printf("Token %d: '%s'\n", i, tokens[i]);
    }
}

void printCommand(CommandType type) {
    if (tokenCount == 0) return;
    if (type != UNKNOWN_COMMAND) {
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

CommandType parseDebug(void) {
    if (tokenCount == 1) return OUTPUT_DEBUG;
    else if (tokenCount == 2) return SET_DEBUG;
    else if (tokenCount == 3 && strcmp(tokens[2], "&") == 0) return SET_DEBUG;
    return FALSE_INPUT;
}

CommandType parsePrompt(void) {
    if (tokenCount == 1) return OUTPUT_PROMPT;
    else if (tokenCount == 2 && strlen(tokens[1]) <= 8) return SET_PROMPT;
    return FALSE_INPUT;
}

CommandType parseStatus(void) {
    if (tokenCount == 1) return OUTPUT_STATUS;
    return FALSE_INPUT;
}

CommandType parseExit(void) {
    if (tokenCount == 2) return EXIT_WITH_NEW_STATUS;
    else if (tokenCount == 1) return EXIT_WITH_PREV_STATUS;
    return FALSE_INPUT;
}

CommandType parsePrint(void) {
    if (tokenCount > 1) return PRINT;
    return FALSE_INPUT;
}

CommandType parseEcho(void) {
    if (tokenCount > 0) return ECHO;
    return FALSE_INPUT;
}

CommandType parseLen(void) {
    if (tokenCount > 0) return LEN;
    return FALSE_INPUT;
}

CommandType parseSum(void) {
    if (tokenCount > 0) return SUM;
    return FALSE_INPUT;
}

CommandType parseCalc(void) {
    if (tokenCount == 4) return CALC;
    return FALSE_INPUT;
}

CommandType parseBasename(void) {
    if (tokenCount == 2) return BASENAME;
    return FALSE_INPUT;
}

CommandType parseDirname(void) {
    if (tokenCount == 2) return DIRNAME;
    return FALSE_INPUT;
}

CommandType parseDirch(void) {
    if (tokenCount == 1) return DIRCH_ROOT;
    else if (tokenCount == 2) return DIRCH_PATH;
    return FALSE_INPUT;
}

CommandType parseDirwd(void) {
    if (tokenCount == 1) return DIRWD_BASE;
    else if (tokenCount == 2 && strcmp(tokens[1], "base") == 0) return DIRWD_BASE;
    else if (tokenCount == 2 && strcmp(tokens[1], "full") == 0) return DIRWD_FULL;
    return FALSE_INPUT;
}

CommandType parseDirmk(void) {
    if (tokenCount == 2) return DIRMK;
    return FALSE_INPUT;
}

CommandType parseDirrm(void) {
    if (tokenCount == 2) return DIRRM;
    return FALSE_INPUT;
}

CommandType parseDirls(void) {
    if (tokenCount == 2) return DIRLS;
    return FALSE_INPUT;
}

CommandType parse(void) {
    if (tokenCount == 0) return EMPTY;
    else if (strcmp(tokens[0], "debug") == 0) return parseDebug();
    else if (strcmp(tokens[0], "prompt") == 0) return parsePrompt();
    else if (strcmp(tokens[0], "status") == 0) return parseStatus();
    else if (strcmp(tokens[0], "exit") == 0) return parseExit();
    else if (strcmp(tokens[0], "print") == 0) return parsePrint();
    else if (strcmp(tokens[0], "echo") == 0) return parseEcho();
    else if (strcmp(tokens[0], "len") == 0) return parseLen();
    else if (strcmp(tokens[0], "sum") == 0) return parseSum();
    else if (strcmp(tokens[0], "calc") == 0) return parseCalc();
    else if (strcmp(tokens[0], "basename") == 0) return parseBasename();
    else if (strcmp(tokens[0], "dirname") == 0) return parseDirname();
    else if (strcmp(tokens[0], "dirch") == 0) return parseDirch();
    else if (strcmp(tokens[0], "dirwd") == 0) return parseDirwd();
    else if (strcmp(tokens[0], "dirmk") == 0) return parseDirmk();
    else if (strcmp(tokens[0], "dirrm") == 0) return parseDirrm();
    else if (strcmp(tokens[0], "dirls") == 0) return parseDirls();


    bool inputRedirect = false;
    char *inputRedirect_arg;
    bool outputRedirect = false;
    char *outputRedirect_arg;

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

    if (inputRedirect)
        printf("Input redirect: '%s'\n", inputRedirect_arg);
    if (outputRedirect)
        printf("Output redirect: '%s'\n", outputRedirect_arg);
    if (strcmp(tokens[tokenCount - 1], "&") == 0)
        printf("Background: 1\n");

    return UNKNOWN_COMMAND;
}

void executeCommand(CommandType type) {
    switch (type) {
    case EMPTY:
        break;
    case UNKNOWN_COMMAND:
        exitStatus = 1;
        break;
    case FALSE_INPUT:
        exitStatus = 1;
        break;
    case OUTPUT_DEBUG:
        printf("%i\n", debug);
        exitStatus = 0;
        break;
    case SET_DEBUG:
        debug = atoi(tokens[1]);
        exitStatus = 0;
        break;
    case OUTPUT_PROMPT:
        printf("%s\n", prompt);
        exitStatus = 0;
        break;
    case SET_PROMPT:
        strcpy(prompt, tokens[1]);
        exitStatus = 0;
        break;
    case OUTPUT_STATUS:
        printf("%i\n", exitStatus);
        break;
    case EXIT_WITH_NEW_STATUS:
        exit(atoi(tokens[1]));
        break;
    case EXIT_WITH_PREV_STATUS:
        exit(exitStatus);
        break;
    case PRINT:
        for (int i = 1; i < tokenCount; i++) {
            printf("%s", tokens[i]);
            if (i != tokenCount - 1) printf(" ");
        }
        break;
    case ECHO:
        for (int i = 1; i < tokenCount; i++) {
            printf("%s", tokens[i]);
            if (i != tokenCount - 1) printf(" ");
        }
        printf("\n");
        break;
    case LEN: {
        int length = 0;
        for (int i = 1; i < tokenCount; i++) {
            length += strlen(tokens[i]);
        }
        printf("%i\n", length);
    } break;
    case SUM: {
        int sum = 0;
        for (int i = 1; i < tokenCount; i++) {
            sum += atoi(tokens[i]);
        }
        printf("%i\n", sum);
    } break;
    case CALC: {
        int a = atoi(tokens[1]);
        char *op = tokens[2];
        int b = atoi(tokens[3]);

        int answer = 0;
        if (strcmp(op, "+") == 0) {
            answer = a + b;
        } else if (strcmp(op, "-") == 0) {
            answer = a - b;
        } else if (strcmp(op, "*") == 0) {
            answer = a * b;
        } else if (strcmp(op, "/") == 0) {
            answer = a / b;
        } else if (strcmp(op, "%") == 0) {
            answer = a % b;
        } else {
            printf("Error: not valid operator in builtin command 'calc' %s\n", op);
            exit(1);
        }
        printf("%i\n", answer);
    } break;
    case BASENAME: {
        char *last = tokens[1];
        for (int i = 0; i < strlen(tokens[1]) - 1; i++) {
            if (tokens[1][i] == '/' && i != strlen(tokens[1]) - 2) {
                last = &tokens[1][i + 1];
            }
        }
        printf("%s\n", last);
    } break;
    case DIRNAME: {
        char beforeLast[1024];
        strcpy(beforeLast, tokens[1]);

        int foundSlash = 0;
        for (int i = strlen(tokens[1]) - 2; i >= 0; i--) {
            if (tokens[1][i] == '/') {
                foundSlash = 1;
                beforeLast[i] = '\0';
                break;
            }
        }
        if (!foundSlash) {
            printf("Error: no '/' found in builtin DIRNAME command\n");
            exit(1);
        } else {
            printf("%s\n", beforeLast);
        }
    } break;
    case DIRCH_PATH: {
        if (chdir(tokens[1]) != 0) {
            printf("dirch: No such file or directory\n");
            exitStatus = 2;
            break;
        }
    } break;
    case DIRCH_ROOT: {
        if (chdir("/") != 0) {
            printf("Error: directory not found: %s\n", tokens[2]);
            exitStatus = 2;
            break;
        }
    } break;
    case DIRWD_BASE: {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            printf("Error: current working directory not found\n");
            exitStatus = 2;
            break;
        }

        char *last = cwd;
        for (int i = 0; i < strlen(cwd) - 1; i++) {
            if (cwd[i] == '/' && i != strlen(cwd) - 2) {
                last = &cwd[i + 1];
            }
        }
        printf("%s\n", last);

    } break;
    case DIRWD_FULL: {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            printf("Error: current working directory not found\n");
            exitStatus = 2;
            break;
        }
        printf("%s\n", cwd);
    } break;
    case DIRMK: {
    } break;
    case DIRRM: {
    } break;
    case DIRLS: {
    } break;
    default:
        fprintf(stderr, "Error while parsing command\n");
        exit(1);
    }
}
