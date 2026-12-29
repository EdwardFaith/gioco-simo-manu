# ingombro_V.py <S>: per ogni colonna, la quota piu' bassa della nave (zampe, gusci, testa) sopra la collina -> ingombro_V.npz
import sys, struct, zlib, numpy as np
S = sys.argv[1]; d = open(S + '/nd/NaveB_V.eye', 'rb').read(); b = zlib.decompress(d[8:]); X0, Y0, Z0, NX, NY, NZ, _ = struct.unpack('<7i', b[:28]); at = 28; G = np.zeros((NX, NY, 256), bool)
for i in range(NX * NY):
    n = b[at]; at += 1
    for _ in range(n): a = b[at] + 256 * b[at + 1] + Z0; l = b[at + 2]; at += 4; G[i % NX, i // NX, max(0, a):max(0, a + l)] = True
P = np.load('colle_V_prima.npz'); H = P['H']; g = G[-340 - X0:-340 - X0 + 680, -130 - Y0:-130 - Y0 + 260]; z = np.arange(256)[None, None]
Hm = np.ceil(H).copy()
for ax in (0, 1):
    for q in (3, 2, 1): Hm = np.maximum(Hm, np.maximum(np.roll(Hm, q, ax), np.roll(Hm, -q, ax)))      # il ciglio dei terrazzi vicini non e' una zampa
su = g & (z > Hm[..., None] + 6); basso = np.where(su.any(2), su.argmax(2), 999).astype(float); basso[basso < Hm + 9] = 0      # tocca il terreno: e' una zampa piantata
M = basso < 60; [print('%5d %s' % (y - 130, ''.join('#' if M[x:x + 8, y:y + 10].mean() > .3 else ('+' if M[x:x + 8, y:y + 10].any() else '.') for x in range(0, 680, 8)))) for y in range(250, -1, -10)]
np.savez_compressed('ingombro_V.npz', basso=basso); print('colonne con la nave sotto quota 60:', int((basso < 60).sum()), 'piantate', int((basso == 0).sum()))
v = P['vie']; I = (v[:, 0] + 340).astype(int); J = (v[:, 1] + 130).astype(int); m = np.min([basso[np.clip(I + a, 0, 679), np.clip(J + c, 0, 259)] for a in (-2, 0, 2) for c in (-2, 0, 2)], 0) < v[:, 2] + 6
for k in np.unique(v[m, 3]): w = v[m & (v[:, 3] == k)]; print('via', int(k), 'ostruita in', len(w), 'punti, x', w[:, 0].min().round(), w[:, 0].max().round(), 'y', w[:, 1].min().round(), w[:, 1].max().round())
