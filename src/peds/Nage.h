// Ce que le piéton fait dans l'eau : la suite de FUN_00475650 (CPed, appelée par 004812d0 à chaque image), après le test de
// l'eau (CDeplacementPieton::TesterEau), et les nœuds globaux qu'elle lit.
#pragma once
#include "../core/ActionController.h"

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
