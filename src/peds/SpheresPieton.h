#pragma once

#include <cmath>
#include "../common.h"

// Les six sphères d'un piéton vues de dehors, et la condition TargetRelativePedCollisionSpheres qui les lit.

// FUN_004744e0(i, centre, rayon) (méthode d'un piéton, ret 0xc, lue à l'assembleur de 0x4744e0 à 0x474614, 311 octets) : le
// centre dans le monde et le rayon de sa sphère de rang i.
//  - le modèle du piéton (le mot court +0x10e) est l'un des quatre des mots 0xbf42dc, 0xbf42d4, 0xbf42d0 et 0xbf42cc
//    (`sansSpheres` ; ces quatre modèles ne sont pas suivis), ou i vaut 6 ou plus (comparaison signée) : le centre est la
//    position du piéton (le +0x30 de sa matrice, ou son +4), le rayon le réel 0xcf311c (`rayonCommun`) ; vrai ;
//  - sinon, le mot +0xa4 du piéton nul : le centre est la position de l'os de rang [+0x1d64 + 4 i] (le +0x24 de son
//    NiTransform de 0x34 octets, dans la table [[+0x114] + 0x14] + 8 : `os(rang, sortie)`), le rayon [+0x1d7c + 4 i] ; vrai ;
//    ce sont les six os et les six rayons de la fiche FightCollisionButes (src/collision/ModelePieton.h) ;
//  - sinon (+0xa4 non nul, non suivi) : seules les sphères 1, 2 et 4 existent, les autres rendent faux ; le centre est la
//    position du piéton plus (FUN_00412850) le centre de la sphère 1, 2 ou 0 du modèle unique (0xcf312c, +0x38, des sphères
//    de 0x14 octets : `modeleUnique`), le rayon `rayonCommun`.
template<class OS>
inline bool
SphereDuPieton(bool sansSpheres, int32 i, bool motA4, const float *pos, const int32 *rangs, const float *rayons, OS &&os,
               const float (*modeleUnique)[3], float rayonCommun, float *centre, float *rayon)
{
	if(sansSpheres || i >= 6){
		centre[0] = pos[0]; centre[1] = pos[1]; centre[2] = pos[2];
		*rayon = rayonCommun;
		return true;
	}
	if(!motA4){
		os(rangs[i], centre);
		*rayon = rayons[i];
		return true;
	}
	int32 k;
	if(i == 1) k = 1;
	else if(i == 2) k = 2;
	else if(i == 4) k = 0;
	else return false;
	centre[0] = pos[0] + modeleUnique[k][0]; centre[1] = pos[1] + modeleUnique[k][1]; centre[2] = pos[2] + modeleUnique[k][2];
	*rayon = rayonCommun;
	return true;
}

// FUN_00432830(a, b) (cdecl, lue à l'assembleur de 0x432830 à 0x432901, 210 octets) : chaque angle moins 2π (le réel
// 0x9f4794) fois la partie entière (0085c6f0, la troncature) de l'angle × 1/2π (le double 0x903338), plus 2π s'il est
// strictement négatif ; puis b − a (dans cet ordre), moins 2π au-dessus de π (le double 0x900160), plus 2π sous −π (le
// double 0x900cf8). Chaque étape arrondie à float.
inline float
EcartDesAngles(float a, float b)
{
	const float deuxPi = 6.2831854820251465f;
	const double inverse = 0.15915493866300567, pi = 3.1415927410125732;
	float ra = (float)((double)a - (double)(int)((double)a * inverse) * (double)deuxPi);
	if(ra < 0.0f) ra = (float)((double)ra + (double)deuxPi);
	float rb = (float)((double)b - (double)(int)((double)b * inverse) * (double)deuxPi);
	if(rb < 0.0f) rb = (float)((double)rb + (double)deuxPi);
	float e = (float)((double)rb - (double)ra);
	if((double)e > pi) e = (float)((double)e - 6.2831854820251465);     // le double 0x9009b0
	if((double)e < -pi) e = (float)((double)e + 6.2831854820251465);
	return e;
}

