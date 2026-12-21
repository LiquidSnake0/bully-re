#!/usr/bin/env python3
"""Classe les 20 819 fonctions de bully.exe : code de Bully, bibliothèque au source
public, moteur tiers sans source, code généré par le compilateur, ou inconnu.

  tools/classer_fonctions.py                 écrit docs/classement-fonctions.tsv
                                             et imprime les comptes
  tools/classer_fonctions.py --echantillon N tire N fonctions par catégorie
                                             (graine 20261221) et imprime pour
                                             chacune un condensé à relire

Entrées (lecture seule) : export/index.sqlite, build/bully.asm, le RTTI de
l'export Ghidra (bully-test/export/rtti.json, variable BULLY_RTTI),
docs/api-lua-tables.tsv, docs/fonctions-nommees.tsv, les sources de
tiers/lua-5.0.2 et src/ (pour savoir ce qui est déjà recréé, même règle que
tools/avancement.py).

Méthode (détail dans docs/classement.md) :
  1. Les plages. L'éditeur de liens pose les fichiers objet à la suite : le jeu,
     puis Lua, puis Gamebryo, TinyXML, le runtime C, encore Gamebryo, les
     funclets. Chaque frontière est posée par une preuve écrite dans PLAGES.
  2. Les preuves propres à chaque fonction : nom (liaison Lua, nom posé par le
     dépôt, nom de bibliothèque reconnu par Ghidra), table virtuelle d'une
     classe du RTTI, chaîne citée, octets (saut vers l'IAT), appels.
  3. Le niveau : « sûr » si une preuve propre confirme la plage ; « probable » si
     la plage seule classe la fonction et que le graphe d'appels ne la
     contredit pas ; « faible » si le graphe la contredit ; « inconnu » si deux
     preuves propres se contredisent.

Toutes les adresses écrites ici et dans les sorties sont nues (huit chiffres
hexadécimaux, sans préfixe), pour ne pas toucher au compte de tools/avancement.py.
"""
import collections, glob, json, os, random, re, sqlite3, sys

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RTTI = os.environ.get("BULLY_RTTI", os.path.expanduser("~/Documents/bully-test/export/rtti.json"))
GRAINE = 20261221

# Les plages, dans l'ordre des adresses. (début inclus, fin exclue, catégorie,
# bibliothèque, preuve de la frontière basse).
PLAGES = [
    ("00401000", "0073abb0", "bully", "bully",
     "début de .text ; le jeu et le portage PC (BullyMain, Md*) ; dernière fonction 0073ab40 (compare deux noms par _stricmp, ce que Lua 5.0.2 ne fait pas)"),
    ("0073abb0", "00746430", "source-public", "lua-5.0.2",
     "0073abb0 est l'index de pile de lapi.c (appelée par 31 fonctions voisines) ; 00746180-007462e0 sont les cinq fonctions de lzio.c, dernier fichier de la bibliothèque"),
    ("00746430", "00857000", "sans-source", "gamebryo-2.3",
     "00748380 cite NiD3DXEffectShaderLib, 0075ab30 « Gamebryo File Format, Version 20.3.0.9 » ; jusqu'à NiApplication (0082a270) et NiEntity (00840860, 008544a0)"),
    ("00857000", "0085ab5a", "source-public", "tinyxml",
     "00857000 ouvre TiXmlString (00857230 « &#x%02X; », 00857b30 « <%s », 008596c0 « <?xml ») ; slots de TiXmlDocument"),
    ("0085ab5a", "00877bc0", "source-public", "crt-msvc",
     "0085ab5a premier saut vers l'IAT, puis les noms de bibliothèque de Ghidra (__cfltcvt_init, _strchr…) jusqu'à vcomp_fork (00877bb4) ; adresses non alignées (style libcmt)"),
    ("00877bc0", "008d8570", "sans-source", "gamebryo-2.3",
     "slots hérités de NiDX9Renderer (00877c70…), 00878d20 « D3D9.DLL », 0087c080 « NiDX9Renderer::Copy », 008ab0e0 « D3D10.dll », 008d17a0 « Stick 1 Vert » (NiInput)"),
    ("008d8570", "008d9b9a", "source-public", "crt-msvc",
     "sauts vers l'IAT (RtlUnwind, D3DX…) et _strupr/_strlwr du runtime"),
    ("008d9b9a", "ffffffff", "genere", "funclets",
     "Unwind@008d9b9a et la suite : destructeurs d'objets statiques et funclets de déroulement que le compilateur pose en fin de .text"),
]

