#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

// -----------------------------------------------------------------------------
// Configuration / globals
// -----------------------------------------------------------------------------

#define MAX_TOKENS 30

static char *tokens[MAX_TOKENS];
static int tokenCount = 0;
static int debug = 0;
static char prompt[9] = "mysh";
static int exitStatus = 0;

// -----------------------------------------------------------------------------
// Command model
// -----------------------------------------------------------------------------

typedef enum {
    EMPTY,
    UNKNOWN_COMMAND,
    FALSE_INPUT,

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

// -----------------------------------------------------------------------------
// Forward declarations
// -----------------------------------------------------------------------------

static int tokenize(char *line);
static void printTokens(void);
static void printCommand(CommandType type);

// Parse helpers
static CommandType parse(void);
static CommandType parseDebug(void);
static CommandType parsePrompt(void);
static CommandType parseStatus(void);
static CommandType parseExit(void);
static CommandType parsePrint(void);
static CommandType parseEcho(void);
static CommandType parseLen(void);
static CommandType parseSum(void);
static CommandType parseCalc(void);
static CommandType parseBasename(void);
static CommandType parseDirname(void);
static CommandType parseDirch(void);
static CommandType parseDirwd(void);
static CommandType parseDirmk(void);
static CommandType parseDirrm(void);
static CommandType parseDirls(void);

// Execute helpers
static void executeCommand(CommandType type);
static void execDebug(void);
static void execPrompt(void);
static void execStatus(void);
static void execExit(void);
static void execPrint(void);
static void execEcho(void);
static void execLen(void);
static void execSum(void);
static void execCalc(void);
static void execBasename(void);
static void execDirname(void);
static void execDirch(void);
static void execDirwd(void);
static void execDirmk(void);
static void execDirrm(void);
static void execDirls(void);

// Small utilities that keep the main logic readable
static const char *lastPathComponent(const char *path);
static int hasBackgroundMarker(void);
static void printExternalCommand(void);

// -----------------------------------------------------------------------------
// Program entry
// -----------------------------------------------------------------------------

int main(void) {
    /*
     * 1. Read input line
     * 2. Tokenize
     * 3. Parse command
     * 4. Execute command
     */
    return 0;
}

// -----------------------------------------------------------------------------
// Tokenization
// -----------------------------------------------------------------------------

static int tokenize(char *line) {
    // Split the input line into tokens and handle quotes/comments.
    return 0;
}

static void printTokens(void) {
    // Debug helper: print the current token list.
}

static void printCommand(CommandType type) {
    // Debug helper: show what will be executed.
}

// -----------------------------------------------------------------------------
// Parsing
// -----------------------------------------------------------------------------

static CommandType parse(void) {
    // Command dispatch lives here.
    return EMPTY;
}

static CommandType parseDebug(void) {
    // Validate `debug` usage.
    return EMPTY;
}

static CommandType parsePrompt(void) {
    // Validate `prompt` usage.
    return EMPTY;
}

static CommandType parseStatus(void) {
    // Validate `status` usage.
    return EMPTY;
}

static CommandType parseExit(void) {
    // Validate `exit` usage.
    return EMPTY;
}

static CommandType parsePrint(void) {
    // Validate `print` usage.
    return EMPTY;
}

static CommandType parseEcho(void) {
    // Validate `echo` usage.
    return EMPTY;
}

static CommandType parseLen(void) {
    // Validate `len` usage.
    return EMPTY;
}

static CommandType parseSum(void) {
    // Validate `sum` usage.
    return EMPTY;
}

static CommandType parseCalc(void) {
    // Validate `calc` usage.
    return EMPTY;
}

static CommandType parseBasename(void) {
    // Validate `basename` usage.
    return EMPTY;
}

static CommandType parseDirname(void) {
    // Validate `dirname` usage.
    return EMPTY;
}

static CommandType parseDirch(void) {
    // Validate `dirch` usage.
    return EMPTY;
}

static CommandType parseDirwd(void) {
    // Validate `dirwd` usage.
    return EMPTY;
}

static CommandType parseDirmk(void) {
    // Validate `dirmk` usage.
    return EMPTY;
}

static CommandType parseDirrm(void) {
    // Validate `dirrm` usage.
    return EMPTY;
}

static CommandType parseDirls(void) {
    // Validate `dirls` usage.
    return EMPTY;
}

// -----------------------------------------------------------------------------
// Execution
// -----------------------------------------------------------------------------

static void executeCommand(CommandType type) {
    // Keep this as a thin dispatcher.
    (void)type;
}

static void execDebug(void) {
    // Handle `debug`.
}

static void execPrompt(void) {
    // Handle `prompt`.
}

static void execStatus(void) {
    // Handle `status`.
}

static void execExit(void) {
    // Handle `exit`.
}

static void execPrint(void) {
    // Handle `print`.
}

static void execEcho(void) {
    // Handle `echo`.
}

static void execLen(void) {
    // Handle `len`.
}

static void execSum(void) {
    // Handle `sum`.
}

static void execCalc(void) {
    // Handle `calc`.
}

static void execBasename(void) {
    // Handle `basename`.
}

static void execDirname(void) {
    // Handle `dirname`.
}

static void execDirch(void) {
    // Handle `dirch`.
}

static void execDirwd(void) {
    // Handle `dirwd`.
}

static void execDirmk(void) {
    // Handle `dirmk`.
}

static void execDirrm(void) {
    // Handle `dirrm`.
}

static void execDirls(void) {
    // Handle `dirls`.
}

// -----------------------------------------------------------------------------
// Shared utilities
// -----------------------------------------------------------------------------

static const char *lastPathComponent(const char *path) {
    // Shared path helper for basename-like behaviour.
    (void)path;
    return "";
}

static int hasBackgroundMarker(void) {
    // Check whether the command ends with `&`.
    return 0;
}

static void printExternalCommand(void) {
    // Formatting for non-builtin commands.
}
