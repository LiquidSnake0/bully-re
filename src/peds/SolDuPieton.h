// La réponse d'un piéton à la sonde du sol, dans 00481f20 (5 656 octets, ret 8 ; appelée par ProcessCollision 004839c0 et par
// 00483540). Elle est lue à l'assembleur de l'appel de la sonde (0x48294e) à la remise de la référence du contact (0x483156),
// et recréée ici par morceaux, dans l'ordre de l'assembleur. Ce qui précède l'appel (du début de 00481f20 à 0x48294e : la matrice
// locale, la boucle des côtés par 0046c970, la montée du z de la position) n'est lu qu'en partie (docs/suite.md, point 0 d).
// Les fonctions qu'elle appelle passent par `m`.
#pragma once
#include "../objects/Projectiles.h"

struct CSolDuPieton {
	typedef CVolProjectile::ContactBalaye Contact;

	// Ce que la réponse lit et écrit du piéton, sous le nom de son offset.
	struct Etat {
		float position[3] = {0, 0, 0};  // la position : la ligne +0x30 de la matrice +0x14 si elle existe, sinon +4, +8, +0xc
		uint8 o1e24 = 0;                // l'octet +0x1e24 (son bit 0 seul est lu ici)
		uint32 o1324 = 0;               // +0x1324 : 1 quand la sonde du sol ne touche rien, 0 sinon
	};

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
