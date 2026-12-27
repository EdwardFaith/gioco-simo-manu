# EYE IN THE SKY - (Claude di Simo) LE NOVE CLASSI PER LA FOLLA: gli stessi corpi dei giocatori, pochi pezzi gia' uniti e leggeri.
# I soldati del gioco usano le classi; i corpi di prima (IF_/SF_/WF_) restano ai civili (chiesto da Simo il 27/12/2026).
#   Seguaci K?F_  Busto Testa Coscia[S] Stinco[S] Braccio[S] Avambraccio[S] (nel destro anche il tamburo con le tre armi)     K?R_ = rovinati
#   Fedeli  F?F_  Corpo BracciaD BracciaS (FA anche AliD AliS)     F?R_     Origini come SF_ (corpo a 118, braccia -2 20 34, ali -12 7 26)
#   Fnord   Q?F_  Corpo Testa Addome Falci     Q?R_                          Origini come WF_ (corpo a 78, testa 44 0 62, addome -26 0 2)
# Uso: blender -b --factory-startup --python Tools/folla_classi_blender.py -- <cartella> [KF KA ...] [foto]
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import classi_seguaci_blender as K
import classi_fedeli_blender as F
import classi_fnord_blender as Q
import incrociatori_blender as IB
from modelli_lib import *

SY = (1, -1)


def insieme(*q):
    p = Pezzo()
    for x in q: p.join(*x) if isinstance(x, tuple) else p.join(x)
    return p


def seguace(k, d):
    g = lambda n: insieme(K.pezzo(k, n)) if d else insieme(K.pezzo(k, n), K.pezzo(k, "Guscio" + n)); o = {}
    o["Busto"] = (lambda: insieme(K.pezzo(k, "Busto")) if d else insieme(K.pezzo(k, "Busto"), K.pezzo(k, "GuscioPetto"), K.pezzo(k, "GuscioSchiena"))), 9000
    o["Testa"] = (lambda: g("Testa")), 4500
    for n in ("Coscia", "Stinco", "Braccio", "Avambraccio"):
        for s in ("", "S"):
            if n + s == "Avambraccio": o[n] = (lambda: insieme(g("Avambraccio"), (K.armato(k, 1), None, V(0, 0, -15)))), 5500
            else: o[n + s] = (lambda m=n + s: g(m)), 3000
    return o


def fedele(k, d):
    U = lambda n: F.uno(k, n); su = V(0, 0, 14 if k == "FG" else 10 if k == "FA" else 0); C = V(-1.43, 0, 52.28); o = {}
    def corpo():
        p = insieme((U("corpo"), None, su), (U("testa"), None, C + su))
        if not d: [p.join(U(n), None, t + su) for n, t in (("guscio_petto", V(0, 0, 0)), ("guscio_schiena", V(0, 0, 0)), ("guscio_testa", C))]
        if k != "FA" and not d: p.join(U("guscio_gonna"), None, su)
        if k == "FG": p.join(U("aureola"), None, V(-24, 0, 66) + su)
        if k == "FC":
            p.join(U("organo" if not d else "organo_rotto"), None, su)
            for a in ((14, -58, 44), (14, 60, 58), (14, 52, -8)): p.join(U("maschera"), None, V(*a))
        if k == "FA":
            for s in SY:
                w = (lambda q: q) if s > 0 else mirror; h = V(-2, s * 7, -16) + su; p.join(w(U("gamba")), None, h)
                if not d: p.join(w(U("guscio_gamba")), None, h)
        return p
    def braccia(s):
        w = (lambda q: q) if s > 0 else mirror; a = V(-0.42, s * 2.33, 8.7) + su; p = insieme((w(F.ST.braccio_rotto() if d and s > 0 else F.ST.braccio()), None, a))
        if not d: p.join(w(U("guscio_spalla")), None, a)
        if k == "FG": p.join(U("lancia" if s > 0 else "bilancia"), rot(62) if s > 0 else None, a + V(26, s * 51, -4))
        if k == "FA": p.join(U("anello"), None, a + V(26, s * 51, -4))
        return p
    def ali(s):
        w = (lambda q: q) if s > 0 else mirror
        return insieme((w(U("ala_ossa" if d and s > 0 else "ala")), rot(0, s * 16), V(-1, 0, 12) + su), (w(U("ala_bassa")), rot(0, s * 24), V(-3, 0, -12) + su))
    o["Corpo"] = corpo, 15000
    for s, n in ((1, "D"), (-1, "S")):
        o["Braccia" + n] = (lambda s=s: braccia(s)), 5000
        if k == "FA": o["Ali" + n] = (lambda s=s: ali(s)), 8000
    return o


def fnord(k, d):
    U = lambda n: Q.uno(k, n); s = Q.SCALA[k]; N = Q.COLLO * s - V(44, 0, 62); W = Q.VITA * s - V(-26, 0, 2); o = {}
    def corpo():
        p = insieme(U("corpo"))
        if not d: [p.join(U(n)) for n in ("guscio_petto", "guscio_dorso", "guscio_anche") + (("guscio_manto",) if k == "QV" else ())]
        return p
    def addome():
        p = insieme((U("addome"), None, W))
        if not d: [p.join(U(n), None, W) for n in ("guscio_ventre", "guscio_coda") + (("guscio_uova_d", "guscio_uova_s") if k == "QR" else ())]
        return p
    def falci():
        p = Pezzo()
        for q, (g, y) in zip((1, -1), Q.POSA[k]): R = rot(0, q * y); a = Q.SPALLA * s * V(1, q, 1); p.join(U("braccio_ossa" if d and q > 0 else "braccio"), R, a); p.join(U("arma"), R @ Q.CA.gira(g), a + R @ (Q.GOMITO * s))
        return p
    o["Corpo"] = corpo, 9000; o["Addome"] = addome, 8000; o["Falci"] = falci, 9000
    o["Testa"] = (lambda: insieme((U("testa"), None, N)) if d else insieme((U("testa"), None, N), (U("guscio_testa"), None, N))), 7000
    return o


FARE = {"K": seguace, "F": fedele, "Q": fnord}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; cart = os.path.abspath(a[0]); os.makedirs(cart, exist_ok=True)
    for k in [x for x in a[1:] if x != "foto"] or ["KF", "KA", "KN", "FG", "FA", "FC", "QR", "QV", "QP"]:
        for d in (0, 1):
            for n, (f, tri) in FARE[k[0]](k, d).items():
                clear(); p = f(); finish(p, 5, ao_dist=20.0, salto=4); o = IB.to_obj(p, "SM_%s%s_%s" % (k, "R" if d else "F", n)); n0 = IB.decima(o, tri); o.data.materials.append(IB.mat_foto()); IB.esporta([o], cart)
        print("FOLLA", k, flush=True)


if __name__ == "__main__": main()
