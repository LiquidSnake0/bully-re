// Les modèles de collision que CTempColModels::Initialise (005712f0, 4 994 octets, appelée par 0042ec80) bâtit pour les piétons :
// 0xcf3124 (le joueur contre un piéton : quatre sphères et deux lignes), 0xcf3128 (deux sphères) et 0xcf312c (le modèle que le
// chargeur des .idb donne aux piétons : trois sphères). Lus à l'assembleur de son début à 0x571a3f (la création des modèles de
// son début à 0x5714f6, les réels de 0x5714f6 à 0x571532, puis chaque modèle) ; le modèle 0xcf3120 (une boîte de ±10, sans
// données à ce point) et la suite (0xcf3134 et au-delà, depuis 0x571a45) ne sont pas recréés : 005712f0 reste nue.
// Les petites méthodes qu'elle appelle sont recréées : FUN_0056e650 (le constructeur d'un modèle), FUN_0056d980 (celui de ses
// données), FUN_0056ea30 (la sphère englobante) et FUN_005646e0 (la boîte), comme dans src/collision/ModelePieton.h
// (CModelePieton::Englobante, Boite) mais sur la disposition du modèle, FUN_005647d0 (une ligne). Non recréées : 0056e670 et
// 005ee930 (les allocations de 0x40 et 0x24 octets), 005ee8f0 (l'allocation des tableaux).
#pragma once
#include "Balayes.h"

struct CModelesTemporaires {
	typedef CCollisionBalayee::SphereCol Sphere;   // 0x14 octets : le centre, le rayon en +0xc, la surface en +0x10, +0x11
	// Une ligne : deux points de seize octets (le quatrième réel de chacun n'est pas écrit par FUN_005647d0).
	struct Ligne { float a[4]; float b[4]; };
	// Les données d'un modèle (0x24 octets) : les sphères en +0, les lignes en +4, les boîtes en +8, les sommets en +0xc, les
	// triangles en +0x10, l'arbre en +0x14, +0x18, le nombre de triangles en +0x1c (16 bits), de sphères en +0x1e, de boîtes en
	// +0x1f, de lignes en +0x20 (l'octet que la méthode +0xa4 de CPed passe à 2 sur 0xcf3124, CContactPieton::Fin).
	struct Donnees {
		const Sphere *spheres; const Ligne *lignes; const void *boites, *sommets, *triangles, *arbre; uint32 o18;
		int16 nTriangles; int8 nSpheres, nBoites, nLignes;
	};
	// Un modèle (CColModel, 0x40 octets) : le centre de sa sphère englobante en +0, son rayon en +0xc, la boîte en +0x10 (le min) et
	// +0x20 (le max), les mots +0x30 et +0x32, l'octet +0x34, les données en +0x38, +0x3c.
	struct Modele {
		float centre[3]; float rayon; float min[4]; float max[4]; uint16 o30, o32; uint8 o34; const Donnees *donnees; uint32 o3c;
	};

