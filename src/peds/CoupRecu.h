// Le coup reçu par un piéton : la fin de 0047b810 (CPed, l'emplacement 15 de sa table, 0x3c), ce que fait son contrôleur
// d'actions quand aucun nœud de coup n'est donné.
#pragma once
#include "../core/ActionController.h"
#include "Nage.h"

// La fin de 0047b810, lue à l'assembleur de 0x47c40a à 0x47c56e (atteinte sans nœud de coup donné), sur le composant +0x2e0 :
// - rien si +0x4b8 du composant est nul (0x47c410) ; c'est 0x1b649b4, HitTreeBase (FUN_005f3670, CNoeudsGlobaux::coups) ;
// - de 0x47c41d à 0x47c510 : le relais au partenaire de prise, RelaisAuPartenaire ci-dessous ;
// - sans nœud joué (+0x268, 0x47c516) : la méthode +0x4c de l'arbre +0x4b0 sur le contexte +0x300 (la descente jugée), dont le
//   nœud rendu est joué par FUN_005f4490 sur le contrôleur (+0x258) : CActionController::Poser ;
// - puis la méthode +0x4c de +0x4b8 (HitTreeBase) sur le même contexte (0x47c53f à 0x47c556) : non nul, ses pistes rejoignent
//   le nœud joué par FUN_005f4960 (CActionController::AjouterPistes). Le nœud joué ne change pas : c'est une Opportunity de
//   ces pistes (DEFAULT/DEFAULT, « ../../../../ » vers HitTree, priorité 10) qui mène le piéton dans HitTree, et une parade
//   (Defence/…/BlockHits, priorité 20) l'emporte sur elle.
// Rend le nœud de HitTreeBase dont les pistes ont été ajoutées (nil sinon) ; *pose, s'il est donné, le nœud posé faute de nœud
// joué (nil si aucun).
inline const CActionNode *
DescendreCoupRecu(const CActionBank &b, CActionController &c, const CNoeudsGlobaux &g, const CJugeAction &juge, float t,
                  const CActionNode **pose = nil)
{
	if(pose) *pose = nil;
	if(g.coups == nil) return nil;
	if(c.joue == nil && c.arbre){
		c.Poser(b, c.arbre, juge, t);
		if(pose) *pose = c.joue;
	}
	const CActionNode *m = b.Choisir(g.coups, juge);
	if(m) c.AjouterPistes(b, m, t, &juge);
	return m;
}

// Le relais au partenaire de prise : 0047b810 lue à l'assembleur de 0x47c41d à 0x47c510 (le cadre : 0x38 octets et quatre registres
// poussés, le n-ième argument en [esp+0x48+4n] ; ret 0x48, dix-huit arguments). Le partenaire P est le +0x155c du piéton frappé
// (rien sans lui) ; il faut que le +0x155c de P soit ce piéton et que le mot +0x1348 de P soit nul (0x47c437). Puis :
// - avec l'octet +0x43c du composant du frappé (le 10e argument, [esp+0x70], posé en 0x47be1b) et l'arme du coup (le 4e
//   argument, [esp+0x58]) égale à 0xbf43e8, ou l'arme égale à 0xbf4344 : relais si le mot +0x466 du composant de P (l'arme du
//   dernier coup qu'il a reçu) en diffère, ou s'il est égal et que le réel +0x434 de P (le temps depuis ce coup, -1 sans coup)
//   est strictement positif (fcomp avec 0, « test ah,5 ; jp ») ;
// - sinon : relais si P n'est pas l'attaquant (le 3e argument, [esp+0x54]).
// Les deux armes : la table des noms de modèles (0x613a6c, paires nom puis globale) nomme 0xbf43e8 « bagmrbls » (le sac de
// billes) et 0xbf4344 « Banana ».
// Le relais rappelle l'emplacement 15 (+0x3c) sur P (de 0x47c49c à 0x47c50e) avec les arguments du coup reçu, sauf le 1er (les
// dégâts) à 0 (fldz en 0x47c509), le 3e (l'attaquant) qui devient le piéton frappé (push esi en 0x47c501), le 7e et le 8e à 0
// (0x47c4f0, 0x47c4f2) et le 13e à 1 (0x47c4c7). Il passe avant la descente du frappé (0x47c510).
struct CRelaisCoup {
	int partenaire = -1;               // +0x155c du frappé
	int partenaireDuPartenaire = -1;   // +0x155c de P
	bool partenaireOccupe = false;     // le mot +0x1348 de P non nul
	bool octet43c = false;             // l'octet +0x43c du composant du frappé (le 10e argument)
	int32 arme = -1;                   // le 4e argument
	int32 billes = -1, banane = -1;    // 0xbf43e8 et 0xbf4344
	int32 armePartenaire = -1;         // le mot +0x466 du composant de P
	float depuisPartenaire = -1.0f;    // le réel +0x434 du composant de P
	int attaquant = -1;                // le 3e argument
};
// Rend vrai si le coup reçu par le piéton « frappe » est relayé à son partenaire de prise.
inline bool
RelaisAuPartenaire(int frappe, const CRelaisCoup &r)
{
	if(r.partenaire < 0 || r.partenaireDuPartenaire != frappe || r.partenaireOccupe) return false;
	if((r.octet43c && r.arme == r.billes) || r.arme == r.banane)
		return r.armePartenaire != r.arme || r.depuisPartenaire > 0.0f;
	return r.partenaire != r.attaquant;
}
