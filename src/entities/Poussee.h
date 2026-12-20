// La poussée d'un CPhysical par un contact : FUN_0046b880 (méthode d'un CPhysical, 646 octets, ret 0x14), que la méthode +0xa4 de
// CPed (FUN_0047ef50, CContactPieton::Deplacement, src/peds/ContactPieton.h) appelle deux fois, et les deux méthodes qu'elle
// appelle : la force (FUN_0046a690) et le couple (FUN_0046a800, par FUN_0045d2c0). Toutes lues à l'assembleur. Essai dans
// test_armes. Le piéton de l'outil porte cet état (CScriptPed::physique, src/peds/ScriptPedPool.h), posé comme le font le
// constructeur de CPhysical (00468d40) puis celui de CPed (FUN_0047ffe0) : PoserCPhysical, PoserCPed ; rien ne pousse encore.
//
// Ce que ces méthodes lisent et écrivent du CPhysical, sous le nom de son offset (les noms de reVC sont supposés : m_vecMoveSpeed,
// m_vecTurnSpeed, m_fMass, m_fTurnMass, m_fElasticity, m_vecCentreOfMass).
#pragma once
#include "../collision/Balayes.h"
#include <cmath>

struct CPousseePhysique {
	struct Etat {
		float position[3] = {0, 0, 0};   // la ligne +0x30 de la matrice +0x14, sinon le placement +4
		float vitesse[3] = {0, 0, 0};    // +0x124, +0x128, +0x12c
		float rotation[3] = {0, 0, 0};   // +0x130, +0x134, +0x138 : la vitesse de rotation
		float masse = 1.0f;              // +0x158
		float inertie = 1.0f;            // +0x15c
		float elasticite = 0.0f;         // +0x164
		float centre[3] = {0, 0, 0};     // +0x16c, +0x170, +0x174 : le centre de masse, dans le repère de l'entité
		uint8 o108 = 0;                  // +0x108 : le genre dans ses trois bits bas
		uint8 o1bc = 0;                  // +0x1bc : le bit 2 coupe la force et le couple
		float o154 = 0.0f;               // +0x154 (1 par le constructeur de CPhysical ; non lu ici)
		float o160 = 0.0f;               // +0x160 (0,4 / 70 pour un piéton : supposé la résistance de l'air de reVC ; non lu ici)
	};

	// Ce que le constructeur de CPhysical (00468d40, ecx = l'entité, lu à l'assembleur en entier, 538 octets, jusqu'au ret de 0x468f59) pose de
	// cet état, après le constructeur de CEntity (00465550, non recréé) : la vitesse +0x124 et la vitesse de rotation +0x130 à 0
	// (deux fois : fst en 0x468d54…0x468d6e, puis des mots copiés d'un 0 de la pile en 0x468e03…0x468e35), le centre de masse +0x16c
	// à 0 (de même, 0x468da6…0x468db2 puis 0x468f04…0x468f45), +0x154 à 1 (fld1 en 0x468e5f), l'octet +0x1bc à 2 (0x468f4b : le bit
	// 2 baissé, la poussée garde sa force et son couple). Il n'écrit ni la masse +0x158, ni l'inertie +0x15c, ni +0x160, ni
	// l'élasticité +0x164 : la classe fille les pose. Les autres champs qu'il pose (+0x13c à +0x150, +0x178, +0x17c, +0x180 à
	// +0x1b8, +0x1bd, +0x20, +0xf0, puis 0046dbf0) ne sont pas dans cet état.
	static void PoserCPhysical(Etat &s) {
		for(int k = 0; k < 3; k++){ s.vitesse[k] = 0.0f; s.rotation[k] = 0.0f; s.centre[k] = 0.0f; }
		s.o154 = 1.0f;
		s.o1bc = 2;
	}
	// Ce que le constructeur de CPed (FUN_0047ffe0) pose ensuite de cet état, lu à l'assembleur de 0x480825 à 0x4808ab : le genre
	// (and 0xfb, or 3 sur l'octet +0x108 : 3, le piéton), la masse +0x158 au réel 0x90d0c8 (70), l'inertie +0x15c au réel 0x900490
	// (100), +0x160 au réel 0x90d0c4 (0,0057142857), l'élasticité +0x164 au réel 0x9068b8 (0,05). Les mêmes valeurs que le CPed de
	// reVC (m_fMass 70, m_fTurnMass 100, m_fAirResistance 0,4 / m_fMass, m_fElasticity 0,05). Lu en passant : 008fb960 (18 octets)
	// copie ces champs mot à mot (0x445ac1, 0x488d0a), non suivi.
	static void PoserCPed(Etat &s) {
		s.o108 = (uint8)((s.o108 & 0xfb) | 3);
		s.masse = 70.0f;
		s.inertie = 100.0f;
		s.o160 = 0.0057142856530845165f;
		s.elasticite = 0.05000000074505806f;
	}