LIB_LUA_DOSSIER = os.path.join(RACINE, "tiers/lua-5.0.2/src")
NOMS_CRT = re.compile(r"^(_|`|~|FID_conflict|EH4|Catch_All@|entry$|swap$|shortsort$|vscan_fn|strtoxl|write_|fast|check_managed|terminate$|unexpected$|siglookup|setSB|getSystemCP|parse_cmdline|x_ismbbtype|findenv|copy_environ|CallUnexpected|CallCatchBlock|CatchIt|FindHandler|IsInExceptionSpec|exception$|operator==$|vcomp|TranslatorGuardHandler)")
IMPORTS = re.compile(r"^(D3DX|Ordinal_|DirectDrawCreateEx$|DirectInput8Create$|RtlUnwind$)")
MOTIF_ADR = re.compile(r"(?:FUN_|0x)([0-9a-fA-F]{6,8})\b")
# La table des adresses d'import (IAT) : tous les sauts « ff 25 » des fonctions
# nommées par Ghidra d'après un import (D3DX…, Ordinal_…, RtlUnwind) y pointent
# (relevé du 21.12.2026 : 008fc024 à 008fc34c). Quatre autres sauts « ff 25 »
# passent par des pointeurs de .data (bc74ec…) : ce ne sont pas des imports.
IAT = (int("008fc000", 16), int("008fd000", 16))
# L'allocateur global du jeu (operator new / delete remplacés) : Gamebryo et
# TinyXML l'appellent, il reste au jeu.
ALLOCATEUR = ("GameMalloc", "operator_delete")
# Messages d'erreur de la STL de Visual C++ et des en-têtes de Gamebryo : une
# fonction de la plage du jeu qui les cite est un inline de ces en-têtes.
CHAINES_STL = re.compile(r"^(vector<T> too long|string too long|invalid string position|invalid vector<T> subscript|map/set<T> too long|deque<T> too long|list<T> too long|bad allocation|invalid map/set<T> iterator)$")
CHAINES_NI = re.compile(r"^Ni[A-Z]\w*::\w+>")
LITTERAL = re.compile(r'"((?:[^"\\]|\\.){4,})"')


def nu(t):
    """Retire tout préfixe d'adresse d'un texte de preuve."""
    return MOTIF_ADR.sub(lambda m: m.group(1).lower().zfill(8), t).replace("\t", " ").replace("\n", " ")


def plage(a):
    for p in PLAGES:
        if p[0] <= a < p[1]:
            return p
    return PLAGES[0]


def famille(nom, bases):
    tout = [nom] + bases
    if any(n.startswith("std::") or n == "type_info" for n in tout):
        return "crt"
    if any(n.startswith("TiXml") for n in tout):
        return "tinyxml"
    if nom.startswith("Ni") or "VNi" in nom or "PAVNi" in nom or "?$Ni" in nom:
        return "ni"
    if any(b.startswith("Ni") for b in bases):
        return "bully-ni"   # classe du jeu dérivée d'une classe Gamebryo
    return "bully"


def charger():
    db = sqlite3.connect(os.path.join(RACINE, "export/index.sqlite"))
    fs = db.execute("SELECT adresse, nom, taille, code FROM fonctions ORDER BY adresse").fetchall()
    appels = collections.defaultdict(set)
    appelants = collections.defaultdict(set)
    for de, vers in db.execute("SELECT de, vers FROM appels"):
        if not vers.startswith("EXTERNAL") and de != vers:
            appels[de].add(vers)
            appelants[vers].add(de)
    return fs, appels, appelants


