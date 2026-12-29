# EYE IN THE SKY - (Claude di Simo) LE ICONE DELLE NOVE CLASSI: 9 abilita', 9 doti, 27 armi (stile "Emblema di fazione", scelto da Simo il 27/12/2026).
# Dai disegni SVG 48x48 ai triangoli di Terra/EyeClassIcons.inl. Uso: python Tools/icone_abilita.py
# Ogni riga: nome, forma principale, seconda forma, righe chiare.
import re, math, os
IC = [
 ['Torretta', 'M10 40h28v-5H10z M20 35l4-11 4 11z', 'M12 14h18v12H12z M30 17h13v5H30z', 'M16 20h6'],
 ['Bombardamento', 'M12 5h6v12l-3 5-3-5z M30 5h6v12l-3 5-3-5z', 'M21 13h6v14l-3 6-3-6z', 'M6 41c6-7 30-7 36 0 M24 35v8'],
 ['Falco', 'M24 14l5 6 15-11-7 17-9 3-4 13-4-13-9-3L4 9l15 11z', 'M24 14l3-7h-6z', 'M11 18l8 6 M37 18l-8 6'],
 ['Pioggia di spade', 'M13 6h4v20l-2 6-2-6z M22 14h4v20l-2 6-2-6z M31 6h4v20l-2 6-2-6z', 'M9 12h12v3H9z M18 20h12v3H18z M27 12h12v3H27z', 'M6 43h36'],
 ['Colonna di sole', 'M18 4h12v30H18z', 'M8 37c6-5 26-5 32 0-6 6-26 6-32 0z', 'M12 8L7 5 M36 8l5-3 M13 20H6 M35 20h7 M21 9v20 M27 9v20'],
 ['Coro', 'M8 10c6-3 10-3 16 0v14c0 8-5 12-8 13-4-2-8-6-8-13z', 'M12 27a4 5 0 1 0 8 0 4 5 0 1 0-8 0z', 'M30 16c4 5 4 12 0 17 M36 11c7 8 7 19 0 27'],
 ['Uovo di soldati', 'M24 4c9 0 14 14 14 23 0 10-6 16-14 16S10 37 10 27C10 18 15 4 24 4z', 'M18 22a6 8 0 1 0 12 0 6 8 0 1 0-12 0z', 'M12 30l7-3 4 5 6-5 7 3'],
 ['Mimetismo', 'M4 24C12 12 36 12 44 24 36 36 12 36 4 24z', 'M24 17a7 7 0 1 0 .1 0z', 'M8 42L40 6'],
 ['Parassita', 'M24 6a8 8 0 1 0 .1 0z M12 42c0-12 5-18 12-18s12 6 12 18z', 'M20 14c8 0 8 7 2 10s-6 8 2 12', 'M10 14c-4 4-4 10 0 14 M38 14c4 4 4 10 0 14'],
 ['Rattoppo', 'M10 8h28v20c0 8-8 12-14 14-6-2-14-6-14-14z', 'M21 14h6v6h6v6h-6v6h-6v-6h-6v-6h6z', 'M13 11l2 2 M35 11l-2 2'],
 ['Piantato', 'M18 6h12v18H18z M12 24h24v8H12z', 'M8 32h10v9H8z M30 32h10v9H30z', 'M4 44h40 M24 10v10'],
 ['Occhio del falco', 'M3 24C11 11 37 11 45 24 37 37 11 37 3 24z', 'M24 16a8 8 0 1 0 .1 0z', 'M24 4v8 M24 36v8 M24 20v8 M20 24h8'],
 ['Occhio per occhio', 'M4 14C9 6 21 6 26 14 21 22 9 22 4 14z M22 34C27 26 39 26 44 34 39 42 27 42 22 34z', 'M15 10a4 4 0 1 0 .1 0z M33 30a4 4 0 1 0 .1 0z', 'M13 22c0 8 3 12 8 13 M28 13c8 0 8 7 6 12'],
 ['Vento sacro', 'M6 8c18-4 32 6 38 22-6 2-11 1-13 0 1 3 0 6-3 8C14 36 6 26 6 8z', 'M5 30c4 6 8 9 15 11l-4 4C8 42 4 37 5 30z', 'M12 14c9 2 17 8 21 14 M11 21c6 3 11 8 14 13'],
 ['A tempo', 'M18 9l20-5v8L22 16v20h-4z M15 31a6 5 0 1 0 .1 0z', 'M34 10h4v18h-4z M31 24a6 5 0 1 0 .1 0z', 'M4 16c1-5 3-8 7-11 M4 24h5 M42 34l3 3'],
 ['Covata', 'M8 30c0-8 6-10 10-8s6 10 0 14-10 0-10-6z M26 18c4-6 12-4 13 2s-4 12-9 10-7-7-4-12z', 'M22 37c4-3 10-1 11 3s-5 5-9 4-5-5-2-7z', 'M12 26l8 4 M11 32l7 3 M30 17l7 8 M29 22l5 6'],
 ['Agguato', 'M32 3c6 14 2 26-14 38 2-10 3-24 14-38z', 'M14 26l10 10-4 8-12-6z', 'M6 6l8 8 M4 16l8 4 M17 3l3 8'],
 ['Si nutre', 'M24 3c8 11 14 18 14 26 0 8-6 14-14 14S10 37 10 29C10 21 16 14 24 3z', 'M24 38c-8-5-10-9-8-12 2-2 6-2 8 1 2-3 6-3 8-1 2 3 0 7-8 12z', 'M16 21c1-3 3-6 5-9'],
 ['Maglio', 'M8 7h32v17H8z', 'M20 24h8v19h-8z', 'M16 8v15 M24 8v15 M32 8v15'],
 ['Rivettatrice', 'M4 15h28v13H4z M10 28h9v13h-9z', 'M32 18h6v8h-6z M40 18h5v3h-5z M40 23h5v3h-5z', 'M9 20h18 M9 24h18'],
 ['Colata', 'M5 7h20v11l-7 7H5z', 'M22 20c11 2 18 9 20 22H24c2-8-1-13-6-16z', 'M9 12h12 M29 28c3 3 5 7 5 11'],
 ['Obice', 'M6 33L29 10l9 9-23 23z', 'M37 2a5 5 0 1 0 .1 0z', 'M5 44h24 M15 29l5 5 M22 22l5 5'],
 ['Rotante', 'M5 13h15v22H5z', 'M20 14h23v4H20z M20 22h23v4H20z M20 30h23v4H20z', 'M10 18v12 M15 18v12 M37 11v26'],
 ['Contraccolpo', 'M4 16h14v16H4z', 'M18 11h6v26h-6z', 'M29 15c4 5 4 13 0 18 M35 10c6 9 6 19 0 28 M41 6c7 12 7 24 0 36'],
 ['Impulso', 'M4 20h28v8H4z M11 28h7v11h-7z', 'M32 21h13v6H32z', 'M9 13h16 M13 13v7 M21 13v7 M36 14v4 M36 30v4'],
 ['Artiglio a razzo', 'M18 18h12v12H18z M20 30h8v14h-8z', 'M18 18C9 16 7 8 14 2c0 7 3 10 8 13z M30 18c9-2 11-10 4-16 0 7-3 10-8 13z', 'M21 35h6 M21 39h6 M24 4v9'],
 ['Fascio', 'M5 30L18 17l9 9-13 13z', 'M31 6h5v5h5v5h-5v5h-5v-5h-5v-5h5z', 'M10 30l6 6 M30 26l3 3 M36 30l3 3'],
 ['Lancia', 'M42 6l-4 14-6-6z M34 12l2 2L12 38l-4 2 2-4z', 'M29 9l10 10-3 2L27 12z', 'M8 26l8-8 M22 40l8-8'],
 ['Bilancia', 'M22 5h4v33h-4z M14 38h20v5H14z', 'M3 22h16c0 5-4 9-8 9s-8-4-8-9z M29 22h16c0 5-4 9-8 9s-8-4-8-9z', 'M8 11h32 M11 11L5 21 M11 11l6 10 M37 11l-6 10 M37 11l6 10'],
 ['Catene', 'M4 16h18v16H4z M26 16h18v16H26z', 'M17 21h14v6H17z', 'M9 21h7v6H9z M32 21h7v6h-7z'],
 ['Piume lama', 'M42 4C26 7 13 18 8 40 25 36 38 22 42 4z', 'M20 42c10-2 18-8 23-18 1 11-9 20-23 18z', 'M36 11L11 36 M22 18l2 6 M29 13l2 6'],
 ['Aureola tagliente', 'M24 6a18 18 0 1 0 .1 0z M24 14a10 10 0 1 1-.1 0z', 'M24 1l4 6h-8z M47 24l-6 4v-8z M24 47l-4-6h8z M1 24l6-4v8z', 'M24 19v10 M19 24h10'],
 ['Stella cadente', 'M31 4l4 9 10 1-7 7 2 10-9-5-9 5 2-10-7-7 10-1z', 'M17 27L4 44l18-11z', 'M12 20L3 30 M30 35l-8 9'],
 ['Voce', 'M5 18h8l13-11v34L13 30H5z', 'M26 18h4v12h-4z', 'M34 16c4 5 4 11 0 16 M39 11c7 8 7 18 0 26'],
 ['Campana', 'M24 6c9 0 11 8 11 16 0 6 2 9 6 13H7c4-4 6-7 6-13 0-8 2-16 11-16z', 'M24 35a5 5 0 1 0 .1 0z', 'M13 30h22 M24 2v4 M4 14c0-4 2-7 5-9 M44 14c0-4-2-7-5-9'],
 ['Organo', 'M7 18h6v18H7z M14 11h6v25h-6z M21 4h6v32h-6z M28 11h6v25h-6z M35 18h6v18h-6z', 'M5 37h38v7H5z', 'M8 31h4 M15 29h4 M22 27h4 M29 29h4 M36 31h4'],
 ['Falci reali', 'M5 42C2 20 13 7 36 3 22 14 14 25 12 43z', 'M43 41c2-16-4-26-17-32 7 10 11 20 11 34z', 'M9 34c2-10 8-18 17-24 M40 34c0-8-3-14-7-19'],
 ['Larve', 'M5 29c0-10 11-15 19-13s18 4 18 12-10 10-18 10S5 37 5 29z', 'M36 22a5 5 0 1 0 .1 0z', 'M14 20v16 M20 17v20 M26 17v20 M10 38l-3 5 M18 39l-2 5 M28 39l2 5'],
 ['Ago acido', 'M45 3L16 36l-4-4z', 'M13 28c6 5 8 10 3 14-5 3-12-1-10-7 1-3 4-5 7-7z', 'M41 7L20 31 M30 33c-3 4-3 7 0 7s3-3 0-7z M39 22c-3 4-3 7 0 7s3-3 0-7z M10 35c0 2 1 4 3 4'],
 ['Doppie falci', 'M7 5c13 6 18 19 13 38C18 28 14 18 3 12z', 'M41 5C28 11 23 24 28 43c2-15 6-25 17-31z', 'M10 11c5 5 8 12 9 20 M38 11c-5 5-8 12-9 20'],
 ['Filo tagliente', 'M5 8h7v35H5z M36 8h7v35h-7z', 'M20 28l4-9 4 9-4 9z', 'M12 14l24 4 M12 17l24 4 M24 4v10 M3 45h42'],
 ['Dardo velenoso', 'M45 3L31 27l-9-9z', 'M27 25L11 43l-6-6 18-16z', 'M37 11l-8 9 M10 12c-4 5-4 9 0 9s4-4 0-9z M38 31c-4 5-4 9 0 9s4-4 0-9z'],
 ['Falce uncinata', 'M8 45C3 22 15 5 35 5c8 0 10 7 5 12-7-5-20-1-22 28z', 'M41 18c4 5 2 11-6 12 3-5 1-8-3-10z', 'M12 36c0-14 8-24 21-26'],
 ['Bava acida', 'M24 3c7 10 11 15 11 21 0 7-5 11-11 11s-11-4-11-11C13 18 17 13 24 3z', 'M5 39c4-5 34-5 38 0-4 7-34 7-38 0z', 'M19 23c0 4 2 6 4 7 M7 26v6 M41 24v7'],
 ['Zecche', 'M24 15c9 0 13 6 13 13s-5 13-13 13-13-6-13-13 4-13 13-13z', 'M24 5a5 5 0 1 0 .1 0z', 'M11 23l-7-6 M11 29H3 M13 35l-7 6 M37 23l7-6 M37 29h8 M35 35l7 6 M18 25l6 6 6-6'],
 ['Ragnatela', 'M24 18a6 6 0 1 0 .1 0z', 'M22 3h4v8h-4z M22 37h4v8h-4z M3 22h8v4H3z M37 22h8v4h-8z', 'M9 9l30 30 M39 9L9 39 M24 10l10 4 4 10-4 10-10 4-10-4-4-10 4-10z']]
