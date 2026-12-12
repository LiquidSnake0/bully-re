// La hauteur du sol sous un point : FUN_00463560 et FUN_00473680, lues à l'assembleur. La ligne verticale elle-même
// (00462870, CWorld : la case de la grille des secteurs, 0xc1b178, puis 004610b0 sur ses listes) n'est pas recréée : elle
// est un argument, comme les primitives du test général (Balayes.h).
#pragma once
#include "../common.h"

// Le contact que remplit la ligne, tel que 00463560 le pose sur sa pile (le même que celui du test général, Balayes.h) : le
// point en +0, une référence d'entité en +0xc (nulle au départ, déliée à la fin par 00465690 si la ligne en a posé une), la
// normale en +0x10, la fraction en +0x24 (FLT_MAX, 0x9009b8, au départ). Les autres champs (+0x1c à +0x22) partent à 0.
struct CContactSol {
	CVector point = CVector(0.0f, 0.0f, 0.0f);
	CVector normale = CVector(0.0f, 0.0f, 0.0f);
	float fraction = 3.4028234663852886e+38f;
};

// FUN_00473680 (23 octets, cdecl, un réel ; lue à l'assembleur de 0x473680 à 0x473696) : fld r, fld1, fsubrp (de e1 : 1 − r),
// fmul du double 0x90ce50 (0,43 en float, 0,4300000071525574), arrondi en float (fstp, fld). Appelée par FUN_00463560 avec la
// composante z de la normale du sol : 0 sur un sol plat, 0,43 sur un mur ; aussi par 004626f0 et 004b6b00 (non lues).
inline float
DecalageDePente(float r)
{
	return (float)((1.0 - (double)r) * 0.4300000071525574);
}

// FUN_00463560 (281 octets, cdecl à cinq arguments : x, y, z, l'adresse d'un octet « trouvé » (peut être nulle), des
// drapeaux ; lue à l'assembleur de 0x463560 à 0x463678) : la hauteur du sol sous (x, y, z).
// - le contact sur sa pile (CContactSol), le point de départ (x, y, z) ;
// - 00462870(&départ, z − 100 (le double 0x900130, soustrait puis arrondi en float), &contact, &entité, drapeaux, 0) : la ligne
//   verticale de z à z − 100 ; les drapeaux lui sont passés tels quels (0xb depuis la chute FUN_00473a70, 1 depuis
//   0048af70 ; ce qu'ils choisissent n'est pas lu) ;
// - rien de touché : l'octet trouvé (s'il est donné) à 0, la référence du contact déliée si elle n'est pas nulle (00465690,
//   la même des deux côtés du test de 0xc2a8e8), et 0 est rendu (fldz) ;
// - touché : l'octet à 1 ; le z du point (+8) plus FUN_00473680(z de la normale, +0x18), arrondi en float (fstp) ; la
//   référence déliée de même ; ce réel est rendu.
// `ligne(départ, zFin, drapeaux, contact)` tient lieu de 00462870 : vrai si elle touche, le contact rempli.
template<class L>
inline float
HauteurDuSol(float x, float y, float z, bool *trouve, uint32 drapeaux, L &&ligne)
{
	CContactSol c;
	const CVector depart(x, y, z);
	const float fin = (float)((double)z - 100.0);
	if(!ligne(depart, fin, drapeaux, c)){
		if(trouve) *trouve = false;
		return 0.0f;
	}
	if(trouve) *trouve = true;
	return (float)((double)DecalageDePente(c.normale.z) + (double)c.point.z);
}