def octets_debut():
    """Premiers octets de chaque début de fonction, relus dans build/bully.asm."""
    r = {}
    motif = re.compile(r"^\s*([0-9a-f]+):\t([0-9a-f ]+)\t")
    with open(os.path.join(RACINE, "build/bully.asm"), errors="ignore") as fh:
        for l in fh:
            m = motif.match(l)
            if m:
                a = m.group(1).zfill(8)
                if a not in r:
                    r[a] = m.group(2).strip()
    return r


def chaines_lua():
    s = set()
    for p in glob.glob(os.path.join(LIB_LUA_DOSSIER, "**/*.c"), recursive=True):
        s |= {x for x in LITTERAL.findall(open(p, errors="ignore").read()) if len(x) >= 5}
    return s


def recreees(adresses):
    """Même règle que tools/avancement.py : adresse citée dans src/ hors squelettes."""
    motif = re.compile(r"(?:FUN_|0x)([0-9a-fA-F]{6,8})\b")
    r = set()
    for c in glob.glob(os.path.join(RACINE, "src/**/*"), recursive=True):
        if c.endswith((".cpp", ".h")) and "/squelettes/" not in c:
            r |= {m.group(1).lower().zfill(8) for m in motif.finditer(open(c, errors="ignore").read())}
    return r & adresses


