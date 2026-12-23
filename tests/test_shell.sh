#!/bin/sh
# Run the same lines in this shell and in bash, then compare the output and
# the exit code. Usage: sh tests/test_shell.sh ./shell

shell=$(realpath "${1:-./shell}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work" || exit 1
printf 'pear\napple\nfig\n' > fruit.txt
mkdir sub
passed=0
failed=0

check() {
    for name in ours real; do
        [ "$name" = ours ] && program=$shell || program=bash
        printf '%b' "$1" | "$program" > "$name.txt" 2> "$name.err"
        echo "exit $?" >> "$name.txt"
        rm -f out.txt
    done
    # Error text differs between shells, so only compare whether there was one.
    if cmp -s ours.txt real.txt && { [ -s ours.err ] && e1=1 || e1=0; [ -s real.err ] && e2=1 || e2=0; [ $e1 = $e2 ]; }; then
        passed=$((passed + 1))
    else
        failed=$((failed + 1))
        echo "FAIL: $1"
        diff real.txt ours.txt
    fi
}

# Programs, words, and quotes
check 'echo hello   world\n'
check '/bin/echo full path\n'
check 'echo "two  spaces" '"'single | quotes'"'\n'
check 'echo a"b c"d\n'
check 'echo ""\n'
check 'echo hi # a comment\n'
check '\n   \n# only a comment\necho after blanks\n'
check 'echo no newline at the end'
# Pipes and files
check 'sort fruit.txt | head -n 1\n'
check 'cat fruit.txt|sort|wc -l\n'
check 'echo saved > out.txt\ncat out.txt\n'
check 'sort < fruit.txt > out.txt\ncat out.txt\n'
check 'yes | head -n 2\n'
check 'cat\nthis line goes to cat\n'
# cd, exit, and exit codes
check 'cd sub\npwd\ncd ..\npwd\n'
check 'cd /no/such/folder\n'
check 'false\n'
check 'false | true\n'
check 'exit 7\n'
check 'false\nexit\n'
check 'no-such-program\n'
check '/tmp\n'
check 'cat < missing.txt\n'
check 'cat missing.txt\necho still running\n'
# Lines with a mistake
check '| sort\n'
check 'echo hi |\n'
check 'echo hi >\n'

echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
