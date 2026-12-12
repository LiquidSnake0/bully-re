// Ce que le piéton fait dans l'eau : la suite de FUN_00475650 (CPed, appelée par 004812d0 à chaque image), après le test de
// l'eau (CDeplacementPieton::TesterEau), les nœuds globaux qu'elle lit, et la chute (FUN_00473a70).
#pragma once
#include "../core/ActionController.h"
#include "../collision/Sol.h"
#include <cmath>

// FUN_005f3670 (89 octets, lue à l'assembleur de 0x5f3670 à 0x5f36c8 ; appelée par 0042f8d0, 0042fa40 et 0067c690) : cinq
// chemins résolus par 005f59b0(chemin, 0) dans cinq globales : 0x1b649b4 « /Global/HitTree/Base/HitTreeBase », 0x1b649b8
// « /Global/Actions/Swimming/Base », 0x1b649bc « /Global/NPCFacial », 0x1b649c0 « /Global/AI/InLiquid/IsSwimming », 0x1b649c4
// « /Global/Player/JumpActions/Jump/FallingOpps/FallingOppsBase » (les chaînes 0x92d37c, 0x92d35c, 0x92d348, 0x92d328 et
// 0x92d2ec). Nul quand le chemin ne se résout pas.
struct CNoeudsGlobaux {
	const CActionNode *coups = nil;     // 0x1b649b4
	const CActionNode *nage = nil;      // 0x1b649b8
	const CActionNode *visage = nil;    // 0x1b649bc
	const CActionNode *nageIA = nil;    // 0x1b649c0
	const CActionNode *chute = nil;     // 0x1b649c4
	void Resoudre(const CActionBank &b) {
		coups = b.Trouver("/Global/HitTree/Base/HitTreeBase");
		nage = b.Trouver("/Global/Actions/Swimming/Base");
		visage = b.Trouver("/Global/NPCFacial");
		nageIA = b.Trouver("/Global/AI/InLiquid/IsSwimming");
		chute = b.Trouver("/Global/Player/JumpActions/Jump/FallingOpps/FallingOppsBase");
	}
};

// La suite de FUN_00475650, lue à l'assembleur de 0x4756c9 à 0x47581c : rien si l'octet +0x16cc (dans l'eau) est baissé ;
// sinon, dans l'ordre :
// - la descente (la méthode +0x4c) de 0x1b649c0 (IsSwimming) sur le contexte de l'IA (+0x358 du composant +0x2e0) ; pour un
//   piéton qui n'est pas le joueur (+0x1310 ≠ 13, ebx = 13) et si elle rend un nœud : la laisse lâchée si son genre +0x360
//   n'est pas nul (004998f0 sur +0x358), puis FUN_005f3bc0(nœud, 0, 0) sur le contrôleur de l'IA (+0x290) : une demande de
//   priorité 0 ;
// - pour tous : la descente de 0x1b649b8 (Swimming/Base) sur le contexte +0x300 et, s'il rend un nœud, ses pistes ajoutées au
//   contrôleur d'actions (+0x258, FUN_005f4960) ;
// - la santé +0x1cb8 remise à 1 si elle n'est pas strictement positive (fldz, fcomp, test ah,1 : 0 < santé passe) ;
// - « dans un saut » : PedMePlaying(1, 1) (FUN_005f46a0 sur +0x258) de 0x1b652b8 (« Jump », posé en 0x617c1f depuis
//   0x90e53c), sinon de 0x1b652bc (« JumpActions », 0x932a3c) ;
// - l'octet global 0xc2b1b4 (le plouf joué) : baissé et dans un saut, le son « Jump_Splash » (0x90ce90) à la position du
//   piéton (00595a30 puis 0059b750 sur 0xcf3da0 ; l'outil n'a pas le son) et l'octet levé ; hors d'un saut, il retombe ;
// - le réel +0x18d8 (le temps du glissement sur une pente, 0047a130) remis à 0.
// `ia` : le contrôleur de l'IA, nul si le piéton n'en a pas. Rend vrai quand le plouf est joué.
struct CNage {
	bool laisseLachee = false, demandeIA = false, pistesAjoutees = false, ploufJoue = false;
};

inline CNage
NageDuPieton(const CActionBank &b, const CNoeudsGlobaux &g, bool dansLEau, bool joueur, CActionController &actions,
             CActionController *ia, const CJugeAction &jugeIA, const CJugeAction &juge, float t, int32 &laisse, float &sante,
             float &glissement, bool &plouf)
{
	CNage r;
	if(!dansLEau) return r;
	const CActionNode *n = g.nageIA ? b.Choisir(g.nageIA, jugeIA) : nil;
	if(!joueur && n){
		if(laisse != 0){ laisse = 0; r.laisseLachee = true; }   // 004998f0
		if(ia){ ia->Demander(n, 0); r.demandeIA = true; }
	}
	const CActionNode *m = g.nage ? b.Choisir(g.nage, juge) : nil;
	if(m){ actions.AjouterPistes(b, m, t, &juge); r.pistesAjoutees = true; }
	if(!(0.0f < sante)) sante = 1.0f;
	bool saut = actions.joue && (b.JoueNom(actions.joue, "Jump") || b.JoueNom(actions.joue, "JumpActions"));
	if(!plouf && saut){ plouf = true; r.ploufJoue = true; }
	else if(!saut) plouf = false;
	glissement = 0.0f;
	return r;
}

