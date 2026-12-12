// Poser un piéton : la pose des scripts (FUN_005c74a0, PedSetPosXYZ et PedSetPosPoint), la pose au sol de FUN_00473d10, et la
// distance du centre à la base du modèle (FUN_00465fc0, FUN_0051ae00). Lues à l'assembleur.
#pragma once
#include "../collision/Sol.h"

// FUN_0051ae00 (71 octets, cdecl, l'entité ; lue à l'assembleur de 0x51ae00 à 0x51ae46) : le modèle de collision de l'entité.
// Si son genre (les trois bits bas de l'octet +0x108) vaut 6, que 004ea210 (non lue) est vraie sur elle et que son modelinfo
// (ms_modelInfoPtrs, 0xc67738, au rang du mot signé +0x10e) a un modèle en +0x80, celui-là ; sinon le +0xc du modelinfo.
template<class T>
inline T *
ModeleDeCollision(uint8 octet108, bool test4ea210, T *modele80, T *modele0c)
{
	if((octet108 & 7) == 6 && test4ea210 && modele80) return modele80;
	return modele0c;
}

// FUN_00465fc0 (47 octets, ecx = l'entité ; lue à l'assembleur de 0x465fc0 à 0x465fee) : FUN_0051ae00, puis les quatre mots
// +0x10 à +0x1c du modèle recopiés sur la pile et fld du troisième (+0x18, le z du minimum de la boîte), fchs : la distance du
// centre de l'entité à la base de son modèle, −min.z. Pour un piéton, la boîte de CTempColModels::Initialise (005712f0) va
// de z = 0 à 1,9 : elle rend −0.
inline float
DistanceDuCentreALaBase(float minZ)
{
	return -minZ;
}

// FUN_00473d10 (162 octets, ecx = le piéton ; lue à l'assembleur de 0x473d10 à 0x473db1), appelée par 0048b970 pour l'allié
// qui passe avec le joueur : la position (la matrice +0x30, sinon +4) ; FUN_00463560(x, y, z + 1 (le double 0x8ff1d8, fstp en
// float), &trouvé, 1) ; sans sol, rien ; avec un sol, FUN_00465fc0 du piéton plus ce sol (fadd, fstp en float) pour z, et la
// méthode +0x38 du piéton (la pose) avec (x, y, ce z). `poser(position)` tient lieu de la méthode +0x38 ; rend vrai s'il a posé.
template<class L, class P>
inline bool
PlacerAuSol(const CVector &pos, float distanceBase, L &&ligne, P &&poser)
{
	bool trouve = false;
	float sol = HauteurDuSol(pos.x, pos.y, (float)((double)pos.z + 1.0), &trouve, 1, ligne);
	if(!trouve) return false;
	poser(CVector(pos.x, pos.y, (float)((double)distanceBase + (double)sol)));
	return true;
}

// FUN_005c74a0 (331 octets, cdecl : le piéton, l'adresse de la position ; lue à l'assembleur de 0x5c74a0 à 0x5c75ea), la pose de
// PedSetPosXYZ (005c8250, lue : le piéton par 005c7220(handle, 2), les trois nombres par 005d82a0) et de PedSetPosPoint
// (005c82c0). Sans piéton, rien. La position recopiée ; si z n'est pas strictement au-dessus de −20 (le réel 0xa14a8c ; fcompp,
// test ah,1), z = FUN_00463350(x, y, 1). Puis :
// - le joueur (+0x1310 = 13) : l'octet +0x8dc de [0x9e4f4c] à 1 (le fondu immédiat), son cap (atan2(−m.x de l'avant, m.y)
//   par 0085ceea avec une matrice, sinon +0x10), et 00415730 sur 0xbcc580 (position, cap, la zone visible 0xbd1008) : une
//   demande de zone, rien n'est posé ;
// - un piéton dans un véhicule (+0x1554) : le véhicule posé à (x, y, z + FUN_00465fc0 du véhicule) par sa méthode +0x38
//   (005db800 sur 0xd02850 est appelée deux fois avant, son résultat n'est pas gardé) ;
// - sinon le piéton posé à (x, y, z + FUN_00465fc0 du piéton) par sa méthode +0x38.
// `demanderZone(position)` et `poser(position)` tiennent lieu de 00415730 et de la méthode +0x38 ; `distanceBase` est
// FUN_00465fc0 de ce qui est posé.
template<class L, class Z, class P>
inline void
PoserPieton(bool joueur, CVector pos, float distanceBase, L &&ligne, Z &&demanderZone, P &&poser)
{
	if(!(-20.0f < pos.z)) pos.z = HauteurDuSolDepuis100(pos.x, pos.y, 1, ligne);
	if(joueur){
		demanderZone(pos);
		return;
	}
	poser(CVector(pos.x, pos.y, (float)((double)distanceBase + (double)pos.z)));
}