SH = ['M7 4h34l5 6v28l-5 6H7l-5-6V10z','M24 1a23 23 0 1 0 .1 0z','M24 2c7 4 16 3 20 9 3 6-1 11 1 17 1 8-6 11-11 14-5 2-9 4-15 2C11 41 4 40 3 32c-1-6 3-9 2-15C5 8 16 7 24 2z']

def leggi(d):
    t = re.findall(r'[a-zA-Z]|-?(?:\d+\.?\d*|\.\d+)', d); i = 0; out = []; p = (0., 0.); st = p; cmd = 'M'; prev = None
    def n():
        nonlocal i; i += 1; return float(t[i - 1])
    def bez(a, b, c, e): return [tuple((1 - u) ** 3 * a[k] + 3 * (1 - u) ** 2 * u * b[k] + 3 * (1 - u) * u * u * c[k] + u ** 3 * e[k] for k in (0, 1)) for u in [j / 8 for j in range(1, 9)]]
    while i < len(t):
        if t[i].isalpha(): cmd = t[i]; i += 1
        r = cmd.islower(); o = p if r else (0, 0); C = cmd.upper(); old = prev; prev = None
        if C == 'Z': p = st; out[-1][1] = True; continue
        if C == 'M': p = (o[0] + n(), o[1] + n()); st = p; out.append([[p], False]); cmd = 'l' if r else 'L'
        elif C == 'L': p = (o[0] + n(), o[1] + n()); out[-1][0].append(p)
        elif C == 'H': p = (o[0] + n(), p[1]); out[-1][0].append(p)
        elif C == 'V': p = (p[0], o[1] + n()); out[-1][0].append(p)
        elif C in 'CS':
            b = (o[0] + n(), o[1] + n()) if C == 'C' else ((2 * p[0] - old[0], 2 * p[1] - old[1]) if old else p); c = (o[0] + n(), o[1] + n()); e = (o[0] + n(), o[1] + n())
            out[-1][0] += bez(p, b, c, e); p = e; prev = c
        elif C == 'A':
            rx, ry, _, la, sw = n(), n(), n(), int(n()), int(n()); e = (o[0] + n(), o[1] + n())
            x1, y1 = (p[0] - e[0]) / 2, (p[1] - e[1]) / 2; L = x1 * x1 / rx / rx + y1 * y1 / ry / ry
            if L > 1: rx *= L ** .5; ry *= L ** .5
            q = max(0, (rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1) / (rx * rx * y1 * y1 + ry * ry * x1 * x1)) ** .5 * (-1 if la == sw else 1)
            cx, cy = q * rx * y1 / ry, -q * ry * x1 / rx; X, Y = cx + (p[0] + e[0]) / 2, cy + (p[1] + e[1]) / 2
            a = math.atan2((p[1] - Y) / ry, (p[0] - X) / rx); b = math.atan2((e[1] - Y) / ry, (e[0] - X) / rx); D = b - a
            if sw and D < 0: D += 2 * math.pi
            if not sw and D > 0: D -= 2 * math.pi
            N = max(3, int(abs(D) / 0.3)); out[-1][0] += [(X + rx * math.cos(a + D * k / N), Y + ry * math.sin(a + D * k / N)) for k in range(1, N + 1)]; p = e
        else: raise SystemExit('comando ' + cmd)
    return out