def classer():
    fs, appels, appelants = charger()
    adresses = {a for a, _, _, _ in fs}
    taille = {a: t for a, _, t, _ in fs}
    zone = {a: plage(a) for a in adresses}
    octets = octets_debut()
    lua_s = chaines_lua()
    api = {}
    for l in open(os.path.join(RACINE, "docs/api-lua-tables.tsv")).read().split("\n")[1:]:
        p = l.split("\t")
        if len(p) >= 2:
            api[p[1]] = p[0]
    nommees = {}
    for l in open(os.path.join(RACINE, "docs/fonctions-nommees.tsv")).read().split("\n")[1:]:
        p = l.split("\t")
        if len(p) >= 2:
            nommees[p[0]] = p[1]
    classes = collections.defaultdict(set)
    for x in json.load(open(RTTI)):
        fam = famille(x["nom"], x["bases"])
        for s in x["slots"]:
            classes[s[4:].lower()].add((fam, x["nom"]))
    rec = recreees(adresses)

    # Catégorie de départ : celle de la plage. Dans la plage du jeu, une fonction
    # qui ne construit ou ne détruit que des classes Gamebryo, de la STL ou de
    # TinyXML est un inline de leurs en-têtes, compilé dans un objet du jeu.
    depart = {}
    for a, nom, t, code in fs:
        z = zone[a]
        depart[a] = (z[2], z[3], None)
        if z[3] != "bully":
            continue
        vt = {v.strip() for v in re.findall(r"([\w:<>,?$ ]+?)::vftable", code)}
        # La vtable doit être posée sur l'objet reçu (constructeur ou destructeur
        # de la classe elle-même), pas sur un objet que la fonction alloue.
        if not re.search(r"\*(?:\([^)]*\))?param_1 = [\w:<>,?$ ]+::vftable", code):
            vt = set()
        fam = set()
        for v in vt:
            if v.startswith("std::"):
                fam.add("crt-msvc")
            elif v.startswith("TiXml"):
                fam.add("tinyxml")
            elif v.startswith("Ni") or v.startswith("NiT"):
                fam.add("gamebryo-2.3")
            else:
                fam.add("bully")
        lits = [x for x in LITTERAL.findall(code) if re.search(r"[A-Za-z]{3}", x)]
        if any(not CHAINES_STL.match(x) and not CHAINES_NI.match(x) for x in lits):
            fam.add("bully")
        elif lits and all(CHAINES_STL.match(x) for x in lits):
            fam = {"crt-msvc"}
            vt = vt or {"cite « %s »" % lits[0]}
        elif lits and all(CHAINES_NI.match(x) for x in lits):
            fam = {"gamebryo-2.3"}
            vt = vt or {"cite « %s »" % lits[0][:40]}
        if len(fam) == 1 and "bully" not in fam:
            lib = fam.pop()
            depart[a] = ("sans-source" if lib == "gamebryo-2.3" else "source-public", lib,
                         "inline des en-têtes : " + (sorted(vt)[0][:60] if sorted(vt)[0].startswith("cite") else "pose la vtable de " + sorted(vt)[0][:60]))

    # Fonctions du jeu appelées depuis les bibliothèques : allocateur global,
    # fonctions repliées par l'éditeur de liens (/OPT:ICF). Ce sont des appels
    # attendus, pas une contradiction.
    depuis_lib = collections.Counter()
    for a in adresses:
        if depart[a][1] != "bully":
            for v in appels[a]:
                if v in zone and depart[v][1] == "bully":
                    depuis_lib[v] += 1
    infra = {v for v, n in depuis_lib.items() if n >= 3 or taille.get(v, 99) <= 16}

    def evaluer(a, nom, t, code, cat, lib, carte):
        preuves, contre = [], []
        cls = classes.get(a, set())
        fams = {f for f, _ in cls}
        lits = [x for x in LITTERAL.findall(code) if not x.startswith((");", "\\n"))]
        prem = octets.get(a, "")
        if t == 6 and prem.startswith("ff 25") and IAT[0] <= int("".join(prem.split()[5:1:-1]), 16) < IAT[1]:
            return ("genere", "stub-import", "saut indirect vers l'IAT (ff 25)" + (", nom " + nom if not nom.startswith("FUN_") else ""), "sûr")
        if carte[a][2]:
            preuves.append(carte[a][2])
        if nom.startswith("lua_") or a in api:
            (preuves if lib == "bully" else contre).append("liaison Lua " + (api.get(a) or nom[4:]))
        if a in nommees and NOMS_CRT.match(nommees[a]):
            (preuves if lib == "crt-msvc" else contre).append("nommée par le dépôt " + nommees[a] + " (runtime C)")
        elif a in nommees:
            (preuves if lib == "bully" else contre).append("nommée par le dépôt " + nommees[a])
        elif not nom.startswith(("FUN_", "thunk_", "lua_", "Catch@", "Unwind@")):
            if NOMS_CRT.match(nom):
                if lib == "crt-msvc":
                    preuves.append("nom de bibliothèque (Ghidra) " + nom)
                elif nom.startswith("`vector") or nom.startswith("`eh vector"):
                    cat, lib = "source-public", "crt-msvc"
                    preuves.append("aide du compilateur " + nom + " (runtime C++)")
                else:
                    preuves.append("nom générique " + nom + " (rendu au code de sa plage)")
            elif IMPORTS.match(nom):
                preuves.append("nom d'import " + nom)
            elif lib == "bully":
                preuves.append("nom du jeu " + nom)
            else:
                contre.append("nom du jeu " + nom)
        if nom.startswith(("Catch@", "Unwind@", "Catch_All@")):
            preuves.append("funclet " + nom.split("@")[0] + " de sa plage")
        if cls:
            noms = sorted(n for _, n in cls)
            court = ", ".join(noms[:2]) + (" +%d" % (len(noms) - 2) if len(noms) > 2 else "")
            if lib == "bully":
                if fams & {"bully", "bully-ni"}:
                    preuves.append("vtable " + court)
                elif t > 16:
                    contre.append("vtable " + court)
            elif lib == "gamebryo-2.3":
                if fams & {"ni", "bully-ni"}:
                    preuves.append("vtable " + court + (" (slot hérité)" if "ni" not in fams else ""))
                elif t > 16 and fams & {"bully"}:
                    contre.append("vtable " + court)
            elif lib == "tinyxml" and "tinyxml" in fams:
                preuves.append("vtable " + court)
            elif lib == "crt-msvc" and "crt" in fams:
                preuves.append("vtable " + court)
            elif t > 16 and fams & {"bully"}:
                contre.append("vtable " + court)
        if lits:
            if lib == "lua-5.0.2":
                l = [x for x in lits if x in lua_s]
                if l:
                    preuves.append("chaîne de Lua « %s »" % l[0][:50])
            elif lib == "gamebryo-2.3":
                l = [x for x in lits if re.search(r"Ni[A-Z]|Gamebryo|GAMEBRYO|D3D|DXGI|KFM|Shader|shader", x)]
                if l:
                    preuves.append("chaîne de Gamebryo « %s »" % l[0][:50])
            elif lib == "tinyxml":
                l = [x for x in lits if re.search(r"<|&#|CDATA|UTF", x)]
                if l:
                    preuves.append("chaîne XML « %s »" % l[0][:40])
            elif lib == "bully":
                l = [x for x in lits if x not in lua_s and re.search(r"[A-Za-z]{3}", x)]
                if l:
                    preuves.append("chaîne du jeu « %s »" % l[0][:50])
        if lib == "bully":
            m = re.search(r"\*(?:\([^)]*\))?param_1 = ([A-Za-z_]\w*)::vftable", code)
            if m and not m.group(1).startswith(("Ni", "std", "TiXml")):
                preuves.append("pose la vtable de %s (classe du jeu)" % m.group(1))
        if a in rec and lib == "bully":
            preuves.append("recréée dans src/")
        # Le graphe d'appels (hors allocateur et fonctions repliées).
        if lib != "bully":
            # Lua et le runtime C appellent le jeu par des crochets prévus
            # (l_realloc, WinMain) : ce n'est pas une contradiction.
            vers_jeu = [] if lib in ("lua-5.0.2", "crt-msvc", "funclets") else \
                [v for v in appels[a] if v in carte and carte[v][1] == "bully" and v not in infra]
            if vers_jeu:
                contre.append("appelle le jeu (%s)" % " ".join(sorted(vers_jeu)[:3]))
        else:
            des_lib = {carte[v][1] for v in appelants[a] if v in carte and carte[v][1] in ("gamebryo-2.3", "tinyxml")}
            if des_lib and t > 16 and nom not in ALLOCATEUR:
                contre.append("appelée par %s" % " ".join(sorted(des_lib)))
        if contre and preuves:
            return ("inconnu", lib, "; ".join(preuves + ["contre : " + c for c in contre]), "inconnu")
        if contre:
            return (cat, lib, "; ".join(["plage seule"] + ["contre : " + c for c in contre]), "faible")
        if preuves:
            return (cat, lib, "; ".join(preuves), "sûr")
        voisins = [v for v in (appels[a] | appelants[a]) if v in carte and v not in infra and carte[v][1] == lib]
        return (cat, lib, "plage seule" + (" (%d voisine(s) d'appel dans la même bibliothèque)" % len(voisins) if voisins else " (aucun appel dans la bibliothèque)"), "probable")

    # Dans la plage du jeu, une méthode qui n'apparaît que dans les tables
    # virtuelles de classes Gamebryo, de la STL ou de TinyXML est un inline de
    # leurs en-têtes.
    for a, n, t, c in fs:
        fams = {f for f, _ in classes.get(a, set())}
        if depart[a][1] == "bully" and fams and t > 16 and not fams & {"bully", "bully-ni"}:
            lib = {"ni": "gamebryo-2.3", "crt": "crt-msvc", "tinyxml": "tinyxml"}[sorted(fams)[0]]
            nom = sorted(x for _, x in classes[a])[0][:60]
            depart[a] = ("sans-source" if lib == "gamebryo-2.3" else "source-public", lib,
                         "inline des en-têtes : méthode de %s seulement" % nom)

    # Puis, jusqu'à stabilité : une fonction de la plage du jeu sans preuve
    # propre, appelée par Gamebryo ou TinyXML, est un inline de leurs en-têtes.
    carte = dict(depart)
    for _ in range(20):
        bouge = 0
        for a, n, t, c in fs:
            if carte[a][1] != "bully":
                continue
            r = evaluer(a, n, t, c, "bully", "bully", carte)
            if r[3] == "faible" and "appelée par" in r[2]:
                libs = sorted({carte[v][1] for v in appelants[a] if carte[v][1] in ("gamebryo-2.3", "tinyxml")})
                carte[a] = ("sans-source" if libs[0] == "gamebryo-2.3" else "source-public", libs[0], None)
                bouge += 1
        if not bouge:
            break
    res = {}
    for a, n, t, c in fs:
        r = evaluer(a, n, t, c, carte[a][0], carte[a][1], carte)
        if carte[a] != depart[a] and r[3] == "probable":
            r = (r[0], r[1], "inline probable des en-têtes : appelée par %s, aucune preuve du jeu" % r[1], "probable")
        res[a] = r
    return fs, res, rec, taille


