"""Prøve av folkene: blender -b -P b_prove.py -- <fil> navn navn ..."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from b_folk import *
A = sys.argv[sys.argv.index('--') + 1:]
tom(); S = bpy.context.scene; n = A[1:]
for i, k in enumerate(n): q = person(folk(k)); q.location.x = (i - (len(n) - 1) / 2) * 1.02
eske((0, 0, -0.05), (40, 40, 0.1), enkel('#6f7f5a', 0.9), kant=0)
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'b_lys.py'), encoding='utf-8').read())
lys_og_kamera((0.0, -7.4, 1.35), (0, 0, 0.92), 26 if len(n) > 3 else 16, 1600, 900, 48)
S.render.filepath = os.path.abspath(A[0]); bpy.ops.render.render(write_still=True)
