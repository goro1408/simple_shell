CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -O2

shell: shell.c
	$(CC) $(CFLAGS) -o shell shell.c

test: shell
	sh tests/test_shell.sh ./shell

clean:
	rm -f shell

.PHONY: test clean
