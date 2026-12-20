// La méthode +0xa4 de CPed : le test d'un piéton contre une entité (FUN_0047ef50, l'emplacement 41 de la table 0x90d0d4, 3 672 octets,
// ret 0x10), que la sonde du piéton (FUN_0047fdb0, CSondePieton::Sonder, src/peds/Sonde.h) appelle sur chaque entité qui a passé
// ses filtres, avec arg1 (la matrice du piéton d'avant son déplacement), l'entité, un contact local et arg5. Le contact est celui
// du balayage d'un CPhysical (CVolProjectile::ContactBalaye, src/objects/Projectiles.h). Elle est lue en entier à l'assembleur
// (de 0x47ef50 à 0x47fda5) et recréée ici par morceaux, dans l'ordre de l'assembleur : Tester (l'entrée), SansPietons (l'octet
// 0xc2b10b), Reponse (ContactDeCote, Deplacement, NormaleEtCompteurs) et Fin. Les fonctions qu'elle appelle passent par `m` : la
// pose de la position (FUN_0041c390, recréée : CVolProjectile::PoserPosition, src/objects/Projectiles.h), FUN_004c0d70 et FUN_004ce410 (SpheresVehicule, Place), FUN_004786d0 et
// FUN_00429350 (Normee, Normer), FUN_0046b880
// (CPousseePhysique::Pousser, src/entities/Poussee.h : l'état physique du piéton n'est pas dans Etat), FUN_0047c980
// (CPietonTouche::Toucher, src/peds/PietonTouche.h), FUN_00569c70 (CCollisionBalayee::TestLignes, src/collision/Balayes.h ;
// le modèle 0xcf3124 du joueur et ses lignes sont posés par CModelesTemporaires, src/collision/ModelesTemporaires.h) et FUN_00738530 (CManette::Vibrer, src/core/Manette.h). Elle
// n'est pas encore branchée dans l'outil.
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
		uint32 o131c = 0;               // +0x131c
		float o1604 = 0.0f, o1608 = 0.0f;   // +0x1604, +0x1608 : le z du centre et le rayon de la première sphère du modèle 0xcf3128
		float o160c[3] = {0, 0, 0};     // +0x160c, +0x1610, +0x1614 : un point du piéton (+0x1614 est aussi le z de la seconde sphère)
		float o1618 = 0.0f;             // +0x1618 : le rayon de la seconde sphère
		bool o18a5 = false;             // +0x18a5 : +0x1898 a déjà une normale
		float o1898[3] = {0, 0, 0};     // +0x1898, +0x189c, +0x18a0 : la normale gardée de ce test
		uint32 o1470 = 0;               // +0x1470
		int16 modele1d0 = -1;           // le modèle (+0x10e) de l'entité +0x1d0
		uint32 o7c = 0;                 // +0x7c, mis à 1 par un contact de côté
		uint32 o13a8 = 0, o13ac = 0;    // +0x13a8 : le contact de côté +0x1864 est pris ; +0x13ac
		bool o1474 = false;             // +0x1474 : le déplacement de CPhysical (voir DeplacementPieton.h)
		float vitesse[3] = {0, 0, 0};   // +0x124, +0x128, +0x12c
		Contact c1864;                  // +0x1864 : un contact (le point en +0x1864, la référence en +0x1870, la normale en +0x1874)
		uint32 o148c = 0;               // +0x148c
		const void *o16c8 = nullptr;    // +0x16c8 : une entité
		float position[3] = {0, 0, 0};  // la position (la ligne +0x30 de la matrice +0x14, sinon +4)
		bool o18a4 = false;             // +0x18a4 : +0x188c a déjà une normale
		float o188c[3] = {0, 0, 0};     // +0x188c, +0x1890, +0x1894 : la normale gardée des contacts
		uint32 o1318 = 0;               // +0x1318
	};
	// Ce qu'elle lit des globales.
	struct Globales {
		bool c2b109 = false;            // l'octet 0xc2b109
		bool c2b10b = false;            // l'octet 0xc2b10b (la sonde des secteurs passe alors les piétons)
		float c2b1a4 = 0.0f;            // le réel 0xc2b1a4 (le seuil du glissement sur une pente)
		float c2b1a0 = 0.0f;            // le réel 0xc2b1a0
		uint32 c2b10c = 0;              // le mot 0xc2b10c (lu par le glissement sur une pente)
		int32 bf4330 = -2;              // le mot 0xbf4330 (un numéro de modèle ; son nom n'est pas cherché)
		bool ballon = false;            // FUN_006838d0, le ballon prisonnier actif (CVolProjectile::BallonActif)
		uint32 c2b114 = 0;              // le mot 0xc2b114, un compteur
		float cf3110 = 0.0f, cf310c = 0.0f, cf311c = 0.0f;   // les réels 0xcf3110, 0xcf310c, 0xcf311c (0xcf311c : 0,35, écrit en 0x571500)
		uint32 a339c8 = 1;              // le mot 0xa339c8 (1 dans le fichier)
		const void *c2b118 = nullptr;   // le mot 0xc2b118 : le dernier piéton qui a écarté celui-ci
	};
	// FUN_0041a420(sortie, a, b) (cdecl, lue à l'assembleur de 0x41a420 à 0x41a45a, 59 octets) : le produit vectoriel a × b, chaque
	// composante arrondie en float.
	static void Vectoriel(float *o, const float *a, const float *b) {
		o[0] = (float)((double)a[1] * b[2] - (double)a[2] * b[1]);
		o[1] = (float)((double)a[2] * b[0] - (double)a[0] * b[2]);
		o[2] = (float)((double)b[1] * a[0] - (double)b[0] * a[1]);
	}
	// FUN_00429350 (méthode d'un vecteur, lue à l'assembleur de 0x429350 à 0x4293cc, 125 octets) : le vecteur normé. L = la racine
	// (0085c4d0) de |(x² + y²) + z²|, chaque étape arrondie en float ; i = 1 / L (fld1, fdivrp st(1) : de f1), arrondi, ou 0 si L
	// est nul (fucom, test ah,0x44, jp : une longueur non ordonnée prend 1 / L) ; chaque composante multipliée par i, arrondie. Elle
	// rend L sur la pile x87.
	static float Normer(float *v) {
		float n2 = (float)(((double)v[0] * v[0] + (double)v[1] * v[1]) + (double)v[2] * v[2]);
		float a = (float)std::fabs((double)n2);
		float L = (float)std::sqrt((double)a);
		float i = (L == 0.0f) ? 0.0f : (float)(1.0 / (double)L);
		for(int k = 0; k < 3; k++) v[k] = (float)((double)i * v[k]);
		return L;
	}
	// FUN_004786d0(sortie, v) (cdecl, lue à l'assembleur de 0x4786d0 à 0x4786f5, 38 octets) : les trois réels de v copiés dans la
	// sortie, FUN_00429350 sur la sortie (sa longueur jetée : fstp st(0)) ; elle rend la sortie. Le quatrième mot de la sortie n'est
	// pas écrit (Fin le lit : `m.Methode4786d0` le donne).
	static float *Normee(float *sortie, const float *v) {
		for(int k = 0; k < 3; k++) sortie[k] = v[k];
		Normer(sortie);
		return sortie;
	}
	// Le composant +0x1c4 d'un véhicule : quatre entrées de 0x30 octets à partir de son +8 ; de chacune, l'octet +0 et le mot +0xc
	// (supposé : les places, l'octet « occupée » et le piéton assis).
	struct PlacesVehicule {
		struct Place { uint8 o0 = 0; uint32 oc = 0; } places[4];
	};
	// FUN_004ce410(i) (méthode de ce composant, lue à l'assembleur de 0x4ce410 à 0x4ce439, 42 octets, ret 4) : 0 si i est au-dessus
	// de 3 (ja, sans signe) ou vaut −1, ou si l'octet +0 de l'entrée i est nul ; sinon son mot +0xc.
	static uint32 Place(const PlacesVehicule &p, uint32 i) {
		if(i > 3 || i == 0xffffffffu) return 0;
		if(p.places[i].o0 == 0) return 0;
		return p.places[i].oc;
	}
	// FUN_004c0d70 (méthode d'un véhicule, lue à l'assembleur de 0x4c0d70 à 0x4c0d9e, 47 octets) : l'octet +0x1e des données de
	// collision (+0x38) de son modèle (la fiche du mot court +0x10e dans la table 0xc67738, son mot +0xc) reçoit 8 si
	// FUN_004ce410(0) sur +0x1c4 n'est pas nul, sinon 5 (neg, sbb, and 3, add 5). Cet octet est le nombre de sphères du modèle
	// (DonneesCol::nSpheres) ; `m.OctetVehicule` l'écrit.
	static uint8 SpheresVehicule(const PlacesVehicule &p) { return Place(p, 0) != 0 ? 8 : 5; }
	// FUN_00424560 (méthode d'un vecteur, lue à l'assembleur de 0x424560 à 0x424588, 41 octets) : la longueur de x et y, la somme
	// x² + y² arrondie en float, sa valeur absolue, sa racine (0085c4d0) arrondie en float.
	static float Longueur2D(const float *v) {
		float n2 = (float)((double)v[0] * v[0] + (double)v[1] * v[1]);
		return (float)std::sqrt((double)std::fabs(n2));
	}
	// FUN_0040d9d0 (méthode d'un vecteur, lue à l'assembleur de 0x40d9d0 à 0x40d9f0, 33 octets, ret sans argument : le mot 1 que
	// 0047ef50 pousse avant l'appel n'est pas lu ; c'est le quatrième argument de FUN_00738530) : le carré de la norme, (x² + y²) + z² arrondi en float.
	static float Carre(const float *v) { return (float)(((double)v[0] * v[0] + (double)v[1] * v[1]) + (double)v[2] * v[2]); }
	// FUN_0045d270 (méthode d'une entité, lue à l'assembleur de 0x45d270 à 0x45d287, 24 octets) : vrai si son +0x28 ou son +0xac
	// n'est pas nul.
	static bool Methode45d270(uint32 o28, uint32 oac) { return o28 != 0 || oac != 0; }
	// FUN_00414340(a, b) (cdecl, lue à l'assembleur de 0x414340 à 0x414356, 23 octets) : b, sauf s'il est strictement sous a (fcom,
	// test ah,5, jp : l'égalité et le non-ordonné rendent b).
	static float Max(float a, float b) { return b < a ? a : b; }
	// FUN_0041a320(x, bas, haut) (cdecl, lue à l'assembleur de 0x41a320 à 0x41a345, 38 octets) : bas s'il est strictement au-dessus
	// de x ; sinon haut s'il est strictement sous x ; sinon x (le non-ordonné rend x).
	static float Borner(float x, float bas, float haut) {
		if(bas > x) return bas;
		if(haut < x) return haut;
		return x;
	}
	// FUN_00473cc0 (méthode du piéton, lue à l'assembleur de 0x473cc0 à 0x473ce6, 39 octets) : vrai si son +0x1470 n'est pas nul, ou
	// si le modèle (le mot court signé +0x10e) de l'entité +0x1d0 vaut le mot 0xbf4330 (le pointeur +0x1d0 est lu sans test du nul).
	static bool Methode473cc0(const Etat &moi, const Globales &g) { return moi.o1470 != 0 || moi.modele1d0 == g.bf4330; }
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
	//   (0x47f043 à 0x47f383, SansPietons plus bas) qui rend le mot rendu.
	// - Sinon : a8 du test (une seule sphère) quand arg5 est levé ou que le piéton n'est pas le joueur ; le modèle du piéton, le mot
	//   0xcf3124 avec `joueurContrePieton`, sinon le mot +0xc de la fiche de son modèle (le mot court signé +0x10e, table
	//   0xc67738). Un véhicule (genre 2) au +0x46c de 1 : FUN_004c0d70 (SpheresVehicule : l'octet +0x1e des données de collision
	//   de son modèle reçoit 8 si FUN_004ce410(+0x1c4, 0) rend non nul, sinon 5 ; `m.OctetVehicule`). Les seize octets de `Octets` à 0 (les trois
	//   octets et la normale ; le quatrième octet garde sa valeur, ici 0). Le code des parties testées : 10 si la méthode +0x14 de
	//   l'entité rend vrai et que le +0x1554 du piéton est nul, sinon 0xf.
	// - Le test général (FUN_0056c770) : m1 = arg1, m2 = la matrice redressée du piéton, son modèle, m4 = m5 = la matrice de
	//   l'entité, son modèle, le contact, a8, trois faux, a12 = 1, le code, les octets, a15 = 1.
	// - Rien : la fin (0x47fb72) avec `touche` faux. Touché : le mot rendu passe à 1 ; un piéton touché passe par FUN_0047c980
	//   (méthode du piéton, avec l'entité ; CPietonTouche::Toucher, src/peds/PietonTouche.h ; `m.PietonTouche`) ; la référence +0xc du contact passe à l'entité (si elle
	//   change : l'ancienne, non nulle, déliée par 00465690, la nouvelle posée puis liée par 00465680, sans test du nul) ; la paire
	//   du contact (FUN_0046b720, méthode du piéton, avec l'entité, le contact et 0,0 ; `m.Paire`). La normale du contact (+0x10)
	//   est gardée.
	// - arg5 levé : avec l'octet +2, +0x130d = (le seuil 0xc2b1a4 strictement au-dessus du z de la normale des octets ; fcompp,
	//   test ah,0x41 : l'égalité et le non-ordonné donnent 0) et +0x130c = (les octets +0 et +1 tous deux nuls) ; puis la fin.
	// - arg5 baissé : la réponse (Reponse plus bas, 0x47f4e5 à 0x47fb28) ; elle rend faux quand la méthode rend tout de suite (le piéton
	//   n'est pas le joueur, 0x47fad5), vrai pour aller à la fin.
	// La fin (Fin plus bas, de 0x47fb72 à 0x47fd93) ne fait rien avec arg5.
	template<class E, class M>
	static int Tester(Etat &moi, Globales &g, const float *arg1, E *e, Contact *contact, bool arg5, M &m) {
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
			return SansPietons(moi, g, arg1, mp.m, me.m, e, modeleJoueurB, m);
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
			}else if(!Reponse(moi, g, arg1, e, contact, m)) return rendu;
		}
		Fin(moi, g, arg1, me.m, e, contact, touche, arg5, modeleJoueurB, m);
		return rendu;
	}

	// Le morceau de l'octet 0xc2b10b (lu à l'assembleur de 0x47f043 à 0x47f383) : un seul test, d'un modèle à deux sphères le long
	// de l'axe z du piéton, et le piéton reposé. Rend 1 quand il a touché sur une normale presque à plat, sinon 0.
	// - Le centre : le point +0x160c du piéton posé par arg1 (FUN_0045d3b0), son z remplacé par celui de arg1 moins le double
	//   0x90ced8 (0,025). Une matrice locale : la matrice redressée du piéton copiée (FUN_004128c0), sa position mise au centre.
	// - Le modèle 0xcf3128 (ses données +0x38, leur tableau de sphères) : la sphère 0 centrée en (0, 0, +0x1604), de rayon
	//   +0x1608 ; la sphère 1 en (0, 0, +0x1614), de rayon +0x1618 (seuls ces réels sont écrits).
	// - Un contact local (les réels de +0x0 et +0x10 nuls, la référence nulle, la fraction au réel 0x9009b8) ; le test général
	//   FUN_0056c770 : arg1, la matrice locale, le modèle 0xcf3128, la matrice de l'entité deux fois, le modèle de l'entité de
	//   l'entrée, le contact local, quatre faux, a12 = 1, 0xf, pas d'octets, a15 = 0.
	// - Touché et le réel 0xc2b1a0 strictement au-dessus de |z| de la normale (fcompp, test ah,0x41 : l'égalité et le non-ordonné
	//   n'en sont pas) : le mot rendu à 1 ; D = centre − position de arg1 (FUN_00414a20) ; f = 0,05 (le réel 0x9068b8) si +0x131c
	//   n'est pas nul, sinon 0 ; t = (1 − f) − la fraction, arrondi en float ; la position du piéton devient position de arg1 −
	//   D × t (FUN_00412200, FUN_00414a20 ; posée par 0041ecd0, lue : elle passe ses trois réels à 0041c390 ; `m.PoserPosition`). La normale : sans
	//   +0x18a5, +0x1898 la prend ; avec, +0x1898 = (+0x1898 + normale) × 0,5 (le réel 0x9055a0 ; FUN_00412850, FUN_00412200),
	//   normée (FUN_00414cc0). +0x18a5 à 1. Puis, pour le joueur (+0x1310 = 0xd) au +0x131c non nul, si FUN_00473cc0 rend faux,
	//   le mot 0xc2b10c reçoit 1.
	// - La référence du contact local, non nulle, est déliée (00465690 ; les deux branches de la comparaison au mot 0xc2a8e8 font le
	//   même appel).
	// `m` porte : SpheresCf3128() (le tableau des sphères du modèle, CCollisionBalayee::SphereCol), TestDeuxSpheres(...) (le test
	// général sur ce modèle), PoserPosition(p), Delier(e).
	template<class E, class M>
	static int SansPietons(Etat &moi, Globales &g, const float *arg1, const float *mp, const float *me, E *e, bool modeleJoueurB, M &m) {
		int rendu = 0;
		float c[3];
		CCollisionBalayee::Point(c, arg1, moi.o160c);
		c[2] = (float)((double)arg1[14] - 0.02500000037252903);
		const float pos1[3] = {arg1[12], arg1[13], arg1[14]};
		Matrice mc;
		CopierMatrice(mc.m, mp);
		mc.m[12] = c[0]; mc.m[13] = c[1]; mc.m[14] = c[2];
		auto *s = m.SpheresCf3128();
		s[0].centre[0] = 0.0f; s[0].centre[1] = 0.0f; s[0].centre[2] = moi.o1604; s[0].rayon = moi.o1608;
		s[1].centre[0] = 0.0f; s[1].centre[1] = 0.0f; s[1].centre[2] = moi.o160c[2]; s[1].rayon = moi.o1618;
		Contact local;
		bool touche = m.TestDeuxSpheres(arg1, mc.m, me, me, modeleJoueurB, &local, false, false, false, false, true, (uint8)0xf, (uint8 *)nullptr,
		                                false) != 0;
		if(touche && g.c2b1a0 > std::fabs(local.normale[2])){
			rendu = 1;
			float d[3], p[3];
			for(int i = 0; i < 3; i++) d[i] = (float)(c[i] - pos1[i]);
			float f = moi.o131c != 0 ? 0.05000000074505806f : 0.0f;
			float t = (float)((1.0 - (double)f) - (double)local.fraction);
			for(int i = 0; i < 3; i++) p[i] = (float)(pos1[i] - (float)((double)d[i] * t));
			m.PoserPosition(p);
			if(!moi.o18a5) for(int i = 0; i < 3; i++) moi.o1898[i] = local.normale[i];
			else {
				for(int i = 0; i < 3; i++) moi.o1898[i] = (float)((double)(float)(moi.o1898[i] + local.normale[i]) * 0.5f);
				CCollisionBalayee::Normaliser(moi.o1898);
			}
			moi.o18a5 = true;
			if(moi.type == 0xd && moi.o131c != 0 && !Methode473cc0(moi, g)) g.c2b10c = 1;
		}
		if(local.entite) m.Delier(local.entite);
		return rendu;
	}

	// La réponse sans arg5 (de 0x47f4e5 à 0x47fb28), dans l'ordre : le contact de côté (ContactDeCote), le déplacement (Deplacement,
	// 0x47f6d9 à 0x47fa48), puis la normale gardée et les compteurs du joueur (NormaleEtCompteurs, 0x47fa48 à 0x47fb28). Rend faux quand la méthode rend tout de suite.
	template<class E, class M>
	static bool Reponse(Etat &moi, Globales &g, const float *arg1, E *e, Contact *contact, M &m) {
		float n[3] = {contact->normale[0], contact->normale[1], contact->normale[2]};
		ContactDeCote(moi, g, e, contact, n, m);
		Deplacement(moi, g, arg1, e, contact, m);
		return NormaleEtCompteurs(moi, g, n);
	}
	// Le contact de côté (lu à l'assembleur de 0x47f4e5 à 0x47f6d9). La normale `n` est celle du contact, gardée à l'entrée.
	// - Rien si le ballon prisonnier est actif (006838d0), si la méthode +0x7c de l'entité rend vrai, ou si l'entité n'est pas de
	//   genre 1 et que FUN_0045d270 rend faux ; rien si |n.z| n'est pas strictement sous le réel 0x911e30 (0,3 ; fcomp, test
	//   ah,5, jp : le non-ordonné non plus).
	// - +0x7c à 1. Puis rien si +0x13a8 ou +0x13ac n'est pas nul.
	// - H = (n.x, n.y, 0) normé (FUN_00414cc0) ; rien si |H · avant| (l'avant du piéton, FUN_00415350 ; FUN_004144f0 arrondi en
	//   float) n'est pas strictement au-dessus du réel 0x90d0bc (0,707 ; test ah,0x41, jne).
	// - Sans +0x1474 : le contact +0x1864 prend le point (+0x0) du contact et la normale `n` (en +0x1874), sa référence passe à
	//   l'entité (FUN_0045f0a0 sur +0x1864), et +0x13a8 vaut 1.
	// - Avec +0x1474 : la même prise, seulement si la longueur de x et y de la vitesse +0x124 (FUN_00424560) n'est pas sous le réel
	//   0x90d0b8 (0,16 ; fcomp, test ah,1, jne : dessous ou non-ordonnée, pas de prise) et que vitesse · H (FUN_004144f0) est strictement sous le
	//   réel 0x900e84 (−0,15 ; test ah,5, jp). Puis, pour le joueur (+0x1310 = 0xd), prise ou non : le carré de la vitesse
	//   (FUN_0040d9d0) fois le double 0x90d000 (200), tronqué en entier (fistp sous le mode d'arrondi 0xc00), son octet bas fois
	//   0x19 (imul cl : ax, les seize bits hauts nuls), et FUN_00738530(0, 0x4b, ce mot, 1) (CManette::Vibrer, src/core/Manette.h ;
	//   `m.Vibrer`). Le quatrième argument est le 1 poussé avant FUN_0040d9d0, qui ne le lit pas : `add esp,0x10` après l'appel ;
	//   0050b5c0 n'en garde que l'octet bas, comme du mot.
	template<class E, class M>
	static void ContactDeCote(Etat &moi, const Globales &g, E *e, const Contact *contact, const float *n, M &m) {
		if(g.ballon || m.Methode7c(e)) return;
		if((e->o108 & 7) != 1 && !Methode45d270(e->o28, e->oac)) return;
		if(!(std::fabs(n[2]) < 0.30000001192092896f)) return;
		moi.o7c = 1;
		if(moi.o13a8 != 0 || moi.o13ac != 0) return;
		float avant[3];
		m.Avant(avant);
		float h[3] = {n[0], n[1], 0.0f};
		CCollisionBalayee::Normaliser(h);
		float d = std::fabs(CCollisionBalayee::Scalaire(h, avant));
		if(!(d > 0.7070000171661377f)) return;
		auto prendre = [&]{
			for(int i = 0; i < 3; i++){ moi.c1864.point[i] = contact->point[i]; moi.c1864.normale[i] = n[i]; }
			moi.c1864.LierEntite(e, [&](const void *x){ m.Delier(x); }, [&](const void *x){ m.Lier(x); });
			moi.o13a8 = 1;
		};
		if(!moi.o1474){ prendre(); return; }
		if(Longueur2D(moi.vitesse) >= 0.1599999964237213f && CCollisionBalayee::Scalaire(moi.vitesse, h) < -0.15000000596046448f) prendre();
		if(moi.type == 0xd){
			int32 k = (int32)((double)Carre(moi.vitesse) * 200.0);
			int16 ax = (int16)((int8)(uint8)k * 25);
			m.Vibrer(0, 0x4b, (uint32)(uint16)ax, 1);
		}
	}

	// Le déplacement (lu à l'assembleur de 0x47f6d9 à 0x47fa48). « Tenu » : +0x148c n'est pas nul et l'entité est celle de +0x16c8.
	// - Sans +0x1474 : FUN_0047a5b0(contact, arg1) (Repousser, plus bas), et c'est tout.
	// - Avec +0x1474 et tenu : A = la position de arg1, D = la position du piéton − A (FUN_00414a20) ; r = FUN_00414340(0, la fraction
	//   du contact moins le double 0x900128 (0,1), arrondie en float) ; la position devient A + D × r (FUN_00412200, FUN_00412850,
	//   posée par 0041ecd0). Et c'est tout.
	// - Avec +0x1474, pas tenu : FUN_0047a5b0(contact, arg1) si la fraction est strictement positive (fldz, fcomp, test ah,5, jp) ; puis :
	//   · P : l'avant du piéton (FUN_00415350) ; si la vitesse +0x124 · avant (FUN_004144f0) est strictement positive (fcomp au réel
	//     0x8ff1f0, 0, test ah,0x41, jne), P = −avant × le double 0x90d0b0 (1,2000000476837158, chaque produit arrondi en float) ;
	//     sinon P = avant × le réel 0x900df8 (1,2 ; FUN_00412200). Puis P.z = le z du point du contact − celui du piéton.
	//   · Avec +0x13a8 et la longueur de x et y de la vitesse (FUN_00424560) au plus le réel 0x90d0ac (0,19 ; test ah,0x41, jp :
	//     strictement au-dessus ou non-ordonnée, non) : FUN_0046b880(contact, &local, 1,1 (0x90cec8), 1,0, &P) (méthode du piéton,
	//     lue : CPousseePhysique::Pousser ; `m.Methode46b880`, l'état physique n'est pas dans Etat), et c'est tout.
	//   · Sinon FUN_0046b880(contact, &local, 0,35 (0x90d0a8), 7,0 (0x900e14), &P) ; puis, si |z| de la normale du contact est
	//     strictement sous le double 0x900db8 (0,2 ; test ah,5, jp) et que le carré de la vitesse (FUN_0040d9d0) est strictement
	//     au-dessus du réel 0x90d0a4 (0,0005 ; test ah,0x41, jne) : V = (vx, vy, 0) ; Vn = V normé (FUN_00472bf0) ; s = FUN_0041a320(
	//     (−Vn) · normale (FUN_004144f0), 0, le réel 0x90d0a0 (0,999)) ; la vitesse devient vitesse − (s × V (FUN_004121d0)) ×
	//     le réel 0x911e30 (0,3 ; FUN_00412200), FUN_00414a20, posée par FUN_0041a2f0 (les trois mots en +0x124).
	// `m` porte : Methode46b880(contact, local, a, b, P), Avant(sortie), PoserPosition(p), et ce que Repousser lit.
	template<class E, class M>
	static void Deplacement(Etat &moi, Globales &g, const float *arg1, E *e, Contact *contact, M &m) {
		bool tenu = moi.o148c != 0 && moi.o16c8 == (const void *)e;
		if(!moi.o1474){ Repousser(moi, g, contact, arg1, m); return; }
		if(tenu){
			const float a[3] = {arg1[12], arg1[13], arg1[14]};
			float d[3], p[3];
			for(int i = 0; i < 3; i++) d[i] = (float)(moi.position[i] - a[i]);
			float r = Max(0.0f, (float)((double)contact->fraction - 0.10000000149011612));
			for(int i = 0; i < 3; i++) p[i] = (float)(a[i] + (float)((double)d[i] * r));
			m.PoserPosition(p);
			return;
		}
		if(0.0f < contact->fraction) Repousser(moi, g, contact, arg1, m);
		float p[3] = {0.0f, 0.0f, 0.0f}, avant[3], local = 0.0f;
		m.Avant(avant);
		if(CCollisionBalayee::Scalaire(moi.vitesse, avant) > 0.0f)
			for(int i = 0; i < 3; i++) p[i] = (float)((double)-avant[i] * 1.2000000476837158);
		else
			for(int i = 0; i < 3; i++) p[i] = (float)((double)avant[i] * 1.2000000476837158);
		p[2] = (float)(contact->point[2] - moi.position[2]);
		if(moi.o13a8 != 0){
			float v2 = Longueur2D(moi.vitesse);
			if(v2 < 0.1899999976158142f || v2 == 0.1899999976158142f){ m.Methode46b880(contact, &local, 1.100000023841858f, 1.0f, p); return; }
		}
		m.Methode46b880(contact, &local, 0.3499999940395355f, 7.0f, p);
		if(!(std::fabs(contact->normale[2]) < 0.20000000298023224)) return;
		if(!(Carre(moi.vitesse) > 0.0005000000237487257f)) return;
		float v[3] = {moi.vitesse[0], moi.vitesse[1], 0.0f}, vn[3], mvn[3], sv[3];
		for(int i = 0; i < 3; i++) vn[i] = v[i];
		CCollisionBalayee::Normaliser(vn);
		for(int i = 0; i < 3; i++) mvn[i] = -vn[i];
		float sc = Borner(CCollisionBalayee::Scalaire(mvn, contact->normale), 0.0f, 0.9990000128746033f);
		for(int i = 0; i < 3; i++) sv[i] = (float)((double)v[i] * sc);
		for(int i = 0; i < 3; i++) moi.vitesse[i] = (float)(moi.vitesse[i] - (float)((double)sv[i] * 0.30000001192092896f));
	}

	// La normale gardée et les compteurs du joueur (lus à l'assembleur de 0x47fa48 à 0x47fb28) ; `n` est la normale du contact
	// gardée à l'entrée. Rend faux quand la méthode rend tout de suite (le piéton n'est pas le joueur), vrai pour aller à la fin.
	// - Sans +0x18a4, +0x188c prend `n` ; avec, +0x188c = (+0x188c + n) (FUN_00412850) fois le double 0x8ff1f8 (0,5), chaque
	//   composante arrondie en float, puis normé (FUN_00414cc0). +0x18a4 à 1.
	// - Pas le joueur (+0x1310 ≠ 0xd) : faux.
	// - Le joueur, l'octet 0xc2b109 baissé et FUN_00473cc0 fausse : le mot 0xc2b10c reçoit 1 ; puis, si le réel 0xc2b1a0 est
	//   strictement au-dessus de n.z (fcompp, test ah,0x41, jne), le mot 0xc2b114 monte de 1, et revient à 1 s'il vaut alors
	//   0xffffffff.
	static bool NormaleEtCompteurs(Etat &moi, Globales &g, const float *n) {
		if(!moi.o18a4) for(int i = 0; i < 3; i++) moi.o188c[i] = n[i];
		else {
			for(int i = 0; i < 3; i++) moi.o188c[i] = (float)((double)(float)(moi.o188c[i] + n[i]) * 0.5);
			CCollisionBalayee::Normaliser(moi.o188c);
		}
		moi.o18a4 = true;
		if(moi.type != 0xd) return false;
		if(g.c2b109 || Methode473cc0(moi, g)) return true;
		g.c2b10c = 1;
		if(!(g.c2b1a0 > n[2])) return true;
		g.c2b114 += 1;
		if(g.c2b114 == 0xffffffffu) g.c2b114 = 1;
		return true;
	}

	// La fin du joueur (lue à l'assembleur de 0x47fb72 à 0x47fd93), après un test qui n'a rien touché, après arg5, ou après la
	// réponse du joueur. Rien sauf pour le joueur (+0x1310 = 0xd), arg5 baissé, l'octet 0xc2b109 baissé, FUN_00473cc0 fausse, le
	// mot 0xc2b10c non nul (jbe : sans signe) et une entité qui n'est ni un piéton, ni un véhicule (genre 2), ni de genre 7. Alors :
	// - l'octet +0x20 des données (+0x38) du modèle 0xcf3124 passe à 2 (`m.OctetCf3124`) ;
	// - si le test a touché : r = le réel 0xcf3110 si le mot +0x1c du contact (le rang de la sphère) vaut 1, 0xcf310c s'il vaut 2,
	//   sinon 0xcf311c ; les réels +0x8, +0x18, +0x28 et +0x38 du tableau +0x4 de ces données le reçoivent (`m.ReelsCf3124` ;
	//   supposé : les z des boîtes du modèle) ;
	// - une matrice : l'avant A = FUN_004786d0((vx, vy, 0)) (Normee ; `m.Methode4786d0`, quatre mots, le
	//   quatrième ce que la pile portait), le haut H = le vecteur 0x9e33dc ((0, 0, 1) dans le fichier), la droite A × H (FUN_0041a420,
	//   copiée par FUN_00412880) ; les lignes droite, avant (ses quatre mots), haut, et la position de arg1 (+0x30 à +0x3c, quatre
	//   mots), le mot +0x40 de la matrice à 0 ; les quatrièmes mots des lignes droite et haut ne sont pas écrits (ici 0) ;
	// - FUN_00569c70(la matrice, le modèle 0xcf3124, la matrice de l'entité, le modèle de l'entité de l'entrée, &0xc2b150, &0xa3393c)
	//   (cdecl, 661 octets : les lignes du modèle du joueur contre celui de l'entité, un contact et une fraction par ligne ;
	//   CCollisionBalayee::TestLignes ; `m.Test569c70`) ;
	// - l'octet +0x20 revient à 0.
	// FUN_00412880(source) (méthode d'un vecteur, lue de 0x412880 à 0x4128b9) : les trois réels copiés par la pile.
	template<class E, class M>
	static void Fin(Etat &moi, Globales &g, const float *arg1, const float *me, E *e, const Contact *contact, bool touche, bool arg5,
	                bool modeleJoueurB, M &m) {
		if(moi.type != 0xd || arg5 || g.c2b109 || Methode473cc0(moi, g) || g.c2b10c == 0) return;
		int genre = e->o108 & 7;
		if(genre == 3 || genre == 2 || genre == 7) return;
		m.OctetCf3124(2);
		if(touche) m.ReelsCf3124(contact->o1c == 1 ? g.cf3110 : contact->o1c == 2 ? g.cf310c : g.cf311c);
		const float v[3] = {moi.vitesse[0], moi.vitesse[1], 0.0f}, haut[3] = {0.0f, 0.0f, 1.0f};
		float a[4], d[3];
		m.Methode4786d0(a, v);
		Vectoriel(d, a, haut);
		float mat[16];
		for(int i = 0; i < 3; i++){ mat[i] = d[i]; mat[4 + i] = a[i]; mat[8 + i] = haut[i]; }
		mat[3] = 0.0f; mat[7] = a[3]; mat[11] = 0.0f;
		for(int i = 0; i < 4; i++) mat[12 + i] = arg1[12 + i];
		m.Test569c70(mat, me, modeleJoueurB);
		m.OctetCf3124(0);
	}

	// FUN_0047a5b0(contact, arg1) (méthode du piéton, lue à l'assembleur de 0x47a5b0 à 0x47a88b, 734 octets, ret 8) : le piéton
	// reposé hors de l'entité touchée. A = la position de arg1, P = celle du piéton (la matrice +0x14 + 0x30, sinon +4).
	// - D = P − A (FUN_00414a20) ; f = la fraction du contact moins le double 0x90c740 (0,005), arrondie en float ; E = D × f.
	// - Le mot 0xa339c8 non nul (1 dans le fichier), +0x1318 non nul et l'entité du contact (+0xc) un piéton (+0x108 & 7 == 3) :
	//   W = P − sa position, W.z = 0 ; L = la racine (0085c4d0) de |x² + y² + 0| arrondie en float ; r = le réel 0xcf311c. Si
	//   r × le double 0x905408 (0,75) est strictement au-dessus de L (fcomp, test ah,0x41, jne) : D += (r × le double 0x900498
	//   (0,25), arrondi) × W normé (FUN_00472bf0), et le mot 0xc2b118 reçoit ce piéton.
	// - G = D − E ; t = (−G) · normale du contact ((y + x) + z, arrondi en float), t2 = t + le double 0x90bff8 (0,02), arrondi ;
	//   K = normale × t2. La nouvelle position : (A + E) + (G + K) (FUN_00412850 trois fois, chaque somme arrondie).
	// - Le joueur (+0x1310 = 0xd), l'octet 0xc2b109 levé, le réel 0xc2b1a4 strictement au-dessus du z de la normale (fcompp, test
	//   ah,0x41) et FUN_00476c20 fausse (SauteOuGrimpe, Nage.h ; `m.SauteOuGrimpe`) : le z de la position reste celui de arg1.
	// - Posée par 0041c390 (`m.PoserPosition`).
	// Sans le cas du piéton, la somme vaut P − n (n · D') + 0,02 n, avec D' = D × (1 − f) : la part du déplacement d'après la
	// fraction ôtée le long de la normale, et 0,02 de plus le long d'elle (supposé : le piéton glisse le long de l'entité).
	// `m` porte : EstPieton(entité), PositionEntite(entité, sortie), SauteOuGrimpe(), PoserPosition(p).
	template<class M>
	static void Repousser(Etat &moi, Globales &g, const Contact *contact, const float *arg1, M &m) {
		const float a[3] = {arg1[12], arg1[13], arg1[14]};
		float d[3], e[3], gg[3], k[3], ae[3], gk[3], p[3];
		for(int i = 0; i < 3; i++) d[i] = (float)(moi.position[i] - a[i]);
		float f = (float)((double)contact->fraction - 0.004999999888241291);
		for(int i = 0; i < 3; i++) e[i] = (float)((double)d[i] * f);
		const void *ent = contact->entite;
		if(g.a339c8 != 0 && moi.o1318 != 0 && m.EstPieton(ent)){
			float q[3], w[3];
			m.PositionEntite(ent, q);
			for(int i = 0; i < 3; i++) w[i] = (float)(moi.position[i] - q[i]);
			w[2] = 0.0f;
			float n2 = (float)(((double)w[0] * w[0] + (double)w[1] * w[1]) + 0.0);
			float l = (float)std::sqrt((double)std::fabs(n2));
			float r = g.cf311c;
			if((double)r * 0.75 > (double)l){
				float s = (float)((double)r * 0.25);
				float wn[3] = {w[0], w[1], w[2]};
				CCollisionBalayee::Normaliser(wn);
				for(int i = 0; i < 3; i++) d[i] = (float)((float)((double)wn[i] * s) + d[i]);
				g.c2b118 = ent;
			}
		}
		for(int i = 0; i < 3; i++) gg[i] = (float)(d[i] - e[i]);
		const float *n = contact->normale;
		float t = (float)(((double)n[1] * -gg[1] + (double)-gg[0] * n[0]) + (double)n[2] * -gg[2]);
		float t2 = (float)((double)t + 0.019999999552965164);
		for(int i = 0; i < 3; i++) k[i] = (float)((double)n[i] * t2);
		for(int i = 0; i < 3; i++){ gk[i] = (float)(gg[i] + k[i]); ae[i] = (float)(a[i] + e[i]); p[i] = (float)(ae[i] + gk[i]); }
		if(moi.type == 0xd && g.c2b109 && g.c2b1a4 > n[2] && !m.SauteOuGrimpe()) p[2] = a[2];
		m.PoserPosition(p);
	}
};
