#!/bin/bash
# runs every tests/*/*.mc file with the compiler and checks the result
# usage:   bash tests/run_suite.sh ./minic          (short report, run it from the project folder)
#          bash tests/run_suite.sh ./minic -v       (also shows the compiler output)
#
# valid/*            must compile (exit code 0)
# *_errors/*         must fail (exit code 1) and the compiler output must contain EXACTLY the
#                    errors listed for that file in tests/expected.txt  (path|line:col|message)
COMPILER=${1:-./minic}
VERBOSE=$2
pass=0
fail=0

for f in tests/*/*.mc; do
    folder=$(basename $(dirname $f))                      # valid, syntax_errors, ...
    out=$($COMPILER $f --no-ast 2>&1)                      # run the compiler, keep all its messages
    code=$?                                                # 0 = compiled, 1 = errors, other = crash

    ok=0                                                   # did this test give the expected result?
    why=""
    if [ "$folder" = "valid" ]; then
        [ $code -eq 0 ] && ok=1                            # valid programs must compile
        [ $ok -eq 0 ] && why="a valid program was rejected"
    else
        if [ $code -ne 1 ]; then
            why="expected exit code 1"
        else
            expected=$(grep -F "$f|" tests/expected.txt)   # the errors this test must produce
            if [ -z "$expected" ]; then
                why="no entry in tests/expected.txt"
            else
                ok=1
                count=0
                while IFS= read -r line; do
                    pos=$(echo "$line" | cut -d'|' -f2)
                    msg=$(echo "$line" | cut -d'|' -f3-)
                    count=$((count+1))
                    if ! echo "$out" | grep -qF -- "$f:$pos: "; then ok=0; why="missing error at $pos"; break; fi
                    if ! echo "$out" | grep -F -- "$f:$pos: " | grep -qF -- "$msg"; then ok=0; why="wrong message at $pos (expected: $msg)"; break; fi
                done <<< "$expected"
                actual=$(echo "$out" | grep -cE ": (Lexical|Syntax|Semantic) Error")
                if [ $ok -eq 1 ] && [ "$actual" -ne "$count" ]; then ok=0; why="expected $count errors but got $actual"; fi
            fi
        fi
    fi

    if [ $ok -eq 1 ]; then
        pass=$((pass+1)); echo "PASS  $f"
    else
        fail=$((fail+1)); echo "FAIL  $f   (exit code $code) $why"
    fi
    if [ -n "$VERBOSE" ]; then echo "$out" | sed 's/^/        /'; fi
done

echo
echo "passed=$pass failed=$fail"
[ $fail -eq 0 ]
