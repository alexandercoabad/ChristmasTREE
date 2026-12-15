import os
import re
v = open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','src','project.v')).read()
# glyph ROM
gl = {}
for m in re.finditer(r"8'd(\d+): glyph = 8'b([01]{8});", v):
    gl[int(m.group(1))] = int(m.group(2), 2)
glyph = [gl.get(i, 0) for i in range(256)][:18*8]
# star table
st = {}
for m in re.finditer(r"5'd(\d+): begin s_in = 6'd(\d+); s_out = 6'd(\d+); end", v):
    st[int(m.group(1))] = (int(m.group(2)), int(m.group(3)))
star = [st.get(i, (0,0)) for i in range(32)]
# ball table: {5'dX, 4'dY}: ball = {1'b1, 2'dC};
balls = [(int(a),int(b),int(c)) for a,b,c in re.findall(r"\{5'd(\d+), 4'd(\d+)\}: ball = \{1'b1, 2'd(\d)\};", v)]
# text lines
def text(block):
    return {int(a): int(b) for a, b in re.findall(r"6'd(\d+): code = 5'd(\d+);", block)}
l1 = v[v.index('if (line1) begin'):v.index('end else if (line2)')]
l2 = v[v.index('end else if (line2)'):v.index('reg [7:0] glyph;')]
t1, t2 = text(l1), text(l2)
out = []
out.append('// Auto-generated from project.v by gen_tables.py -- do not edit\n#pragma once\n#include <stdint.h>\n')
out.append('static const uint8_t GLYPH[%d] = {%s};' % (len(glyph), ','.join(str(x) for x in glyph)))
out.append('static const uint8_t STAR_IN[32] = {%s};' % ','.join(str(a) for a,b in star))
out.append('static const uint8_t STAR_OUT[32] = {%s};' % ','.join(str(b) for a,b in star))
out.append('typedef struct { uint8_t cx, cy, col; } ball_t;')
out.append('static const ball_t BALLS[%d] = {%s};' % (len(balls), ','.join('{%d,%d,%d}'%b for b in balls)))
def arr(name, t):
    a = [0]*64
    for k, c in t.items(): a[k] = c
    return 'static const uint8_t %s[64] = {%s};' % (name, ','.join(map(str, a)))
out.append(arr('TEXT1', t1)); out.append(arr('TEXT2', t2))
open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','firmware','tables.h'),'w').write('\n'.join(out)+'\n')
print(len(glyph), len(balls), len(t1), len(t2), len(gl))