def ecrire(fs, res, taille):
    with open(os.path.join(RACINE, "docs/classement-fonctions.tsv"), "w") as fh:
        fh.write("adresse\ttaille\tcategorie\tbibliotheque\tconfiance\tpreuve\n")
        for a, _, t, _ in fs:
            cat, lib, pr, niv = res[a]
            fh.write("%s\t%d\t%s\t%s\t%s\t%s\n" % (a, t, cat, lib, niv, nu(pr)))


def comptes(fs, res, rec, taille):
    e = lambda n: "{:,}".format(n).replace(",", " ")
    par = collections.defaultdict(lambda: [0, 0, 0, 0, collections.Counter()])
    for a, _, t, _ in fs:
        cat, lib, _, niv = res[a]
        for k in ((cat, lib), (cat, "*")):
            p = par[k]
            p[0] += 1; p[1] += t
            if a in rec:
                p[2] += 1; p[3] += t
            p[4][niv] += 1
    print("| Catégorie | Bibliothèque | Fonctions | Octets | Recréées | Octets recréés | Restantes | sûr / probable / faible / inconnu |")
    print("|---|---|---:|---:|---:|---:|---:|---|")
    for k in sorted(par):
        p = par[k]
        print("| %s | %s | %s | %s | %s | %s | %s | %d / %d / %d / %d |" % (k[0], k[1], e(p[0]), e(p[1]), e(p[2]), e(p[3]), e(p[0] - p[2]),
              p[4]["sûr"], p[4]["probable"], p[4]["faible"], p[4]["inconnu"]))
    tot = sum(taille.values())
    print("total", len(fs), tot)
    b = par[("bully", "*")]
    bs = [a for a, _, t, _ in fs if res[a][0] == "bully" and res[a][3] == "sûr"]
    print("bully : %d fonctions, %d octets ; recréées %d (%.1f %%), %d octets (%.1f %%)" % (b[0], b[1], b[2], 100 * b[2] / b[0], b[3], 100 * b[3] / b[1]))
    rec_all = len(rec); rec_o = sum(taille[a] for a in rec)
    print("recréées partout : %d, %d octets ; hors bully : %d" % (rec_all, rec_o, len([a for a in rec if res[a][0] != "bully"])))
    print([a for a in sorted(rec) if res[a][0] != "bully"])