	// FUN_0056d980 (ecx = les données, lue à l'assembleur de 0x56d980 à 0x56d9a5) : tout à 0, les sept mots de +0 à +0x18, le mot
	// court +0x1c, les octets +0x1e, +0x1f et +0x20. Rend les données.
	static Donnees *ConstruireDonnees(Donnees *d) {
		d->spheres = nullptr; d->lignes = nullptr; d->boites = d->sommets = d->triangles = d->arbre = nullptr; d->o18 = 0;
		d->nTriangles = 0; d->nSpheres = 0; d->nBoites = 0; d->nLignes = 0;
		return d;
	}
	// FUN_0056e650 (ecx = le modèle, lue à l'assembleur de 0x56e650 à 0x56e66f) : le centre (+0, +4, +8) à 0, les mots +0x30 et
	// +0x32, +0x38, +0x3c et l'octet +0x34 à 0. Le rayon et la boîte ne sont pas écrits. Rend le modèle.
	static Modele *ConstruireModele(Modele *m) {
		m->centre[0] = m->centre[1] = m->centre[2] = 0.0f;
		m->o30 = 0; m->o32 = 0; m->donnees = nullptr; m->o3c = 0; m->o34 = 0;
		return m;
	}
	// FUN_0056ea30(rayon, &centre) (méthode du modèle, lue à l'assembleur de 0x56ea30 à 0x56ea4b, ret 8) : le rayon en +0xc, puis les
	// trois mots du centre.
	static void PoserSphere(Modele *m, float rayon, const float *centre) {
		m->rayon = rayon;
		for(int k = 0; k < 3; k++) m->centre[k] = centre[k];
	}
	// FUN_005646e0(&min, &max) (méthode d'une boîte, ici le +0x10 du modèle ; lue à l'assembleur de 0x5646e0 à 0x564749, ret 8) :
	// les trois réels de min puis ceux de max (fld, fstp). Le quatrième mot de chacun reçoit un mot de la pile que rien n'a écrit
	// ([esp+0xc] de sa propre réserve) : il n'est pas touché ici.
	static void PoserBoite(float *boite, const float *min, const float *max) {
		for(int k = 0; k < 3; k++){ boite[k] = min[k]; boite[4 + k] = max[k]; }
	}
	// FUN_005647d0(&a, &b) (méthode d'une ligne, lue à l'assembleur de 0x5647d0 à 0x5647f9, ret 8) : les trois mots de a en +0, ceux
	// de b en +0x10.
	static void PoserLigne(Ligne *l, const float *a, const float *b) {
		for(int k = 0; k < 3; k++){ l->a[k] = a[k]; l->b[k] = b[k]; }
	}

	// Les réels que 005712f0 pose avant les modèles (de 0x5714f6 à 0x571532) : 0xcf311c au réel 0x90d0a8 (0,35, le rayon des
	// sphères), 0xcf3118 au réel 0x91c104 (0,54), 0xcf3114 et 0xcf3110 au réel 0x91c100 (0,95), 0xcf310c au réel 0x91c0fc (1,55).
	struct Reels { float cf310c = 1.5499999523162842f, cf3110 = 0.949999988079071f, cf3114 = 0.949999988079071f,
	                     cf3118 = 0.5400000214576721f, cf311c = 0.3499999940395355f; };

	// Ce que chaque modèle reçoit après ses sphères, le même code trois fois (0x571714, 0x571859, 0x5719ab) : la sphère englobante
	// de centre (0, 0, 1) et de rayon 1 (fld1), la boîte de (−0xcf311c, −0xcf311c, 0) à (0xcf311c, 0xcf311c, 0xcf310c + 0xcf311c),
	// soit ±0,35 et z de 0 à 1,9 ; le mot +0x30 à 0 ; des données neuves (FUN_0056d980) en +0x38, avec ses sphères en +0 et leur
	// nombre en +0x1e.
	static void Finir(Modele *m, Donnees *d, const Reels &r, const Sphere *spheres, int8 n) {
		const float c[3] = {0.0f, 0.0f, 1.0f};
		PoserSphere(m, 1.0f, c);
		float haut = (float)((double)r.cf310c + r.cf311c);
		const float mx[3] = {r.cf311c, r.cf311c, haut}, mn[3] = {-r.cf311c, -r.cf311c, 0.0f};
		PoserBoite(m->min, mn, mx);
		m->o30 = 0;
		ConstruireDonnees(d);
		m->donnees = d;
		d->nSpheres = n;
		d->spheres = spheres;
	}
	// Une sphère de rayon 0xcf311c au-dessus de l'origine, de surface 0x1a (l'octet +0x10 ; +0x11 à 0), comme les boucles de
	// 0x571670, 0x57184b et 0x57199d les posent.
	static void PoserSphereDuModele(Sphere *s, float z, float rayon) {
		s->centre[0] = 0.0f; s->centre[1] = 0.0f; s->centre[2] = z; s->rayon = rayon; s->surface = 0x1a; s->o11 = 0;
	}

