#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_TOKENS 30
char *tokens[MAX_TOKENS + 1];
int tokenCount = 0;

bool background = false;

typedef struct {
    bool inputRedirect;
    char inputRedirectArg[128];
    bool outputRedirect;
    char outputRedirectArg[128];
} Redirects;

Redirects redirect;

int debug = 0;
char prompt[9] = "mysh";
int exitStatus = 0;
char procPath[1024] = "/proc";

#define MAX_CHILDREN 128
pid_t childPIDs[MAX_CHILDREN];
int childPIDCount = 0;

void addChildPID(pid_t pid) {
    if (childPIDCount >= MAX_CHILDREN) {
        printf("too many child processes\n");
        exitStatus = 1;
        return;
    }

    childPIDs[childPIDCount] = pid;
    childPIDCount++;
}

void removeChildPID(pid_t pid) {
    for (int i = 0; i < childPIDCount; i++) {
        if (childPIDs[i] == pid) {
            for (int j = i; j < childPIDCount - 1; j++) {
                childPIDs[j] = childPIDs[j + 1];
            }
            childPIDCount--;
            return;
        }
    }
}

typedef enum {
    EMPTY,
    FALSE_INPUT,

    FOREIGN_COMMAND,

    // Builtin Commands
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
    RENAME,
    UNLINK,
    REMOVE,
    LINKHARD,
    LINKSOFT,
    LINKREAD,
    LINKLIST,
    CPCAT_FILE_FILE,
    CPCAT_FILE_STDOUT,
    CPCAT_STDIN_FILE,
    CPCAT_STDIN_STDOUT,

    PID,
    PPID,
    UID,
    EUID,
    GID,
    EGID,
    SYSINFO,
    PROC_PATH,
    PROC_BASE,
    PIDS,
    PINFO,
    WAITONE_BASE,
    WAITONE_PID,
    WAITALL,

    PIPES,
} CommandType;

int tokenize(char *line);
void printTokens(void);
void printCommand(CommandType type);

CommandType parse(void);

// Builtin commands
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
CommandType parseRename(void);
CommandType parseUnlink(void);
CommandType parseRemove(void);
CommandType parseLinkhard(void);
CommandType parseLinksoft(void);
CommandType parseLinkread(void);
CommandType parseLinklist(void);
CommandType parseCpcat(void);
CommandType parsePid(void);
CommandType parsePpid(void);
CommandType parseUid(void);
CommandType parseEuid(void);
CommandType parseGid(void);
CommandType parseEgid(void);
CommandType parseSysinfo(void);
CommandType parseProc(void);
CommandType parsePids(void);
CommandType parsePinfo(void);
CommandType parseWaitone(void);
CommandType parseWaitall(void);
CommandType parsePipes(void);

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
    {"rename",   parseRename  },
    {"unlink",   parseUnlink  },
    {"remove",   parseRemove  },
    {"linkhard", parseLinkhard},
    {"linksoft", parseLinksoft},
    {"linkread", parseLinkread},
    {"linklist", parseLinklist},
    {"cpcat",    parseCpcat   },
    {"pid",      parsePid     },
    {"ppid",     parsePpid    },
    {"uid",      parseUid     },
    {"euid",     parseEuid    },
    {"gid",      parseGid     },
    {"egid",     parseEgid    },
    {"sysinfo",  parseSysinfo },
    {"proc",     parseProc    },
    {"pids",     parsePids    },
    {"pinfo",    parsePinfo   },
    {"waitone",  parseWaitone },
    {"waitall",  parseWaitall },
    {"pipes",    parsePipes   },
};

void executeCommand(CommandType type, bool background, Redirects redirect);

void executeBuiltinCommand(CommandType type);

void executeForeignCommandInForeground(void);
void executeForeignCommandInBackground(void);

