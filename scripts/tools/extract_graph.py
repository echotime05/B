from pathlib import Path

import pandas as pd

ROOT = Path(__file__).resolve().parents[2]
df = pd.read_csv(ROOT / 'data' / 'inputs' / 'level2_map.csv', header=None, skiprows=1)
out_path = ROOT / 'data' / 'inputs' / 'graphs' / 'level2_graph.txt'
out_path.parent.mkdir(parents=True, exist_ok=True)
with out_path.open('w', encoding='utf-8') as f:
    for i in range(64):
        row = df.iloc[i, 1:65].values
        neighbors = [j+1 for j, val in enumerate(row) if int(val) == 1 and j+1 != i+1]
        f.write(f'[{i+1}] = {{{len(neighbors)}, {", ".join(map(str, neighbors))}}},\n')
