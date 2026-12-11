# -*- coding: utf-8 -*-
# Fill diode goldens by running volt_solve after build.
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / 'build' / 'normal' / 'volt_solve'
FIX = ROOT / 'data' / 'fixtures' / 'cases'
RUN = ROOT / 'data' / 'runs'

def fill(name: str) -> None:
    case = FIX / name
    out = RUN / f'_gold_{name}'
    out.mkdir(parents=True, exist_ok=True)
    subprocess.check_call([str(BIN), str(case), str(out)])
    nodes = (out / 'node_v.txt').read_text(encoding='utf-8').strip().splitlines()
    vals = [float(x) for x in nodes]
    body = '\n'.join(f'{v:.12g}' for v in vals[1:]) + '\n'
    (case / 'golden_node_v.txt').write_text(body, encoding='utf-8')
    print('filled', name, body.strip())

if __name__ == '__main__':
    for n in ('diode_series', 'source_step_diode'):
        fill(n)
