// La réponse d'un piéton à la sonde du sol, dans 00481f20 (5 656 octets, ret 8 ; appelée par ProcessCollision 004839c0 et par
// 00483540). Elle est lue à l'assembleur de l'appel de la sonde (0x48294e) à la remise de la référence du contact (0x483156),
// et recréée ici par morceaux, dans l'ordre de l'assembleur. Ce qui précède l'appel (du début de 00481f20 à 0x48294e : la matrice
// locale, la boucle des côtés par 0046c970, la montée du z de la position) n'est lu qu'en partie (docs/suite.md, point 0 d).
// Les fonctions qu'elle appelle passent par `m`.
#pragma once
#include "../objects/Projectiles.h"
#include <cmath>

struct CSolDuPieton {
	typedef CVolProjectile::ContactBalaye Contact;

	// Ce que la réponse lit et écrit du piéton, sous le nom de son offset.
	struct Etat {
		float position[3] = {0, 0, 0};  // la position : la ligne +0x30 de la matrice +0x14 si elle existe, sinon +4, +8, +0xc
		uint8 o1e24 = 0;                // l'octet +0x1e24 (son bit 0 seul est lu ici)
		uint32 o1324 = 0;               // +0x1324 : 1 quand la sonde du sol ne touche rien, 0 sinon
		uint8 o1be = 0;                 // +0x1be : l'octet +0x22 du contact du sol
		float o173c[3] = {0, 0, 0};     // +0x173c, +0x1740, +0x1744 : la normale du contact du sol (+0x1744, lu par le glissement)
		float o174c[3] = {0, 0, 0};     // +0x174c, +0x1750, +0x1754 : son point
		const void *o1758 = nullptr;    // +0x1758 : son entité (une référence, liée et déliée)
		float o175c[3] = {0, 0, 0};     // +0x175c, +0x1760, +0x1764 : la normale du sol gardée (pas sur une pente trop raide)
		uint32 o1768 = 0;               // +0x1768 : le mot +0x1c du contact
		uint8 o176c[4] = {0, 0, 0, 0};  // +0x176c à +0x176f : les octets +0x20 à +0x23 du contact
		float o1770 = 0.0f;             // +0x1770 : sa fraction
	};

	// FUN_008dbf60 (un initialiseur du programme, absent de l'index : non compté ; lu à l'assembleur de 0x8dbf60 à 0x8dbf79, 26 octets) : le réel 0xc2b1a8 reçoit
	// le cosinus (0085ad50) du double 0x90d1e8 (0,3490658700466156 : 20°), arrondi en float. 0,9397 : le seuil d'une pente,
	// lu par la réponse au contact et par le glissement (FUN_0047a130, `seuilJoueur`).
	static float SeuilC2b1a8() { return (float)std::cos(0.3490658700466156); }

	// Le passage de 0x482a22 à 0x482c73 : la réponse au contact, sa première partie (la pose au contact).
	// - La position : la différence (FUN_00414a20, chaque composante arrondie) de la position du piéton (la ligne +0x30 de sa
	//   matrice +0x14, sinon +4) et de la ligne +0x30 de la matrice de la sonde ([esp+0xf0] : le point d'où le balayage part) ;
	//   f = la fraction du contact moins le double 0x90c740 (0,004999999888241291), arrondie en float ; chaque composante de la
	//   différence fois f, arrondie ; la somme avec le départ (FUN_00412850). La position est posée là : la ligne +0x30 de la
	//   matrice +0x14 si elle existe (son quatrième mot reçoit [esp+0x30], non suivi), et dans tous les cas +4, +8, +0xc.
	// - L'octet +0x1be reçoit l'octet +0x22 du contact ; +0x174c le point (+0) ; +0x1758 l'entité (+0xc) quand elle change :
	//   l'ancienne, non nulle, déliée (00465690), la nouvelle posée puis, non nulle, liée (00465680) ; +0x1768 le mot +0x1c ; les
	//   octets +0x176c à +0x176f les octets +0x20 à +0x23 ; +0x1770 la fraction ; +0x173c la normale (+0x10).
	// - La méthode +0x14 de l'entité (« call [edx+0x14] » en 0x482c34, appelée sans tester l'entité : touchée, elle n'est pas
	//   nulle) fausse, ou le réel 0xc2b1a8 strictement sous le z de la normale (fld z, fld 0xc2b1a8, fcompp, test ah,5, jp : le
	//   seuil au-dessus ou égal, ou non ordonné, passe) : +0x175c reçoit la normale. Sinon (une pente de plus de 20° sur une
	//   entité dont la méthode +0x14 est vraie) +0x175c garde l'ancienne.
	// `m` porte : Lier(e), Delier(e) et Methode14(e) (la méthode +0x14 de l'entité : 00828240, faux, pour un CObject).
	template<class M>
	static void PoserAuContact(Etat &moi, const float *matrice, const Contact &c, float seuil, M &m) {
		const float *a = matrice + 12;
		float d[3], v[3];
		for(int i = 0; i < 3; i++) d[i] = (float)((double)moi.position[i] - a[i]);
		const float f = (float)((double)c.fraction - 0.004999999888241291);
		for(int i = 0; i < 3; i++) v[i] = (float)((double)f * d[i]);
		for(int i = 0; i < 3; i++) moi.position[i] = (float)((double)a[i] + v[i]);
		moi.o1be = (uint8)(c.o22 & 0xff);
		for(int i = 0; i < 3; i++) moi.o174c[i] = c.point[i];
		if(c.entite != moi.o1758){
			if(moi.o1758) m.Delier(moi.o1758);
			moi.o1758 = c.entite;
			if(c.entite) m.Lier(c.entite);
		}
		moi.o1768 = c.o1c;
		moi.o176c[0] = (uint8)(c.o20 & 0xff); moi.o176c[1] = (uint8)(c.o20 >> 8);
		moi.o176c[2] = (uint8)(c.o22 & 0xff); moi.o176c[3] = (uint8)(c.o22 >> 8);
		moi.o1770 = c.fraction;
		for(int i = 0; i < 3; i++) moi.o173c[i] = c.normale[i];
		if(!m.Methode14(c.entite) || seuil < c.normale[2])
			for(int i = 0; i < 3; i++) moi.o175c[i] = moi.o173c[i];
	}