def tranches(fs, res, rec):
    bornes = [32, 64, 128, 256, 10 ** 9]
    c = collections.Counter(); o = collections.Counter()
    for a, _, t, _ in fs:
        if res[a][0] == "bully" and a not in rec:
            for b in bornes:
                if t <= b:
                    c[b] += 1; o[b] += t
                    break
    for b in bornes:
        print("≤ %s : %d fonctions, %d octets" % (b if b < 10 ** 9 else "au-delà", c[b], o[b]))


def echantillon(fs, res, n):
    db = sqlite3.connect(os.path.join(RACINE, "export/index.sqlite"))
    rnd = random.Random(GRAINE)
    groupes = collections.defaultdict(list)
    for a, _, t, _ in fs:
        cat, lib, _, niv = res[a]
        groupes[lib if cat != "inconnu" else "inconnu"].append(a)
    code = {a: c for a, _, _, c in fs}
    for g in sorted(groupes):
        if "--groupe" in sys.argv and g != sys.argv[sys.argv.index("--groupe") + 1]:
            continue
        tire = sorted(rnd.sample(groupes[g], min(n, len(groupes[g]))))
        print("=== %s (%d tirées sur %d)" % (g, len(tire), len(groupes[g])))
        for a in tire:
            corps = [l.strip() for l in code[a].split("\n") if l.strip() and l.strip() not in ("{", "}", "return;")
                     and not re.match(r"^(undefined\w*|int|uint|float\w*|char|byte|bool|short|ushort|LONG|code|void) \*?\w+(\[\d+\])?;$", l.strip())]
            print("--", a, res[a][3], nu(res[a][2])[:110])
            print("   ", nu(" ¦ ".join(corps[:6]))[:300])