def pulisci(P):
    Q = []
    for a in P:
        if not Q or math.dist(a, Q[-1]) > 0.12: Q.append(a)
    while len(Q) > 1 and math.dist(Q[0], Q[-1]) < 0.12: Q.pop()
    return Q
area = lambda P: sum(P[i][0] * P[(i + 1) % len(P)][1] - P[(i + 1) % len(P)][0] * P[i][1] for i in range(len(P))) / 2
cr = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])

def orecchie(P):
    P = P[:] if area(P) > 0 else P[::-1]; T = []; giri = 0
    while len(P) > 3 and giri < 4000:
        giri += 1; fatto = False
        for i in range(len(P)):
            a, b, c = P[i - 1], P[i], P[(i + 1) % len(P)]
            if cr(a, b, c) <= 1e-6: continue
            if any(q not in (a, b, c) and cr(a, b, q) > -1e-9 and cr(b, c, q) > -1e-9 and cr(c, a, q) > -1e-9 for q in P): continue
            T.append((a, b, c)); P.pop(i); fatto = True; break
        if not fatto:
            i = min(range(len(P)), key=lambda k: abs(cr(P[k - 1], P[k], P[(k + 1) % len(P)]))); P.pop(i)
    if len(P) == 3: T.append(tuple(P))
    return T