	// FUN_004747d0 (la méthode +0x70 de CPed, l'emplacement 28 de la table 0x90d0d4 ; lue à l'assembleur de 0x4747d0 à 0x4747e0,
	// 17 octets) : le réel 0xcf311c ajouté à lui-même (fadd st(0),st), arrondi en float par la pile (fstp, fld [esp]). 0xcf311c
	// vaut 0,35 (écrit en 0x571500 par CTempColModels::Initialise) : 0,7.
	static float Methode70(float cf311c) { return (float)((double)cf311c + cf311c); }

	// Le passage de 0x482953 à 0x482a1c, et celui de 0x4830fc à 0x483128 : ce que 00481f20 fait de ce que rend la sonde du sol.
	// - La première sonde (0x48294e) : FUN_0047fdb0(matrice, centre, rayon, &contact, 0) (CSondePieton::Sonder, src/peds/Sonde.h).
	//   Touché (« test al,al ; jne 0x482a22 ») : la réponse au contact (plus bas), on rend vrai.
	// - Rien touché, le compte [esp+0x18] nul (« cmp [esp+0x18],0 ; jne 0x4830fc » ; il monte de 1 en 0x482735 à chaque passe de
	//   la boucle d'avant qui touche par 0046c970, et il est remis à 0 en 0x4827de quand elle pose la position ; supposé : les
	//   passes qui ont touché un côté sans se poser) et FUN_00476c20 fausse (SauteOuGrimpe, src/peds/Nage.h) : une seconde sonde
	//   (0x482a15). Le z de la position de la matrice (son +0x38) monte de la méthode +0x70 du piéton (FUN_004747d0) fois le double
	//   0x90cee0 (1,100000023841858), la somme faite sur la pile x87 puis arrondie en float (fmul, fadd, fstp) ; x, y et le
	//   quatrième mot sont recopiés tels quels. Puis FUN_0047fdb0(matrice, centre, rayon, &contact, 1) : avec arg5 levé (« push
	//   0x1 » en 0x4829a5), sans les secteurs (FUN_0047af60), et par les listes, les rangs 0 et 1 seulement. Le centre et le rayon
	//   sont ceux de la première sonde ([esp+0x138] et [esp+0x10], non recalculés) ; le contact n'est pas remis à FLT_MAX entre
	//   les deux. Touché (« test al,al ; je 0x4830fc ») : la réponse au contact, avec la matrice montée.
	// - Ni l'une ni l'autre (0x4830fc) : +0x1324 reçoit 1 (le « mov » de 0x483103 suit le « test BYTE PTR [esi+0x1e24],0x1 » et
	//   ne touche pas aux drapeaux : +0x1324 est posé dans les deux cas) ; le bit 0 de +0x1e24 baissé, le z de la position (la
	//   ligne +0x30 de la matrice +0x14 si elle existe, sinon +0xc) reprend [esp+0x180] : le z de la matrice que la fonction a
	//   copiée en entrant (008b5f90 puis FUN_004128c0 vers [esp+0x148] en 0x482100 ; sa ligne +0x30 est en [esp+0x178]).
	//   On rend faux.
	// `m` porte : Sonder(matrice, centre, rayon, &contact, arg5) (FUN_0047fdb0), SauteOuGrimpe() (FUN_00476c20) et Methode70() (la
	// méthode +0x70 du piéton).
	template<class M>
	static bool SondeDuSol(Etat &moi, float *matrice, const float *centre, float rayon, Contact *contact, uint32 compte, float zEntree, M &m) {
		if(m.Sonder(matrice, centre, rayon, contact, false)) return true;
		if(compte == 0 && !m.SauteOuGrimpe()){
			matrice[14] = (float)((double)m.Methode70() * 1.100000023841858 + matrice[14]);
			if(m.Sonder(matrice, centre, rayon, contact, true)) return true;
		}
		moi.o1324 = 1;
		if(!(moi.o1e24 & 1)) moi.position[2] = zEntree;
		return false;
	}
};
