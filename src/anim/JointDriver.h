#pragma once

#include <cmath>

// JointDriver (JointDriverTrack, table 0x930f40, dérivée d'AnimationTrack) : une piste qui tient une articulation d'une
// entité par rapport à une articulation d'une autre, par une animation de MOT_CTRL.agr (« motion controller »). Les prises
// en posent sur chaque nœud Give (Grapples.cat, GrappleLoco.cat) : « JointDriver MOTIONCONTROLLERS\07Y180ROT, 88=0,
// 92='dummy', 96=1, 100='dummy' » tient le « dummy » du partenaire par rapport au « dummy » du piéton, les suivantes
// (88=1, 92='GrappleAnchor', 96=0, 100='Right Hand') ses mains sur le partenaire.
//
// Le lancement, 00612b00 (lu à l'assembleur, de 0x612b0f à 0x612d9e ; non recréé : seul son choix des entités l'est) :
// - FUN_0060b1c0(le piéton, son partenaire de prise +0x155c) choisit les deux entités ; faux : la piste rend faux (0x612b34) ;
// - avec une entité contrainte (+0x6c) : un JointConstraint de 0x80 octets (00730670, 00733170), compté ; ses deux fondus
//   (les emplacements +0x30 et +0x38 de sa table) sont les réels +0x34 et +0x38 de la piste, ou 00607640 pour un réel
//   négatif ; son octet +0x7c est l'octet +0x68 de la piste ; sans modèle (+0x94 de son +0x2c nul), il est rendu ;
// - FUN_00612360, le lancement d'AnimationTrack, dont le résultat est rendu ;
// - l'articulation « ROOT » (la chaîne 0x90b8f4, hachée par 00576d80) du squelette du JointConstraint (00465430) ; absente,
//   il est rendu ; l'articulation contrainte est celle du nom +0x64 dans le squelette de l'entité contrainte (004a6a60 sur
//   le +0x94 de son +0x114 ; son rang en +8), ou 1 ; 0072ed00 attache le JointConstraint à ce rang sur le +0x2ec de
//   l'entité contrainte, dont l'octet +0x1624 passe à 1 (et l'octet +0x70 de la piste) ; l'emplacement +0x1c du
//   JointConstraint reçoit ce que 00473380 rend pour l'entité contrainte ;
// - avec une entité de référence (+0x78) : son articulation du nom +0x5c (00576d80 puis 00465430 sur le +0x94 de son
//   +0x114) est donnée avec le « ROOT » du JointConstraint à 006c1f10 (sur 0x20c4910) ; sans modèle ni squelette, le point
//   de ce nom sur l'entité (FUN_00467c30) passe par 00412920.
// MOT_CTRL.agr le confirme : ses animations ont deux os, le premier à l'origine sans rotation (« ROOT », posé sur
// l'articulation de référence), le second à la place de l'articulation contrainte (07Y180ROT : (0 ; 0,7 ; 0), tourné d'un
// demi-tour autour de z ; GPUSH : (0,02 ; 0,65 ; 0), le même demi-tour).
// Non lus : le JointConstraint lui-même (table 0x94d28c), 006c1f10, 0072ed00, 00412920, 004a6a60, 00465430.
//
// E : une entité, avec `tenue` (le mot +0xe4, que la piste lève sur l'entité de référence).
template<class E>
struct CJointDriver {
	int32 modeReference = 0;       // +0x58 (88) : 0 le piéton, 1 son partenaire de prise, 2 et 3 une autre entité, 4 aucune
	int32 modeContraint = 0;       // +0x60 (96) : 0 le piéton, 1 son partenaire de prise
	bool tenueAvant = false;       // +0x71 : le mot +0xe4 de l'entité de référence n'était pas nul avant la piste
	E *reference = nil;            // +0x78
	E *contraint = nil;            // +0x6c

	// FUN_0060b1c0(piéton, partenaire) (thiscall, de 0x60b1c0 à 0x60b2aa, la table de sauts 0x60b2b0 à cinq entrées) : sans
	// piéton, faux sans rien toucher. Les deux entités remises à nil, puis par +0x58 : 0, le piéton ; 1, le partenaire (sans
	// lui : échec) ; 2, `tenu` (le +0x1554 du piéton, sinon son +0x430 ; aucun : échec) ; 3, `deLArme` (004eaa60 sur ce que
	// rend la méthode +0x40 du piéton ; nil : échec) ; 4, aucune, et c'est réussi ; au-delà, échec. L'entité de référence
	// garde dans +0x71 si son mot +0xe4 était levé, et il passe à 1. Puis, réussi ou non, l'entité contrainte par +0x60 : 0 le
	// piéton, 1 le partenaire s'il y en a un, sinon aucune. Rend la réussite du premier choix.
	bool Choisir(E *pieton, E *partenaire, E *tenu = nil, E *deLArme = nil){
		if(pieton == nil) return false;
		bool reussi = false;
		reference = nil; contraint = nil;
		E *r = nil;
		switch(modeReference){
		case 0: r = pieton; reussi = true; break;
		case 1: r = partenaire; reussi = r != nil; break;
		case 2: r = tenu; reussi = r != nil; break;
		case 3: r = deLArme; reussi = r != nil; break;
		case 4: reussi = true; break;
		default: break;
		}
		if(r){
			tenueAvant = r->tenue != 0;
			r->tenue = 1;
			reference = r;
		}
		if(modeContraint == 0) contraint = pieton;
		else if(modeContraint == 1 && partenaire) contraint = partenaire;
		return reussi;
	}

	// FUN_0060b2d0, la fin de la piste (de 0x60b2d0 à 0x60b33a, la table de sauts 0x60b36c à quatre entrées) : le mot +0xe4
	// de l'entité de référence, retrouvée comme au lancement (le piéton, son partenaire +0x155c, `tenu`, `deLArme`), reprend
	// l'octet +0x71. Puis (0x60b33a à 0x60b365) le JointConstraint reçoit 3 par l'emplacement +0x50 de sa table, il est
	// rendu, et 0060af80 (la fin d'AnimationTrack) finit : non recréés ici.
	void Rendre(E *pieton, E *partenaire, E *tenu = nil, E *deLArme = nil) const {
		E *r = nil;
		switch(modeReference){
		case 0: r = pieton; break;
		case 1: r = partenaire; break;
		case 2: r = tenu; break;
		case 3: r = deLArme; break;
		default: break;
		}
		if(r) r->tenue = tenueAvant ? 1 : 0;
	}
};

// La place d'un piéton contraint par son « dummy » au « dummy » d'un autre. Supposé (le JointConstraint n'est pas lu) : le
// « dummy » d'un piéton est sa place et son cap ; le second os de l'animation de MOT_CTRL.agr (position p, quaternion
// w, x, y, z) est dans le repère du piéton de référence, y vers l'avant (cos cap, sin cap) et x vers la droite
// (sin cap, −cos cap) ; seule la rotation autour de z tourne le cap. Les caps en degrés.
inline void
JointDriverPlaceDummy(float refX, float refY, float refCap, float px, float py, const float q[4], float *x, float *y, float *cap)
{
	const float kPi = 3.14159265f;
	float a = refCap * kPi / 180.0f, c = cosf(a), s = sinf(a);
	*x = refX + s * px + c * py;
	*y = refY - c * px + s * py;
	float tour = 2.0f * atan2f(q[3], q[0]) * 180.0f / kPi;
	float r = refCap + tour;
	while(r > 180.0f) r -= 360.0f;
	while(r <= -180.0f) r += 360.0f;
	*cap = r;
}
