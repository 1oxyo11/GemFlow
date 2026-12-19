"""Optional: compile one temporary reference error at a time. Run with Python 3 and g++."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import os

tests = Path(__file__).resolve().parents[1]
ref = (tests / 'reference/plain_rules.hpp').read_text(encoding='utf-8')
# Each case changes a single expression in the test-only reference header.
cases = [
    ('M1', 'unit/reference_exhaustive', 'x + 2 < Side', 'x + 2 < Side - 1'),
    ('M2', 'unit/reference_smoke', 'if (v == 0) continue;', ''),
    ('M3', 'unit/reference_smoke', 'out.set(index(x+i, y))', 'out.flip(index(x+i, y))'),
    ('M4', 'unit/reference_exhaustive', 'Board out{};', 'return b; Board out{};'),
    ('M5', 'randomized/reference_gravity', 'out[write++][x] = b[y][x]',
     'out[Side - 1 - (write++ - (Side - count))][x] = b[y][x]'),
    ('M6', 'randomized/reference_swaps', 'if (y + 1 < Side) tryPair',
     'if (y + 1 < Side - 1) tryPair'),
]

with TemporaryDirectory() as tmp:
    root = Path(tmp)
    (root / 'reference').mkdir()
    for label, source, old, new in cases:
        if ref.count(old) != 1:
            raise SystemExit(f'{label}: reference changed, check replacement')
        (root / 'reference/plain_rules.hpp').write_text(ref.replace(old, new), encoding='utf-8')
        exe = root / (label + ('.exe' if os.name == 'nt' else ''))
        run(['g++', '-std=c++17', '-O2', '-DNDEBUG', '-I', str(root), '-I', str(tests),
             str(tests / (source + '.cpp')), '-o', str(exe)], check=True)
        result = run([str(exe)], text=True, capture_output=True, timeout=15)
        print(label, source, 'exit', result.returncode)
        print(result.stderr.strip())
        if result.returncode != 1 or not result.stderr:
            raise SystemExit(f'{label}: expected a reported test failure')
