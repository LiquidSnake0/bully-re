// La matrice d'une entité qui n'en a pas : son placement (+4 : la position, puis le cap en +0xc, le +0x10 de l'entité) posé dans
// une matrice. Trois fonctions lues à l'assembleur : FUN_00412ad0 (une matrice tournée autour de z), FUN_0046db50 (la matrice
// d'un placement) et FUN_0046dbd0 (la matrice d'une entité, la sienne ou celle de son placement). La poussée d'un CPhysical
// (FUN_0046a800, src/entities/Poussee.h) et la sphère d'une entité (FUN_00465bc0, src/objects/Projectiles.h) passent par
// FUN_0046dbd0.
#pragma once
#include "../common.h"
#include <cmath>

struct CPlacementMatrice {
	// FUN_00412ad0(angle) (méthode d'une matrice, lue à l'assembleur de 0x412ad0 à 0x412b4b, ret 4) : un angle nul (fucom contre 0,
	// test ah,0x44, jp : l'égalité seule) donne c = 1 et s = 0 ; sinon c = cos(angle) (0085ad50) et s = sin(angle) (0085aec0), chacun
	// rangé en float. La droite (+0) = (c, s, 0), l'avant (+0x10) = (−s, c, 0), le haut (+0x20) = (0, 0, 1). La position (+0x30) et
	// les quatrièmes mots des lignes ne sont pas écrits.
	static void TournerZ(float *m, float angle) {
		float c = 1.0f, s = 0.0f;
		if(angle != 0.0f){ c = (float)std::cos((double)angle); s = (float)std::sin((double)angle); }
		m[0] = c; m[1] = s; m[2] = 0.0f;
		m[4] = -s; m[5] = c; m[6] = 0.0f;
		m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f;
	}
	// FUN_0046db50(&matrice) (méthode d'un placement, lue à l'assembleur de 0x46db50 à 0x46db9e, ret 4) : la matrice tournée de son
	// cap (+0xc ; FUN_00412ad0), puis ses trois réels de position (+0, +4, +8) en +0x30, +0x34, +0x38 (fld, fstp). Le mot +0x3c reçoit
	// un mot de sa pile que rien n'a écrit ([esp+0x14]) : il n'est pas touché ici.
	static void Matrice(const float *placement, float *m) {
		TournerZ(m, placement[3]);
		m[12] = placement[0]; m[13] = placement[1]; m[14] = placement[2];
	}
	// FUN_0046dbd0() (méthode d'une entité, lue à l'assembleur de 0x46dbd0 à 0x46dbe9) : sa matrice (+0x14) si elle en a une ; sinon
	// la matrice de la globale 0xc2ab18, posée depuis son placement (+4) par FUN_0046db50, et rendue. `globale` tient lieu de 0xc2ab18.
	static const float *MatriceEntite(const float *matrice14, const float *placement, float *globale) {
		if(matrice14) return matrice14;
		Matrice(placement, globale);
		return globale;
	}
};
