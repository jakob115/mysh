#include <dirent.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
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
    DIRLS_PATH,
    DIRLS_CURR,

} CommandType;

int tokenize(char *line);
void printTokens(void);
void printCommand(CommandType type);

CommandType parse(void);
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

typedef CommandType (*ParserFn)(void);

typedef struct {
    const char *name;
    ParserFn parse;
} DispatchTable;

const DispatchTable dispatchTable[] = {
    {"debug",    parseDebug   },
    {"prompt",   parsePrompt  },
    {"status",   parseStatus  },
    {"exit",     parseExit    },
    {"print",    parsePrint   },
    {"echo",     parseEcho    },
    {"len",      parseLen     },
    {"sum",      parseSum     },
    {"calc",     parseCalc    },
    {"basename", parseBasename},
    {"dirname",  parseDirname },
    {"dirch",    parseDirch   },
    {"dirwd",    parseDirwd   },
    {"dirmk",    parseDirmk   },
    {"dirrm",    parseDirrm   },
    {"dirls",    parseDirls   },
};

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
    if (tokenCount == 1) return DIRLS_CURR;
    else if (tokenCount == 2) return DIRLS_PATH;
    return FALSE_INPUT;
}

CommandType parse(void) {
    if (tokenCount == 0) return EMPTY;

    for (size_t i = 0; i < sizeof(dispatchTable) / sizeof(dispatchTable[0]); i++) {
        if (strcmp(tokens[0], dispatchTable[i].name) == 0) {
            return dispatchTable[i].parse();
        }
    }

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

void executeOutputDebug(void) {
    printf("%i\n", debug);
    exitStatus = 0;
}

void executeSetDebug(void) {
    debug = atoi(tokens[1]);
    exitStatus = 0;
}

void executeOutputPrompt(void) {
    printf("%s\n", prompt);
    exitStatus = 0;
}

void executeSetPrompt(void) {
    strcpy(prompt, tokens[1]);
    exitStatus = 0;
}

void executeOutputStatus(void) {
    printf("%i\n", exitStatus);
}

void executeExitWithNewStatus(void) {
    exit(atoi(tokens[1]));
}

void executeExitWithPrevStatus(void) {
    exit(exitStatus);
}

void executePrint(void) {
    for (int i = 1; i < tokenCount; i++) {
        printf("%s", tokens[i]);
        if (i != tokenCount - 1) printf(" ");
    }
    exitStatus = 0;
}

void executeEcho(void) {
    for (int i = 1; i < tokenCount; i++) {
        printf("%s", tokens[i]);
        if (i != tokenCount - 1) printf(" ");
    }
    printf("\n");
    exitStatus = 0;
}

void executeLen(void) {
    int length = 0;
    for (int i = 1; i < tokenCount; i++) {
        length += strlen(tokens[i]);
    }
    printf("%i\n", length);
    exitStatus = 0;
}

void executeSum(void) {
    int sum = 0;
    for (int i = 1; i < tokenCount; i++) {
        sum += atoi(tokens[i]);
    }
    printf("%i\n", sum);
    exitStatus = 0;
}

void executeCalc(void) {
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
        exitStatus = 1;
        return;
    }
    printf("%i\n", answer);
    exitStatus = 0;
}

void executeBasename(void) {
    char *last = tokens[1];
    for (int i = 0; i < strlen(tokens[1]) - 1; i++) {
        if (tokens[1][i] == '/' && i != strlen(tokens[1]) - 2) {
            last = &tokens[1][i + 1];
        }
    }
    printf("%s\n", last);
    exitStatus = 0;
}

void executeDirname(void) {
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
        exitStatus = 1;
        return;
    } else {
        printf("%s\n", beforeLast);
    }
    exitStatus = 0;
}

void executeDirchPath(void) {
    if (chdir(tokens[1]) != 0) {
        printf("dirch: No such file or directory\n");
        exitStatus = 2;
        return;
    }
    exitStatus = 0;
}

void executeDirchRoot(void) {
    if (chdir("/") != 0) {
        printf("Error: directory not found: %s\n", tokens[2]);
        exitStatus = 2;
        return;
    }
    exitStatus = 0;
}

