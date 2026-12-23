# A small Unix shell in C

A command-line shell in about 260 lines of C. It runs programs, joins them with
pipes, and sends their input and output to files.

Inspired by the Holberton School simple shell project. This repository first held a
copy of the version by [Gabriel Rivera](https://github.com/Gabyriv) and Adrian
Santiago. The code here is new.

## Try it

It needs a C compiler and `make` on Linux or macOS.

```sh
make
printf 'pear\napple\nfig\n' > fruit.txt
./shell
```

A real session with that file:

```
$ sort < fruit.txt | head -n 2
apple
fig
$ echo "saved to a file" > note.txt
$ cat note.txt
saved to a file
$ no-such-program
shell: no-such-program: not found
$ exit
```

## What it supports

| Feature | Example |
|---|---|
| Programs with arguments | `ls -l /tmp` |
| Quotes | `echo "two  spaces"` |
| Pipes | `cat notes.txt \| sort \| head` |
| Input and output files | `sort < in.txt > out.txt` |
| Built-in commands | `cd`, `exit` |
| Comments | `# ignored` |

Ctrl+C stops the running program and keeps the shell open. Exit codes follow
`bash`: 127 for a program that does not exist, 126 for one that cannot run.

## How it works

Each line goes through three steps in `shell.c`:

1. `split_words` cuts the line into words and handles quotes.
2. `parse` groups the words into commands and finds the files.
3. `run_commands` starts one process for each command with `fork` and `execvp`, and
   connects them with `pipe`.

## Tests

```sh
make test
```

The test runs 27 short scripts in this shell and in `bash`, then compares the output
and the exit codes.

## Limits

It has no variables, wildcards, or background jobs. It does not understand `;`,
`&&`, `>>`, `2>`, or a backslash before a character.