def sous_systemes(fs, res, rec, limite=64):
    """Rattache chaque fonction de Bully restante à l'ancre la plus proche dans
    l'ordre des adresses : classe racine du RTTI (méthode ou vtable posée),
    liaison Lua, dossier de src/ qui recrée une voisine. Les fichiers objet
    étant posés à la suite, deux ancres voisines d'accord donnent le
    sous-système ; sinon l'ancre qui précède (marqué « ~ »)."""
    racine_de = {}
    for x in json.load(open(RTTI)):
        if famille(x["nom"], x["bases"]) in ("bully", "bully-ni"):
            b = [x["nom"]] + [n for n in x["bases"] if not n.startswith("Ni")
                              and n not in ("NodeSL", "TrackOrCondition", "IArchivable", "IArchivableBin")]
            racine_de[x["nom"]] = b[-1]
    dossier = {}
    for c in glob.glob(os.path.join(RACINE, "src/**/*"), recursive=True):
        if c.endswith((".cpp", ".h")) and "/squelettes/" not in c:
            d = os.path.relpath(c, RACINE).split("/")[1]
            for m in MOTIF_ADR.finditer(open(c, errors="ignore").read()):
                dossier.setdefault(m.group(1).lower().zfill(8), "src/" + d)
    code = {a: c for a, _, _, c in fs}
    ancre = {}
    for a, nom, t, c in fs:
        if res[a][0] != "bully":
            continue
        pr = res[a][2]
        m = re.search(r"(?:vtable|pose la vtable de) ([A-Za-z_]\w*)", pr)
        if m and m.group(1) in racine_de:
            ancre[a] = racine_de[m.group(1)]
        elif "liaison Lua" in pr:
            ancre[a] = "API Lua (liaisons)"
        elif a in dossier and not dossier[a].endswith((".cpp", ".h")):
            ancre[a] = dossier[a]
    ordre = [a for a, _, _, _ in fs if res[a][0] == "bully"]
    idx = {a: i for i, a in enumerate(ordre)}
    prec, suiv, der = {}, {}, None
    for a in ordre:
        if a in ancre:
            der = ancre[a]
        prec[a] = der
    der = None
    for a in reversed(ordre):
        if a in ancre:
            der = ancre[a]
        suiv[a] = der
    tab = collections.defaultdict(lambda: [0, 0, 0])
    for a, _, t, _ in fs:
        if res[a][0] != "bully" or a in rec:
            continue
        lab = ancre.get(a) or (prec[a] if prec[a] == suiv[a] else "~" + str(prec[a]))
        k = lab
        tab[k][2] += 1
        if t <= limite:
            tab[k][0] += 1; tab[k][1] += t
    print("| Sous-système (ancre) | Restantes ≤ %d o | Octets | Restantes en tout |" % limite)
    print("|---|---:|---:|---:|")
    for k, v in sorted(tab.items(), key=lambda x: -x[1][0])[:25]:
        print("| %s | %d | %d | %d |" % (k, v[0], v[1], v[2]))


if __name__ == "__main__":
    fs, res, rec, taille = classer()
    if "--sous-systemes" in sys.argv:
        sous_systemes(fs, res, rec)
    elif "--echantillon" in sys.argv:
        echantillon(fs, res, int(sys.argv[sys.argv.index("--echantillon") + 1]))
    else:
        ecrire(fs, res, taille)
        comptes(fs, res, rec, taille)
        tranches(fs, res, rec)