void executeDirwdBase(void) {
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        printf("Error: current working directory not found\n");
        exitStatus = 2;
        return;
    }

    char *last = cwd;
    for (int i = 0; i < strlen(cwd) - 1; i++) {
        if (cwd[i] == '/' && i != strlen(cwd) - 2) {
            last = &cwd[i + 1];
        }
    }
    printf("%s\n", last);
    exitStatus = 0;
}

void executeDirwdFull(void) {
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        printf("Error: current working directory not found\n");
        exitStatus = 2;
        return;
    }
    printf("%s\n", cwd);
    exitStatus = 0;
}

void executeDirmk(void) {
    if (mkdir(tokens[1], 0700) == -1) {
        printf("dirmk: File exists\n");
        exitStatus = 17;
        return;
    }
    exitStatus = 0;
}

int rmDir(char *dirPath) {
    DIR *dir = opendir(dirPath);
    struct dirent *entry;
    if (dir == NULL) {
        printf("dirrm: No such file or directory\n");
        exitStatus = 2;
        return -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) continue;


        char entryPath[1024];
        snprintf(entryPath, sizeof(entryPath), "%s/%s", dirPath, entry->d_name);

        struct stat dir_stat;
        if (stat(entryPath, &dir_stat) != 0) {
            closedir(dir);
            printf("dirrm: No such file or directory\n");
            exitStatus = 2;
            return -1;
        }

        if (S_ISDIR(dir_stat.st_mode)) {
            if (rmDir(entryPath) != 0) {
                closedir(dir);
                return -1;
            }
        } else {
            if (remove(entryPath) != 0) {
                closedir(dir);
                return -1;
            }
        }
    }
    closedir(dir);

    if (remove(dirPath) != 0) return -1;
    return 0;
}

void executeDirrm(void) {
    if (strcmp(tokens[1], ".") == 0 ||
        strcmp(tokens[1], "..") == 0) {
        printf("dirrm: Invalid argument\n");
        exitStatus = 22;
        return;
    }
    if (rmDir(tokens[1]) != 0) {
        return;
    }
    exitStatus = 0;
}

void executeDirlsPath(void) {
    DIR *d;
    struct dirent *e;
    d = opendir(tokens[1]);
    if (d) {
        while ((e = readdir(d)) != NULL) {
            printf("%s  ", e->d_name);
        }
    }
    closedir(d);
    printf("\n");
    exitStatus = 0;
}

void executeDirlsCurr(void) {
    DIR *d;
    struct dirent *e;
    d = opendir(".");
    if (d) {
        while ((e = readdir(d)) != NULL) {
            printf("%s  ", e->d_name);
        }
    }
    closedir(d);
    printf("\n");
    exitStatus = 0;
}

void executeCommand(CommandType type) {
    switch (type) {
    case EMPTY:
        break;
    case UNKNOWN_COMMAND || FALSE_INPUT:
        exitStatus = 1;
        break;
    case OUTPUT_DEBUG:
        executeOutputDebug();
        break;
    case SET_DEBUG:
        executeSetDebug();
        break;
    case OUTPUT_PROMPT:
        executeOutputPrompt();
        break;
    case SET_PROMPT:
        executeSetPrompt();
        break;
    case OUTPUT_STATUS:
        executeOutputStatus();
        break;
    case EXIT_WITH_NEW_STATUS:
        executeExitWithNewStatus();
        break;
    case EXIT_WITH_PREV_STATUS:
        executeExitWithPrevStatus();
        break;
    case PRINT:
        executePrint();
        break;
    case ECHO:
        executeEcho();
        break;
    case LEN:
        executeLen();
        break;
    case SUM:
        executeSum();
        break;
    case CALC:
        executeCalc();
        break;
    case BASENAME:
        executeBasename();
        break;
    case DIRNAME:
        executeDirname();
        break;
    case DIRCH_PATH:
        executeDirchPath();
        break;
    case DIRCH_ROOT:
        executeDirchRoot();
        break;
    case DIRWD_BASE:
        executeDirwdBase();
        break;
    case DIRWD_FULL:
        executeDirwdFull();
        break;
    case DIRMK:
        executeDirmk();
        break;
    case DIRRM:
        executeDirrm();
        break;
    case DIRLS_PATH:
        executeDirlsPath();
        break;
    case DIRLS_CURR:
        executeDirlsCurr();
        break;
    default:
        fprintf(stderr, "Error while parsing command\n");
        exit(1);
    }
}
