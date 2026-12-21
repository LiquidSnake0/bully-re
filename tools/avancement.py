#!/usr/bin/env python3
"""Compteur d'avancement : combien des fonctions de bully.exe le dépôt a recréées.

  tools/avancement.py            écrit docs/avancement.md
  tools/avancement.py --court    une ligne, pour le terminal

La liste des fonctions (adresse, taille) vient de l'export Ghidra,
bully-test/export/fonctions.tsv (variable BULLY_FONCTIONS) ; elle reste hors du
dépôt. Une fonction compte :
  - « recréée » si son adresse (0x… ou FUN_…) est citée dans src/ (hors
    src/squelettes, générés depuis le RTTI) : le code qui la refait ou qui
    l'appelle sous son vrai nom ;
  - « comprise » si elle est recréée, ou citée dans docs/, outils/, tools/, ou
    nommée dans docs/fonctions-nommees.tsv.
Une adresse qui n'est pas un début de fonction (une donnée, une constante) ne
compte pas. Le dénominateur affiché en premier est le code propre à Bully
(catégorie « bully » de docs/classement-fonctions.tsv, voir docs/classement.md) :
le moteur Gamebryo, Lua, TinyXML et le runtime C ne se recréent pas à la main.
Le compte sur l'exe entier reste donné à côté. Le pourcentage pondéré par la taille dit mieux l'effort : une
fonction de 20 octets ne vaut pas une boucle de jeu de 5 000.
"""
import glob, os, re, sys, datetime

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONCTIONS = os.environ.get("BULLY_FONCTIONS", os.path.expanduser("~/Documents/bully-test/export/fonctions.tsv"))
MOTIF = re.compile(r"(?:FUN_|0x)([0-9a-fA-F]{6,8})\b")


def fonctions():
    f = {}
    with open(FONCTIONS) as fh:
        next(fh)
        for l in fh:
            p = l.rstrip("\n").split("\t")
            if len(p) >= 2:
                f[int(p[0], 16)] = int(p[1])
    return f


def du_jeu(f):
    """Les fonctions classées « bully » : le code du jeu et du portage PC."""
    with open("docs/classement-fonctions.tsv") as fh:
        next(fh)
        return {int(p[0], 16) for p in (l.split("\t") for l in fh) if len(p) > 2 and p[2] == "bully"} & f.keys()


def citees(chemins, f):
    par_fichier, toutes = {}, set()
    for c in chemins:
        s = {int(m.group(1), 16) for m in MOTIF.finditer(open(c, errors="ignore").read())} & f.keys()
        if s:
            par_fichier[os.path.relpath(c, RACINE)] = s
            toutes |= s
    return toutes, par_fichier


