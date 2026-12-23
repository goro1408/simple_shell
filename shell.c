/*
 * A small Unix shell.
 *
 * It runs programs, joins them with pipes, and sends input and output to files.
 * Each line goes through three steps: split it into words, group the words into
 * commands, then start one process for each command.
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_WORDS 256
#define MAX_COMMANDS 16

struct word {
    char *text;
    int is_operator;            /* 1 for an unquoted |, < or > */
};

struct command {
    char *args[MAX_WORDS + 1];  /* ends with NULL, as execvp needs */
    int count;
    char *input;                /* file after <, or NULL */
    char *output;               /* file after >, or NULL */
};

static int last_status = 0;

/*
 * Split a line into words. The words are copied into `storage`, which needs room
 * for twice the line, because each word gets its own ending.
 * Return the word count, or -1 on an error.
 */
static int split_words(const char *line, char *storage, struct word words[])
{
    int count = 0;

    while (1) {
        while (isspace((unsigned char)*line))
            line++;
        if (*line == '\0' || *line == '#')
            return count;
        if (count == MAX_WORDS) {
            fprintf(stderr, "shell: too many words\n");
            return -1;
        }

        words[count].text = storage;
        words[count].is_operator = strchr("|<>", *line) != NULL;
        if (words[count++].is_operator) {
            *storage++ = *line++;
            *storage++ = '\0';
            continue;
        }

        char quote = '\0';
        for (; *line != '\0'; line++) {
            if (quote != '\0') {
                if (*line == quote)
                    quote = '\0';
                else
                    *storage++ = *line;
            } else if (*line == '"' || *line == '\'') {
                quote = *line;
            } else if (isspace((unsigned char)*line) || strchr("|<>", *line)) {
                break;
            } else {
                *storage++ = *line;
            }
        }
        *storage++ = '\0';
        if (quote != '\0') {
            fprintf(stderr, "shell: missing closing quote\n");
            return -1;
        }
    }
}

/* Group words into commands. Return the command count, or -1 on an error. */
static int parse(struct word words[], int word_count, struct command commands[])
{
    int current = 0;

    memset(&commands[0], 0, sizeof(commands[0]));
    for (int i = 0; i < word_count; i++) {
        struct command *command = &commands[current];

        if (!words[i].is_operator) {
            command->args[command->count++] = words[i].text;
        } else if (words[i].text[0] == '|') {
            if (command->count == 0 || i + 1 == word_count || current + 1 == MAX_COMMANDS)
                goto syntax_error;
            memset(&commands[++current], 0, sizeof(commands[0]));
        } else {
            if (i + 1 == word_count || words[i + 1].is_operator)
                goto syntax_error;
            if (words[i].text[0] == '<')
                command->input = words[++i].text;
            else
                command->output = words[++i].text;
        }
    }
    if (commands[current].count > 0)
        return current + 1;

syntax_error:
    fprintf(stderr, "shell: syntax error\n");
    return -1;
}

/* Run cd or exit. Return 1 if the command was one of them. */
static int run_builtin(struct command *command)
{
    if (strcmp(command->args[0], "exit") == 0) {
        exit(command->args[1] ? atoi(command->args[1]) & 255 : last_status);
    }
    if (strcmp(command->args[0], "cd") == 0) {
        char *target = command->args[1] ? command->args[1] : getenv("HOME");

        last_status = 0;
        if (target == NULL || chdir(target) != 0) {
            fprintf(stderr, "shell: cd: %s: %s\n", target ? target : "HOME",
                    target ? strerror(errno) : "not set");
            last_status = 1;
        }
        return 1;
    }
    return 0;
}

/* Point file descriptor `target` at a file. Runs in the child process. */
static void redirect(const char *path, int flags, int target)
{
    int file = open(path, flags, 0644);

    if (file < 0 || dup2(file, target) < 0) {
        fprintf(stderr, "shell: %s: %s\n", path, strerror(errno));
        _exit(1);
    }
    close(file);
}

/* Become the new program. Runs in the child process and never returns. */
static void run_child(struct command *command, int input, int output)
{
    signal(SIGINT, SIG_DFL);
    if (input != STDIN_FILENO) {
        dup2(input, STDIN_FILENO);
        close(input);
    }
    if (output != STDOUT_FILENO) {
        dup2(output, STDOUT_FILENO);
        close(output);
    }
    if (command->input)
        redirect(command->input, O_RDONLY, STDIN_FILENO);
    if (command->output)
        redirect(command->output, O_WRONLY | O_CREAT | O_TRUNC, STDOUT_FILENO);

    execvp(command->args[0], command->args);
    fprintf(stderr, "shell: %s: %s\n", command->args[0],
            errno == ENOENT ? "not found" : strerror(errno));
    _exit(errno == ENOENT ? 127 : 126);
}

/* Start every command, connect them with pipes, and wait for all of them. */
static void run_commands(struct command commands[], int count)
{
    pid_t children[MAX_COMMANDS];
    int started = 0;
    int input = STDIN_FILENO;

    if (count == 1 && run_builtin(&commands[0]))
        return;

    for (int i = 0; i < count; i++) {
        int ends[2] = {-1, STDOUT_FILENO};

        if (i + 1 < count && pipe(ends) != 0) {
            perror("shell: pipe");
            break;
        }
        children[i] = fork();
        if (children[i] == 0) {
            if (ends[0] != -1)
                close(ends[0]);
            run_child(&commands[i], input, ends[1]);
        }
        if (input != STDIN_FILENO)
            close(input);
        if (ends[1] != STDOUT_FILENO)
            close(ends[1]);
        input = ends[0];
        if (children[i] < 0) {
            perror("shell: fork");
            break;
        }
        started++;
    }
    if (started < count) {
        last_status = 1;
        if (input > STDIN_FILENO)
            close(input);
    }
    for (int i = 0; i < started; i++) {
        int status;

        while (waitpid(children[i], &status, 0) < 0 && errno == EINTR)
            ;
        if (i == count - 1)
            last_status = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    }
}

int main(void)
{
    char *line = NULL;
    size_t size = 0;
    int interactive = isatty(STDIN_FILENO);
    struct word words[MAX_WORDS];
    static struct command commands[MAX_COMMANDS];

    /* Read one byte at a time, so programs like cat can read the lines after them. */
    setvbuf(stdin, NULL, _IONBF, 0);

    /* Ctrl+C stops the running program, not the shell. */
    if (interactive)
        signal(SIGINT, SIG_IGN);

    while (1) {
        if (interactive) {
            printf("$ ");
            fflush(stdout);
        }
        ssize_t length = getline(&line, &size, stdin);
        if (length < 0)
            break;

        char *storage = malloc(2 * (size_t)length + 1);
        if (storage == NULL) {
            perror("shell");
            return 1;
        }
        int word_count = split_words(line, storage, words);
        if (word_count == 0) {
            free(storage);
            continue;
        }
        int count = word_count < 0 ? -1 : parse(words, word_count, commands);
        if (count < 0)
            last_status = 2;
        else
            run_commands(commands, count);
        free(storage);
    }
    free(line);
    return last_status;
}
