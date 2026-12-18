// Un piéton touché par un autre piéton : FUN_0047c980 (méthode d'un CPed, 700 octets, ret 4), que la méthode +0xa4 de CPed
// (FUN_0047ef50, CContactPieton::Tester, src/peds/ContactPieton.h, `m.PietonTouche`) appelle quand son test général a touché une
// entité de genre 3. Lue à l'assembleur de 0x47c980 à 0x47cc3b. Elle décide si le contact compte (les deux piétons « en jeu »,
// leurs modèles, leurs états), puis : le stimulus 0x12, les deux appels de 0047c6d0 (non lue), l'événement 0x12 de 005a47d0 (non
// lue, sur 0xcf4378) et le cri « MaleHitVox » ou « FemaleHitVox » (00595a30 puis 0059b750 sur 0xcf3da0, la banque de sons ;
// l'outil n'a pas le son). Non branchée dans l'outil ; essai dans test_armes.
#pragma once
#include "../common.h"

struct CPietonTouche {
	// Ce qu'elle lit de chacun des deux piétons, sous le nom de son offset.
	struct Pieton {
		const void *id = nullptr;       // le piéton, rendu tel quel à `m`
		uint32 o14d0 = 0;               // +0x14d0
		uint32 o1348 = 0;               // +0x1348 (le partenaire de prise, voir CoupRecu.h)
		int16 modele = -1;              // +0x10e
		bool a1d24 = false;             // +0x1d24 non nul
		int32 o1d24_70 = 0;             // le mot +0x70 de l'objet +0x1d24
		uint32 o14cc = 0;               // +0x14cc
		int32 type = 0;                 // +0x1310 : 0xd pour le joueur
		uint8 o1570 = 0;                // +0x1570
		uint32 o153c = 0;               // +0x153c
		float position[3] = {0, 0, 0};  // la ligne +0x30 de la matrice +0x14, sinon +4
	};
	struct Globales {
		int32 bf42dc = -1;              // le mot 0xbf42dc (le modèle « Rat_Ped »)
		int32 bf42d8 = -1;              // le mot 0xbf42d8
		bool c2c1a0 = false;            // le mot 0xc2c1a0 non nul (le gestionnaire des stimuli)
	};

	// FUN_0047c980(o) (méthode de « moi », lue à l'assembleur) :
	// - Rien si o est nul. A = les +0x14d0 de o et de moi tous deux non nuls.
	// - Six drapeaux, dans cet ordre d'appel : a = 0048f9f0 sur le composant +0xb44 de o (442 octets, non lue ; `m.Composant48f9f0`) ;
	//   b = 004748e0 sur o (`m.Methode4748e0`) ; c = le +0x1348 de o ou de moi non nul ; d = le modèle de o ou de moi égal au mot
	//   0xbf42dc (movsx, cmp sur 32 bits), sinon FUN_00447290 sur o puis sur moi (le chien, CVolProjectile::EstUnChien ; `m.Chien`) ;
	//   e = pour o puis pour moi, +0x1d24 non nul dont le mot +0x70 vaut 3, ou +0x14cc non nul ; f = le modèle de o ou de moi égal au
	//   mot 0xbf42d8. g = o n'est pas le joueur (+0x1310 ≠ 0xd) et son octet +0x1570 vaut 2 ; h = de même pour moi ; k = les +0x153c
	//   de o et de moi tous deux non nuls.
	// - Avec A : k → le ballon ; un seul de a à h → 004853e0 ; aucun → la suite. Sans A : k → le ballon ; sinon 004853e0.
	//   004853e0 : sur le composant +0x2f0 de o (48 octets, non lue ; `m.Methode4853e0`), vrai → la suite, faux → le ballon. Le
	//   ballon : FUN_006838d0 (le ballon prisonnier actif, CVolProjectile::BallonActif ; `m.Ballon`), faux → rien.
	// - La suite. Si le mot 0xc2c1a0 n'est pas nul et que 004a6000(moi, 0x12, -1) (méthode de ce gestionnaire, 70 octets, non lue ;
	//   `m.Stimulus`) rend 0 : 004a6520(0x12, moi, o, 0, −1, −1) (le réel 0x9009ac ; Ghidra la nomme PedCreateStimulus, 349 octets,
	//   non lue ; `m.CreerStimulus`).
	// - L'octet A (l'emplacement de l'argument, réutilisé), cri et femme à 0 ; 0047c6d0(moi, o, &cri, &A, &femme) puis 0047c6d0(o,
	//   moi, &cri, &A, &femme) (cdecl, 676 octets, non lue ; `m.Methode47c6d0`).
	// - A levé : 005a47d0(tampon, x, y, 0, 0x12, 0, 0, 0, 0, -1, 0) sur 0xcf4378 (419 octets, non lue ; `m.Evenement`), x = moi et
	//   y = o si o est le joueur, sinon x = o et y = moi.
	// - Cri levé : le son « FemaleHitVox » (0x90cfe0) si femme, sinon « MaleHitVox » (0x90cfd4), par 00595a30 (`m.Son`), joué par
	//   0059b750(son, position, 2, 0, 0, 0x78, 0, 0, 0, 0, 6, 1, 1,0, 0) (`m.Jouer`) à la position de moi si o est le joueur, sinon
	//   à celle de o.
	template<class M>
	static void Toucher(const Pieton &moi, const Pieton *o, const Globales &g, M &m) {
		if(!o) return;
		bool A = o->o14d0 != 0 && moi.o14d0 != 0;
		bool a = m.Composant48f9f0(o->id);
		bool b = m.Methode4748e0(o->id);
		bool c = o->o1348 != 0 || moi.o1348 != 0;
		bool d = (int32)o->modele == g.bf42dc || (int32)moi.modele == g.bf42dc || m.Chien(o->id) || m.Chien(moi.id);
		bool e = (o->a1d24 && o->o1d24_70 == 3) || o->o14cc != 0 || (moi.a1d24 && moi.o1d24_70 == 3) || moi.o14cc != 0;
		bool f = (int32)o->modele == g.bf42d8 || (int32)moi.modele == g.bf42d8;
		bool gg = o->type != 0xd && o->o1570 == 2;
		bool h = moi.type != 0xd && moi.o1570 == 2;
		bool k = o->o153c != 0 && moi.o153c != 0;
		bool suite;
		if(k) suite = m.Ballon();
		else if(A && !(a || b || c || d || e || f || gg || h)) suite = true;
		else suite = m.Methode4853e0(o->id) || m.Ballon();
		if(!suite) return;
		if(g.c2c1a0 && m.Stimulus(moi.id, 0x12, -1) == 0) m.CreerStimulus(0x12, moi.id, o->id, 0, -1.0f, -1.0f);
		bool cri = false, femme = false;
		A = false;
		m.Methode47c6d0(moi.id, o->id, &cri, &A, &femme);
		m.Methode47c6d0(o->id, moi.id, &cri, &A, &femme);
		if(A){
			if(o->type == 0xd) m.Evenement(moi.id, o->id);
			else m.Evenement(o->id, moi.id);
		}
		if(!cri) return;
		uint32 son = m.Son(femme ? "FemaleHitVox" : "MaleHitVox");
		m.Jouer(son, o->type == 0xd ? moi.position : o->position);
	}
};