// FUN_00432e60(x) (cdecl, 45 octets) : 00432d90(x − π) + π. De 00432d90, seule la branche des petits angles est refaite ici
// (moins 2π tant que l'angle dépasse π, plus 2π tant qu'il est sous −π) ; celle des grands (au-delà du réel 0xbd3e70, par
// 00432d20) ne l'est pas.
inline float
RamenerAutourDePi(float x)
{
	const double pi = 3.1415927410125732;
	const float deuxPi = 6.2831854820251465f;
	float v = (float)((double)x - pi);
	while((double)v > pi) v = (float)((double)v - (double)deuxPi);
	while((double)v < -pi) v = (float)((double)deuxPi + (double)v);
	return (float)((double)v + pi);
}

// FUN_005ff1d0, la condition TargetRelativePedCollisionSpheres (table 0x9371d0 ; lue à l'assembleur de 0x5ff1d0 à 0x5ff419,
// 588 octets). L'autre est la cible de genre 0 (FUN_00477ab0), sinon celle du composant de visée (+0x1c8, FUN_004d7630),
// sinon le +0x544 du piéton ; il faut un piéton (les trois bits bas de +0x108 à 3). Ses sphères sont prises dans l'ordre, de
// 0 à 5 (FUN_004744e0 ; une sphère absente est passée) : la première dont le centre est à moins de (+4) + son rayon de la
// position du piéton, strictement (la distance dans l'espace, arrondie à float), décide seule :
//  - `avant` : l'avant du piéton (FUN_00415350, qui écrase le vecteur vers la sphère : il ne sert qu'à la distance) ;
//  - `droite` : la première ligne de sa matrice (sans matrice, FUN_004734b0 : CSolDuPieton::DroiteParLePlacement) ;
//  - d : la position de l'autre moins celle du piéton, normée (FUN_00414cc0 ; ici un vecteur nul reste nul, une garde de
//    l'hôte) ;
//  - l'angle : l'arc cosinus borné (FUN_00413c10) de avant · d ; si droite · d est strictement négatif (comparé au réel
//    0x8ff1f0, 0), 2π (le réel 0xb0aabc) moins l'angle ;
//  - vrai si |FUN_00432830(angle, +8)|, passé par FUN_00432e60, ne dépasse pas +0xc.
// Aucune sphère assez proche : faux. `sphere(i, centre, rayon)` est FUN_004744e0 sur l'autre.
template<class SPHERE>
inline bool
PresDesSpheresDeLaCible(const float *pos, const float *avant, const float *droite, const float *posAutre, SPHERE &&sphere,
                        float seuil, float vise, float tolerance)
{
	for(int32 i = 0; i < 6; i++){
		float centre[3] = {0.0f, 0.0f, 0.0f}, rayon = 0.0f;
		if(!sphere(i, centre, &rayon)) continue;
		float vx = centre[0] - pos[0], vy = centre[1] - pos[1], vz = centre[2] - pos[2];
		float carre = vx * vx + vy * vy + vz * vz;
		float distance = (float)sqrt((double)fabsf(carre));
		if(!(seuil + rayon > distance)) continue;
		float d[3] = {posAutre[0] - pos[0], posAutre[1] - pos[1], posAutre[2] - pos[2]};
		float n = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
		if(n > 0.0f){ d[0] /= n; d[1] /= n; d[2] /= n; }
		float c = avant[1] * d[1] + avant[0] * d[0] + avant[2] * d[2];
		float angle = c >= 1.0f ? 0.0f : c <= -1.0f ? 3.14159265f : acosf(c);
		float cote = droite[1] * d[1] + droite[0] * d[0] + droite[2] * d[2];
		if(cote < 0.0f) angle = 6.2831854820251465f - angle;
		float e = RamenerAutourDePi(fabsf(EcartDesAngles(angle, vise)));
		return tolerance >= e;
	}
	return false;
}
