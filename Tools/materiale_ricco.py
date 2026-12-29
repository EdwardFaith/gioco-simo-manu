# EYE IN THE SKY - (Claude di Simo) M_CorpoRicco e M_CorpoRiccoRotto: i materiali dei modelli nuovi (corpi, mani, compagni, mezzi).
#
# Sono M_CorpoVero e M_CorpoRotto (Tools/materiale_vero.py, che non cambia) con sopra i particolari che nei punti non ci stanno:
#  - ferro e vernice: macchie di ruggine, colature verso il basso; l'oro prende la patina scura;
#  - marmo: venature, macchie, lo sporco sotto;  - chitina: pori, chiazze, riflesso cangiante di taglio.
# Che cos'e' una superficie lo dicono colore, ruvidezza e metallo del modello: non serve scegliere niente.
#   EYE_FBX=<cartella> [EYE_SOLO=MZ_,EV_]  importa anche quei modelli; EYE_ASSEGNA=MZ_,EV_  lo mette a modelli gia' importati.
import unreal, os, sys
sys.path.insert(0, os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools"))
import materiale_vero as VE

RICCO = """
struct FRicco
{
    float H(float3 p) { p = frac(p * 0.1031); p += dot(p, p.zyx + 31.32); return frac((p.x + p.y) * p.z); }
    float N(float3 p)
    {
        float3 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(lerp(H(i), H(i + float3(1, 0, 0)), f.x), lerp(H(i + float3(0, 1, 0)), H(i + float3(1, 1, 0)), f.x), f.y),
                    lerp(lerp(H(i + float3(0, 0, 1)), H(i + float3(1, 0, 1)), f.x), lerp(H(i + float3(0, 1, 1)), H(i + float3(1, 1, 1)), f.x), f.y), f.z);
    }
};
FRicco R;
"""
# G: quanto e' grande la grana (i pezzi grossi ce l'hanno piu' larga). Mas = ruggine, chitina, marmo
DENTRO = """
float3 q = PL * 0.01, n = normalize(NL); Mas = 0;
float3 sc = float3(length(AX), length(AY), length(AZ)); q *= sc;
float lon = max(length(ddx(q)), length(ddy(q))); float fi = 1.0 - smoothstep(0.004, 0.02, lon), me = 1.0 - smoothstep(0.02, 0.09, lon);
float vivo = 1.0 - luce, mx = max(c.r, max(c.g, c.b)), mn = min(c.r, min(c.g, c.b)), sat = (mx - mn) / max(mx, 0.001);
float met = saturate((0.75 - U.y) * 4.0), gr = c.g / max(c.r, 0.001);
float chit = smoothstep(1.06, 1.28, c.g / max(max(c.r, c.b), 0.001)) * vivo;
float oro = met * smoothstep(0.50, 0.62, gr) * smoothstep(0.32, 0.5, sat) * step(c.b, c.g) * (1.0 - chit);
float vern = (1.0 - met) * smoothstep(0.60, 0.78, sat) * step(gr, 0.42) * step(U.x, 0.68) * saturate((0.92 - U.y) * 8.0);   // i tendini rossi non arrugginiscono
float marmo = (1.0 - met) * smoothstep(0.20, 0.34, mx) * (1.0 - smoothstep(0.20, 0.36, sat)) * vivo * (1.0 - chit);
float ferro = saturate(met * (1.0 - oro) + vern) * vivo * (1.0 - chit);
float a = R.N(q * 2.3 + 7.0), d2 = R.N(q * 11.0), e = R.N(q * 47.0);
float lati = saturate(1.0 - abs(n.z) * 1.3), col = smoothstep(0.60, 0.86, R.N(float3(q.xy * 21.0, q.z * 1.7 + 3.0))) * lati * me;
// ferro e vernice
float ru = smoothstep(0.50, 0.70, a * 0.55 + d2 * 0.33 + (1.0 - h) * 0.26) * ferro;
c = lerp(c, float3(0.165, 0.058, 0.020) * (0.55 + 0.9 * lerp(0.5, e, fi)), ru * 0.80);
c = lerp(c, c * float3(0.42, 0.31, 0.25), col * ferro * 0.65);
c *= lerp(1.0, 0.78 + 0.44 * d2, ferro * 0.8);
c = lerp(c, c * float3(0.40, 0.33, 0.22), oro * smoothstep(0.42, 0.72, a * 0.5 + (1.0 - h) * 0.55) * 0.75);
// marmo: una vena larga e una sottile, macchie calde, sporco dove l'acqua ristagna
float w1 = R.N(q * float3(3.1, 3.1, 1.9) + (d2 - 0.5) * 0.55), w2 = R.N(q * float3(8.3, 7.7, 5.1) + 11.0 + (e - 0.5) * 0.12);
float v1 = 1.0 - smoothstep(0.0, 0.045, abs(w1 - 0.5)), v2 = (1.0 - smoothstep(0.0, 0.03, abs(w2 - 0.52))) * me;
c = lerp(c, c * float3(0.40, 0.385, 0.40), marmo * saturate(v1 * 0.62 + v2 * 0.30));
c *= lerp(float3(1, 1, 1), lerp(float3(0.80, 0.755, 0.68), float3(1.06, 1.05, 1.03), a), marmo);
c = lerp(c, c * float3(0.44, 0.39, 0.32), marmo * saturate(col * 0.55 + saturate(-n.z) * smoothstep(0.4, 0.8, d2) * 0.7));
// chitina: chiazze, pori, il riflesso che cambia colore di taglio
float fr = pow(1.0 - saturate(abs(dot(normalize(Parameters.WorldNormal), Parameters.CameraVector))), 2.2);
c *= lerp(1.0, 0.58 + 0.80 * (a * 0.45 + d2 * 0.55), chit);
c *= 1.0 - 0.55 * chit * smoothstep(0.66, 0.80, R.N(q * 95.0)) * fi;
c = lerp(c, max(c, mx * 0.35) * lerp(float3(0.35, 1.25, 1.15), float3(1.05, 0.55, 1.30), saturate(R.N(q * 4.0 + 5.0) * 1.6 - 0.3)), chit * fr * 0.62);
Mas = float3(ru, chit * (0.65 + 0.35 * d2), marmo);
"""


# (i mostri e i colossi: Tools/gusci_blender.py) la stessa roba ma sei volte piu' larga, e la pelle, la crosta, il pelo e il ghiaccio coi loro segni
MOSTRO = """
float pelle = vivo * (1.0 - marmo) * (1.0 - ferro) * (1.0 - oro) * (1.0 - chit); float freddo = pelle * smoothstep(1.0, 1.5, c.b / max(c.r, 0.001));
float rg = 1.0 - smoothstep(0.0, 0.10, abs(R.N(q * float3(5.0, 5.0, 14.0) + (d2 - 0.5) * 1.1) - 0.5));
c *= lerp(1.0, 0.56 + 0.86 * (a * 0.55 + d2 * 0.45), pelle); c *= 1.0 - pelle * rg * 0.34 * me;
c = lerp(c, c * float3(0.52, 0.46, 0.40), pelle * saturate(-n.z) * smoothstep(0.35, 0.8, a) * 0.8);
c = lerp(c, min(c * 1.7 + 0.03, 1.0), freddo * smoothstep(0.62, 0.80, d2 * 0.6 + e * 0.4) * 0.45);
"""


def materiale(rotto=False, mostro=False, scavo=False):
    """Prende il codice di materiale() e ci infila lo strato: cosi' ogni cambio futuro a M_CorpoVero arriva anche qui."""
    import inspect
    src = inspect.getsource(VE.materiale); nome = ("M_CorpoMostroScavo" if scavo else "M_CorpoMostro") if mostro else ("M_CorpoRiccoRotto" if rotto else ("M_CorpoRiccoScavo" if scavo else "M_CorpoRicco"))
    def cambia(a, b):
        nonlocal src
        assert src.count(a) == 1, (src.count(a), a); src = src.replace(a, b)
    cambia('    MAT = "/Game/Materials/" + nome\n', '    nome = "%s"; MAT = "/Game/Materials/" + nome\n' % nome)
    cambia("    if mio:\n        for i in range(5, 9)", "    em.update({'PL': (loc, ''), 'NL': (nl, ''), 'U': (uv[0], '')}); em.update(assi); BA = RICCO + BASE.replace('c *= 1.0 - 0.75 * sp;', DENTRO_ + 'c *= 1.0 - 0.75 * sp;', 1); assert DENTRO_ in BA\n    if mio:\n        for i in range(5, 9)")
    # il colore da' anche le maschere: ruvidezza e metallo le leggono da li'
    cambia("    for e, p in ((cus(BA, 3, VC=(vc, \"\"), VA=(vc, \"A\"), D=d, TMX=(uv[1], \"\"), HR=hr, **em), P.MP_BASE_COLOR),",
           "    ba = cus(BA, 3, [('Mas', 3)], VC=(vc, ''), VA=(vc, 'A'), D=d, TMX=(uv[1], ''), HR=hr, **em); pr_ = 'return' if lib.connect_material_expressions(ba, 'return', cus('return X;', 3, X=(vc, '')), 'X') else ''\n"
           "    ba3 = cus('return X;', 3, X=(ba, pr_)); fin = dict(fin, Q3=(ba, 'Mas'))\n"
           "    ru = 'lerp(lerp(%s, 0.92, Q3.x * 0.85), clamp(U.x * 0.55 + (HR.y - 0.6) * 0.2, 0.14, 0.6), Q3.y * 0.8)' % ru; me = '(%s) * (1.0 - 0.85 * Q3.x)' % me\n"
           "    for e, p in ((ba3, P.MP_BASE_COLOR),")
    G = dict(VE.__dict__); G["RICCO"] = RICCO; G["DENTRO_"] = DENTRO if not mostro else DENTRO.replace("float3 q = PL * 0.01,", "float3 q = PL * 0.0017,").replace("Mas = float3(ru,", MOSTRO + "Mas = float3(ru,")
    exec(src, G)
    return G["materiale"](rotto, scavo)


if __name__ == "__main__":
    eal = unreal.EditorAssetLibrary
    if os.environ.get("EYE_MOSTRI"):   # EYE_MOSTRI=1 (rifa' i due materiali) o 2 (li prende come sono)
        if os.environ["EYE_MOSTRI"] == "1": mat = materiale(False, True); materiale(False, True, True)
        else: mat = eal.load_asset("/Game/Materials/M_CorpoMostro")
    elif os.environ.get("EYE_SCAVO"): mat = eal.load_asset("/Game/Materials/M_CorpoRicco"); materiale(scavo=True)   # (Claude delle costruzioni) M_CorpoRiccoScavo: i pezzi delle navi coi cubetti che mancano
    elif os.environ.get("EYE_NOMAT"): mat = eal.load_asset("/Game/Materials/M_CorpoRicco")
    else: mat = materiale(); materiale(True)
    solo = tuple(x for x in os.environ.get("EYE_SOLO", "").split(",") if x)
    if os.environ.get("EYE_FBX"):
        import tempfile, shutil
        src = open(os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools", "import_modelli.py"), encoding="utf-8").read()
        G = {"__name__": "x"}; exec(src[:src.index("arg = [a for a")], G); t = tempfile.mkdtemp()
        for f in os.listdir(os.environ["EYE_FBX"]):
            if f.lower().endswith(".fbx") and (not solo or f[3:].startswith(solo)): shutil.copy(os.path.join(os.environ["EYE_FBX"], f), t)
        G["importa"](t, mat)
    da = tuple(x for x in os.environ.get("EYE_ASSEGNA", "").split(",") if x); k = 0
    for a in (eal.list_assets("/Game/Modelli", False) if da else []):
        n = a.split("/")[-1].split(".")[0]
        if n[3:].startswith(da) and "Alone" not in n:   # l'alone dell'anima ha il suo
            sm = eal.load_asset(a); sm.set_material(0, mat); eal.save_asset(a.split(".")[0], False); k += 1
    unreal.log_warning("RICCO: assegnato a %d modelli" % k)
