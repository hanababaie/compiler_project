#!/usr/bin/env python3
"""LL(1) analyzer for grammar/minic_ll1.txt.

Computes NULLABLE, FIRST, FOLLOW and the LL(1) predictive parse table, reports
conflicts, and can emit Markdown/CSV for the documentation.

Usage:
    python3 tools/ll1_analyzer.py grammar/minic_ll1.txt            # summary
    python3 tools/ll1_analyzer.py grammar/minic_ll1.txt --markdown docs/ll1_tables.md
    python3 tools/ll1_analyzer.py grammar/minic_ll1.txt --csv docs/ll1_parse_table.csv
"""
import csv
import sys
from collections import OrderedDict

EPS = 'eps'
END = '$'


def load_grammar(path):
    prods = OrderedDict()                       # NT -> list of symbol lists
    for raw in open(path, encoding='utf-8'):
        line = raw.split('#', 1)[0].strip() if raw.lstrip().startswith('#') else raw.strip()
        if not line or line.startswith('#'):
            continue
        lhs, rhs = line.split('->', 1)
        lhs = lhs.strip()
        for alt in rhs.split(' | '):
            syms = alt.split()
            prods.setdefault(lhs, []).append([EPS] if not syms else syms)
    return prods


class Analysis:
    def __init__(self, prods):
        self.prods = prods
        self.start = next(iter(prods))
        self.nts = set(prods)
        self.terminals = sorted({s for alts in prods.values() for a in alts for s in a
                                 if s not in self.nts and s != EPS})
        self._nullable()
        self._first()
        self._follow()
        self._table()

    def is_nt(self, s):
        return s in self.nts

    def _nullable(self):
        self.nullable = set()
        changed = True
        while changed:
            changed = False
            for a, alts in self.prods.items():
                if a in self.nullable:
                    continue
                for alt in alts:
                    if alt == [EPS] or all(s in self.nullable for s in alt):
                        self.nullable.add(a)
                        changed = True
                        break

    def first_seq(self, seq):
        out = set()
        for s in seq:
            if s == EPS:
                continue
            if self.is_nt(s):
                out |= self.first[s]
                if s not in self.nullable:
                    return out, False
            else:
                out.add(s)
                return out, False
        return out, True                         # whole sequence nullable

    def _first(self):
        self.first = {a: set() for a in self.prods}
        changed = True
        while changed:
            changed = False
            for a, alts in self.prods.items():
                for alt in alts:
                    f, _ = self.first_seq(alt)
                    if not f <= self.first[a]:
                        self.first[a] |= f
                        changed = True

    def _follow(self):
        self.follow = {a: set() for a in self.prods}
        self.follow[self.start].add(END)
        changed = True
        while changed:
            changed = False
            for a, alts in self.prods.items():
                for alt in alts:
                    for i, s in enumerate(alt):
                        if not self.is_nt(s):
                            continue
                        f, nullable_rest = self.first_seq(alt[i + 1:])
                        add = set(f)
                        if nullable_rest:
                            add |= self.follow[a]
                        if not add <= self.follow[s]:
                            self.follow[s] |= add
                            changed = True

    def _table(self):
        self.table = {}                          # (A, terminal) -> [production indexes]
        self.conflicts = []
        for a, alts in self.prods.items():
            for idx, alt in enumerate(alts):
                f, nullable_alt = self.first_seq(alt)
                select = set(f)
                if nullable_alt:
                    select |= self.follow[a]
                for t in select:
                    self.table.setdefault((a, t), []).append(idx)
        for (a, t), idxs in sorted(self.table.items()):
            if len(idxs) > 1:
                self.conflicts.append((a, t, idxs))

    # parse table cell with the documented conflict rule:
    # prefer the non-epsilon production ("else binds to the nearest if").
    def cell(self, a, t):
        idxs = self.table.get((a, t))
        if not idxs:
            return None
        non_eps = [i for i in idxs if self.prods[a][i] != [EPS]]
        return (non_eps or idxs)[0]

    def select_set(self, a, idx):
        alt = self.prods[a][idx]
        f, nullable_alt = self.first_seq(alt)
        s = set(f)
        if nullable_alt:
            s |= self.follow[a]
        return s

    def recognize(self, tokens):
        """Table-driven LL(1) recognizer. tokens: list of terminal names (no '$')."""
        toks = list(tokens) + [END]
        stack = [END, self.start]
        i = 0
        while stack:
            top = stack.pop()
            look = toks[i]
            if top == END:
                return look == END
            if not self.is_nt(top):
                if top != look:
                    return False
                i += 1
                continue
            idx = self.cell(top, look)
            if idx is None:
                return False
            alt = self.prods[top][idx]
            if alt != [EPS]:
                stack.extend(reversed(alt))
        return False


def fmt_set(a, extra_eps=False):
    items = sorted(a)
    out = ['`%s`' % x for x in items]
    if extra_eps:
        out.append('ε')
    return ', '.join(out)


def to_markdown(an):
    L = []
    L.append('## NULLABLE\n')
    L.append(', '.join('`%s`' % n for n in an.prods if n in an.nullable) + '\n')
    L.append('## FIRST\n')
    L.append('| Non-terminal | FIRST |\n|---|---|')
    for a in an.prods:
        L.append('| `%s` | %s |' % (a, fmt_set(an.first[a], a in an.nullable)))
    L.append('\n## FOLLOW\n')
    L.append('| Non-terminal | FOLLOW |\n|---|---|')
    for a in an.prods:
        L.append('| `%s` | %s |' % (a, fmt_set(an.follow[a])))
    L.append('\n## LL(1) parse table (predict sets)\n')
    L.append('Each row is one production `A → α` and the lookahead tokens for which '
             'the parser selects it (SELECT set = FIRST(α), plus FOLLOW(A) if α is nullable).\n')
    L.append('| Production | Select (lookahead) tokens |\n|---|---|')
    for a, alts in an.prods.items():
        for idx, alt in enumerate(alts):
            rhs = 'ε' if alt == [EPS] else ' '.join(alt)
            L.append('| `%s → %s` | %s |' % (a, rhs, fmt_set(an.select_set(a, idx))))
    L.append('\n## Conflicts\n')
    if not an.conflicts:
        L.append('None: the grammar is LL(1).')
    else:
        for a, t, idxs in an.conflicts:
            prods = '; '.join('`%s → %s`' % (a, ' '.join(an.prods[a][i])) for i in idxs)
            L.append('- `[%s, %s]` : %s' % (a, t, prods))
    return '\n'.join(L) + '\n'


def to_csv(an, path):
    cols = an.terminals + [END]
    with open(path, 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f)
        w.writerow(['NonTerminal'] + cols)
        for a in an.prods:
            row = [a]
            for t in cols:
                idx = an.cell(a, t)
                row.append('' if idx is None else
                           '%s -> %s' % (a, 'eps' if an.prods[a][idx] == [EPS]
                                         else ' '.join(an.prods[a][idx])))
            w.writerow(row)


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    an = Analysis(load_grammar(argv[1]))
    print('non-terminals: %d   terminals: %d   productions: %d' % (
        len(an.prods), len(an.terminals), sum(len(v) for v in an.prods.values())))
    print('LL(1) conflicts: %d' % len(an.conflicts))
    for a, t, idxs in an.conflicts:
        print('  [%s, %s] -> %s' % (a, t, [' '.join(an.prods[a][i]) for i in idxs]))
    if '--markdown' in argv:
        open(argv[argv.index('--markdown') + 1], 'w', encoding='utf-8').write(to_markdown(an))
    if '--csv' in argv:
        to_csv(an, argv[argv.index('--csv') + 1])
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
