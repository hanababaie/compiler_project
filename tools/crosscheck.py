#!/usr/bin/env python3
"""Cross-check: the documented LL(1) grammar vs. the hand-written parser.

For many programs (the test files plus random mutations of them) this script
  1. feeds the token stream to a table-driven LL(1) recognizer built from
     grammar/minic_ll1.txt, and
  2. asks the real compiler whether it reports a syntax error,
and compares the two verdicts. Any disagreement is printed.

Usage:  python3 tools/crosscheck.py ./minic [mutants=2000]
(run from the project root)
"""
import glob
import os
import random
import subprocess
import sys

sys.path.insert(0, os.path.dirname(__file__))
from ll1_analyzer import Analysis, load_grammar   # noqa: E402

JUNK = ['{', '}', '(', ')', '[', ']', ';', ',', '=', '==', '++', '--', 'int', 'bool', 'void',
        'final', 'if', 'else', 'while', 'for', 'return', 'print', 'break', 'continue', 'and',
        'or', 'not', 'true', 'false', '1', 'x', '0', '-', '+', '*', '<', '!=']


def mutate(s, rnd):
    for _ in range(rnd.randint(1, 5)):
        if not s:
            break
        k = rnd.choice(['del', 'ins', 'dup', 'trunc', 'sub'])
        i = rnd.randrange(len(s))
        j = min(len(s), i + rnd.randint(1, 10))
        if k == 'del':
            s = s[:i] + s[j:]
        elif k == 'ins':
            s = s[:i] + ' ' + rnd.choice(JUNK) + ' ' + s[i:]
        elif k == 'dup':
            s = s[:j] + s[i:j] + s[j:]
        elif k == 'trunc' and rnd.random() < 0.3:
            s = s[:i]
        else:
            s = s[:i] + ' ' + rnd.choice(JUNK) + ' ' + s[i + 1:]
    return s


def terminal(typ, lexeme):
    if typ == 'IDENT':
        return 'id'
    if typ == 'INT_LIT':
        return 'intlit'
    return lexeme


def real_verdict(binary, path):
    """Returns (tokens, accepted_by_parser) or None if the case must be skipped."""
    r = subprocess.run([binary, path, '--tokens', '--no-ast'], capture_output=True, text=True,
                       errors='replace', timeout=20)
    out = r.stdout + '\n' + r.stderr                 # the compiler prints its error report on stdout (new main) or stderr (old main)
    if 'Lexical Error' in out or 'nesting is too deep' in out:
        return None                                # lexer dropped characters: not comparable
    lines = r.stdout.split('\n')
    if 'Tokens:' in lines:                         # new main.cpp: banner first, then "Tokens:", a header line and the rows
        start = lines.index('Tokens:') + 2
    else:                                          # old main.cpp: a header line, then the rows
        start = 1
    toks = []
    for line in lines[start:]:
        if not line.strip():
            break
        parts = line.split(None, 2)
        if parts[1] == 'EOF':
            break
        toks.append(terminal(parts[1], parts[2] if len(parts) > 2 else ''))
    # 'invalid assignment target' is a parser-level (not grammar-level) check
    syntax = [l for l in out.split('\n') if 'Syntax Error' in l and 'invalid assignment target' not in l]
    return toks, not syntax


def main():
    binary = sys.argv[1] if len(sys.argv) > 1 else './minic'
    n_mut = int(sys.argv[2]) if len(sys.argv) > 2 else 2000
    an = Analysis(load_grammar('grammar/minic_ll1.txt'))
    seeds = [open(f, encoding='utf-8', errors='replace').read() for f in sorted(glob.glob('tests/*/*.mc'))]
    rnd = random.Random(2024)
    cases = [(s, 'seed') for s in seeds] + [(mutate(rnd.choice(seeds), rnd), 'mutant') for _ in range(n_mut)]
    agree = skipped = 0
    acc = rej = 0
    bad = []
    for idx, (src, kind) in enumerate(cases):
        open('/tmp/_cc.mc', 'w', encoding='utf-8').write(src)
        v = real_verdict(binary, '/tmp/_cc.mc')
        if v is None:
            skipped += 1
            continue
        toks, real_ok = v
        gram_ok = an.recognize(toks)
        if gram_ok == real_ok:
            agree += 1
            acc += gram_ok
            rej += not gram_ok
        else:
            bad.append((kind, gram_ok, real_ok, src))
    print('cases: %d  compared: %d  skipped (lexical errors): %d' % (len(cases), agree + len(bad), skipped))
    print('agreements: %d  (accepted by both: %d, rejected by both: %d)' % (agree, acc, rej))
    print('DISAGREEMENTS: %d' % len(bad))
    for kind, g, r, src in bad[:5]:
        print('--- %s: grammar=%s parser=%s\n%s' % (kind, g, r, src))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
