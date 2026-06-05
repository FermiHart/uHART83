import re

src = open("/Users/admin/Documents/Code/uHart83-jash/src/font4x8.c").read()
# extract glyph lines
rows = []
for m in re.finditer(r"/\* (.*?) \*/\s*((?:0x[0-9A-Fa-f]{2},\s*){8})", src):
    label = m.group(1)
    bytes_ = [int(x,16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", m.group(2))]
    rows.append((label, bytes_))

print("count:", len(rows))
def art(b):
    out=[]
    for by in b:
        line=""
        for bit in (7,6,5,4):
            line += "#" if (by>>bit)&1 else "."
        out.append(line)
    return out

# print side by side, 8 per band
import sys
sel = sys.argv[1:] if len(sys.argv)>1 else None
for label,b in rows:
    if sel and not any(s==label or s==label.strip("'") for s in sel):
        continue
    a=art(b)
    print(label)
    for ln in a: print("  ",ln)
    print()