// Builtin commands
void executeDebug(void);
void executePrompt(void);
void executeStatus(void);
void executeExit(void);
void executePrint(void);
void executeEcho(void);
void executeLen(void);
void executeSum(void);
void executeCalc(void);
void executeBasename(void);
void executeDirname(void);
void executeDirch(void);
void executeDirwd(void);
void executeDirmk(void);
void executeDirrm(void);
void executeDirls(void);
void executeRename(void);
void executeUnlink(void);
void executeRemove(void);
void executeLinkhard(void);
void executeLinksoft(void);
void executeLinkread(void);
void executeLinklist(void);
void executeCpcat_f2f(void);
void executeCpcat_f2o(void);
void executeCpcat_i2f(void);
void executeCpcat_i2o(void);
void executePid(void);
void executePpid(void);
void executeUid(void);
void executeEuid(void);
void executeGid(void);
void executeEgid(void);
void executeSysinfo(void);
void executeProcPath(void);
void executeProcBase(void);
void executePids(void);
void executePinfo(void);
void executeWaitoneBase(void);
void executeWaitonePID(void);
void executeWaitall(void);
void executePipes(void);

int main(void) {

    char line[128];
    bool interactive = isatty(STDIN_FILENO);


    if (setvbuf(stdin, NULL, _IONBF, 0) != 0) {
        perror("setvbuf stdin failed");
        return 1;
    }
    srand(time(NULL));

    while (true) {
        if (interactive) {
            printf("%s> ", prompt);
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

        executeCommand(r, background, redirect);

        fflush(stdout);
        fflush(stderr);
    }

    return exitStatus;
}


int tokenize(char *line) {

    for (int i = 0; i <= MAX_TOKENS; i++) tokens[i] = NULL;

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

    tokens[tokenCount] = NULL;
    return exitStatus;
}

void printTokens(void) {
    for (int i = 0; i < tokenCount; i++) {
        printf("Token %d: '%s'\n", i, tokens[i]);
    }
}

void printCommand(CommandType type) {
    if (tokenCount == 0) return;
    if (type != FOREIGN_COMMAND) {
        printf("Executing builtin '%s' in ", tokens[0]);
        if (background) {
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

CommandType parseRename(void) {
    if (tokenCount == 3) return RENAME;
    return FALSE_INPUT;
}

CommandType parseUnlink(void) {
    if (tokenCount == 2) return UNLINK;
    return FALSE_INPUT;
}

CommandType parseRemove(void) {
    if (tokenCount == 2) return REMOVE;
    return FALSE_INPUT;
}

CommandType parseLinkhard(void) {
    if (tokenCount == 3) return LINKHARD;
    return FALSE_INPUT;
}

CommandType parseLinksoft(void) {
    if (tokenCount == 3) return LINKSOFT;
    return FALSE_INPUT;
}

CommandType parseLinkread(void) {
    if (tokenCount == 2) return LINKREAD;
    return FALSE_INPUT;
}

CommandType parseLinklist(void) {
    if (tokenCount == 2) return LINKLIST;
    return FALSE_INPUT;
}

CommandType parseCpcat(void) {
    if (tokenCount == 3) {
        if (strcmp(tokens[1], "-") == 0) { // cpcat - file.out
            return CPCAT_STDIN_FILE;
        } else {
            return CPCAT_FILE_FILE;
        }
    } else if (tokenCount == 2) {
        return CPCAT_FILE_STDOUT;
    } else if (tokenCount == 1) {
        return CPCAT_STDIN_STDOUT;
    } else return FALSE_INPUT;
}

CommandType parsePid(void) {
    if (tokenCount == 1) return PID;
    else return FALSE_INPUT;
}

CommandType parsePpid(void) {
    if (tokenCount == 1) return PPID;
    else return FALSE_INPUT;
}

CommandType parseUid(void) {
    if (tokenCount == 1) return UID;
    else return FALSE_INPUT;
}

CommandType parseEuid(void) {
    if (tokenCount == 1) return EUID;
    else return FALSE_INPUT;
}

CommandType parseGid(void) {
    if (tokenCount == 1) return GID;
    else return FALSE_INPUT;
}

CommandType parseEgid(void) {
    if (tokenCount == 1) return EGID;
    else return FALSE_INPUT;
}

CommandType parseSysinfo(void) {
    if (tokenCount == 1) return SYSINFO;
    else return FALSE_INPUT;
}

CommandType parseProc(void) {
    if (tokenCount == 1) return PROC_BASE;
    else if (tokenCount == 2) return PROC_PATH;
    else return FALSE_INPUT;
}

CommandType parsePids(void) {
    if (tokenCount == 1) return PIDS;
    else return FALSE_INPUT;
}

CommandType parsePinfo(void) {
    if (tokenCount == 1) return PINFO;
    else return FALSE_INPUT;
}

CommandType parseWaitone(void) {
    if (tokenCount == 1) return WAITONE_BASE;
    else if (tokenCount == 2) return WAITONE_PID;
    else return FALSE_INPUT;
}

CommandType parseWaitall(void) {
    if (tokenCount == 1) return WAITALL;
    else return FALSE_INPUT;
}

CommandType parsePipes(void) {
    if (tokenCount > 1) return PIPES;
    else return FALSE_INPUT;
}

CommandType parse(void) {
    background = false;

    if (tokenCount == 0) return EMPTY;

    if (strcmp(tokens[tokenCount - 1], "&") == 0) {
        background = true;
        tokens[tokenCount - 1] = NULL;
        tokenCount--;
        if (tokenCount == 0) return FALSE_INPUT;
    }

    redirect.inputRedirect = false;
    redirect.inputRedirectArg[0] = '\0';
    redirect.outputRedirect = false;
    redirect.outputRedirectArg[0] = '\0';

    int newI = 0;
    for (int i = 0; i < tokenCount; i++) {
        char *token = tokens[i];

        if (token[0] == '<') {
            redirect.inputRedirect = true;
            snprintf(redirect.inputRedirectArg,
                     sizeof(redirect.inputRedirectArg),
                     "%s",
                     &token[1]);

        } else if (token[0] == '>') {
            redirect.outputRedirect = true;
            snprintf(redirect.outputRedirectArg,
                     sizeof(redirect.outputRedirectArg),
                     "%s",
                     &token[1]);

        } else {
            tokens[newI] = tokens[i];
            newI++;
        }
    }
    tokenCount = newI;
    tokens[tokenCount] = NULL;

    if (debug > 0) {
        if (redirect.inputRedirect) printf("Input redirect: '%s'\n", redirect.inputRedirectArg);
        if (redirect.outputRedirect) printf("Output redirect: '%s'\n", redirect.outputRedirectArg);
        if (background) printf("Background: 1\n");
    }

    for (size_t i = 0; i < sizeof(dispatchTable) / sizeof(dispatchTable[0]); i++) {
        if (strcmp(tokens[0], dispatchTable[i].name) == 0) {
            return dispatchTable[i].parse();
        }
    }

    return FOREIGN_COMMAND;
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
    if (d == NULL) {
        printf("dirls: error while reading directory\n");
        exitStatus = 1;
        return;
    }

    while ((e = readdir(d)) != NULL) {
        printf("%s  ", e->d_name);
    }
    closedir(d);
    printf("\n");
    exitStatus = 0;
}

void executeDirlsCurr(void) {
    DIR *d;
    struct dirent *e;
    d = opendir(".");
    if (d == NULL) {
        printf("dirls: error while reading current directory\n");
        exitStatus = 1;
        return;
    }

    while ((e = readdir(d)) != NULL) {
        printf("%s  ", e->d_name);
    }
    closedir(d);
    printf("\n");
    exitStatus = 0;
}

void executeRename(void) {
    if (rename(tokens[1], tokens[2]) != 0) {
        printf("rename: error while renaming file\n");
        exitStatus = 1;
        return;
    }
    exitStatus = 0;
}

void executeUnlink(void) {
    if (unlink(tokens[1]) != 0) {
        printf("unlink: error while unlinking file\n");
        exitStatus = 1;
        return;
    }
    exitStatus = 0;
}

void executeRemove(void) {
    if (remove(tokens[1]) != 0) {
        printf("remove: error while removing file\n");
        exitStatus = 1;
        return;
    }
    exitStatus = 0;
}

void executeLinkhard(void) {
    if (link(tokens[1], tokens[2]) != 0) {
        printf("linkhard: error while creating a hard link\n");
        exitStatus = 1;
        return;
    }
    exitStatus = 0;
}

void executeLinksoft(void) {
    if (symlink(tokens[1], tokens[2]) != 0) {
        printf("linksoft: error while creating a symbolic link\n");
        exitStatus = 1;
        return;
    }
    exitStatus = 0;
}

void executeLinkread(void) {
    char buf[1024];
    int len = readlink(tokens[1], buf, sizeof(buf) - 1);

    if (len == -1) {
        printf("linkread: error while reading symbolic link\n");
        exitStatus = 1;
        return;
    }

    buf[len] = '\0';
    printf("%s\n", buf);
    exitStatus = 0;
}

void executeLinklist(void) {
    DIR *dir = opendir(".");
    struct dirent *entry;
    if (dir == NULL) {
        printf("linklist: Cannot access current directory\n");
        exitStatus = 1;
        return;
    }

    struct stat base_stat;
    if (stat(tokens[1], &base_stat) != 0) {
        printf("hardlink: Error during 'stat' of base file\n");
        exitStatus = 1;
        return;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) continue;


        struct stat entry_stat;
        if (stat(entry->d_name, &entry_stat) != 0) {
            closedir(dir);
            printf("hardlink: Error during 'stat' of %s\n", entry->d_name);
            exitStatus = 1;
            return;
        }

        if (entry_stat.st_dev == base_stat.st_dev &&
            entry_stat.st_ino == base_stat.st_ino) {
            printf("%s  ", entry->d_name);
        }
    }
    printf("\n");

    if (closedir(dir) == -1) {
        printf("linklist: error while closing '.' directory\n");
        exitStatus = 1;
        return;
    }

    exitStatus = 0;
}

int copyStream(FILE *fin, FILE *fout) {
    char *buf = NULL;
    size_t len = 0;
    while (getline(&buf, &len, fin) != -1) {
        if (fputs(buf, fout) == EOF) {
            printf("cpcat: Error while writing output file\n");
            free(buf);
            return -1;
        }
    }
    if (ferror(fin)) {
        printf("cpcat: Error while reading input file\n");
        free(buf);
        return -1;
    }

    free(buf);
    return 0;
}

void executeCpcat_f2f(void) { // cpcat file.in file.out
    FILE *fin = fopen(tokens[1], "r");
    if (fin == NULL) {
        printf("cpcat: No such file or directory\n");
        exitStatus = 2;
        return;
    }
    FILE *fout = fopen(tokens[2], "w");
    if (fout == NULL) {
        printf("cpcat: No such file or directory\n");
        fclose(fin);
        exitStatus = 2;
        return;
    }

    if (copyStream(fin, fout) != 0) {
        printf("cpcat: Error while copying file\n");
        fclose(fin);
        fclose(fout);
        exitStatus = 1;
        return;
    }

    if (fclose(fin) != 0) {
        printf("cpcat: No such file or directory\n");
        fclose(fout);
        exitStatus = 2;
        return;
    }
    if (fclose(fout) != 0) {
        printf("cpcat: No such file or directory\n");
        exitStatus = 2;
        return;
    }
    exitStatus = 0;
}

void executeCpcat_f2o(void) { // cpcat file.in
    FILE *fin = fopen(tokens[1], "r");
    if (fin == NULL) {
        printf("cpcat: No such file or directory\n");
        exitStatus = 2;
        return;
    }

    if (copyStream(fin, stdout) != 0) {
        printf("cpcat: Error while copying file\n");
        fclose(fin);
        exitStatus = 1;
        return;
    }

    if (fclose(fin) != 0) {
        printf("cpcat: No such file or directory\n");
        exitStatus = 2;
        return;
    }
    exitStatus = 0;
}

void executeCpcat_i2f(void) { // cpcat - file.out
    FILE *fout = fopen(tokens[2], "w");
    if (fout == NULL) {
        printf("cpcat: No such file or directory\n");
        exitStatus = 2;
        return;
    }

    if (copyStream(stdin, fout) != 0) {
        printf("cpcat: Error while copying file\n");
        fclose(fout);
        exitStatus = 1;
        return;
    }

    if (fclose(fout) != 0) {
        printf("cpcat: No such file or directory\n");
        exitStatus = 2;
        return;
    }
    exitStatus = 0;
}

void executeCpcat_i2o(void) {
    if (copyStream(stdin, stdout) != 0) {
        printf("cpcat: Error while copying file\n");
        exitStatus = 1;
        return;
    }

    exitStatus = 0;
}

void executePid(void) {
    pid_t pid = getpid();
    printf("%ld\n", (long)pid);

    exitStatus = 0;
}

void executePpid(void) {
    pid_t ppid = getppid();
    printf("%ld\n", (long)ppid);

    exitStatus = 0;
}

void executeUid(void) {
    uid_t uid = getuid();
    printf("%ld\n", (long)uid);

    exitStatus = 0;
}

void executeEuid(void) {
    uid_t euid = geteuid();
    printf("%ld\n", (long)euid);

    exitStatus = 0;
}

void executeGid(void) {
    gid_t gid = getgid();
    printf("%ld\n", (long)gid);

    exitStatus = 0;
}

void executeEgid(void) {
    gid_t egid = getegid();
    printf("%ld\n", (long)egid);

    exitStatus = 0;
}

void executeSysinfo(void) {
    struct utsname desc;
    if (uname(&desc) != 0) {
        printf("sysinfo: error when callind 'uname'\n");
        exitStatus = 1;
        return;
    }

    printf("Sysname: %s\n", desc.sysname);
    printf("Nodename: %s\n", desc.nodename);
    printf("Release: %s\n", desc.release);
    printf("Version: %s\n", desc.version);
    printf("Machine: %s\n", desc.machine);

    exitStatus = 0;
}

void executeProcPath(void) {
    char *path = tokens[1];

    if (access(path, F_OK | R_OK) != 0) {
        // printf("proc: error with 'access' command\n");
        exitStatus = 1;
        return;
    }

    strncpy(procPath, path, sizeof(procPath) - 1);
    procPath[sizeof(procPath) - 1] = '\0';

    exitStatus = 0;
}

void executeProcBase(void) {
    printf("%s\n", procPath);
    exitStatus = 0;
}

int isPID(char *e) {
    if (e == NULL || e[0] == '\0') {
        return 0;
    }

    for (int i = 0; i < strlen(e); i++) {
        if (e[i] == '\0') break;
        if (e[i] > '9' || e[i] < '0') return 0;
    }

    return 1;
}

int comparePIDs(const void *a, const void *b) {
    int pidA = *(const int *)a;
    int pidB = *(const int *)b;

    if (pidA < pidB) return -1;
    if (pidA > pidB) return 1;
    return 0;
}

void executePids(void) {
    DIR *procDir = opendir(procPath);

    if (procDir == NULL) {
        printf("pids: error while opening procPath directory\n");
        exitStatus = 1;
        return;
    }

    int pids[2048];
    int count = 0;
    struct dirent *entry;
    while ((entry = readdir(procDir)) != NULL) {
        if (isPID(entry->d_name)) {
            if (count >= 2048) {
                printf("pids: too many processes\n");
                exitStatus = 1;
                return;
            }
            pids[count] = atoi(entry->d_name);
            count++;
        }
    }

    qsort(pids, count, sizeof(int), comparePIDs);

    for (int i = 0; i < count; i++) {
        printf("%d\n", pids[i]);
    }

    closedir(procDir);
    exitStatus = 0;
}

typedef struct {
    int pid;
    int ppid;
    char state;
    char name[256];
} ProcessInfo;

int compareProcessInfo(const void *a, const void *b) {
    const ProcessInfo *processA = (const ProcessInfo *)a;
    const ProcessInfo *processB = (const ProcessInfo *)b;

    if (processA->pid < processB->pid) return -1;
    if (processA->pid > processB->pid) return 1;
    return 0;
}

int getProcessInfo(char *pidName, ProcessInfo *process) {
    char statPath[1024];

    if (snprintf(statPath, sizeof(statPath), "%s/%s/stat", procPath, pidName) < 0) {
        return 0;
    }

    FILE *statFile = fopen(statPath, "r");
    if (statFile == NULL) {
        return 0;
    }

    char line[1024];
    if (fgets(line, sizeof(line), statFile) == NULL) {
        fclose(statFile);
        return 0;
    }

    fclose(statFile);

    int pidI = 0;
    int nameI = 0;
    int stateI = 0;
    int ppidI = 0;
    for (int i = 0; i < 1024; i++) {
        if (line[i] == '(') {
            line[i] = '\0';
            nameI = i + 1;
        }
        if (line[i] == ')') {
            line[i] = '\0';
            stateI = i + 2;
            line[stateI + 1] = '\0';
            ppidI = stateI + 2;
            break;
        }
    }

    process->pid = atoi(line);
    strcpy(process->name, &line[nameI]);
    process->state = line[stateI];
    process->ppid = atoi(&line[ppidI]);

    return 1;
}

void executePinfo(void) {
    DIR *procDir = opendir(procPath);
    if (procDir == NULL) {
        printf("pinfo: error while opening procPath directory\n");
        exitStatus = 1;
        return;
    }

    ProcessInfo processes[2048];
    int processCount = 0;

    struct dirent *entry;
    while ((entry = readdir(procDir)) != NULL) {
        if (!isPID(entry->d_name)) continue;
        if (processCount >= 2048) {
            printf("pinfo: too many processes\n");
            exitStatus = 1;
            return;
        }

        if (getProcessInfo(entry->d_name, &processes[processCount])) processCount++;
    }

    qsort(processes, processCount, sizeof(ProcessInfo), compareProcessInfo);

    printf("%5s %5s %6s %s\n", "PID", "PPID", "STANJE", "IME");
    for (int i = 0; i < processCount; i++) {
        printf("%5d %5d %6c %s\n",
               processes[i].pid,
               processes[i].ppid,
               processes[i].state,
               processes[i].name);
    }

    closedir(procDir);
    exitStatus = 0;
}

void executeWaitoneBase(void) {
    if (childPIDCount <= 0) {
        exitStatus = 0;
        return;
    }

    int randI = rand() % childPIDCount;
    pid_t pid = childPIDs[randI];

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        printf("waitone: waitpid failed\n");
        removeChildPID(pid);
        exitStatus = 1;
        return;
    }
    removeChildPID(pid);

    if (WIFEXITED(status)) {
        exitStatus = WEXITSTATUS(status);
    } else {
        exitStatus = 1;
    }
}

void executeWaitonePID(void) {
    pid_t pid = atoi(tokens[1]);

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        printf("waitone: waitpid failed\n");
        removeChildPID(pid);
        exitStatus = 1;
        return;
    }
    removeChildPID(pid);

    if (WIFEXITED(status)) {
        exitStatus = WEXITSTATUS(status);
    } else {
        exitStatus = 1;
    }
}

void executeWaitall(void) {
    while (childPIDCount > 0) {
        pid_t pid = childPIDs[0];

        int status;
        if (waitpid(pid, &status, 0) == -1) {
            printf("waitall: waitpid failed\n");
            removeChildPID(pid);
            exitStatus = 1;
            return;
        }
        removeChildPID(pid);
    }
    exitStatus = 0;
}

int splitCommand(char *command, char **argv) {
    int argc = 0;
    int i = 0;

    while (command[i] != '\0') {
        while (command[i] == ' ') {
            command[i] = '\0';
            i++;
        }

        if (command[i] == '\0') break;

        if (argc >= MAX_TOKENS + 1) return -1;
        argv[argc] = &command[i];
        argc++;

        while (command[i] != '\0' && command[i] != ' ') {
            i++;
        }
    }

    argv[argc] = NULL;
    return argc;
}

void executePipeElement(char *command) {
    char *argv[MAX_TOKENS + 1];

    int argc = splitCommand(command, argv);

    for (int i = 0; i < argc; i++) tokens[i] = argv[i];

    tokens[argc] = NULL;
    tokenCount = argc;
    background = false;

    CommandType type = parse();

    if (type == EMPTY || type == FALSE_INPUT) _exit(1);

    if (type == FOREIGN_COMMAND) {
        execvp(tokens[0], tokens);
        _exit(127);
    }

    executeBuiltinCommand(type);

    fflush(stdout);
    fflush(stderr);
    _exit(exitStatus);
}

void executePipes(void) {
    int commandCount = tokenCount - 1;

    int prevFd = -1;
    pid_t pids[MAX_TOKENS];

    for (int i = 0; i < commandCount; i++) {
        int fd[2] = {-1, -1};

        if (i < commandCount - 1) pipe(fd);

        pid_t pid = fork();

        if (pid == 0) {
            if (prevFd != -1) dup2(prevFd, STDIN_FILENO);
            if (i < commandCount - 1) dup2(fd[1], STDOUT_FILENO);

            if (prevFd != -1) close(prevFd);
            if (fd[0] != -1) close(fd[0]);
            if (fd[1] != -1) close(fd[1]);

            char *argv[128];

            executePipeElement(tokens[i + 1]);

            _exit(127);
        }

        pids[i] = pid;

        if (prevFd != -1) close(prevFd);
        if (i < commandCount - 1) {
            close(fd[1]);
            prevFd = fd[0];
        }
    }

    // Wait for all of them
    int status;
    for (int i = 0; i < commandCount; i++) {
        waitpid(pids[i], &status, 0);
    }

    if (WIFEXITED(status)) {
        exitStatus = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        exitStatus = 128 + WTERMSIG(status);
    } else {
        exitStatus = 1;
    }
}

void executeForeignCommandInForeground(void) {
    fflush(stdout);
    fflush(stderr);

    pid_t pid = fork();
    if (pid == -1) {
        printf("foreign foreground command: fork failed\n");
        exitStatus = 1;
        return;
    }

    if (pid == 0) { // is child
        execvp(tokens[0], tokens);

        // does not happen on success
        printf("exec: No such file or directory\n");
        fflush(stdout);
        _exit(127);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        printf("foreign foreground command: waitpit failed\n");
        exitStatus = 1;
        return;
    }

    if (WIFEXITED(status)) {
        exitStatus = WEXITSTATUS(status);
    } else {
        exitStatus = 1;
    }
}

void executeForeignCommandInBackground(void) {
    fflush(stdout);
    fflush(stderr);

    pid_t pid = fork();
    if (pid == -1) {
        printf("foreign background command: fork failed\n");
        exitStatus = 1;
        return;
    }

    if (pid == 0) { // is child
        execvp(tokens[0], tokens);

        // does not happen on success
        printf("exec: No such file or directory\n");
        fflush(stdout);
        _exit(127);
    }

    addChildPID(pid);
    exitStatus = 0;
}

void executeBackgroundCommand(CommandType type, bool background) {
    if (type == FOREIGN_COMMAND) {
        if (background) executeForeignCommandInBackground();
        else executeForeignCommandInForeground();
        return;
    }

    // is builtin
    if (background) {
        fflush(stdout);
        fflush(stderr);

        pid_t pid = fork();
        if (pid == -1) {
            printf("executing in background: fork failed\n");
            exitStatus = 1;
            return;
        }

        if (pid == 0) { // is child
            executeBuiltinCommand(type);

            fflush(stdout);
            fflush(stderr);

            _exit(exitStatus);
        }

        addChildPID(pid);
        exitStatus = 0;
    } else executeBuiltinCommand(type);
}
void executeCommand(CommandType type, bool background, Redirects redirect) {

    if (type == EMPTY) {
        exitStatus = 0;
        return;
    } else if (type == FALSE_INPUT) {
        exitStatus = 1;
        return;
    }

    // Does all the redirects
    fflush(stdout);
    fflush(stderr);

    int savedStdin = -1;
    int savedStdout = -1;
    if (redirect.inputRedirect) {
        savedStdin = dup(STDIN_FILENO);
        if (savedStdin == -1) {
            perror("executeCommand: dup stdin failed");
            exitStatus = 1;
            return;
        }

        int fdin = open(redirect.inputRedirectArg, O_RDONLY);
        if (fdin == -1) {
            perror("executeCommand: error opening input file");
            close(savedStdin);
            exitStatus = 1;
            return;
        }
        if (dup2(fdin, STDIN_FILENO) == -1) {
            perror("executeCommand: error during dup2 of input file");
            close(savedStdin);
            close(fdin);
            exitStatus = 1;
            return;
        }
        close(fdin);
    }
    if (redirect.outputRedirect) {
        savedStdout = dup(STDOUT_FILENO);
        if (savedStdout == -1) {
            perror("executeCommand: dup stdout failed");

            if (savedStdin != -1) {
                dup2(savedStdin, STDIN_FILENO);
                close(savedStdin);
            }

            exitStatus = 1;
            return;
        }

        int fdout = open(redirect.outputRedirectArg, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fdout == -1) {
            perror("executeCommand: error opening output file");
            close(savedStdout);

            if (savedStdin != -1) {
                dup2(savedStdin, STDIN_FILENO);
                close(savedStdin);
            }

            exitStatus = 1;
            return;
        }
        if (dup2(fdout, STDOUT_FILENO) == -1) {
            perror("executeCommand: error during dup2 of output file");
            close(savedStdout);
            close(fdout);

            if (savedStdin != -1) {
                dup2(savedStdin, STDIN_FILENO);
                close(savedStdin);
            }

            exitStatus = 1;
            return;
        }
        close(fdout);
    }


    executeBackgroundCommand(type, background);
    fflush(stdout);
    fflush(stderr);


    // closes and undoes redirects
    if (redirect.inputRedirect) {
        if (dup2(savedStdin, STDIN_FILENO) == -1) {
            perror("executeCommand: error during dup2 of stdin");
            close(savedStdin);
            exitStatus = 1;
            return;
        }
        clearerr(stdin);

        close(savedStdin);
    }
    if (redirect.outputRedirect) {
        if (dup2(savedStdout, STDOUT_FILENO) == -1) {
            perror("executeCommand: error during dup2 of stdout");
            close(savedStdout);
            exitStatus = 1;
            return;
        }

        close(savedStdout);
    }
}

void executeBuiltinCommand(CommandType type) {
    switch (type) {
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
    case RENAME:
        executeRename();
        break;
    case UNLINK:
        executeUnlink();
        break;
    case REMOVE:
        executeRemove();
        break;
    case LINKHARD:
        executeLinkhard();
        break;
    case LINKSOFT:
        executeLinksoft();
        break;
    case LINKREAD:
        executeLinkread();
        break;
    case LINKLIST:
        executeLinklist();
        break;
    case CPCAT_FILE_FILE:
        executeCpcat_f2f();
        break;
    case CPCAT_FILE_STDOUT:
        executeCpcat_f2o();
        break;
    case CPCAT_STDIN_FILE:
        executeCpcat_i2f();
        break;
    case CPCAT_STDIN_STDOUT:
        executeCpcat_i2o();
        break;
    case PID:
        executePid();
        break;
    case PPID:
        executePpid();
        break;
    case UID:
        executeUid();
        break;
    case EUID:
        executeEuid();
        break;
    case GID:
        executeGid();
        break;
    case EGID:
        executeEgid();
        break;
    case SYSINFO:
        executeSysinfo();
        break;
    case PROC_PATH:
        executeProcPath();
        break;
    case PROC_BASE:
        executeProcBase();
        break;
    case PIDS:
        executePids();
        break;
    case PINFO:
        executePinfo();
        break;
    case WAITONE_BASE:
        executeWaitoneBase();
        break;
    case WAITONE_PID:
        executeWaitonePID();
        break;
    case WAITALL:
        executeWaitall();
        break;
    case PIPES:
        executePipes();
        break;
    default:
        printf("Error while parsing command\n");
        exitStatus = 1;
    }
}