// FUN_0048af70 (ret 4, ecx = le gestionnaire, le piéton en argument ; lue à l'assembleur de 0x48af70 à 0x48b2d6), appelée par
// 0048b970 pour l'allié qui passe avec le joueur au bout d'un changement de zone. Sans piéton, rien. La base et le candidat partent
// du point d'arrivée (+0x8c4 de [0x9e4f4c]). Avec +0x153c et le joueur ([0xc1aea8]) pour premier meneur (00485410 sur +0x2f0) :
// la base devient la position du joueur plus 1,5 (le double 0x8ffa08) fois le vecteur que rend 004735a0 sur lui (chaque
// composante arrondie en float, 00412850) ; FUN_00463560(x et y du candidat, z de la base + 1 (0x8ff1d8), &trouvé, 1) donne au
// candidat son z s'il y a un sol ; à vue (0049e170), hors des zones interdites (0046ee60 sur 0xc2ab70) et sur le maillage
// (005eb670) lèvent un octet qui n'est relu qu'après la boucle (0x48b1ff), quand le compte vaut 201 : il ne change rien.
// Puis, pour i de 1 à 200 (0xc8) : x = base.x + (rand / 32767 (0x900ce8) × 6 (0x900978) − 3 (0x900988), en float), y de même
// (deux rand(), 0085c6ca, dans cet ordre) ; FUN_00463560(x, y, z du candidat + 1, &trouvé, 1) ; avec un sol, z du candidat = ce
// sol, et si les trois tests passent, le candidat est posé (la méthode +0x38 du piéton, 0x48b2ac). Après les 200 tirages :
// 0049d710 sur [0xc2c108] (la base, &candidat, 1, 0, 0, 0) ; faux, le candidat reprend la base ; puis FUN_00463560(candidat,
// z + 1, &trouvé, 1) : z = ce sol, sinon z plus FUN_00465fc0 du piéton ; il est posé. Rend le nombre de tirages faits (201
// après l'échec, comme le compteur esi) ; `poser` reçoit le point.
// `hasard()` : rand() ; `aVue`, `interdite`, `maillage` : 0049e170, 0046ee60 (vrai = interdite), 005eb670 ; `repli(base, &point)` :
// 0049d710 ; `decalage` : 1,5 fois le vecteur de 004735a0, ajouté à `joueur` quand `aDroiteDuJoueur`.
template<class H, class L, class V, class Z, class M, class R, class P>
inline int
PlacerAllie(const CVector &arrivee, bool aDroiteDuJoueur, const CVector &joueur, const CVector &vecteur, float distanceBase, H &&hasard,
            L &&ligne, V &&aVue, Z &&interdite, M &&maillage, R &&repli, P &&poser)
{
	CVector base = arrivee, cand = arrivee;
	if(aDroiteDuJoueur){
		CVector d((float)((double)vecteur.x * 1.5), (float)((double)vecteur.y * 1.5), (float)((double)vecteur.z * 1.5));
		base = CVector(joueur.x + d.x, joueur.y + d.y, joueur.z + d.z);
		bool t = false;
		float h = HauteurDuSol(cand.x, cand.y, (float)((double)base.z + 1.0), &t, 1, ligne);
		if(t) cand.z = h;
	}
	int i = 0;
	while(i < 200){
		i++;
		cand.x = base.x + (float)((double)hasard() / 32767.0 * 6.0 - 3.0);
		cand.y = base.y + (float)((double)hasard() / 32767.0 * 6.0 - 3.0);
		bool t = false;
		float h = HauteurDuSol(cand.x, cand.y, (float)((double)cand.z + 1.0), &t, 1, ligne);
		if(!t) continue;
		cand.z = h;
		if(aVue(cand) && !interdite(cand) && maillage(cand)){
			poser(cand);
			return i;
		}
	}
	i++;
	CVector r;
	cand = repli(base, &r) ? r : base;
	bool t = false;
	float h = HauteurDuSol(cand.x, cand.y, (float)((double)cand.z + 1.0), &t, 1, ligne);
	cand.z = t ? h : (float)((double)distanceBase + (double)cand.z);
	poser(cand);
	return i;
}