def main():
    os.chdir(RACINE)
    if not os.path.exists(FONCTIONS):
        sys.exit("liste des fonctions introuvable : " + FONCTIONS + " (BULLY_FONCTIONS)")
    f = fonctions()
    total_n, total_o = len(f), sum(f.values())
    src = [c for c in glob.glob("src/**/*", recursive=True) if c.endswith((".cpp", ".h")) and "/squelettes/" not in c]
    rec, par_fichier = citees(src, f)
    doc, _ = citees(glob.glob("docs/*") + glob.glob("outils/*") + glob.glob("tools/*.py"), f)
    nom = set()
    with open("docs/fonctions-nommees.tsv") as fh:
        next(fh)
        nom = {int(l.split("\t")[0], 16) for l in fh if l.strip()} & f.keys()
    comp = rec | doc | nom
    jeu = du_jeu(f)
    rec_j, comp_j = rec & jeu, comp & jeu
    o = lambda s: sum(f[a] for a in s)
    jeu_o = o(jeu)
    pc = lambda a, b: 100.0 * a / b
    v = lambda x: ("%.1f" % x).replace(".", ",")
    e = lambda n: "{:,}".format(n).replace(",", "\u202f")
    if "--court" in sys.argv:
        print("bully-re : code du jeu %d / %s fonctions recréées (%s %%, %s %% du code) ; exe entier %d / %s (%s %%, %s %% du code) ; %d comprises (%s %% de l'exe)"
              % (len(rec_j), e(len(jeu)), v(pc(len(rec_j), len(jeu))), v(pc(o(rec_j), jeu_o)),
                 len(rec), e(total_n), v(pc(len(rec), total_n)), v(pc(o(rec), total_o)), len(comp), v(pc(o(comp), total_o))))
        return
    sous = {}
    for c, s in par_fichier.items():
        d = c.split("/")[1] if c.count("/") > 1 else c[4:]
        sous.setdefault(d, set()).update(s)
    lignes = [
        "# Avancement",
        "",
        "Combien des fonctions de `bully.exe` le dépôt a recréées. Généré par",
        "`tools/avancement.py` (mis à jour à chaque commit) ; méthode dans l'en-tête du script.",
        "",
        "## Sur le code du jeu",
        "",
        "Le code propre à Bully (jeu et portage PC), sans le moteur Gamebryo, Lua, TinyXML ni le",
        "runtime C, qui ne se recréent pas à la main : le tri est dans [classement.md](classement.md).",
        "",
        "| | Fonctions | % du nombre | Octets de code | % du code |",
        "|---|---:|---:|---:|---:|",
        "| **Recréées** (citées dans `src/`) | %s | %s %% | %s | **%s %%** |" % (e(len(rec_j)), v(pc(len(rec_j), len(jeu))), e(o(rec_j)), v(pc(o(rec_j), jeu_o))),
        "| Comprises (code, docs, outils, noms) | %s | %s %% | %s | %s %% |" % (e(len(comp_j)), v(pc(len(comp_j), len(jeu))), e(o(comp_j)), v(pc(o(comp_j), jeu_o))),
        "| Total du code du jeu | %s | 100 %% | %s | 100 %% |" % (e(len(jeu)), e(jeu_o)),
        "",
        "## Sur l'exe entier",
        "",
        "| | Fonctions | % du nombre | Octets de code | % du code |",
        "|---|---:|---:|---:|---:|",
        "| **Recréées** (citées dans `src/`) | %s | %s %% | %s | **%s %%** |" % (e(len(rec)), v(pc(len(rec), total_n)), e(o(rec)), v(pc(o(rec), total_o))),
        "| Comprises (code, docs, outils, noms) | %s | %s %% | %s | %s %% |" % (e(len(comp)), v(pc(len(comp), total_n)), e(o(comp)), v(pc(o(comp), total_o))),
        "| Total de l'exe | %s | 100 %% | %s | 100 %% |" % (e(total_n), e(total_o)),
        "",
        "## Par sous-système (fonctions citées dans `src/`)",
        "",
        "| Dossier | Fonctions | Octets |",
        "|---|---:|---:|",
    ]
    for d, s in sorted(sous.items(), key=lambda x: -o(x[1])):
        lignes.append("| `src/%s` | %d | %s |" % (d, len(s), e(o(s))))
    lignes += ["", "Relevé du %s." % datetime.date.today().strftime("%d.%m.%Y"), ""]
    open("docs/avancement.md", "w").write("\n".join(lignes))
    # Les chiffres repris en tête des deux README.
    for fichier, motif, texte in (
        ("README.fr.md", r"\*\*[0-9,]+ % du code du jeu recréé\*\* \([0-9]+ fonctions sur [0-9 \u202f]+\), soit [0-9,]+ % de `bully.exe` entier \([0-9]+ sur [0-9 \u202f]+\) ; [0-9,]+ % de l'exe compris",
         "**%s %% du code du jeu recréé** (%d fonctions sur %s), soit %s %% de `bully.exe` entier (%d sur %s) ; %s %% de l'exe compris"
         % (v(pc(o(rec_j), jeu_o)), len(rec_j), e(len(jeu)), v(pc(o(rec), total_o)), len(rec), e(total_n), v(pc(o(comp), total_o)))),
        ("README.md", r"\*\*[0-9.]+ % of the game's own code recreated\*\* \([0-9]+ of [0-9,]+ functions\), or [0-9.]+ % of the whole `bully.exe` \([0-9]+ of [0-9,]+\); [0-9.]+ % of the exe",
         "**%.1f %% of the game's own code recreated** (%d of %s functions), or %.1f %% of the whole `bully.exe` (%d of %s); %.1f %% of the exe"
         % (pc(o(rec_j), jeu_o), len(rec_j), "{:,}".format(len(jeu)), pc(o(rec), total_o), len(rec), "{:,}".format(total_n), pc(o(comp), total_o)))):
        t = open(fichier).read()
        n = re.sub(motif, lambda m: texte, t)
        if n != t:
            open(fichier, "w").write(n)
    print("docs/avancement.md : %d recréées sur le code du jeu (%s %% du code), %d sur l'exe (%s %%), %d comprises"
          % (len(rec_j), v(pc(o(rec_j), jeu_o)), len(rec), v(pc(o(rec), total_o)), len(comp)))


if __name__ == "__main__":
    main()
