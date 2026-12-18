// La méthode +0xa4 de CPed : le test d'un piéton contre une entité (0047ef50, l'emplacement 41 de la table 0x90d0d4, 3 672 octets,
// ret 0x10), que la sonde du piéton (FUN_0047fdb0, CSondePieton::Sonder, src/peds/Sonde.h) appelle sur chaque entité qui a passé
// ses filtres, avec arg1 (la matrice du piéton d'avant son déplacement), l'entité, un contact local et arg5. Le contact est celui
// du balayage d'un CPhysical (CVolProjectile::ContactBalaye, src/objects/Projectiles.h). Elle est recréée ici par morceaux, dans
// l'ordre de l'assembleur ; ce qui n'est pas encore recréé passe par `m`.
#pragma once
#include "../objects/Projectiles.h"
#include "../collision/Balayes.h"
#include <cstring>

struct CContactPieton {
	typedef CVolProjectile::ContactBalaye Contact;
	typedef CCollisionBalayee::Matrice Matrice;

	// FUN_004128c0(source) (méthode d'une matrice, lue à l'assembleur de 0x4128c0 à 0x412915, 86 octets, ret 4) : les trois réels
	// des quatre lignes (+0x0, +0x10, +0x20, +0x30) copiés, le quatrième de chaque ligne non écrit, et le mot +0x40 à 0.
	static void CopierMatrice(float *m, const float *source) {
		for(int l = 0; l < 4; l++) for(int i = 0; i < 3; i++) m[l * 4 + i] = source[l * 4 + i];
	}
	// FUN_004134b0(haut) (méthode d'une matrice, lue à l'assembleur de 0x4134b0 à 0x413560, 177 octets, ret 0x10 : le vecteur passé
	// par valeur sur seize octets, le quatrième mot non lu) : la matrice redressée sur l'axe donné. La droite devient avant × haut,
	// l'avant haut × droite, le haut l'axe ; rien n'est normé, la position reste. Chaque produit est arrondi en float à l'écriture.
	static void Redresser(float *m, const float *haut) {
		const float *av = m + 4;
		float d[3], a[3];
		d[0] = (float)((double)av[1] * haut[2] - (double)av[2] * haut[1]);
		d[1] = (float)((double)av[2] * haut[0] - (double)av[0] * haut[2]);
		d[2] = (float)((double)av[0] * haut[1] - (double)av[1] * haut[0]);
		a[0] = (float)((double)haut[1] * d[2] - (double)haut[2] * d[1]);
		a[1] = (float)((double)haut[2] * d[0] - (double)haut[0] * d[2]);
		a[2] = (float)((double)haut[0] * d[1] - (double)haut[1] * d[0]);
		for(int i = 0; i < 3; i++){ m[i] = d[i]; m[4 + i] = a[i]; m[8 + i] = haut[i]; }
	}

	// Ce que la méthode lit et écrit du piéton, sous le nom de son offset.
	struct Etat {
		uint32 o24 = 0;                 // +0x24, mis à 1 en entrant
		int32 type = 0;                 // +0x1310 : 0xd pour le joueur
		uint32 o13f4 = 0;               // +0x13f4
		uint32 o1554 = 0;               // +0x1554 (la prise, voir CoupRecu.h)
		bool o130c = false, o130d = false;   // +0x130c et +0x130d, lus par le glissement sur une pente (FUN_0047a130)
	};
	// Ce qu'elle lit des globales.
	struct Globales {
		bool c2b109 = false;            // l'octet 0xc2b109
		bool c2b10b = false;            // l'octet 0xc2b10b (la sonde des secteurs passe alors les piétons)
		float c2b1a4 = 0.0f;            // le réel 0xc2b1a4 (le seuil du glissement sur une pente)
	};
	// L'octet du test général (son 14e argument, `a14` de CCollisionBalayee::TestGeneral) : +0 l'octet de la face, +1 et +2 posés à
	// partir du second contact, +2 à chaque contact pris, +4 la normale (trois réels).
	struct Octets {
		uint8 o[16] = {};
		float NormaleZ() const { float n[3]; memcpy(n, o + 4, 12); return n[2]; }
	};

