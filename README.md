# C - Simple Shell

Written by [Gabriel Rivera](https://github.com/Gabyriv) and
[Adrian Santiago](https://github.com/sigidibau) at Holberton School in August
2024. I did not write this code. This is a copy of
[their repository](https://github.com/Gabyriv/holbertonschool-simple_shell).


# Description
simple UNIX command interpreter.

Unless specified otherwise, your program must have the exact same output as sh (/bin/sh) as well as the exact same error output.
The only difference is when you print an error, the name of the program must be equivalent to your argv[0].


# How it Works
- Get the code and compile it 
- Run the hsh this command ./hsh
- Put the correct commands and press ENTER
- and to exit the program write exit or press ctl+d.
 
## Installation
Download the repo

```bash
https://github.com/goro1408/simple_shell.git
```
## Compilation
```bash
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh
```
## Example
Your shell should work like this in interactive mode:

```bash
./hsh
($) /bin/ls
hsh main.c shell.c
($)
($) exit
```
```bash
$ echo "/bin/ls" | ./hsh
hsh main.c shell.c test_ls_2
$ cat test_ls_2
/bin/ls
/bin/ls
$ cat test_ls_2 | ./hsh
hsh main.c shell.c test_ls_2
hsh main.c shell.c test_ls_2
$
```
## Authors

- [@Sigidibau](https://github.com/sigidibau)
- [@Gabyriv](https://github.com/Gabyriv)