	// FUN_004145e0(sortie, a, b) (cdecl, lue à l'assembleur de 0x4145e0 à 0x41461a, 59 octets) : a × b, chaque composante arrondie
	// en float (fsubp st(1) : le premier produit moins le second).
	static void Croix(float *o, const float *a, const float *b) {
		float x = (float)((double)a[1] * b[2] - (double)a[2] * b[1]);
		float y = (float)((double)a[2] * b[0] - (double)b[2] * a[0]);
		float z = (float)((double)b[1] * a[0] - (double)a[1] * b[0]);
		o[0] = x; o[1] = y; o[2] = z;
	}

	// FUN_0046a690(fx, fy, fz) (méthode d'un CPhysical, lue à l'assembleur de 0x46a690 à 0x46a7f5, 358 octets, ret 0xc : la force
	// passée par valeur) : la force. i = 1 / +0x158 (fld1, fdivrp st(1) : de f1), arrondi en float ; f = la force × i, chaque
	// composante arrondie ; la vitesse +0x124 reçoit f (fadd, fstp). Puis, si la méthode +0x14 de l'entité rend vrai (`m.Methode14`,
	// non lue) : la matrice +0x14 (008b5f90, lue : « mov eax,[ecx+0x14] ») inversée (FUN_00413620) et recopiée (FUN_004128c0, le mot
	// +0x40 à 0), f tourné dans le repère de l'entité (FUN_00414560) ; son x devient 0 si |x| (arrondi en float) est strictement sous
	// le double 0x900c18 (0,05 ; test ah,5, jp) ; le centre +0x16c perd x × 0, +0x170 perd y × 0 et +0x174 perd 0 × 0 (fldz, fmul) :
	// rien ne change tant que x et y sont finis (supposé : un reste d'un calcul retiré).
	template<class M>
	static void Force(Etat &s, const float *force, M &m) {
		float i = (float)(1.0 / (double)s.masse);
		float f[3];
		for(int k = 0; k < 3; k++) f[k] = (float)((double)i * force[k]);
		for(int k = 0; k < 3; k++) s.vitesse[k] = (float)((double)f[k] + s.vitesse[k]);
		if(!m.Methode14()) return;
		float inv[16] = {0}, loc[3];
		CCollisionBalayee::Inverser(m.Matrice(), inv);
		CCollisionBalayee::Tourner(loc, inv, f);
		if((float)std::fabs(loc[0]) < 0.05000000074505806) loc[0] = 0.0f;
		float a = (float)((double)loc[0] * 0.0), b = (float)((double)loc[1] * 0.0), c = (float)(0.0 * 0.0);
		s.centre[0] = (float)((double)s.centre[0] - a);
		s.centre[1] = (float)((double)s.centre[1] - b);
		s.centre[2] = (float)((double)s.centre[2] - c);
	}

	// FUN_0046a800(fx, fy, fz, px, py, pz) (méthode d'un CPhysical, lue à l'assembleur de 0x46a800 à 0x46a91a, 283 octets, ret 0x18)
	// : le couple. C = le centre +0x16c tourné par la matrice de l'entité (0046dbd0, lue : le pointeur +0x14, sinon une matrice posée
	// en 0xc2ab18 depuis le placement +4 par 0046db50 ; `m.Matrice`) (FUN_00414560) ; d = p − C (FUN_00414a20) ; t = d × f
	// (FUN_004145e0) ; i = 1 / +0x15c (fld1, fdivrp st(1)), arrondi en float ; la vitesse de rotation +0x130 reçoit t × i, chaque
	// produit arrondi en float.
	// FUN_0045d2c0(&f, &p) (méthode, lue à l'assembleur de 0x45d2c0 à 0x45d2f9, 58 octets, ret 8) : les deux vecteurs recopiés par
	// valeur sur la pile, puis FUN_0046a800.
	template<class M>
	static void Couple(Etat &s, const float *f, const float *p, M &m) {
		float c[3], d[3], t[3];
		CCollisionBalayee::Tourner(c, m.Matrice(), s.centre);
		for(int k = 0; k < 3; k++) d[k] = (float)((double)p[k] - c[k]);
		Croix(t, d, f);
		float i = (float)(1.0 / (double)s.inertie);
		for(int k = 0; k < 3; k++) s.rotation[k] = (float)((double)s.rotation[k] + (float)((double)t[k] * i));
	}

