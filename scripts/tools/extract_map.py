import csv

adj = []
# Open with utf-8-sig to handle BOM if present, or just ignore errors
with open('e:/B/data/inputs/level2_map.csv', 'r', encoding='utf-8-sig', errors='ignore') as f:
    reader = csv.reader(f)
    rows = list(reader)

# Row 0: Headers (区域编号, 1, 2, ...)
# Row 1+: Data
for row in rows[1:]:
    if not row or not row[0]: continue
    try:
        n_id = int(row[0])
    except ValueError:
        continue
        
    neighbors = []
    # Check values starting from index 1
    for i, val in enumerate(row[1:], 1):
        if val == '1' and i != n_id:
            neighbors.append(str(i))
    
    adj_str = f"[{n_id}] = {{{len(neighbors)}, {', '.join(neighbors)}}}"
    adj.append(adj_str)

# Ensure nodes are sorted by id
adj.sort(key=lambda x: int(x.split(']')[0][1:]))

# Print all 64 nodes
print(",\n".join(adj))
