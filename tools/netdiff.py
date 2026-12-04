# Compares two PCs' netdiffN.bin (written by loader/netsync.h at the first step where their worlds differ): python netdiff.py A.bin B.bin
import struct, sys
TR_A, TR_B, TR_V = 0x900, 0x9C0, 0x270
def load(p):
    b = open(p, 'rb').read(); mg, F, C, N, Z, at = struct.unpack_from('<6I', b); assert mg == 0x3144464E; o = 24; st = {}
    ch = (3 + 12 + 3 + 12) * 4 + TR_A + TR_B + TR_V; hd = Z - N * ch
    while o + Z <= len(b):
        s = b[o:o + Z]; o += Z; step, n, seed, h = struct.unpack_from('<4I', s); st[step] = (n, s[16:hd], [s[hd + i * ch:hd + (i + 1) * ch] for i in range(n)])
    return at, st
ptr = lambda v: 0x80000000 < v < 0x90000000 or 0x05000000 <= v < 0x09000000   # the two heaps
fl = lambda v: '%.7g' % struct.unpack('<f', struct.pack('<I', v))[0]
aa, a = load(sys.argv[1]); ab, b = load(sys.argv[2]); print('difference seen at step', aa, ab)
for s in sorted(set(a) & set(b)):
    x, y = a[s], b[s]; k = 0
    if x[0] != y[0]: print('step', s, 'characters', x[0], y[0])
    if x[1] != y[1]: print('step', s, 'draws / fpu / load differ at bytes', [i for i in range(len(x[1])) if x[1][i] != y[1][i]][:20])
    for i, (p, q) in enumerate(zip(x[2], y[2])):
        P, Q = struct.unpack('<%dI' % (len(p) // 4), p), struct.unpack('<%dI' % (len(q) // 4), q); d = []
        for j in range(1, len(P)):
            if P[j] != Q[j] and not (ptr(P[j]) and ptr(Q[j])):
                o = (j - 30) * 4; nm = 'head+%X' % (j * 4) if o < 0 else 'char+%X' % o if o < TR_A else 'ai+%X' % (o - TR_A) if o < TR_A + TR_B else 'cam+%X' % (o - TR_A - TR_B); d.append('%s %08X/%08X (%s/%s)' % (nm, P[j], Q[j], fl(P[j]), fl(Q[j])))
        if d: print('step', s, 'character', i, 'type', P[1], len(d), 'fields:', '; '.join(d[:12]))