	// Le modèle 0xcf3124 (de 0x57159c à 0x5717d5) : quatre sphères (0x50 octets) aux z 0xcf311c, 0xcf3110, 0xcf310c (rayon 0xcf311c)
	// et au z du réel 0x90cec8 (1,1 ; rayon 0xcf3118, 0,54) ; deux lignes (0x40 octets) qui partent du centre P de la sphère 1
	// (0, 0, 0,95) vers P + (−0,707, 0,707, 0) (le réel 0x900d48, puis 0x90d0bc) et P + (0,707, 0,707, 0) (0x90d0bc deux fois),
	// chaque somme par FUN_00412850 ; ses données reçoivent 4 sphères (+0x1e), les lignes en +4 et 0 ligne (l'octet +0x20 : la
	// méthode +0xa4 de CPed le passe à 2 avant de s'en servir). Ces données sont aussi gardées au mot 0xcf315c.
	struct Joueur { Modele m; Donnees d; Sphere s[4]; Ligne l[2]; };
	static void PoserCf3124(Joueur *j, const Reels &r) {
		ConstruireModele(&j->m);
		PoserSphereDuModele(&j->s[0], r.cf311c, r.cf311c);
		PoserSphereDuModele(&j->s[1], r.cf3110, r.cf311c);
		PoserSphereDuModele(&j->s[2], r.cf310c, r.cf311c);
		PoserSphereDuModele(&j->s[3], 1.100000023841858f, r.cf3118);
		const float *P = j->s[1].centre;
		const float v1[3] = {-0.7070000171661377f, 0.7070000171661377f, 0.0f}, v2[3] = {0.7070000171661377f, 0.7070000171661377f, 0.0f};
		float b[3];
		for(int k = 0; k < 3; k++) b[k] = (float)((double)P[k] + v1[k]);
		PoserLigne(&j->l[0], P, b);
		for(int k = 0; k < 3; k++) b[k] = (float)((double)P[k] + v2[k]);
		PoserLigne(&j->l[1], P, b);
		Finir(&j->m, &j->d, r, j->s, 4);
		j->d.lignes = j->l;
		j->d.nLignes = 0;
	}
	// Le modèle 0xcf3128 (de 0x5717d8 à 0x5718f6) : deux sphères (0x28 octets) aux z 0xcf3110 et 0xcf310c, de rayon 0xcf311c. La
	// méthode +0xa4 de CPed déplace la première (son z et son rayon : +0x1604, +0x1608 du piéton).
	struct Deux { Modele m; Donnees d; Sphere s[2]; };
	static void PoserCf3128(Deux *x, const Reels &r) {
		ConstruireModele(&x->m);
		PoserSphereDuModele(&x->s[0], r.cf3110, r.cf311c);
		PoserSphereDuModele(&x->s[1], r.cf310c, r.cf311c);
		Finir(&x->m, &x->d, r, x->s, 2);
	}
	// Le modèle 0xcf312c, celui des piétons (de 0x5718fa à 0x571a48) : trois sphères (0x3c octets) aux z 0xcf311c, 0xcf3110 et
	// 0xcf310c, de rayon 0xcf311c. Sa sphère englobante (0, 0, 1) de rayon 1 est celle que FUN_00466b50 et FUN_00465cc0 rendent
	// pour un piéton.
	struct Trois { Modele m; Donnees d; Sphere s[3]; };
	static void PoserCf312c(Trois *x, const Reels &r) {
		ConstruireModele(&x->m);
		PoserSphereDuModele(&x->s[0], r.cf311c, r.cf311c);
		PoserSphereDuModele(&x->s[1], r.cf3110, r.cf311c);
		PoserSphereDuModele(&x->s[2], r.cf310c, r.cf311c);
		Finir(&x->m, &x->d, r, x->s, 3);
	}
};
