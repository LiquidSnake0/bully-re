// Le coup reçu par un piéton : la fin de 0047b810 (CPed, l'emplacement 15 de sa table, 0x3c), ce que fait son contrôleur
// d'actions quand aucun nœud de coup n'est donné.
#pragma once
#include "../core/ActionController.h"
#include "Nage.h"

// La fin de 0047b810, lue à l'assembleur de 0x47c40a à 0x47c56e (atteinte sans nœud de coup donné), sur le composant +0x2e0 :
// - rien si +0x4b8 du composant est nul (0x47c410) ; c'est 0x1b649b4, HitTreeBase (FUN_005f3670, CNoeudsGlobaux::coups) ;
// - de 0x47c41d à 0x47c510 : le relais au partenaire de prise (+0x155c, dont le +0x155c est ce piéton et +0x1348 nul ; les
//   genres du coup 0xbf43e8 et 0xbf4344, le mot +0x466 du composant du partenaire, le réel +0x434), qui rappelle l'emplacement
//   15 (+0x3c) sur le partenaire : non refait ici ;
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