	// FUN_0046b880(contact, &impulsion, a, b, P) (méthode d'un CPhysical, lue à l'assembleur de 0x46b880 à 0x46bb05, 646 octets,
	// ret 0x14) : la poussée par un contact (le point en +0, la normale en +0x10). Rend vrai si elle a poussé.
	// - r = le point du contact − la position (FUN_00414a20) ; avec P non nul, − (la position + P) (FUN_00412850 d'abord).
	// - La vitesse au point : S = +0x130 × r (FUN_004145e0) + +0x124 (FUN_00412850) ; v = n · S ((Sy ny + nx Sx) + Sz nz), arrondi en
	//   float. Rien (faux) si v n'est pas strictement négatif (fldz, fcomp, test ah,0x41, jne : nul, positif ou non ordonné).
	// - c = r × n ; L = |c|² ((cx² + cy²) + cz², arrondi en float) ; la masse vue au point Me = 1 / (1 / +0x158 + L / +0x15c), arrondie
	//   en float (de f2, d8 f9) ; l'impulsion J = −(1 + +0x164) × v × Me, arrondie en float, écrite dans le deuxième argument.
	// - F = n × J, chaque composante arrondie. Si le genre (+0x108 & 7) est 2 et que nz est strictement sous le réel 0x900e00 (0,7 ;
	//   test ah,5, jp), F.z est multiplié par le double 0x900d78 (0,30000001192092896).
	// - Si le bit 2 de +0x1bc est levé : vrai, rien d'autre. Sinon F devient F × a (chaque composante arrondie) et passe à la force
	//   (FUN_0046a690). Si l'octet 0xc1ae76 (CWorld::ms_flags74[2]) n'est pas nul : vrai. Sinon x et y de F sont multipliés par b (z
	//   reste) et passent au couple avec r (FUN_0045d2c0) ; vrai.
	// `m` porte Methode14(), Matrice() et l'octet c1ae76.
	template<class C, class M>
	static bool Pousser(Etat &s, const C *contact, float *impulsion, float a, float b, const float *P, M &m) {
		const float *pt = contact->point, *n = contact->normale;
		float r[3], q[3], S[3];
		if(P){
			for(int k = 0; k < 3; k++) q[k] = (float)((double)s.position[k] + P[k]);
			for(int k = 0; k < 3; k++) r[k] = (float)((double)pt[k] - q[k]);
		}else
			for(int k = 0; k < 3; k++) r[k] = (float)((double)pt[k] - s.position[k]);
		Croix(q, s.rotation, r);
		for(int k = 0; k < 3; k++) S[k] = (float)((double)q[k] + s.vitesse[k]);
		float v = (float)(((double)S[1] * n[1] + (double)n[0] * S[0]) + (double)S[2] * n[2]);
		if(!(v < 0.0f)) return false;
		float c[3];
		Croix(c, r, n);
		float L = (float)(((double)c[0] * c[0] + (double)c[1] * c[1]) + (double)c[2] * c[2]);
		float me = (float)(1.0 / (1.0 / (double)s.masse + (double)L / s.inertie));
		float J = (float)(-((1.0 + (double)s.elasticite) * v * me));
		*impulsion = J;
		float F[3];
		for(int k = 0; k < 3; k++) F[k] = (float)((double)n[k] * J);
		if((s.o108 & 7) == 2 && n[2] < 0.699999988079071f) F[2] = (float)((double)F[2] * 0.30000001192092896);
		if(s.o1bc & 4) return true;
		for(int k = 0; k < 3; k++) F[k] = (float)((double)F[k] * a);
		Force(s, F, m);
		if(m.c1ae76) return true;
		F[0] = (float)((double)F[0] * b);
		F[1] = (float)((double)F[1] * b);
		Couple(s, F, r, m);
		return true;
	}
};
