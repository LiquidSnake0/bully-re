// Un piéton touché par un autre piéton : FUN_0047c980 (méthode d'un CPed, 700 octets, ret 4), que la méthode +0xa4 de CPed
// (FUN_0047ef50, CContactPieton::Tester, src/peds/ContactPieton.h, `m.PietonTouche`) appelle quand son test général a touché une
// entité de genre 3. Lue à l'assembleur de 0x47c980 à 0x47cc3b. Elle décide si le contact compte (les deux piétons « en jeu »,
// leurs modèles, leurs états), puis : le stimulus 0x12, les deux appels de FUN_0047c6d0 (la bousculade du joueur, Bousculer),
// l'événement 0x12 de 005a47d0 (non lue, sur 0xcf4378) et le cri « MaleHitVox » ou « FemaleHitVox » (00595a30 puis 0059b750 sur
// 0xcf3da0, la banque de sons ; l'outil n'a pas le son). Non branchée dans l'outil ; essai dans test_armes.
#pragma once
#include "ContactPieton.h"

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
		bool o1474 = false;             // +0x1474 (le déplacement de CPhysical, voir DeplacementPieton.h)
		float vitesse[3] = {0, 0, 0};   // +0x124
		float o1720[3] = {0, 0, 0};     // +0x1720, la vitesse lue sans +0x1474 (supposé : celle de l'animation)
		float avant[3] = {0, 1, 0};     // FUN_00415350 : l'avant du piéton
		uint8 fiche50 = 0;              // l'octet +0x50 de la fiche de son modèle (table 0xc67738) : la femme (supposé, par le cri)
	};
	struct Globales {
		int32 bf42dc = -1;              // le mot 0xbf42dc (le modèle « Rat_Ped »)
		int32 bf42d8 = -1;              // le mot 0xbf42d8
		bool c2c1a0 = false;            // le mot 0xc2c1a0 non nul (le gestionnaire des stimuli)
	};

	// FUN_0047c6d0(p, q, &cri, &A, &femme) (cdecl, lue à l'assembleur de 0x47c6d0 à 0x47c973, 676 octets) : la bousculade de q par
	// le joueur p.
	// - Les seuils s1 = le réel 0x900484 (0,2) et s2 = 0x90cfd0 (0,28) ; tous deux 0x900170 (0,1) si FUN_00485440(q) sur le composant
	//   +0x2f0 de p (q est p, un de ses meneurs ou un de ses suiveurs : CScriptPedPool::DansSonGroupe, ScriptPedPool.h ;
	//   `m.Methode485440`) ou, sinon, FUN_006838d0 (le ballon prisonnier ; `m.Ballon`) rend vrai ; sinon, avec le +0x1474 de p,
	//   s1 = 0x90cfcc (0,06) et s2 = 0x90cfc8 (0,09). Ces appels viennent avant le test du joueur.
	// - Rien si p n'est pas le joueur (+0x1310 ≠ 0xd). D = la position de q − celle de p (FUN_00414a20) ; l'avant F de p
	//   (FUN_00415350) ; rien si F · D ((Fy Dy + Fx Dx) + Fz Dz, arrondi) n'est pas strictement positif (fcomp au réel 0x8ff1f0,
	//   test ah,0x41, jne).
	// - Rien si q joue « HitTree » puis si q joue « Offense » (FUN_005f46a0(nœud, 1, 1) sur +0x258 du contrôleur +0x2e0 de q :
	//   PedMePlaying ; les nœuds 0x1b65270 et 0x1b652ac, nommés par 0x617b11 et 0x617bf2 ; `m.Joue`).
	// - f = la longueur de x et y (FUN_00424560) de la vitesse +0x124 de p avec +0x1474, sinon de +0x1720 ; rien si s1 > f ou non
	//   ordonné (fcompp, test ah,0x41, jp).
	// - femme = l'octet +0x50 de la fiche du modèle de q. d = |q − p| (FUN_0041a800, lue de 0x41a800 à 0x41a84e, 79 octets : la
	//   différence, (x² + y²) + z², sa valeur absolue, sa racine, chaque étape arrondie ; le réel 0x90048c, 0,4, poussé avant, est
	//   un troisième argument qu'elle ne lit pas et qui sert ensuite). R = q − (p + (F × d) × 0,4) (FUN_00412200 deux fois,
	//   FUN_00412850, FUN_00414a20, chaque étape arrondie).
	// - s2 ≤ f (fcompp, test ah,0x41, jp) : la méthode +0x3c de q (`m.Methode3c`) avec « BUMPSHOVE » (0x90cfbc) et R, puis
	//   004950d0(q) sur le composant +0xb44 de p (141 octets, non lue ; `m.Methode4950d0`), cri et A à 1. Sinon la même méthode
	//   avec « SLIGHTBUMP » (0x90cfb0). Ses dix-huit arguments (le même ordre dans les deux branches, poussés en partie avant le
	//   saut) : 0,0, 0,0, 0, −1, 0, &R, 0, 0, le nom, 0, 0,0, 0,0, 0, 1, 0, −1, 0,0, 0.
	template<class M>
	static void Bousculer(const Pieton &p, const Pieton &q, bool *cri, bool *A, bool *femme, M &m) {
		float s1 = 0.20000000298023224f, s2 = 0.2800000011920929f;
		if(m.Methode485440(p.id, q.id) || m.Ballon()) s1 = s2 = 0.10000000149011612f;
		else if(p.o1474){ s1 = 0.05999999865889549f; s2 = 0.09000000357627869f; }
		if(p.type != 0xd) return;
		float D[3];
		for(int k = 0; k < 3; k++) D[k] = (float)((double)q.position[k] - p.position[k]);
		const float *F = p.avant;
		float dot = (float)(((double)F[1] * D[1] + (double)F[0] * D[0]) + (double)F[2] * D[2]);
		if(!(dot > 0.0f)) return;
		if(m.Joue(q.id, "HitTree")) return;
		if(m.Joue(q.id, "Offense")) return;
		float f = CContactPieton::Longueur2D(p.o1474 ? p.vitesse : p.o1720);
		if(!(s1 <= f)) return;
		*femme = q.fiche50 != 0;
		float n2 = (float)(((double)D[0] * D[0] + (double)D[1] * D[1]) + (double)D[2] * D[2]);
		float d = (float)std::sqrt((double)(float)std::fabs((double)n2));
		float R[3];
		for(int k = 0; k < 3; k++){
			float t1 = (float)((double)F[k] * d), t2 = (float)((double)t1 * 0.4000000059604645), Q = (float)((double)p.position[k] + t2);
			R[k] = (float)((double)q.position[k] - Q);
		}
		if(s2 <= f){
			m.Methode3c(q.id, "BUMPSHOVE", R);
			m.Methode4950d0(p.id, q.id);
			*cri = true;
			*A = true;
		}else
			m.Methode3c(q.id, "SLIGHTBUMP", R);
	}

	// FUN_0047c980(o) (méthode de « moi », lue à l'assembleur) :
	// - Rien si o est nul. A = les +0x14d0 de o et de moi tous deux non nuls.
	// - Six drapeaux, dans cet ordre d'appel : a = 0048f9f0 sur le composant +0xb44 de o (442 octets, non lue ; `m.Composant48f9f0`) ;
	//   b = 004748e0 sur o (`m.Methode4748e0`) ; c = le +0x1348 de o ou de moi non nul ; d = le modèle de o ou de moi égal au mot
	//   0xbf42dc (movsx, cmp sur 32 bits), sinon FUN_00447290 sur o puis sur moi (le chien, CVolProjectile::EstUnChien ; `m.Chien`) ;
	//   e = pour o puis pour moi, +0x1d24 non nul dont le mot +0x70 vaut 3, ou +0x14cc non nul ; f = le modèle de o ou de moi égal au
	//   mot 0xbf42d8. g = o n'est pas le joueur (+0x1310 ≠ 0xd) et son octet +0x1570 vaut 2 ; h = de même pour moi ; k = les +0x153c
	//   de o et de moi tous deux non nuls.
	// - Avec A : k → le ballon ; un seul de a à h → FUN_004853e0 ; aucun → la suite. Sans A : k → le ballon ; sinon FUN_004853e0.
	//   FUN_004853e0 : sur le composant +0x2f0 de o (un de ses meneurs est le joueur : CScriptPedPool::MeneurEstJoueur ;
	//   `m.Methode4853e0`), vrai → la suite, faux → le ballon. Le
	//   ballon : FUN_006838d0 (le ballon prisonnier actif, CVolProjectile::BallonActif ; `m.Ballon`), faux → rien.
	// - La suite. Si le mot 0xc2c1a0 n'est pas nul et que 004a6000(moi, 0x12, -1) (méthode de ce gestionnaire, 70 octets, non lue ;
	//   `m.Stimulus`) rend 0 : 004a6520(0x12, moi, o, 0, −1, −1) (le réel 0x9009ac ; Ghidra la nomme PedCreateStimulus, 349 octets,
	//   non lue ; `m.CreerStimulus`).
	// - L'octet A (l'emplacement de l'argument, réutilisé), cri et femme à 0 ; FUN_0047c6d0(moi, o, &cri, &A, &femme) puis
	//   FUN_0047c6d0(o, moi, &cri, &A, &femme) (Bousculer).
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
		Bousculer(moi, *o, &cri, &A, &femme, m);
		Bousculer(*o, moi, &cri, &A, &femme, m);
		if(A){
			if(o->type == 0xd) m.Evenement(moi.id, o->id);
			else m.Evenement(o->id, moi.id);
		}
		if(!cri) return;
		uint32 son = m.Son(femme ? "FemaleHitVox" : "MaleHitVox");
		m.Jouer(son, o->type == 0xd ? moi.position : o->position);
	}
};
