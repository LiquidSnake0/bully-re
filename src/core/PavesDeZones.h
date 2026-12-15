// Le pool 0xcf306c : des pavés nommés, chacun avec un masque de zones et un rectangle au sol. Créé par 00570450 (lu à
// l'assembleur jusqu'à 0x5704b7, non recréé) : un CPool (src/core/Pools.h) de 0x1c octets, 500 entrées (+8 = 0x1f4), entrées non
// construites (+0x19 à 0), dont 0056f370 fait des entrées de 0x30 octets ; puis une première entrée « generic »
// (FUN_0056f6f0 avec 0x902af4). Ce qui remplit les masques et les rectangles n'est pas lu (supposé : la diffusion des zones).
// FUN_005701e0 le lit pour trouver la zone d'un point (le piéton sans sol de 004812d0, src/peds/Pose.h, TesterSolDuPieton).
#pragma once
#include "Pools.h"
#include "ActionTree.h"
#include <cstring>

struct CPaveDeZone {
	uint32 zones[2];        // +0x00, +0x04 : un bit par zone, -1 à la création
	float xMin, yMax;       // +0x08, +0x0c
	float xMax, yMin;       // +0x10, +0x14
	uint32 nom;             // +0x18 : HashString du nom (0x576d80, ActionHash)
	uint32 champ1c, champ20;// +0x1c, +0x20 : 0 à la création
	int16 champ24, champ26; // +0x24 = 0x7fff, +0x26 = 0x8000 à la création
	uint8 charge;           // +0x28 : le pavé compte pour FUN_005701e0
	uint8 octet29, octet2a, octet2b;
	uint32 champ2c;
};
static_assert(sizeof(CPaveDeZone) == 0x30, "CPaveDeZone : 0x30 octets");

// FUN_0056eca0 (méthode du pool, ecx ; lue à l'assembleur, 114 octets) : la première entrée libre (le bit 7 de son octet) à
// partir de +0x14, en revenant une seule fois à 0 au bout du pool (nil au second tour) ; +0x14 reste sur l'entrée prise. Son
// octet perd le bit 7 et ses 7 bits de référence avancent de 1 (« x ^= ((x + 1) ^ x) & 0x7f ») ; l'entrée est mise à zéro sur
// 0x30 octets.
inline void *
NouvelleEntreeDuPool(CPool &p)
{
	uint8 *drapeaux = p.m_flags;
	bool tour = false;
	if((drapeaux[p.m_allocPtr] & 0x80) == 0){
		do{
			p.m_allocPtr++;
			if(p.m_size <= p.m_allocPtr){
				if(tour) return nil;
				p.m_allocPtr = 0;
				tour = true;
			}
		}while((drapeaux[p.m_allocPtr] & 0x80) == 0);
	}
	drapeaux[p.m_allocPtr] &= 0x7f;
	uint8 &x = p.m_flags[p.m_allocPtr];
	x ^= (uint8)(((uint8)(x + 1) ^ x) & 0x7f);
	void *e = p.m_entries + p.m_entrySize * p.m_allocPtr;
	memset(e, 0, 0x30);
	return e;
}

// FUN_0056f6f0(nom) (lue à l'assembleur de 0x56f6f0 à 0x56f77e) : une entrée de 0xcf306c par FUN_0056eca0 ; le rectangle vide
// (xMin et yMin au réel 0x903498, 1 000 000 ; xMax et yMax au réel 0x903494, -1 000 000), les quatre octets +0x28 à +0x2b à
// 0, les deux masques à -1, +0x24 à 0x7fff, +0x26 à 0x8000, +0x18 le nom haché, +0x1c et +0x20 à 0 ; rend le numéro de
// l'entrée ((entrée - +0) / +0xc). Sans entrée libre, le jeu écrit à partir de l'adresse 0 : ici, -1.
inline int32
AjouterPave(CPool &p, const char *nom)
{
	CPaveDeZone *e = (CPaveDeZone *)NouvelleEntreeDuPool(p);
	if(e == nil) return -1;
	e->xMin = e->yMin = 1000000.0f;
	e->xMax = e->yMax = -1000000.0f;
	e->charge = e->octet29 = e->octet2b = e->octet2a = 0;
	e->zones[0] = e->zones[1] = 0xffffffffu;
	e->champ24 = 0x7fff;
	e->champ26 = (int16)0x8000;
	e->nom = ActionHash(nom);
	e->champ1c = e->champ20 = 0;
	return (int32)(((uint8 *)e - p.m_entries) / p.m_entrySize);
}

// FUN_005701e0(point, &zone) (lue à l'assembleur de 0x5701e0 à 0x57031c, 309 octets) : les entrées 1 à 499 du pool (l'entrée
// 0, « generic », n'est jamais lue ; la borne 0x1f4 est écrite dans le code), sans les libres, les nulles ni celles dont
// l'octet +0x28 est baissé. Les deux masques sont parcourus quatre bits par quatre bits (« test bl,0xf », « shr ebx,4 ») ;
// les groupes non nuls sont comptés, et au premier la zone prend le rang du plus haut bit levé du mot (une boucle de
// « shr eax,1 ») : le rang dans son mot, sans 32 pour le second. Au deuxième groupe non nul le pavé est écarté. Avec un
// seul, le point doit être dans le rectangle, bords compris : xMin ≤ x ≤ xMax et yMin ≤ y ≤ yMax (les quatre fcompp). Le
// premier pavé qui convient donne la zone, et rend vrai ; sinon faux, la zone non écrite.
inline bool
ZoneDuPoint(const CPool &p, const float point[2], int32 *zone)
{
	for(int32 i = 1; i < 0x1f4; i++){
		if(p.m_flags[i] & 0x80) continue;
		const CPaveDeZone *e = (const CPaveDeZone *)(p.m_entries + p.m_entrySize * i);
		if(e == nil || e->charge == 0) continue;
		int32 groupes = 0, z = 0;
		for(int32 j = 0; j < 2; j++){
			uint32 mot = e->zones[j];
			for(uint32 b = mot; b != 0; b >>= 4){
				if((b & 0xf) == 0) continue;
				groupes++;
				if(groupes == 1){ z = 0; for(uint32 r = mot >> 1; r != 0; r >>= 1) z++; }
				else break;
			}
			if(groupes > 1) break;
		}
		if(groupes != 1) continue;
		if(e->xMin <= point[0] && point[0] <= e->xMax && e->yMin <= point[1] && point[1] <= e->yMax){
			*zone = z;
			return true;
		}
	}
	return false;
}