def riempi(d, buco=False):
    S = [pulisci(p) for p, z in leggi(d)]
    if buco:   # l'aureola: anello, due cerchi con lo stesso numero di punti
        N = 28; T = []; c = lambda r, k: (24 + r * math.sin(2 * math.pi * k / N), 24 - r * math.cos(2 * math.pi * k / N))
        for k in range(N): T += [(c(18, k), c(18, k + 1), c(10, k + 1)), (c(18, k), c(10, k + 1), c(10, k))]
        return T, [[c(18, k) for k in range(N + 1)], [c(10, k) for k in range(N + 1)]]
    T = []
    for P in S: T += orecchie(P)
    return T, [P + [P[0]] for P in S]

def cpp(nome, liste):
    f = lambda v: ('%.1f' % (v - 24)).replace('-0.0', '0.0') + 'f'
    dati, inizio = [], [0]
    for L in liste: dati += [f(v) for q in L for v in q]; inizio.append(len(dati))
    return 'static const float %s[] = { %s };\nstatic const int32 %sAt[] = { %s };\n' % (nome, ', '.join(dati), nome, ', '.join(map(str, inizio)))

def righe(L):   # una lista di spezzate diventa segmenti a coppie
    return [q for P in L for i in range(len(P) - 1) for q in (P[i], P[i + 1])]
main, acc, lin, bor = [], [], [], []
for n, a, b, c in IC:
    T, B = riempi(a, n.startswith('Aureola')); main.append([q for t in T for q in t]); bordo = righe(B)
    if n == 'Parassita': acc.append([]); A2 = [p for p, z in leggi(b)]; C2 = [p for p, z in leggi(c)]; bor.append(bordo); lin.append(righe(A2 + C2)); continue
    T, B = riempi(b); acc.append([q for t in T for q in t]); bor.append(bordo); lin.append(righe([pulisci(p) + ([p[0]] if z else []) for p, z in leggi(c)]))
sf = [(lambda P: P + [P[0]])(pulisci(leggi(d)[0][0])) for d in SH]
o = '// Generato da Tools/icone_abilita.py: non modificare a mano. Coordinate -24..24, centro in 0 0.\n' + cpp('IconMain', main) + cpp('IconAcc', acc) + cpp('IconLine', lin) + cpp('IconEdge', bor) + cpp('IconBack', sf)
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Source', 'EyeInTheSky', 'Terra', 'EyeClassIcons.inl'), 'w').write(o)
print(len(o), [len(m) // 3 for m in main], [len(m) // 3 for m in acc])
