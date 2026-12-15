// Poser un piéton : la pose des scripts (FUN_005c74a0, PedSetPosXYZ et PedSetPosPoint), la pose au sol de FUN_00473d10, et la
// distance du centre à la base du modèle (FUN_00465fc0, FUN_0051ae00). Lues à l'assembleur.
#pragma once
#include "../collision/Sol.h"
#include <cmath>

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

// FUN_0041a460 (46 octets, cdecl : a, b ; lue à l'assembleur de 0x41a460 à 0x41a48d) : rand() (85c6ca) en fild, divisé par le
// double 32767 (0x900ce8), fois (b − a), plus a ; fstp en float. `tirage` tient lieu de rand().
inline float
TirageEntre(float a, float b, int tirage)
{
	return (float)((double)tirage / 32767.0 * ((double)b - (double)a) + (double)a);
}

// FUN_004301d0 (11 octets ; lue à l'assembleur) : l'octet de la table 0x901dd0 au rang de la zone. Les 64 premiers octets (une
// zone par code, AREA_MAX), lus dans bully.exe : 1 pour les zones 0, 1, 22, 31, 42 et 43, 0 ailleurs. Au-delà, 0 (supposé).
inline bool
OctetDeZone(int32 zone)
{
	static const uint8 table[64] = {1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
	                                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	return zone >= 0 && zone < 64 && table[zone] != 0;
}

// FUN_00477660 (107 octets, ecx = le piéton ; lue à l'assembleur de 0x477660 à 0x4776ca) : la distance du joueur ([0xc1aea8]) au
// piéton, leurs positions prises à la matrice +0x30 (sinon +4). FUN_00414a20(&d, joueur, piéton) : d = joueur − piéton, chaque
// composante en float ; puis z² + (y² + x²) en pile x87, fstp en float, fabs, fstp, la racine 85c4d0, fstp en float.
inline float
DistanceAuJoueur(const CVector &joueur, const CVector &pieton)
{
	float dx = joueur.x - pieton.x, dy = joueur.y - pieton.y, dz = joueur.z - pieton.z;
	float s = (float)((double)dz * dz + ((double)dy * dy + (double)dx * dx));
	s = fabsf(s);
	return (float)sqrt((double)s);
}

// Ce que 004812d0 (la mise à jour d'un CPed) fait d'un piéton sans sol, lu à l'assembleur de 0x4813ab à 0x4815c4. Rien (rend
// SANS_SOL_HORS_TEST) si le type +0x1310 vaut 13, si l'octet +0x1570 ne vaut pas 2 ou s'il a une entité de sol (+0x1758). Sinon :
// - la position (la matrice +0x30, sinon +4), z plus FUN_00465fc0 du piéton (fadd, fstp en float) ;
// - 005701e0(&position, &zone), la zone valant d'abord la zone visible (0xbd1008) : elle cherche, parmi les entrées 1 à 499 du
//   pool 0xcf306c dont l'octet +0x28 est levé et dont le masque de zones (+0, +4) n'a qu'un groupe de quatre bits non nul, la
//   première dont le pavé (x de +8 à +0x10, y de +0x14 à +0xc) contient le point ; trouvée, la zone devient le rang du plus haut
//   bit de ce mot et elle rend 1 ; sinon 0, la zone reste la visible (lue à l'assembleur le 15.12 et refaite : ZoneDuPoint,
//   src/core/PavesDeZones.h ; l'outil n'a pas les pavés : `zoneDuPoint`) ;
// - si la zone est la visible (0x481437), que FUN_004301d0 l'accepte et que le piéton est à plus de 80 m du joueur (FUN_00477660,
//   le réel 0x9051d8 ; « test ah, 0x41 / jne » : 80 ou moins, pas de recherche) : r = FUN_0041a460(0,1 (0x900170), [0xcf311c])
//   (0,35 : posé par 005712f0 depuis le réel 0x90d0a8), puis FUN_00463450(x + r, y + r, z, &trouvé, 9) (0x4814c9) et, sans sol,
//   FUN_00463450(x − r, y − r, z, &trouvé, 9) (0x481519) : deux lignes verticales en diagonale, pas au-dessus et au-dessous ;
//   l'octet trouvé remplace celui de 005701e0 ;
// - trouvé (0x4815a6) : le véhicule +0x1554 reçoit sa méthode +0x1c(0), le bit 2 de +0x1e24 est levé, +0x1358 vaut 0, et la mise
//   à jour continue (SANS_SOL_SOL) ;
// - sinon (0x48152a) : +0x40 vaut 0 ; si le bit 2 de +0x1e24 était levé, le véhicule reçoit +0x1c(1), sinon le piéton est reposé
//   à la position (z compris le décalage) par 0041ecd0 ; le bit 2 baissé, +0x15e8, +0x15ec et +0x15f0 valent 1000 (0x900f40) et
//   +0x1358 vaut 1 ; la mise à jour s'arrête là (0x48159b, et 0x481f0e quand le bit était baissé) : SANS_SOL_FIGE.
// `zoneDuPoint(p, &zone)` : 005701e0 ; `hasard()` : rand() ; `vehicule(octet)` : la méthode +0x1c du véhicule ; `reposer(p)` :
// 0041ecd0.
enum { SANS_SOL_HORS_TEST = 0, SANS_SOL_SOL = 1, SANS_SOL_FIGE = 2 };
struct CPietonSansSol {
	int32 f40 = 1;              // +0x40
	bool bit2 = false;          // le bit 2 de +0x1e24
	int32 f1358 = 0;            // +0x1358
	float f15e8[3] = {0, 0, 0}; // +0x15e8, +0x15ec, +0x15f0
};
template<class Z, class H, class L, class V, class R>
inline int
TesterSolDuPieton(int32 type1310, uint8 octet1570, bool entiteSol, CVector pos, float base, bool aVehicule, const CVector &joueur,
                  int32 zoneVisible, Z &&zoneDuPoint, H &&hasard, L &&ligne, V &&vehicule, R &&reposer, CPietonSansSol &e)
{
	if(type1310 == 13 || octet1570 != 2 || entiteSol) return SANS_SOL_HORS_TEST;
	const float distance = DistanceAuJoueur(joueur, pos);   // la position du piéton, sans le décalage
	pos.z = (float)((double)base + (double)pos.z);
	int32 zone = zoneVisible;
	bool trouve = zoneDuPoint(pos, &zone);
	if(zone == zoneVisible && OctetDeZone(zone) && !(distance <= 80.0f)){
		float r = TirageEntre(0.1f, 0.35f, hasard());   // [0xcf311c] = 0,35
		HauteurDuPoint((float)((double)pos.x + r), (float)((double)pos.y + r), pos.z, &trouve, 9, ligne);
		if(!trouve) HauteurDuPoint((float)((double)pos.x - r), (float)((double)pos.y - r), pos.z, &trouve, 9, ligne);
	}
	if(trouve){
		if(aVehicule) vehicule(0);
		e.bit2 = true;
		e.f1358 = 0;
		return SANS_SOL_SOL;
	}
	e.f40 = 0;
	if(e.bit2){
		if(aVehicule) vehicule(1);
		else reposer(pos);
		e.bit2 = false;
		e.f15e8[0] = e.f15e8[1] = e.f15e8[2] = 1000.0f;
		e.f1358 = 1;
	}
	return SANS_SOL_FIGE;
}