// FUN_00476c20 (90 octets, ecx = le piéton ; lue à l'assembleur de 0x476c20 à 0x476c79 ; appelée par 0047a5b0, 00481f20, 00489140,
// 0053e760 et 00628ea0) : faux si le mot +0x548 n'est pas nul ; sinon vrai si PedMePlaying(1, 1) (FUN_005f46a0 sur le contrôleur
// +0x258 du composant +0x2e0) l'est pour l'un des trois noms posés par 00617ad0 : 0x1b652b8 « Jump » (0x90e53c, en 0x617c1f),
// 0x1b652bc « JumpActions » (0x932a3c, en 0x617c2e), 0x1b652c0 « WallClimb » (0x9329b8, en 0x617c3d). 00481f20 s'en sert pour
// lever +0x1324 (le piéton en l'air) quand la sonde du sol échoue (0x482968).
inline bool
SauteOuGrimpe(const CActionBank &b, const CActionNode *joue, int32 mot548)
{
	if(mot548 != 0) return false;
	return b.JoueNom(joue, "Jump") || b.JoueNom(joue, "JumpActions") || b.JoueNom(joue, "WallClimb");
}

// FUN_00473a70 (278 octets, lue à l'assembleur de 0x473a70 à 0x473b85 ; ecx = le piéton, appelée par 004812d0) : la chute.
// Rien si la vitesse en z (+0x12c) n'est pas strictement négative (fldz, fcomp, test ah,0x41), si l'octet +0x1c98 (mort) est
// levé ou si +0x1328 n'est pas nul. Avec z la hauteur du piéton (la matrice +0x30, sinon +4), d = +0x18b0 − z doit dépasser
// le réel +0x104 de la globale [0x20c88b8] (PlayerButes : 0,4, l'attribut 260 de sa piste dans Globals.cat) (fcompp, test ah,5, jp) ; puis 00463560(x, y, z, &trouvé, 0xb) rend la hauteur
// du sol sous le piéton (non lue : supposé) ; trouvé, et z − sol dépassant le réel +0x100 de la même globale (2, l'attribut 256), la descente
// de 0x1b649c4 (FallingOppsBase) sur le contexte +0x300 et, si elle rend un nœud, ses pistes ajoutées au contrôleur
// d'actions (+0x258, FUN_005f4960). Rend vrai quand elles le sont.
inline bool
ChuteDuPieton(const CActionBank &b, const CNoeudsGlobaux &g, CActionController &actions, const CJugeAction &juge, float t,
              float vz, bool mort, int32 mot1328, float z, float z18b0, float seuil104, bool solTrouve, float zSol, float seuil100)
{
	if(!(vz < 0.0f) || mort || mot1328 != 0) return false;
	float d = z18b0 - z;
	if(!(seuil104 < d)) return false;
	if(!solTrouve) return false;
	float h = z - zSol;
	if(!(seuil100 < h)) return false;
	const CActionNode *n = g.chute ? b.Choisir(g.chute, juge) : nil;
	if(n == nil) return false;
	actions.AjouterPistes(b, n, t, &juge);
	return true;
}

// FUN_00432ca0 (57 octets, cdecl : l'adresse du vecteur rendu, un angle ; lue à l'assembleur de 0x432ca0 à 0x432cd8) : le sinus
// de l'angle (0085aec0) arrondi en float puis changé de signe (fchs) en x, le cosinus (0085ad50) arrondi en float en y, 0 en z :
// la direction d'un cap (0 vers +y). Rend l'adresse du vecteur.
inline CVector
DirectionDuCap(float angle)
{
	float s = (float)sin((double)angle), c = (float)cos((double)angle);
	return CVector(-s, c, 0.0f);
}