	// FUN_0047ef50(arg1, entité, contact, arg5) : le morceau d'entrée, lu à l'assembleur de 0x47ef50 à 0x47f01e, de 0x47f386 à
	// 0x47f4e4 et de 0x47fb2a à 0x47fb72 ; rend le mot local +0x60 (0, puis 1 quand le test touche).
	// - +0x24 du piéton à 1. Deux matrices sur la pile : celle du piéton (le pointeur +0x14 rendu par 008b5f90, sans repli sur +4)
	//   copiée (FUN_004128c0) puis redressée sur (0, 0, 1) (FUN_004134b0) ; celle de l'entité (FUN_0046dbd0) copiée.
	// - `joueurContrePieton` : le piéton est le joueur (+0x1310 = 0xd) et, soit l'octet 0xc2b109 est levé, soit l'entité est un
	//   piéton (+0x108 & 7 == 3) au +0x13f4 nul.
	// - Le modèle de l'entité : le mot 0xcf3124 quand le +0x13f4 du piéton est nul et que l'entité est un piéton dont le +0x1310
	//   vaut 0xd (le joueur) ; sinon son modèle de collision (FUN_0051ae00).
	// - L'octet 0xc2b10b levé : un piéton ou une entité de genre 7 rend 0 tout de suite ; les autres passent par `sansPietons`
	//   (0x47f043 à 0x47f383) qui rend le mot rendu.
	// - Sinon : a8 du test (une seule sphère) quand arg5 est levé ou que le piéton n'est pas le joueur ; le modèle du piéton, le mot
	//   0xcf3124 avec `joueurContrePieton`, sinon le mot +0xc de la fiche de son modèle (le mot court signé +0x10e, table
	//   0xc67738). Un véhicule (genre 2) au +0x46c de 1 : 004c0d70 (lue : l'octet +0x1e des données de collision de son modèle
	//   reçoit 8 si 004ce410(+0x1c4, 0) rend non nul, sinon 5 ; `m.OctetVehicule`). Les seize octets de `Octets` à 0 (les trois
	//   octets et la normale ; le quatrième octet garde sa valeur, ici 0). Le code des parties testées : 10 si la méthode +0x14 de
	//   l'entité rend vrai et que le +0x1554 du piéton est nul, sinon 0xf.
	// - Le test général (FUN_0056c770) : m1 = arg1, m2 = la matrice redressée du piéton, son modèle, m4 = m5 = la matrice de
	//   l'entité, son modèle, le contact, a8, trois faux, a12 = 1, le code, les octets, a15 = 1.
	// - Rien : la fin (`fin`, 0x47fb72) avec `touche` faux. Touché : le mot rendu passe à 1 ; un piéton touché passe par 0047c980
	//   (non lue, méthode du piéton, avec l'entité ; `m.PietonTouche`) ; la référence +0xc du contact passe à l'entité (si elle
	//   change : l'ancienne, non nulle, déliée par 00465690, la nouvelle posée puis liée par 00465680, sans test du nul) ; la paire
	//   du contact (FUN_0046b720, méthode du piéton, avec l'entité, le contact et 0,0 ; `m.Paire`). La normale du contact (+0x10)
	//   est gardée.
	// - arg5 levé : avec l'octet +2, +0x130d = (le seuil 0xc2b1a4 strictement au-dessus du z de la normale des octets ; fcompp,
	//   test ah,0x41 : l'égalité et le non-ordonné donnent 0) et +0x130c = (les octets +0 et +1 tous deux nuls) ; puis la fin.
	// - arg5 baissé : la réponse (`reponse`, 0x47f4e5 à 0x47fb28) ; elle rend faux quand la méthode rend tout de suite (le piéton
	//   n'est pas le joueur, 0x47fad5), vrai pour aller à la fin.
	// `fin(touche)` est le morceau de 0x47fb72 à 0x47fd93, qui ne fait rien avec arg5.
	template<class E, class M>
	static int Tester(Etat &moi, const Globales &g, const float *arg1, E *e, Contact *contact, bool arg5, M &m) {
		int rendu = 0;
		moi.o24 = 1;
		Matrice mp, me;
		CopierMatrice(mp.m, m.MatricePieton());
		const float haut[3] = {0.0f, 0.0f, 1.0f};
		Redresser(mp.m, haut);
		CopierMatrice(me.m, m.MatriceEntite(e));
		int genre = e->o108 & 7;
		bool joueur = moi.type == 0xd;
		bool joueurContrePieton = joueur && (g.c2b109 || (genre == 3 && e->o13f4 == 0));
		bool modeleJoueurB = moi.o13f4 == 0 && genre == 3 && e->type == 0xd;
		if(g.c2b10b){
			if(genre == 3 || genre == 7) return rendu;
			return m.SansPietons(arg1, e, modeleJoueurB);
		}
		bool a8 = arg5 || !joueur;
		if(genre == 2 && e->o46c == 1) m.OctetVehicule(e);
		Octets oct;
		uint8 code = (m.Methode14(e) && moi.o1554 == 0) ? 10 : 0xf;
		bool touche = m.TestGeneral(arg1, mp.m, joueurContrePieton, me.m, me.m, modeleJoueurB, contact, a8, false, false, false, true,
		                            code, oct.o, true) != 0;
		if(touche){
			rendu = 1;
			if(genre == 3) m.PietonTouche(e);
			if(contact->entite != e){
				if(contact->entite) m.Delier(contact->entite);
				contact->entite = e;
				m.Lier(e);
			}
			m.Paire(e, contact, 0.0f);
			if(arg5){
				if(oct.o[2]){
					moi.o130d = g.c2b1a4 > oct.NormaleZ();
					moi.o130c = oct.o[0] == 0 && oct.o[1] == 0;
				}
			}else if(!m.Reponse(e, contact)) return rendu;
		}
		m.Fin(touche);
		return rendu;
	}
};