// FUN_004579c0 (630 octets, cdecl à cinq arguments : le piéton, une surface, un rayon, l'adresse du point trouvé, un octet ; lue à
// l'assembleur de 0x4579c0 à 0x457c35), la recherche d'une surface autour du piéton, seule appelante FUN_00603560 :
// - deux rand() (0085c6ca) : d = 0 + rand / 32767 (0x900ce8) × (rayon − 0) puis a = 0 + rand / 32767 × 2π (le réel 0xa149b4),
//   chacun arrondi en float ; la direction FUN_00432ca0(a), ses trois composantes multipliées par d (arrondies en float), ajoutées
//   à la position du piéton (la matrice +0x30, sinon +4 ; 00412850) : le point, écrit à l'adresse donnée ;
// - 004996f0 sur la laisse de l'IA (+0x358 du piéton ; avec le point et 0, lue : 00499530 sur +0x30 si +0x34 n'est pas nul, faux
//   si elle y répond vrai, puis 00499530 sur +4) : faux, la recherche échoue (0) ;
// - avec l'octet : 005eb050(position du piéton, point, &octet, 0, 0) (le maillage) ; faux, ou l'octet levé : échec ;
// - la ligne de point + (0, 0, 15) (le réel 0x900e6c, 00412850) à point − (0, 0, 15) (00414a20) : 00462870(&départ, z de la fin,
//   &contact, &entité, 0x1f, 0), le piéton dans la globale 0xc1ae70 le temps de l'appel (remise à 0 après) ; rien de touché :
//   échec ; touché, vrai si l'octet +0x22 du contact (la surface) vaut la surface demandée. La référence du contact déliée
//   (00465690) dans tous les cas.
// `hasard()` tient lieu de rand(), `laisse(point)` de 004996f0, `maillage(point, &octet)` de 005eb050, `ligne` de 00462870.
template<class H, class La, class M, class L>
inline bool
ChercherSurface(const CVector &pos, uint32 surface, float rayon, CVector *point, bool parMaillage, H &&hasard, La &&laisse, M &&maillage,
                L &&ligne)
{
	float d = (float)(0.0 + (double)hasard() / 32767.0 * ((double)rayon - 0.0));
	const float tour = 6.2831854820251465f;
	float a = (float)(0.0 + (double)hasard() / 32767.0 * ((double)tour - 0.0));
	CVector u = DirectionDuCap(a);
	CVector v((float)((double)u.x * d), (float)((double)u.y * d), (float)((double)u.z * d));
	*point = CVector(pos.x + v.x, pos.y + v.y, pos.z + v.z);
	if(!laisse(*point)) return false;
	if(parMaillage){
		bool octet = false;
		if(!maillage(*point, &octet) || octet) return false;
	}
	CVector depart(point->x, point->y, point->z + 15.0f), fin(point->x, point->y, point->z - 15.0f);
	CContactSol c;
	if(!ligne(depart, fin.z, 0x1fu, c)) return false;
	return (uint32)c.surface == surface;
}

// FindSurface (ConditionFindSurface, table 0x9379e4, créateur 00649230 sous le nom 0x9389bc ; le constructeur 005fcdc0 pose le
// rayon +4 à 10 (le réel 0x900d38), l'octet +8 à 1 et la surface +0xc à 0). Son évaluation FUN_00603560 (lue à l'assembleur de
// 0x603560 à 0x6035cd, ret 4) : le piéton du contexte (+8) ; si son octet +0x50c (une surface trouvée) est levé et que la distance
// de sa position au point gardé +0x510 (0041a800, non lue : 00414a20 et la racine 0085c4d0 dans l'index ; supposé la norme de
// la différence) n'est pas plus grande que le rayon (fcompp, test ah,5, jp : l'égalité et
// l'incomparable gardent aussi), l'octet est rendu tel quel ; sinon FUN_004579c0(piéton, surface +0xc, rayon +4, &+0x510,
// octet +8) est rangé dans +0x50c et rendu.
struct CSurfaceTrouvee {
	bool trouvee = false;   // +0x50c
	CVector point;          // +0x510
};
template<class H, class La, class M, class L>
inline bool
TrouverSurface(CSurfaceTrouvee &s, const CVector &pos, float rayon, bool parMaillage, uint32 surface, H &&hasard, La &&laisse, M &&maillage,
               L &&ligne)
{
	if(s.trouvee){
		float dx = pos.x - s.point.x, dy = pos.y - s.point.y, dz = pos.z - s.point.z;
		float dist = (float)sqrt((double)(dx * dx + dy * dy + dz * dz));
		if(!(rayon < dist)) return s.trouvee;
	}
	s.trouvee = ChercherSurface(pos, surface, rayon, &s.point, parMaillage, hasard, laisse, maillage, ligne);
	return s.trouvee;
}

// SeekToSurfaceTrack (la table 0x935908), la piste SeekToSurface du nœud /Global/AI/InLiquid/IsSwimming. Sa mise à jour, l'emplacement
// 3, FUN_00629400 (210 octets, ecx = la piste, ret 4 ; lue à l'assembleur de 0x629400 à 0x6294cf) : le piéton du contexte de son
// contrôleur (+0x18 de la piste, puis +8) ; l'octet +0x50c (la surface de FindSurface) baissé : 0 ; sinon le point +0x510,
// FUN_00463560(x, y, z + 1 (0x8ff1d8), &trouvé, 1) et, s'il y a un sol, z = ce sol (sinon z du point) ; puis 004a4eb0 (non lue,
// sur +0x654 du piéton) avec ce point, 0x1c, 1, 0,3 (le réel 0x911e30), 0 et 0 : vrai, la piste rend 1 ; faux, l'octet +0x50c
// est baissé et la piste rend 0. `allerVers(point)` tient lieu de 004a4eb0.
template<class L, class A>
inline bool
SeekToSurface(CSurfaceTrouvee &s, L &&ligne, A &&allerVers)
{
	if(!s.trouvee) return false;
	bool trouve = false;
	float sol = HauteurDuSol(s.point.x, s.point.y, (float)((double)s.point.z + 1.0), &trouve, 1, ligne);
	CVector but(s.point.x, s.point.y, trouve ? sol : s.point.z);
	if(allerVers(but)) return true;
	s.trouvee = false;
	return false;
}
