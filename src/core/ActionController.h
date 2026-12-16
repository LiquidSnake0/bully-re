// Le contrôleur d'actions d'un piéton (+0x10 : le nœud joué), tel que l'outil le fait tourner.
//
// Relevé dans bully.exe : FUN_005dc040 pose l'arbre (PedSetActionTree) et le contrôleur y descend (FUN_005f5490 pour
// une banque, FUN_005f5500 pour un nœud jouable) ; une piste vit dans son nœud de son instant d'entrée (+12) pendant
// sa durée de vie (+16, -1 : sans limite) ; le nœud joué se compare par PedIsPlaying (FUN_005f3bf0).
// Les passages viennent des pistes Opportunity du nœud joué (src/core/Opportunite.h, FUN_005f7d70 / FUN_005f7440 /
// FUN_005f3bc0) : chaque image, chacune tente sa chance ; une piste prise qui s'arrête dépose une demande, et la plus
// forte priorité l'emporte (à priorité égale, la première déposée).
// Quand le nœud joué finit, ses pistes Sequence s'arrêtent (table 0x93…, arrêt FUN_005f7030) : chacune descend dans
// son nœud visé et dépose une demande de priorité 0 (FUN_005f3bc0) ; la première qui aboutit l'emporte.
// Règle de l'outil en secours, faute des pistes Sequence et des autres passages pas encore lus : quand le nœud joué
//   est fini (toutes ses pistes à durée finie terminées) ou qu'une demande (ActionRequest) attend sans qu'une
//   Opportunity ait fait passer, un enfant du nœud joué qui aboutit le remplace, sinon le contrôleur redescend depuis
//   l'arbre posé. Un nœud sans fin attend une demande.
#pragma once
#include "ActionBank.h"
#include "Opportunite.h"
#include "../peds/DeplacementPieton.h"
#include <algorithm>

class CActionController
{
public:
	const CActionNode *arbre = nil;   // l'arbre posé par PedSetActionTree
	const CActionNode *joue = nil;    // le nœud joué (+0x10)
	float debut = 0.0f;               // l'instant où le nœud joué a commencé
	float fin = -1.0f;                // l'instant où il se termine (-1 : jamais, il attend)
	std::vector<COpportunite> occasions;   // les pistes Opportunity du nœud joué, vivantes
	std::vector<std::string> suites;       // les chemins de ses pistes Sequence, dans l'ordre
	std::vector<const CActionNode *> suitesExecutees;   // les nœuds visés par les Sequence des nœuds exécutés, après
	// Ses pistes PlayOnTarget et ExecuteOnTarget. **Le registre des pistes (0x6517a3 … 0x6517d6 et 0x653d68) donne le nom
	// « PlayOnTarget » (0x93b3b0) au créateur 0064aa20 : TargetPlayTrack (table 0x93816c), et « ExecuteOnTarget » (0x93a768) à
	// 0064aec0 : ExecuteOnTargetTrack (table 0x938314)** ; l'outil prenait PlayOnTarget pour la seconde jusqu'au 12.12.
	// - PlayOnTarget : le lancement FUN_005f7c70 (lu à l'assembleur de 0x5f7c70 à 0x5f7d1d) range le contexte (+0x2c), résout
	//   le nœud visé (+0x18, FUN_005f4e30 avec la clé du contexte) : faux sans lui ; la cible est **le partenaire de prise**
	//   (+0x155c du piéton du contexte), et sans lui la piste rend vrai sans rien faire (aucun nouvel essai : le lancement
	//   n'a lieu qu'une fois). Avec lui : FUN_004742f0(1, l'octet +0x29) sur le partenaire, sa clé de contexte empilée
	//   (FUN_005f3700 sur +0x300) si elle n'est pas déjà la nôtre, puis, l'octet +0x28 (40) levé, ses pistes ajoutées
	//   (FUN_005f4a50 → FUN_005f4960), sinon le nœud joué (FUN_005f48f0, puis FUN_005f3fb0(0, 0) : ses pistes lancées tout de
	//   suite) ; vrai.
	// - ExecuteOnTarget (mise à jour FUN_006615f0, lue de 0x6615f0 à 0x66164f) : à son entrée, sans cible (le +0xa0 du composant
	//   de visée +0x1c8 du piéton du contexte, FUN_004d5980) ou si ce n'est pas un piéton, elle rend vrai et réessaie à
	//   l'image suivante ; sinon la cible joue le nœud (FUN_005f4500, son contrôleur +0x2e0 + 0x258) et la piste meurt.
	// `noeud` : le nœud résolu au lancement ; SansCible remet une ExecuteOnTarget en attente.
	struct SurCible { float entree; std::string chemin; bool fait; const CActionNode *noeud = nil;
	                  bool executer = false;   // ExecuteOnTarget
	                  bool ajouter = false;    // PlayOnTarget, l'octet 40 (+0x28) : les pistes ajoutées à la cible
	                  bool cri = false;        // PlayOnTarget, l'octet 41 (+0x29), passé à FUN_004742f0
	                  const CActionNode *porteur = nil;   // le nœud exécuté qui porte la piste (nil : le nœud joué)
	};
	void SansCible(const CActionNode *n) { for(SurCible &c : surCible) if(c.fait && c.executer && c.noeud == n) c.fait = false; }
	std::vector<SurCible> surCible;
	// Ses pistes Play (PlayTrack, table 0x938144 ; nom « Play », 0x93b3c0, créateur 0064a9d0) : le lancement 00672a10 range le
	// contexte (+0x2c) et rend vrai ; la mise à jour FUN_005f7be0 (l'emplacement 3, lue à l'assembleur de 0x5f7be0 à 0x5f7c6b)
	// résout le nœud visé (+0x18, FUN_005f4e30 avec la clé du contexte) : faux sans lui (la piste meurt) ; puis sa descente
	// (+0x4c, avec ce que rend la méthode +0x40 du piéton du contexte) ; si elle rend un nœud : l'octet +0x28 (40) levé, ses
	// pistes ajoutées au contrôleur d'actions du piéton (FUN_005f4960), sinon il le joue (FUN_005f4490) ; elle rend l'octet
	// +0x29 (41). L'outil : à la première image où le temps du nœud atteint l'entrée de la piste, puis à chaque image tant
	// qu'elle vit (l'octet 41) ; un nœud joué ainsi remplace le nœud joué (Avancer rend vrai).
	struct Renvoi { float entree; std::string chemin; const CActionNode *porteur; bool ajouter, vivante, morte; };
	std::vector<Renvoi> renvois;
	std::vector<SurCible> pourCible;   // les nœuds à faire jouer à la cible, rendus par Avancer (vidés à chaque image)
	// Ses pistes Collision (CollisionTrack, table 0x92decc ; mise à jour FUN_005f9e70), y compris celles du nœud qu'une
	// piste Execute fait jouer à côté (« ./Collision » sous HeavyAttacks) : le coup porte entre +0x18 (24) et +0x1c
	// (28) du temps du nœud. Le moteur cherche alors le contact entre les sphères des os de l'attaquant et les
	// piétons proches ; l'outil n'a pas les os : le coup est rendu à l'appelant, qui le porte à la cible verrouillée.
	// +0x2c (44) le drapeau du coup (« GROUNDHITHEAVY »), passé à la méthode du coup de la cible (slot 15 de CPed,
	// FUN_0047b810) ; +0x34 (52) les dégâts ; +0x68 (104) un nœud de l'attaquant, joué si le coup porte sur un
	// piéton (FUN_005f4490), relatif au nœud qui porte la piste ; +0x78 (120) le nœud de coup donné à la cible (Contact::noeudCoup).
	// La phase de l'attaque du piéton (+0x71c) et son échéance (+0x720, en millisecondes du jeu, DAT_00c1a9b4), que la
	// piste tient : son lancement (FUN_005f9480) pose la phase 1, l'octet +0x4e5 (CollisionStart) et l'échéance au début
	// de la fenêtre (maintenant + (+0x18) s) ; sa mise à jour (FUN_005f9e70), une fois le temps du nœud à (+0x18), pose
	// la phase 2 et l'échéance maintenant + (+0x1c) s dans la fenêtre (ou si +0x1c est négatif), puis, passé +0x1c, la
	// phase 3 et l'échéance maintenant + la durée de vie (+0x10) si elle est positive, sinon maintenant + ce qui reste de
	// l'animation (FUN_006b1df0 ; l'outil : la fin du nœud) ; son arrêt (FUN_005f8240) remet la phase à 0 (et +0xe4).
	// WeaponCollisionTrack (0x9382f0, lancement FUN_00661660) fait de même pour une arme.
	struct Contact { const CActionNode *porteur; float debut, fin; uint32 drapeau; float degats; std::string surCoup; bool fait;
	                 float entree = 0.0f, vie = -1.0f, debutFenetre = 0.0f, finFenetre = -1.0f, debutBrut = 0.0f, finBrut = -1.0f;
	                 bool lancee = false, arretee = false;
	                 bool agresseur = false;   // l'octet +0x214 (532) : la cible retient l'attaquant (FUN_004973d0)
	                 bool prise = false;       // l'octet +0x215 (533) : une prise, les deux deviennent partenaires (FUN_005f9e70)
	                 int32 genrePrise = 0;     // l'octet +0x216 (534) : copié en +0x1500 des deux partenaires
	                 std::string noeudCoup;    // +0x70 (le chemin en +0x78, 120) : le nœud de coup donné à la cible (7e argument de 0047b810)
	                 bool ajouterCoup = false; // l'octet +0x218 (536) : le 8e argument, ses pistes ajoutées (FUN_005f3e20) au lieu d'être joué
	                 bool ajouterSurCoup = false; };  // l'octet +0x217 (535) : le nœud +0x60 de l'attaquant ajouté (FUN_005f3e20) au lieu d'être joué
	std::vector<Contact> contacts;
	int32 phaseAttaque = 0;          // +0x71c du piéton
	uint32 echeanceAttaque = 0;      // +0x720
	// +0x4e5 : posé à 1 par le lancement d'une piste Collision ou WeaponCollision (0x5f94aa, 0x661694) ; vérifié à
	// l'assembleur, aucune instruction ne le remet à 0 dans un CPed (la seule autre écriture, 0x6f2d68, est dans
	// FUN_006f2d10, sur un autre objet) : une fois qu'un piéton a lancé un coup, CollisionStart reste vraie.
	bool collisionDemarree = false;
	// +0x550 du piéton (+0x194 du composant de visée +0x3bc) : l'instant (ms) de son dernier coup, que l'arrêt d'une piste
	// Collision pose (FUN_005f8240 → FUN_0048c040(0) : maintenant moins 0), comme PlayerRecordAttackTime (0x5d2910) ;
	// 0 au départ. La condition AttackTimer le lit et peut le reposer.
	uint32 minuterieAttaque = 0;
	// Ses pistes AttackTimerReset (AttackTimerResetTrack, table 0x931628, créateur 0x644980 ; lancement FUN_006121d0, lu dans l'index)
	// : avec un piéton au contexte (+8), FUN_0048c040(la durée +0x18 (24) × 1000 (le double 0x900138), arrondie) sur son composant de
	// visée : la minuterie (+0x550 du piéton) reçoit maintenant moins cette durée, 0 si elle n'est pas sous l'horloge. Le lancement
	// rend vrai, la mise à jour (FUN_006094f0) faux. Une entrée négative (-1) se lance à l'arrêt du nœud (FUN_005f3fb0) : l'arrêt du
	// contrôleur du lance-pierre et l'accueil (Player.act, Social_Actions/…/GREET) la remettent à maintenant.
	struct RemiseAttaque { float entree, duree; bool fait; };
	std::vector<RemiseAttaque> remisesAttaque;
	uint32 maintenantMs = 0;         // l'horloge du jeu (DAT_00c1a9b4) à la dernière image des pistes
	std::vector<Contact> touches;                 // les coups qui portent à cette image, rendus par Avancer
	// Ses pistes DamageHandle (HandleDamageTrack, table 0x9313e4 ; lancement FUN_0060fc70), y compris celles des nœuds
	// que ses Execute font jouer (HitTree/…/Base/HitBase) : à leur lancement, le piéton subit les dégâts du coup reçu
	// (le relevé +0x408 du contrôleur, ses dégâts en +0x38 : +0x440) multipliés par +0x18 (24), portés par
	// l'attaquant du relevé (+4 : +0x40c), par FUN_0047b7f0 → FUN_0047b6b0. L'octet +0x1c (28) ajoute un effet de
	// coup (FUN_0059b750), que l'outil ne joue pas.
	struct Blessure { const CActionNode *porteur; float entree; float facteur; bool effet; bool fait; };
	std::vector<Blessure> degats;
	std::vector<Blessure> blessures;              // celles qui se lancent à cette image, rendues par Avancer
	// Ses pistes SetHealth (SetHealthTrack, table 0x9350b0 ; lancement FUN_00627500) : la valeur +0x1c (28) pose la
	// santé (octet +0x18, FUN_00478190 : jamais sous la santé minimale), la rend (+0x19, FUN_00474b70 : jusqu'au
	// maximum) ou l'ôte (+0x1a, FUN_004782a0 : sans les invulnérabilités).
	struct Sante { float entree; int mode; float valeur; bool fait; };   // mode 0 poser, 1 rendre, 2 ôter
	std::vector<Sante> santes;
	std::vector<Sante> santesLancees;             // celles qui se lancent à cette image, rendues par Avancer
	// Ses pistes SetTargetAsGrappleTarget (table 0x… ; lancement FUN_0062a580) : le piéton et sa cible deviennent
	// partenaires de prise (PedSetGrappleTarget, +0x1500 = l'octet +0x18), le piéton descend dans le nœud +0x24 (36) et
	// la cible dans le nœud +0x34 (52), relatifs au nœud qui porte la piste ; chacun le joue (FUN_005f4490), ou en
	// exécute les pistes si l'octet +0x19 / +0x1a est posé (FUN_005f3e20).
	struct PriseCible { float entree; std::string soi, cible; bool executerSoi, executerCible, fait; const CActionNode *porteur = nil; };
	std::vector<PriseCible> prisesCible;
	// Ses pistes SetPedFlags (PedFlagsTrack 0x931380, lancement FUN_0060f8e0) : le drapeau +0x1c (28) du piéton reçoit
	// l'octet +0x18 (24). Une entrée négative (-1) se lance quand le nœud s'arrête (FUN_005f3fb0 avec son troisième
	// argument). Les lancées s'accumulent dans `drapeauxPoses`, que l'appelant applique et vide.
	// Ses pistes Death (DeathTrack 0x934aa0, lancement FUN_0060fdc0) : le piéton meurt (l'emplacement 42 de CPed,
	// FUN_00479110, avec l'octet +0x18), y compris celles des nœuds exécutés (HitTree/…/Dead exécute Base/DeadCleanup,
	// dont la piste Death est à 0) ; une entrée négative se lance à l'arrêt du nœud (Player.act, Humiliate_Me/…/MISSION).
	// Les lancées s'accumulent dans `mortsLancees`, que l'appelant applique et vide.
	struct Mort { float entree; uint8 octet; bool fait; };
	std::vector<Mort> morts, mortsLancees;
	struct Drapeau { float entree; uint32 numero; int32 valeur; bool fait; };
	std::vector<Drapeau> drapeaux;
	std::vector<Drapeau> drapeauxPoses;
	// Ses pistes SpeechTrack (table 0x932ed8, lancement FUN_006195a0) : l'événement de parole +0x18 (24), la ligne +0x20
	// (32) si l'octet +0x1c (28) est posé (sinon -1, une ligne au hasard), la tenue +0x28 (40) : non nulle, la ligne est
	// préchargée et retenue (une place parmi les cinq de 0x1b655d0, le rappel 0x619550) jusqu'à ce qu'une piste
	// SpeechStartTrack du piéton la lâche (lancement FUN_00619950) ou que son échéance passe (12 s si la cible du
	// piéton est le joueur ; alors la tenue 1 la joue, 2 l'annule). Une entrée négative se lance à l'arrêt du nœud.
	// Les lancées s'accumulent dans `parolesLancees` et `departsLances`, que l'appelant traite et vide.
	struct Parole { float entree; int32 evenement, ligne, tenue; bool fait; };
	std::vector<Parole> paroles, parolesLancees;
	struct Depart { float entree; bool fait; };
	std::vector<Depart> departs;
	int departsLances = 0;
	// Ses pistes FaceTarget (FaceTargetTrack 0x934b00, mise à jour FUN_00620dc0) : tant qu'elles vivent, le piéton se
	// tourne vers sa cible de genre +0x20 (32 ; FUN_00477ab0 : 0 la cible verrouillée, 1 le partenaire de prise +0x155c),
	// décalée de +0x28 (40) degrés. Ses pistes SeekEntityPosition (0x933634, lancement FUN_0062a720, mise à jour
	// FUN_0062a940) : le piéton va vers sa cible de genre +0x1c (28) jusqu'à moins de +0x28 (40) mètres. L'outil prend
	// aussi celles des nœuds qu'une piste spawn (SpawnTrack 0x92de80) fait jouer à côté, sans le reste de ces nœuds.
	// `regardsActifs` et `poursuitesActives` : celles qui vivent à cette image, rendues par Avancer.
	struct Regard { float entree, vie; int32 genre; float decalage; };
	std::vector<Regard> regards, regardsActifs;
	// Ses pistes JointDriver (JointDriverTrack 0x930f40, src/anim/JointDriver.h), celles des nœuds exécutés comprises : le
	// haché +0x18 (24) de l'animation de MOT_CTRL.agr, les modes +0x58 (88) et +0x60 (96) des deux entités, les noms
	// +0x5c (92) et +0x64 (100) de leurs articulations. `articulationsActives` : celles qui vivent à cette image.
	struct Articulation { float entree, vie; uint32 anim; int32 modeReference, modeContraint; std::string osReference, osContraint; };
	std::vector<Articulation> articulations, articulationsActives;
	struct Poursuite { float entree, vie; int32 genre; float arrivee; };
	// Les pistes Animation et HitAnimation (AnimationTrack : lancement FUN_00612360, lu de 0x612360 à 0x6126c1 : voir
	// Animation et Couches plus bas ; mise à jour FUN_0060ae00 ; arrêt
	// FUN_0060af80, lu de 0x60af80 à 0x60afd9 : la méthode +0x14 de la piste (60afe0, qui choisit le squelette +0x4c), faux
	// sans squelette ; si le champ 36 (+0x24) est positif, la place que 6b1df0 rend pour ce rang parmi les sept du
	// squelette (+0x18) est retirée par 6bd320 sur le lecteur 0x20c4910, avec le champ 56 (+0x38) ; puis, pour un
	// piéton dont l'octet 60 (+0x3c) de la piste est levé, le mot +0xe4 du piéton reprend l'octet +0x50 de la piste. **Rien
	// n'est retiré quand le champ 36 vaut 0** : l'animation de la couche 0 reste au lecteur après son nœud ; HitAnimationTrack, table 0x934cb8, une AnimationTrack) du nœud joué et des nœuds que ses Execute font
	// jouer (FUN_005f3e20 : une seule liste), dans l'ordre de la liste : l'entrée (12, au plus tôt celle du nœud ajouté), la vie
	// (16), le haché de l'animation (24), le masque d'os (28), le mode (32), la couche (36), le départ (40), la fin (44), la
	// vitesse (48) et le fondu (52), docs/cat.md. Le contrôleur ne les joue pas : l'outil y lit ce que le piéton anime.
	struct PisteAnimation { float entree, vie; uint32 hache; std::string masque; int32 mode, couche; float depart, fin, vitesse, fondu;
	                        float sortie = -1.0f;      // le champ 56 (+0x38) : le fondu de sortie de sa couche, à son arrêt
	                        // Une piste LocomotionAnimationNew (FUN_0060e240) : une entrée de la couche de locomotion, avec le
	                        // seuil d'angle (28, +0x1c) et les quatre marques de ses appuis (32 à 44, +0x20 à +0x2c), en secondes.
	                        bool loco = false; float seuil = 0.0f; float marques[4] = {0.0f, 0.0f, 0.0f, 0.0f}; };
	// La piste Locomotion du nœud joué (table 0x930ec4 ; lancement 0060c5b0, lu à l'assembleur de 0x60c5b0 à 0x60c890 pour
	// ce qui suit ; mise à jour 00613480, 8 071 octets, plus bas). Le lancement crée la couche de locomotion
	// (FUN_00731470), lui donne le piéton (+0x48) et une copie de la piste (+0x4c, 0xa4 octets), et pose son poids selon le
	// fondu (68, +0x44) : négatif, 0,5 s (0xb0b13c) ; nul, le poids 1 d'emblée ; sinon le poids part de 0 et monte en ce
	// temps. Le rang où les pistes LocomotionAnimationNew installent la couche est le champ 64 (+0x40). L'octet +0x7c de
	// la piste est levé si ses quatre réels 24 à 36 le permettent : (36) > 0, (32) ≥ 0, (24) ≥ 0 et (28) ≥ 0.
	// **La mise à jour, 00613480** (méthode de la piste, ret 4, 8 071 octets ; lue à l'assembleur de son début à
	// 0x613a01 et de 0x614ec3 à 0x615404 : l'entrée, la tête de la branche de l'octet +0x4c, toute la branche commune
	// et les deux sorties) :
	// - si l'octet +0x3a (58) est levé et que l'octet +0x4c (76) ne l'est pas, l'octet +0xa0 tombe et elle rend vrai
	//   sans rien donner au piéton (0x61348c) ;
	// - x est la vitesse de l'intention de mouvement (+0x1c du composant +0x2e0 du piéton) et la direction son +0, le
	//   cap étant ce même +0, ou le cap voulu +0xc si l'octet +0x39 (57) est levé ; avec l'octet +0x38 (56) et une cible
	//   (FUN_004d5980 sur +0x1c8 du piéton), le cap est l'écart du piéton à la cible (FUN_00414a20) et x vaut 0,3
	//   (0x911e30) ; sans cible, pour le piéton dont +0x1310 vaut 13, si FUN_007386f0(10, 0) rend 0 et que l'entier
	//   0xc3ccf8 vaut 1, le cap est le vecteur que rend 0041a920 sur 0xc3cc68 et x vaut 0,3 aussi ;
	// - la direction et le cap sont mis à plat et normés (FUN_00414cc0) ;
	// - **l'octet +0x4c (76) à 1** prend une autre branche (de 0x613623 à 0x614f71, lue jusqu'à 0x613a01 seulement) :
	//   elle lit les axes de la manette (FUN_007386f0) et donne au piéton sa propre vitesse (+0x124) projetée sur son
	//   avant (FUN_00415350), divisée par le réel +0x74 de la piste (0x6139be) ; non refaite ;
	// - sinon, si l'octet +0x28 (40) est levé (de 0x614f74 à 0x6152ce), le piéton tourne vers le cap : l'angle que
	//   rend 00608220 (680 octets, non lue) avec les réels +0x2c et +0x30 (44, 48) et l'adresse +0x88 de la piste,
	//   ramené par 00432d90, est posé sur le piéton (+0x10, FUN_00412ad0 sur sa matrice, 00473370) ; avec
	//   l'octet +0x3a, l'avant du piéton est retourné quand FUN_00413c10 de son produit avec le cap ne dépasse pas le
	//   réel +0x3c (60), et π (le double 0x900160) est alors ajouté à l'angle ; non refait ;
	// - **la vitesse donnée au piéton** (+0x1c de M, celle que la cadence de la couche divise par la vitesse naturelle
	//   de l'animation ; de 0x6152d3 à 0x615382) : −1 (0x9009ac) sans l'octet +0x7c ; sinon (24) si x atteint (36)
	//   (fcom, test ah,0x41, jp) ; sinon (28), plus ((24) − (28)) × (x − (32)) / ((36) − (32)) quand x − (32) est
	//   strictement positif. La direction mise à plat est rangée en +0x24 de M (0x61538e et 0x6153d8).
	// **Ce que le lancement et la fin posent sur le piéton** (relu le 25.11 : le lancement de 0x60c738 à 0x60c88d, la fin
	// FUN_0060c890, la méthode +0x10 de la table 0x930ec4, lue en entier de 0x60c890 à 0x60c97a) :
	// - le lancement met +0x147c du piéton à 0, puis range dans la piste (+0x90) le produit scalaire de la vitesse du
	//   piéton (+0x124) et du vecteur que rend FUN_00415350 (supposé : son avant), +0x94 à 0, +0x98 et +0x9c à −1 si
	//   +0x1488 du piéton n'est pas nul, à 1 sinon, l'octet +0xa0 à 0 ;
	// - **l'octet 76 à 0 (la branche commune) : ce produit est rangé en +0x1d5c du piéton et c'est tout** (jne 0x60c87f
	//   en 0x60c7eb, sur le cmp de l'octet +0x4c à 1 en 0x60c7b5 : rien entre les deux ne touche aux drapeaux). +0x1334
	//   n'est pas baissé : **le piéton reste déplacé par ses animations** (CPed::ApplyMoveSpeed, FUN_0047d510,
	//   src/peds/DeplacementPieton.h), et la vitesse de la piste (00613480) n'y entre que par la cadence de la couche ;
	// - l'octet 76 à 1 : +0x1334 à 0 (le piéton n'est plus déplacé par ses animations), +0x1474 à 1 (le déplacement de
	//   CPhysical, par sa vitesse +0x124), +0x1484 à 1 sans l'octet 40, à 0 avec ; puis, si |(+0xc) − (+0x10)| de la
	//   piste dépasse 0,001 (0x900c04), sa mise à jour (+0xc de sa table) est appelée une fois avec le pas CTimer ;
	// - la fin : +0x1334 à 1, +0x1474 et +0x1484 à 0 ; sans l'octet 40 et avec l'entier 0x1b65038 non nul, 00474420
	//   (non lue) ; puis la couche de locomotion de la piste (+0x18 de son contexte +0x80) : si l'octet +0x1c du contexte
	//   est nul, détruite (le rang 1 de sa table) ; sinon, avec un fondu (+0x40 de la piste) strictement positif, sortie
	//   du lecteur par 006bd320 (non lue) sur 0x20c4910 au fondu +0x48 de la piste, ou 0x9055a0 s'il n'est pas
	//   strictement positif ; le +0x18 du contexte revient à 0 ; rend 1.
	// La vitesse −1 (sans l'octet +0x7c) n'est traitée nulle part dans 00613480 : elle est rangée telle quelle en +0x1c de
	// M (0x6153cc), où la cadence de la couche (CMotionTrack::Cadence) la lit : négative, l'animation est jouée à sa vitesse
	// naturelle fois la stat, et le piéton avance donc de la vitesse naturelle de ses animations.
	// Les autres pistes qui touchent ces drapeaux (lues pour cela seulement) : LocomotionJump (table 0x931044) met +0x1334
	// à 0 à son lancement 0060d630 (en 0x60d641) et sa fin 0060e0e0 (lue en entier, 34 octets ; la piste n'est pas lue par l'outil) remet +0x1334 à 1 et
	// +0x1474 à 0 ; PedReset (lancement 006162d0, table 0x9311b4) met +0x1334 à 1, +0x1474 et +0x1484 à 0 (de 0x616492 à
	// 0x61649e). Aucune écriture de +0x1334 dans le constructeur de CPed (FUN_0047ffe0) : sa valeur à la création n'est pas
	// lue ; l'outil suppose 1.
	// Supposé : un champ absent de la piste vaut 0.
	struct PisteLocomotion {
		bool ok = false;
		float entree = 0.0f, vie = -1.0f;
		float haute = 0.0f, basse = 0.0f, seuilBas = 0.0f, seuilHaut = 0.0f;   // 24, 28, 32, 36
		int32 rang = 0;                                                        // 64
		float fondu = 0.0f;                                                    // 68
		float sortie = 0.0f;                                                   // 72 (+0x48) : le fondu de sortie de la couche
		float vmaxVirage = 0.0f, accVirage = 0.0f;                             // 44 (+0x2c), 48 (+0x30) : passés au virage (00608220)
		// Les octets que la mise à jour lit : 40 (+0x28, le piéton tourne vers le cap), 56 (+0x38, le cap vers la
		// cible), 57 (+0x39, le cap voulu de l'intention), 58 (+0x3a) et 76 (+0x4c, l'autre branche).
		bool tourne = false, cible = false, capVoulu = false, retourne = false, autre = false;
		// La mise à jour sort sans rien donner au piéton (0x61348c) : l'octet 58 sans l'octet 76.
		bool Muette(void) const { return retourne && !autre; }
		bool Cadencee(void) const { return seuilHaut > 0.0f && seuilBas >= 0.0f && haute >= 0.0f && basse >= 0.0f; }
		float Vitesse(float x) const {
			if(!Cadencee()) return -1.0f;
			if(x >= seuilHaut) return haute;
			float v = basse;
			if(x - seuilBas > 0.0f) v = basse + (haute - basse) * ((x - seuilBas) / (seuilHaut - seuilBas));
			return v;
		}
		// Le lancement (0060c5b0) et la fin (FUN_0060c890) sur les drapeaux de déplacement du piéton, ci-dessus.
		void Lancer(CDeplacementPieton &d) const {
			if(!autre) return;
			d.parAnimations = false; d.locomotion = true; d.tourneParAnim = !tourne;
		}
		static void Finir(CDeplacementPieton &d) { d.parAnimations = true; d.locomotion = false; d.tourneParAnim = false; }
		// Le fondu d'entrée de la couche, en secondes (0 : sans fondu).
		float Fondu(void) const { return fondu < 0.0f ? 0.5f : fondu; }
		// Le fondu de sortie que la fin (FUN_0060c890, de 0x60c926 à 0x60c964) passe à 006bd320 : le réel +0x48 de la piste
		// s'il n'est pas négatif (fldz, fcomp, test ah,0x41 : 0 compris), sinon 0,5 (0x9055a0).
		float FonduDeSortie(void) const { return sortie >= 0.0f ? sortie : 0.5f; }
	};
	PisteLocomotion locomotion;
	// Les pistes LocomotionEvent du nœud joué : le bruit des pas. Leur mise à jour, FUN_0060ec30 (méthode de la piste, ret 4,
	// lue en entier de 0x60ec30 à 0x60ede8, 441 octets, rend toujours vrai) : la position du piéton (sa matrice +0x14, à
	// défaut +0x4) montée de 0,5 (le double 0x8ff1f8) ; si l'octet d'appui du pied 0 (+0x30 de M) est levé, il est effacé
	// (FUN_005f3610(0)), 0060e5d0 (non suivie : ce qu'il y a sous le pied, deux sorties) est appelée, **le son nommé par
	// le champ 24 de la piste (+0x18 ; nul : le nom par défaut 0xb0b0f0) est cherché (00595a30 sur le gestionnaire
	// 0xcf3da0) et joué** (0059cab0 sur le piéton si 00595550 rend vrai, sinon 0059b750 à la position, avec le champ 32,
	// +0x20), et le réel +0x38 de la piste prend le 0x9009ac ; de même pour le pied 1 (+0x31, FUN_005f3640(0)) avec le
	// nom du champ 36 (+0x24) et le champ 44 (+0x2c), +0x38 prenant 1.
	struct PistePas { float entree, vie; std::string son[2]; };
	std::vector<PistePas> pas;
	const PistePas *Pas(float tn) const {
		for(const PistePas &p : pas) if(p.entree <= tn && (p.vie < 0.0f || tn < p.entree + p.vie)) return &p;
		return nil;
	}
	std::vector<PisteAnimation> animations;
	// L'animation que le nœud quitté jouait (celle que Animation() rend à l'instant où Jouer change de nœud) : le lecteur du
	// jeu la garde le temps du fondu de la suivante (FUN_006b6570, la place de l'animation remplacée). `tNoeud` : le temps
	// du nœud quitté à cet instant ; `quitte` : l'instant (s). ok faux : aucune. Un nœud quitté sans piste vivante la laisse
	// telle quelle : c'est toujours elle que le lecteur porte (l'arrêt FUN_0060af80 ne retire pas la couche 0).
	struct Quittee { PisteAnimation p; float tNoeud = 0.0f, quitte = 0.0f; bool ok = false; };
	Quittee quittee;
	// Une couche 1 à 6 en sortie : son animation, le temps du nœud à l'arrêt (`tNoeud`),
	// le temps écoulé depuis l'arrêt (`depuis`) et le champ 56 de la piste arrêtée (`sortie`). L'arrêt d'une piste de rang
	// positif (FUN_0060af80) passe la place de son rang à FUN_006bd320 avec ce champ : un fondu d'au moins 0,001 s laisse la
	// place en sortie (+0x10 et +0x14), en dessous elle est rendue aussitôt (CHxdFile::FonduDeSortie dit le fondu).
	struct Sortante { PisteAnimation p; float tNoeud = 0.0f, depuis = 0.0f, sortie = -1.0f; };
	// Les couches du nœud quitté, vivantes ou déjà en sortie quand Jouer l'a quitté, et l'instant de leur arrêt (`depuis`
	// y est cet instant, en secondes du jeu). Supposé : l'arrêt du nœud arrête toutes ses pistes à la même image.
	std::vector<Sortante> couchesQuittees;
	// Une piste Animation vivante au temps tn du nœud joué : lancée (l'entrée atteinte) et sans vie ou pas encore à son bout.
	static bool Vivante(const PisteAnimation &p, float tn) { return p.entree <= tn && (p.vie < 0.0f || tn < p.entree + p.vie); }
	// Le rang de la couche d'une piste parmi les sept places d'un squelette (+0x18 ; le champ 36). Le lancement
	// FUN_00612360 demande une place neuve pour ce rang (6b9220 : rien pour un rang de 7 ou plus, la place porte son rang en
	// +0x44) ; **le masque d'os (28) n'est cherché que pour un rang positif** (0x6123d0 à 0x6123f8 : FUN_00607340 par le nom,
	// à défaut ou sans nom le premier masque du fichier, CHxdFile::MasqueDeCouche), et posé en +0x8 de la place : la couche 0
	// n'a pas de masque, même si sa piste en nomme un (79 pistes des arbres). Puis l'animation est cherchée par son haché
	// (607610 ; absente, 612270, non lu), le fondu (52) nul lève le bit 1 des drapeaux (sans fondu), négatif devient -1
	// (celui de l'enregistrement, FUN_006b6570), le mode 2 lève le bit 2 (la boucle), la vitesse (48) fois la stat 0x14 du
	// piéton sur 100 va en +0x54, et le lecteur lance l'animation sur la place (6c0be0, puis 6bcad0 : la place prend la case
	// de son rang, **celle qui y était est remplacée**, gardée par 6b9130 dans la liste de sa couche si elle a déjà joué) et
	// la met à son départ (40) borné à sa durée (6c0d30). Hors de 0 à 6, l'outil compte 0 (supposé : 6b9220 rend alors
	// une place nulle et 6c0be0 prend la première case occupée).
	static int32 Rang(const PisteAnimation &p) { return p.couche >= 1 && p.couche <= 6 ? p.couche : 0; }
	// L'animation de la couche 0 au temps tn : la dernière piste de rang 0 lancée (l'entrée atteinte ; à égalité, la dernière
	// de la liste, lancée après), **qu'elle vive encore ou non** : son arrêt (FUN_0060af80) ne retire rien. nil : aucune.
	const PisteAnimation *Animation(float tn) const {
		const PisteAnimation *m = nil;
		for(const PisteAnimation &p : animations)
			if(Rang(p) == 0 && p.entree <= tn && (m == nil || p.entree >= m->entree)) m = &p;
		return m;
	}
	// Les animations des couches 1 à 6 au temps tn, dans l'ordre des rangs : pour chaque rang, la dernière piste lancée, sauf
	// si elle a fini sa vie (16) ou si une autre piste du même rang a fini la sienne depuis (l'arrêt FUN_0060af80 retire la
	// place du rang, quelle que soit la piste qui l'a posée). L'outil les pose par-dessus la couche 0, chacune sur les os de
	// son masque (supposé : l'ordre des rangs ; le mélange des couches par le lecteur n'est pas lu).
	std::vector<const PisteAnimation *> Couches(float tn) const {
		std::vector<const PisteAnimation *> v;
		for(int32 r = 1; r <= 6; r++){
			const PisteAnimation *arretee = nil;
			const PisteAnimation *m = CoucheDuRang(r, tn, &arretee);
			if(m && arretee == nil) v.push_back(m);
		}
		return v;
	}
	// La place d'un rang de 1 à 6 au temps tn : la dernière piste lancée de ce rang (nil : aucune), et dans `arretee` la
	// première piste du rang qui a fini sa vie depuis ce lancement (nil : la place vit) : c'est son arrêt qui met la place en
	// sortie, avec son champ 56 à elle.
	const PisteAnimation *CoucheDuRang(int32 r, float tn, const PisteAnimation **arretee) const {
		const PisteAnimation *m = nil;
		*arretee = nil;
		for(const PisteAnimation &p : animations)
			if(Rang(p) == r && p.entree <= tn && (m == nil || p.entree >= m->entree)) m = &p;
		if(m == nil) return nil;
		for(const PisteAnimation &p : animations){
			if(Rang(p) != r || p.vie < 0.0f || p.entree + p.vie > tn) continue;
			if(&p != m && p.entree + p.vie <= m->entree) continue;
			if(*arretee == nil || p.entree + p.vie < (*arretee)->entree + (*arretee)->vie) *arretee = &p;
		}
		return m;
	}
	// Les couches 1 à 6 en sortie au temps tn du nœud joué, dans l'ordre des rangs : celles du nœud dont une piste du rang
	// a fini sa vie, puis celles du nœud quitté (`maintenant` : l'instant du jeu) dont le rang n'a pas été repris par une piste
	// du nœud joué (le lancement remplace la place du rang, 6bcad0). L'appelant les garde tant que `depuis` est sous leur
	// fondu de sortie.
	std::vector<Sortante> Sortantes(float tn, float maintenant) const {
		std::vector<Sortante> v;
		for(int32 r = 1; r <= 6; r++){
			const PisteAnimation *arretee = nil;
			const PisteAnimation *m = CoucheDuRang(r, tn, &arretee);
			if(m && arretee) v.push_back({*m, arretee->entree + arretee->vie, tn - (arretee->entree + arretee->vie), arretee->sortie});
			if(m) continue;
			for(const Sortante &q : couchesQuittees)
				if(Rang(q.p) == r) v.push_back({q.p, q.tNoeud, maintenant - q.depuis, q.sortie});
		}
		return v;
	}
	std::vector<Poursuite> poursuites, poursuitesActives;
	// Les pistes de l'IA (relevées dans AI_FightTutorial), suivies quand `sousControleurs` est posé :
	// - ManageTargets (ManageTargetsTrack 0x934d14 ; lancement FUN_006273f0, mise à jour FUN_00627420, à chaque image tant
	//   qu'elle vit) : l'octet +0x18 (24) fait du joueur la cible du piéton (FUN_004989c0) ; la cible (+0x538, FUN_0048bee0)
	//   est surveillée : si c'est le joueur, sa victime peut recevoir son groupe d'humiliation (FUN_00492950). Elle vit tant
	//   que le piéton a une cible.
	// - CombatLoco (CombatLocoTrack 0x9349e0 ; lancement FUN_0062e9e0, mise à jour FUN_0062ea40) : le piéton gagne sa zone
	//   de combat autour de sa cible (FUN_006252d0 la rejoint, PedJoinCombatZone ; FUN_006253e0 en prend les rayons dans
	//   AIButes ; FUN_0062e120 pose l'intention de mouvement). L'octet +0x18 (24) vise le joueur. Elle vit tant que le piéton
	//   a une cible et une zone.
	// - ActionNodeRequest (ActionNodeRequestTrack 0x9334dc ; lancement FUN_0061bb40, mise à jour FUN_006262a0 →
	//   FUN_006261f0) : tant que le piéton ne joue pas le nœud nommé +0x18 (24) dans son contrôleur d'actions, l'intention
	//   (+0x254 du composant +0x2e0, FUN_005f35e0) reçoit ce nom à chaque image ; une fois joué (l'octet +0x24 en mémoire),
	//   la piste vit tant qu'il le joue si l'octet +0x1d (29), sinon elle rend l'octet +0x1e (30) ; pas encore joué, elle vit
	//   si +0x1c (28) ou +0x1d.
	// L'octet +8 d'une piste retient le nœud (FUN_005f4230 : le nœud finit quand plus aucune piste vivante à l'octet +8 ne
	// reste ; une piste meurt quand sa mise à jour rend faux ou que sa durée de vie +0x10 est passée). L'outil s'en sert
	// pour ces trois pistes, quand le nœud n'a pas d'autre fin : il finit quand elles sont toutes mortes.
	// Les pistes des objectifs, suivies dans tous les contrôleurs (HumiliateFlee les porte) :
	// - ClearCurrentObjective (0x936094 ; lancement FUN_0061bbf0, mise à jour FUN_0062a180 → FUN_00470110) : retire de la
	//   file des objectifs ceux du type +0x18 (24), puis meurt (sa mise à jour rend faux) ;
	// - FleeObjective (0x935578 ; lancement FUN_00628ce0) : un FleeObjective (type 22) fuyant la cible du piéton (+0x538 ;
	//   +0x544 si l'octet +0x19 (25) ; d'abord le +4 du +0x10 du contexte, non suivi), mis devant la file (FUN_00471320),
	//   ou au bout si l'octet +0x18 (24) (CPed::PushObjective) ; rien sans cible.
	// - IDLE (IdleTrack 0x934cd8 ; lancement FUN_0061d8e0, mise à jour FUN_0061d850) : au lancement, le composant d'actions
	//   du piéton vide ses entrées (FUN_005f38e0, CScriptPedPool::ViderEntrees : la vitesse de l'intention de mouvement
	//   retombe à 0 ; vérifié à l'assembleur, ecx = +0x2e0 en 0x61d97b) ; pour un piéton à vélo (+0x1570 = 1), le vélo
	//   (+0x1554) est aussi arrêté (non suivi). Sa mise à jour la garde en vie tant que son piéton existe : un nœud IDLE
	//   (AMBIENT/IDLE d'AI_FightTutorial, à l'octet +8) ne finit pas de lui-même. `reposLances` : celles lancées à cette image.
	// - SetWeaponInfo (SetWeaponInfoTrack 0x935d04 ; lancement FUN_00660f50) : pose les réglages de l'arme du piéton : sur
	//   son objet arme (+0x1d0, un CWeapon), +0x120 = le champ +0x2c (44), +0x124 = +0x40 (64), +0x12c = l'arme du nom +0x44
	//   (68, FUN_0051ad50) ou son modèle ; sur son composant de visée (+0x1c8), les angles +0x18, +0x20, +0x30 (en degrés,
	//   passés en radians) et les champs voisins (non suivis). La condition WeaponNeedInit (FUN_0065b7b0) attend +0x120 = -1 :
	//   la banque NeedInit de Weapons.cat ne passe qu'une fois. `infosArmeLancees` : celles lancées à cette image.
	// Ses pistes DamageTarget (TargetDamageTrack 0x935290 ; créateur 0x640e70, le nom « DamageTarget » du registre des pistes
	// FUN_00650150 en 0x6525dc) : la cible est le partenaire de prise du piéton (FUN_0060fc60 : +0x155c), qui subit +0x18 (24)
	// points portés par le piéton (FUN_0047b7f0 → FUN_0047b6b0, sans relevé de coup). Mise à jour (FUN_0060fad0, à chaque
	// image, le pas en secondes) : sans durée de vie (+0x10 négatif), tout d'un coup, puis la piste meurt ; sinon le reste
	// (+0x18 moins le fait, +0x28) × pas / (ce qui reste du temps de la piste : +0x10 − +0xc − l'écoulé +0x2c), rien quand ce
	// qui reste ne dépasse pas le pas. Arrêt (FUN_0060fbe0) : avant la fin de sa durée, rien ; sinon le reste. Sans partenaire,
	// rien. +0x20 (32), s'il est positif, pose le genre du coup reçu (+0x464 du composant de la cible, moins 1), non suivi.
	// L'outil compte la durée depuis le lancement de la piste. `coupsCible` : les dégâts de cette image, rendus par Avancer.
	struct DegatsCible { float entree, duree, total, fait, ecoule; bool finie; };
	std::vector<DegatsCible> degatsCibles;
	std::vector<float> coupsCible;
	float dernierAvancer = -1.0f;    // le temps de la dernière image (le pas des mises à jour)
	struct InfoArme { float entree, init, champ40; bool fait; std::string munition; };   // munition : le nom +0x44 (68)
	std::vector<InfoArme> infosArme, infosArmeLancees;
	// Les pistes de l'arme en main (lues le 04.11.2026, séance 2 ; créateurs dans le registre FUN_00650150) :
	// - PropSetDesired (PropSetDesiredTrack 0x935e84, lancement FUN_00660770) : l'arme voulue (+0x18 du composant +0x2e0) prend
	//   l'arme du nom haché +0x18 (24 ; FUN_0051adb0, -1 pour le haché DAT_01b65558) ; avec l'octet +0x1c, celle de la cible
	//   visée (FUN_004d5980, FUN_004d7630, un piéton) si elle en tient une, avec +0x1e celle du partenaire de prise (+0x155c) ;
	//   +0x1d la passe au HUD (FUN_0055c6f0). Les deux cas de la cible ne sont pas suivis.
	// - PropGetDesired (PropGetDesiredTrack 0x935e6c, lancement FUN_00660870) : l'arme voulue passe en +0x1574 du piéton (l'arme
	//   en passage) et l'arme voulue revient à 0.
	// - PropAttach (PropAttachTrack 0x935dac, lancement FUN_0065fad0) : si l'arme en passage n'est ni -1 ni 0, l'objet arme (+0x1d0)
	//   est remis (FUN_004d92c0) puis prend ce modèle (FUN_004da6f0 : WeaponRequestModel, le +0x10e par l'emplacement +0x20 de
	//   l'entité ; le type en +0x264) ; ses attaches (les octets +0x20 : les douilles du type +0x90, +0x94 ; sinon +0x18, +0x1c), le
	//   son (+0x21 et +0x78 du type) ne sont pas suivis ; avec l'octet +0x22 (34) et un arbre au type (+0x1c), le contexte des actions
	//   du piéton prend cet arbre (FUN_005f59b0, FUN_005f36d0) et l'octet +0x33c du composant est posé.
	// - PropDetach (PropDetachTrack 0x935ddc, lancement FUN_00660640) : +0x1578 à 0 ; avec le drapeau 21 du piéton (+0x1368), l'arme
	//   tenue repasse en +0x1574 et l'objet arme est remis (FUN_004d92c0 → FUN_004da790 : plus de modèle) ; avec l'octet +0x1c (28)
	//   et l'octet +0x33c, le contexte reprend l'arbre du piéton (+0x4b0) et +0x33c retombe ; sans le drapeau 21, +0x1574 = -1.
	// `pistesArmeLancees` : celles lancées à cette image, que l'appelant applique.
	// - WeaponFire (WeaponFireTrack 0x935b94, créateur 0x642d50 ; lancement FUN_00661f10, le tir par l'emplacement +0x14,
	//   FUN_00664710) : il faut une arme en main ; la charge (+0x128 de l'objet arme, × +0x34 (52) s'il est positif) bornée à
	//   [0, 1] ; puis le tir (le projectile des munitions de l'objet arme, +0x12c) et, sans le drapeau 24 du piéton (+0x1374), une
	//   munition retirée (FUN_0045cf70) ; avec l'octet +0x32 (50), l'arme est lâchée quand il n'en reste plus. `tirsLances`.
	// degats : le flottant +0x2c (44), -1 sans lui ; avance : le flottant +0x28 (40), le facteur de la durée du vol dans l'avance sur
	// une cible qui bouge (FUN_0065ecb0 ; 1 sans lui, supposé : toutes les pistes WeaponFire relues le portent à 1).
	// decalages : les flottants +0x18 … +0x24 (24 à 36), les décalages de visée (FUN_00662760 ; 0 pour la bille et la brique).
	// objetVise : l'octet +0x31 (49), le tir vers l'objet visé du piéton (+0x438) et son point (+0x43c) (FUN_00662a40 ; 0 pour la
	// bille et la brique).
	struct Tir { float entree, facteur; bool lacher, fait; float degats = -1.0f, avance = 1.0f; float decalages[4] = {0, 0, 0, 0};
	             bool objetVise = false; };
	std::vector<Tir> tirs, tirsLances;
	// - WeaponSetCharge (WeaponSetChargeTrack 0x935c74 ; lancement FUN_0065e7c0, lu dans l'index) : la charge de l'objet arme du
	//   piéton (+0x128 de +0x1d0) reçoit le flottant +0x18 (24) ; sa mise à jour (FUN_006094f0) rend faux. `chargesPosees`.
	// - WeaponIncrementCharge (WeaponIncrementChargeTrack ; lancement FUN_0061abf0, qui garde le contexte en +0x18) : sa mise à jour
	//   (FUN_0065e810, CChargeArme::Augmenter) fait monter la charge à chaque image tant qu'elle vit (+0x10 (16), -1 : avec le nœud).
	//   `croissancesActives`.
	struct Charge { float entree, valeur; bool fait; };
	std::vector<Charge> charges, chargesPosees;
	// - WeaponFireOffset, WeaponFireStartOffset et WeaponFireRotation (tables 0x935cbc, 0x935cd4 et 0x935ca4 ; lancements FUN_0065d3f0,
	//   FUN_0065d430 et FUN_0065d350) : les réglages du prochain tir (CReglagesTir, src/peds/Armes.h) reçoivent les flottants +0x18,
	//   +0x1c et +0x20 (24, 28, 32). `reglagesTirLances`, dans l'ordre des pistes, que l'appelant applique avant les tirs de l'image.
	struct ReglageTir { float entree; int genre; float v[3]; bool fait; };   // genre 0 décalage, 1 départ, 2 rotation
	std::vector<ReglageTir> reglagesTir, reglagesTirLances;
	struct Croissance { float entree, vie; };
	std::vector<Croissance> croissances, croissancesActives;
	// - SetWeaponFlags (SetWeaponFlagsTrack ; lancement FUN_00661d40, lu dans l'index) : avec une arme en main (le modèle +0x10e de
	//   l'objet arme), le drapeau +0x1c (28) de son entrée d'inventaire et de l'objet arme (+0x26c + 4n) reçoit l'octet +0x18 (24) ;
	//   sa mise à jour (FUN_006094f0) rend faux. `drapeauxArmeLances`.
	struct DrapeauArme { float entree; int32 numero, valeur; bool fait; };
	std::vector<DrapeauArme> drapeauxArme, drapeauxArmeLances;
	// - PropSetInTransition (PropSetInTransitionTrack 0x935378, lancement FUN_00660840) : l'arme du nom haché +0x18 (24, FUN_0051adb0)
	//   passe en +0x1574, l'arme en passage, que la PropAttach suivante prend en main (1_03 : PlayerPickupSlingshot).
	enum { ARME_VOULUE_POSER, ARME_VOULUE_PRENDRE, ARME_ATTACHER, ARME_DETACHER, ARME_PASSAGE };
	struct PisteArme { float entree; int32 genre; uint32 nom; bool octet, fait; };
	std::vector<PisteArme> pistesArme, pistesArmeLancees;
	// Les pistes des objets animés (le registre des pistes FUN_00650150, lu le 06.11.2026) :
	// - PropFlags (PropFlagsTrack 0x935458, créateur 0x6413c0 ; lancement FUN_00655b50) : l'objet du contexte (FUN_004eaa60 : sans
	//   piéton, l'objet lui-même, le +0xc du contexte ; avec un piéton, l'objet dont il se sert (+0x548), sinon son objet visé
	//   (+0x438) puis son objet repéré (+0x444) s'ils sont animés) reçoit FUN_004ea300(+0x1c (28), l'octet +0x18 (24)) ; rend vrai.
	// - PropSetPedAction (0x938248, créateur 0x64ac50 ; lancement FUN_006561a0) : l'objet du contexte (son +0xc) prend en +0x230 le
	//   nœud du chemin +0x20 (32), résolu depuis le nœud qui porte la piste (FUN_005f4e30) : ce que l'objet fera jouer au piéton qui
	//   s'en sert ; rend faux.
	// - HoldState (0x931368, créateur 0x640b00) : le lancement (FUN_006092d0) garde le contexte en +0x18 et rend faux, la mise à
	//   jour (FUN_00609b30) rend vrai ; rien à suivre.
	// `drapeauxObjetPoses` et `actionsObjetPosees` : celles lancées à cette image, que l'appelant applique à l'objet du contexte.
	struct DrapeauObjet { float entree; int32 numero; bool valeur, fait; };
	// - WeaponPlayerFireAutoTarget (WeaponPlayerFireAutoTargetTrack, table 0x936494 ; lancement FUN_00661ee0, lu dans l'index) : le
	//   contexte gardé en +0x1c ; si le piéton du contexte (+8) est le joueur (son type +0x1310 vaut 0xd), son octet +0x1ec0 (la visée
	//   automatique, que FUN_00662a40 lit) reçoit l'octet +0x18 (24) de la piste ; rend vrai. Sa mise à jour (FUN_00609b30) rend
	//   toujours vrai : elle vit avec le nœud. Une entrée négative (-1) se lance à l'arrêt du nœud (FUN_005f3fb0). `viseesAutoLancees`.
	struct ViseeAuto { float entree; uint8 valeur; bool fait; };
	std::vector<ViseeAuto> viseesAuto, viseesAutoLancees;
	std::vector<DrapeauObjet> drapeauxObjet, drapeauxObjetPoses;
	struct ActionObjet { float entree; const CActionNode *noeud; bool fait; };
	// ActionRegisterButtonHistory (0x9358c0 ; lancement FUN_0061bab0, lu dans l'index) : le bouton (+0x20, 32) et l'état (+0x24, 36 :
	// 0 pressé, 1 relâché, 3 tenu) rapportés à l'historique des boutons (FUN_0053b340 sur DAT_00c674f4) à son entrée ; sa mise à
	// jour (FUN_00626190 → FUN_0053b1e0 : l'historique de la manette, hors du mode de l'arbre) n'est pas suivie. `boutonsLances` :
	// ceux lancés à cette image, que l'appelant rapporte.
	struct BoutonHistorique { float entree; int32 bouton, etat; bool fait; };
	std::vector<BoutonHistorique> boutonsHistorique, boutonsLances;
	std::vector<ActionObjet> actionsObjet, actionsObjetPosees;
	// - Sync (SyncTrack 0x938208, créateur 0x64abb0 ; lancement FUN_00615f00, mise à jour FUN_00616170, lus dans l'index) : le
	//   piéton se cale sur un point de synchronisation : le genre +0x28 (40 : 2 le partenaire +0x430, 3 l'objet du contexte par
	//   FUN_004eaab0, 4 et 6 un cap seulement), le point +0x2c (44, FeetSync…) ; avec +0x30 (48) non nul, la mise à jour recale
	//   le piéton (FUN_00615800) et rend vrai tant qu'il n'est pas en place. L'outil n'a pas les points des modèles
	//   (FUN_00467c30) : la piste ne déplace pas le piéton et meurt à sa première mise à jour (supposé : déjà en place).
	struct Synchro { float entree; int32 genre; bool lancee, vivante, retient; };
	std::vector<Synchro> synchros;
	// - PropInteract (PropInteractTrack 0x935440, créateur 0x641380 ; lancement FUN_00656120) : le piéton se sert de son objet
	//   visé, que l'appelant traite (`interactionsLancees` : celles lancées à cette image) ; le lancement rend faux.
	struct Interaction { float entree; bool fait; };
	std::vector<Interaction> interactions;
	int interactionsLancees = 0;
	// - PedReset (table 0x9311b4 ; lancement 006162d0, lu à l'assembleur en entier) : le piéton du contexte (+8)
	//   est remis à zéro ; ce que l'appelant en fait (`remisesLancees`, celles lancées à cette image) : le partenaire de prise
	//   lâché (de 0x616373 à 0x61638c : si +0x155c n'est pas nul, 00477320 sur lui quand son +0x155c est ce piéton, puis
	//   sur ce piéton). Le reste du lancement n'est pas refait (voir RemiseDuPieton, src/peds/CoupRecu.h).
	struct Remise { float entree; bool fait; };
	std::vector<Remise> remises;
	int remisesLancees = 0;
	// Le contrôleur d'un objet animé dans l'outil : son nœud ne finit pas et ne cède à rien (pas d'Opportunity, de Sequence ni de
	// descente) ; seules ses pistes se lancent. Le moteur fait avancer le contrôleur de l'objet (+0x1bc, FUN_005f49a0 depuis
	// FUN_004edec0) avec sa racine (+0x228) : non suivi.
	bool fige = false;
	struct Repos { float entree; bool fait; };
	std::vector<Repos> repos;
	int reposLances = 0;
	// TargetAttackRightsAcquire (0x93610c, lancement FUN_0062a1a0) et TargetAttackRightsRelease (0x936124, FUN_0062a1e0) : au
	// lancement, le piéton prend ou rend les droits d'attaque sur sa cible (CScriptPedPool::PrendreDroits, RendreDroits) ; le
	// lancement rend faux, la piste meurt aussitôt. `droitsLances` : celles lancées à cette image (prendre vrai, rendre faux).
	// Les tirages du contexte du contrôleur (+0x24, puis quatre dés en +0x28 à +0x34), mis à 0 par le constructeur du
	// composant d'actions (FUN_00484ab0 : +0x324 à +0x334 pour le contexte des actions, +0x37c à +0x38c pour celui de
	// l'IA) : WeightedRandom (FUN_00600b00) compare le premier et le renouvelle quand elle passe ; Random (FUN_00600a50)
	// relance un dé avec son octet +0xd et le lit avec son octet +0xe ; stat (0x5ffff0) en lit un avec son octet +0x10 ;
	// la piste RandomDiceRoll (RandomDiceRollTrack, lancement FUN_00632810) relance le dé +0x18. Chaque piste spawn a son
	// propre contexte (+0x2c), donc ses propres tirages. `desLances` : les dés des pistes RandomDiceRoll lancées à cette
	// image, que l'appelant relance (le rand() du CRT est le sien).
	mutable float tirageContexte = 0.0f;
	mutable float des[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	struct De { float entree; uint32 indice; bool fait, retient; };
	std::vector<De> desPistes;
	std::vector<uint32> desLances;
	// SetActionTimer (SetActionTimerTrack 0x9355a8, lancement FUN_00628e50 → FUN_00474840) : la minuterie d'action du piéton
	// (+0x1e0c) à maintenant + la durée +0x18 (s) ; le lancement rend faux. `minuteriesLancees` : les durées de cette image.
	struct Minuterie { float entree, duree; bool fait; };
	std::vector<Minuterie> minuteries;
	std::vector<float> minuteriesLancees;
	// Script (ScriptTrack 0x935ad4, lancement FUN_006851a0) : la fonction +0x28 de l'espace de noms +0x24 (« mission » : celui de la
	// mission en cours) est appelée (FUN_005d80a0) ; sans l'octet +0x18, sans argument ; avec, l'octet +0x20 passe la poignée du
	// piéton (FUN_005c60d0) et le nombre +0x1c. L'octet +0x2c (la réponse choisit un enfant du nœud, FUN_005f4490) et l'octet
	// +0x21 (la poignée du déclencheur d'un objet animé) ne sont pas suivis. `appelsLances` : ceux de cette image.
	// avecNombre : l'octet +0x18 (un argument, le nombre +0x1c) ; avecPieton : l'octet +0x20 (la poignée du piéton d'abord) ;
	// avecDeclencheur : l'octet +0x21 à 1 (la poignée du déclencheur de l'objet du contexte d'abord, FUN_006d7910 sur son +0x23c).
	struct AppelScript { float entree; std::string script, fonction; bool avecPieton; float nombre; bool fait; bool avecNombre = false, avecDeclencheur = false; };
	std::vector<AppelScript> appelsScript, appelsLances;
	struct Droits { float entree; bool prendre, fait, retient; };   // retient : l'octet +8, jusqu'au lancement
	std::vector<Droits> droits;
	std::vector<bool> droitsLances;
	struct Effacement { float entree; int32 type; bool fait; };
	std::vector<Effacement> effacements, effacementsLances;
	struct Fuite { float entree; bool auBout, autreCible, fait; };
	std::vector<Fuite> fuites, fuitesLancees;
	struct Gestion { float entree, vie; bool joueur, retient; };
	std::vector<Gestion> gestions, gestionsActives, combats, combatsActifs;
	// TetherLoco (TetherLocoTrack 0x9354d0 ; lancement FUN_00627f10, mise à jour FUN_00627fc0, arrêt FUN_006286b0) : le piéton
	// va vers le point de sa laisse (+0x35c du piéton), la place à côté de son meneur s'il est tenu par le premier meneur de sa
	// chaîne (FUN_00485490). Les champs : l'octet +0x18 (aller vers la cible plutôt que vers la laisse, avec l'octet +0x3b4 du
	// piéton), le décalage +0x1c, +0x20 (posé dans +0x378, +0x37c de la laisse au lancement), le rayon +0x24 (s'il est positif,
	// il remplace celui de la laisse, l'ancien gardé en +0xcc), l'arrivée +0x28, les octets +0x2c à +0x2f, le gain +0x30 et son
	// seuil +0x34 (la vitesse du point quand l'octet +0x2f), l'octet +0x38. `vie` : -2 quand la mise à jour a rendu faux.
	struct Laisse {
		float entree, vie;
		bool versCible; float dx, dy, rayon, arrivee; bool b2c, b2d, sansMoyenne, suitVitesse; float gain, seuil; bool b38, retient;
		bool lancee = false, enMarche = false;   // +0x40 : la navigation avance
		float rayonAvant = 0;                    // +0xcc
		float moyenne[30] = {};                  // +0x44 … +0xb8, l'indice en +0xbc
		int indice = 0;
		float px = 0, py = 0, pz = 0;            // +0xc0 … +0xc8 : le point visé à l'image d'avant
	};
	std::vector<Laisse> laisses;
	struct DemandeNoeud { float entree; uint32 nom; bool tenir, suivre, rendre, retient, vu, vivante; };
	// - ActionRequest (ActionRequestTrack 0x9348a0 ; lancement FUN_0061ba70, mise à jour FUN_006260d0, arrêt FUN_00626160) :
	//   à chaque image, appuie sur le bouton brut +0x18 (24) du composant d'actions dans le mode +0x1c (28) (FUN_005f3930 :
	//   3 lâché, 2 appuyé et tenu, sinon appuyé) ; le bouton 12 pose aussi l'instant de la parade (+0x4d0, que lit la
	//   condition BlockTimer, FUN_00600160), les boutons 1, 2, 3 et 8, pendant un nœud de HitTree, la minuterie du dernier
	//   coup (+0x550, non suivi). Elle vit si l'octet +0x20 (32) ; à l'arrêt, un mode 2 lâche le bouton (le mode 3).
	//   `appuis` : les boutons appuyés à cette image (bouton, mode) ; `laches` : ceux lâchés, que l'appelant vide.
	struct DemandeBouton { float entree; int32 bouton, mode; bool vivante, retient, morte, lancee; };
	std::vector<DemandeBouton> demandesBouton;
	std::vector<std::pair<int32, int32>> appuis;
	std::vector<int32> laches;
	std::vector<DemandeNoeud> demandesNoeud;
	std::vector<uint32> intentions;               // les noms posés en intention à cette image, rendus par Avancer
	bool finParRetenues = false;                  // le nœud finit à la mort de ses pistes de l'IA qui le retiennent
	bool retenu = false;                          // une piste du nœud (ou d'un nœud exécuté) a l'octet +8
	bool parLaManette = false;                    // posé par l'appelant le temps d'un Entrer / Jouer de sa manette
	// L'outil seul, pas le jeu : le rang de création du contrôleur (1, 2, …). Un journal qui reconnaît un contrôleur à son
	// adresse prend pour le même un contrôleur détruit puis recréé à cette adresse dans la même image (les pistes spawn
	// arrêtées par lances.clear() puis relancées) : sa sortie dépendait de la disposition de la mémoire (06.12.2026).
	static inline uint32 compteurCrees = 0;
	uint32 rangCree = ++compteurCrees;
	// Ses pistes spawn (SpawnTrack 0x92de80 ; lancement FUN_005f8860, mise à jour FUN_005f72e0, arrêt FUN_005f7390) : la
	// piste a son propre contrôleur (+0x84) et son contexte (+0x2c, dont la racine +0x40 est le nœud visé +0x6c, résolu
	// d'avance) ; au lancement, le contrôleur descend dans le nœud visé et joue ce qu'il trouve ; à chaque image il avance
	// (FUN_005f49a0), et quand son nœud finit, l'octet +0x29 (41) le fait redescendre depuis le nœud visé (sinon il
	// s'arrête) ; l'octet +0x28 (40) le fait avancer dès le lancement. La durée de vie +0x10 (16) l'arrête. Suivies quand
	// `sousControleurs` est posé (les arbres de l'IA) ; sinon l'outil n'en garde que les FaceTarget et SeekEntityPosition.
	// FUN_005f72e0 (lu dans l'index le 09.11.2026) : un contrôleur qui joue un nœud avance (FUN_005f49a0) et, devenu vide avec +0x29,
	// redescend depuis le nœud visé (la méthode +0x4c du nœud, FUN_005f4490) ; la piste vit (1). Un contrôleur vide sans +0x29 rend 0 :
	// la piste meurt, et avec l'octet +8 (`retient`) elle ne retient plus son nœud (FUN_005f4230), qui finit quand plus rien ne le
	// retient : le nœud Controller du lance-pierre (Spawn './UpperBody', +8 = 1, +0x29 = 0) finit avec son haut du corps, sa Sequence
	// '../' le rend à la banque, qui reprend Controller au bouton suivant.
	struct Lance { float entree, vie; const CActionNode *vise; bool boucle, lancee, morte; std::shared_ptr<CActionController> c;
	               bool retient = false; };
	std::vector<Lance> lances;
	bool sousControleurs = false;
	// Hors des arbres de l'IA, les pistes spawn dont le nœud visé est sous cet arbre ont aussi leur contrôleur (l'outil le pose à
	// l'arbre de l'arme quand PropAttach le donne au contexte : le haut du corps du lance-pierre, Default_KEY → ../Actions →
	// Controller → ./UpperBody) ; leurs contrôleurs le gardent et suivent les règles de l'IA (sousControleurs).
	const CActionNode *arbreDesLances = nil;
	// Ce contrôleur et ceux de ses pistes spawn vivantes, en profondeur : l'appelant en traite les sorties.
	void Recueillir(std::vector<CActionController *> &tous);
	bool SpawnSous(const CActionBank &b, const CActionNode &n, const CActionTreeFile &f, const CActionTrack &p) const;
	float finExecutees = -1.0f;   // la fin la plus tardive des pistes venues des nœuds exécutés (-1 : aucune)
	struct Prise { const CActionNode *soi, *cible; bool executerSoi, executerCible; };
	std::vector<Prise> prises;                    // celles qui se lancent à cette image, rendues par Avancer
	uint16 graine = 0;                // le mot +0x10c du piéton, pour le tirage (FUN_00465910) ; posé par l'appelant
	uint32 image = 0;                 // le compteur d'images du jeu (DAT_00c1a99c, CTimer), tenu par l'appelant
	uint32 hasard = 1;                // la graine du rand() du CRT (OpportunityRandomLatch)
	// FUN_005f3bc0 (lue à l'assembleur de 0x5f3bc0 à 0x5f3be2 ; le nœud, la priorité, un octet) : l'octet non nul lève +1 ; la
	// priorité, si elle dépasse strictement le mot +4 (-1 après la remise, 005f3f10), devient +4 et le nœud +0x14. Demander :
	// une demande déposée hors des pistes du contrôleur (la nage, FUN_00475650), avant ses Opportunity de l'image suivante
	// (supposé : le piéton est mis à jour avant son contrôleur) ; Occasions la reprend comme la première déposée.
	void Demander(const CActionNode *n, int32 priorite) { if(priorite > prioriteHors){ prioriteHors = priorite; demandeHors = n; } }
	const CActionNode *demandeHors = nil;
	int32 prioriteHors = -1;
	const CActionNode *demandeNoeud = nil;   // la demande retenue à cette image (FUN_005f3bc0 : +0x14)
	int32 demandePriorite = -1;              // sa priorité (+4)
	bool finDemandee = false;                // FUN_005f3bc0 avec son dernier octet (+1) : une Opportunity prise s'est arrêtée,
	                                         // le nœud joué finit, même sans nœud demandé (FUN_005f7440, FUN_005f49a0)

	// La pile du contexte (+0x44 le haut, +0x48 les clés) : FUN_005f36d0 pose la racine (+0x40) et y met sa clé
	// (FUN_005f4e40, le nom haché de l'arbre de tête de la racine) ; FUN_005f3700 en empile une seconde (le partenaire de
	// prise qui joue un nœud de l'arbre de son meneur, FUN_005f7c70). Le haut est la clé des parents (DAT_00b0a604) quand
	// le contrôleur résout un chemin. Vide : -1.
	std::vector<uint32> pile;
	uint32 Cle(void) const { return pile.empty() ? 0xffffffffu : pile.back(); }
	void Racine(const CActionBank &b, const CActionNode *r);
	void Empiler(uint32 k);
	// PedSetActionTree : l'arbre posé, la descente faite tout de suite. Faux si rien n'aboutit (le nœud ne change pas).
	bool Poser(const CActionBank &b, const CActionNode *a, const CJugeAction &juge, float t);
	// Ce nœud devient le nœud joué. Ses pistes Execute (lancement FUN_005f7070) font descendre le nœud visé (+0x4c, avec
	// le juge s'il est donné, sans lui sinon) et ajoutent les pistes du nœud obtenu à celles du contrôleur
	// (FUN_005f3e20, la même liste que le nœud joué : pas de contrôleur à part) ; chacune se lance quand le temps du nœud
	// atteint son entrée (FUN_005f3fb0). L'outil en garde les Opportunity, les Collision et les DamageHandle.
	void Jouer(const CActionBank &b, const CActionNode *n, float t, const CJugeAction *juge = nil);
	// PedSetActionNode (FUN_004849a0 joue le nœud par l'emplacement +0x4c, la descente) et la manette de l'outil :
	// une banque descend jusqu'au nœud qui aboutit (FUN_005f5490), un nœud jouable se joue lui-même. Faux si rien
	// n'aboutit ; le nœud joué ne change pas alors.
	bool Entrer(const CActionBank &b, const CActionNode *n, const CJugeAction &juge, float t);
	// Une image : vrai si le nœud joué a changé. `demande` : une ActionRequest attend.
	bool Avancer(const CActionBank &b, const CActionNode *depuisRacine, const CJugeAction &juge, float t, bool demande = false);
	float Temps(float t) const { return t - debut; }
	// FUN_005f7d70 puis, à l'arrêt, FUN_005f7440 : une image des pistes Opportunity du nœud joué. Rend le nœud de la
	// demande retenue, ou nil.
	const CActionNode *Occasions(const CActionBank &b, const CJugeAction &juge, float t);   // ce que ActionNodePlayTime mesure
	// La fin d'un nœud : le plus tard des (entrée + durée de vie) de ses pistes à durée finie ; -1 si aucune n'en a.
	static float Duree(const CActionBank &b, const CActionNode &n);
	// Les pistes Collision à une image (FUN_005f9480, FUN_005f9e70, FUN_005f8240) : la phase et l'échéance ci-dessus.
	void PhasesCollision(float t);
	// L'arrêt des pistes Collision lancées et pas encore arrêtées (FUN_005f8240), quand le nœud joué change.
	void ArreterCollisions(void);
	// FUN_005f4960 (55 octets, lue à l'assembleur de 0x5f4960 à 0x5f4994 ; ecx = le contrôleur, un nœud) : pour chaque piste
	// du nœud (le compte : sa méthode +0x40, 0077e460, le mot +0x10 du nœud), FUN_005f4580. Sans nœud, rien.
	// FUN_005f4580 (163 octets, lue de 0x5f4580 à 0x5f4622 ; le rang i, le nœud) : la clé de la piste i est ce que rend la
	// méthode +0x48 du nœud (005f5530 : l'entrée i du tableau +0x14, la description de la piste dans le fichier) ; si une piste
	// de la liste des lancées (+0x2c/+0x30/+0x34, où FUN_005f3fb0 range une piste dont l'entrée +0xc est atteinte) porte
	// cette clé en +0x14 (posé par 005fa7e0 en 0x5fa840 : la description qui l'a remplie), rien ; sinon la piste est créée
	// (méthode +0x44, 005f6100), son test de genre (sa méthode +0, avec le numéro de 005f3b80) passé, elle reçoit le nœud
	// (+0x1c) et résout ses chemins (+0x14), puis elle rejoint la liste en attente (+0x20/+0x24/+0x28), comme dans
	// FUN_005f3e20 mais sans poser la clé du contexte (0xb0a604) ni doubler une piste déjà lancée. Dans l'outil : les
	// pistes du nœud rejoignent celles du nœud joué comme celles d'un Execute (Pistes, profondeur 1), entrées au temps du
	// nœud joué, sauf celles déjà lancées (`Lancee`). Supposé : la clé du contexte est celle du contrôleur (CGardeCle).
	void AjouterPistes(const CActionBank &b, const CActionNode *n, float t, const CJugeAction *juge = nil);
	// Une piste (le fichier, sa description) est-elle dans la liste des lancées au temps T du nœud joué ? Lancée quand son
	// entrée (au plus tôt celle de son ajout) est atteinte (FUN_005f3fb0), retirée quand 0 <= +0x10 <= T (FUN_005f4110, lue
	// de 0x5f4110 à 0x5f4221 : le réel +0x10 de la piste comparé au temps +8 du contrôleur, puis arrêt +0xc et +0x10).
	bool Lancee(const CActionTreeFile *f, int32 dp, float T) const;
	struct Listee { const CActionTreeFile *f; int32 dp; float entree, fin; };
	std::vector<Listee> listees;   // les pistes du nœud joué et des nœuds ajoutés (+0x20 et +0x2c), vidées par Jouer
private:
	void Pistes(const CActionBank &b, const CActionNode &n, float entree, int prof, const CJugeAction *juge, bool sansLancees = false);
	void PistesLancees(const CActionBank &b, const CActionNode &n, float entree, int prof, const CJugeAction *juge);
	const CActionNode *Descendre(const CActionBank &b, const CActionNode *depuis, const CJugeAction &juge) const;
};

// La condition CollisionStart (ConditionCollisionStart, table 0x936a30, FUN_00602260) : l'octet +0x4e5 du piéton.
bool ConditionCollisionStart(const CActionController &c);
// La condition AttackPhase (ConditionAttackPhase, table 0x9369d0, FUN_00601fc0) : la phase de l'attaque du piéton est
// +4 ; si le délai +8 est positif, il faut aussi une échéance posée et qu'elle tombe plus de +8 secondes après
// maintenant (maintenant + 1000 × (+8), arrondi, strictement avant l'échéance).
bool ConditionAttackPhase(const CActionController &c, int32 phase, float delai, uint32 maintenantMs);
// La condition AttackTimer (ConditionAttackTimerPlayTime, table 0x9369e4, FUN_006000c0) : faux si le piéton n'a jamais
// frappé (+0x550 nul) et que l'horloge n'a pas passé 2 000 ms ; sinon maintenant comparé à +0x550 + 1000 × (+4) par le
// comparateur +0xc (FUN_005fb750) ; vrai et l'octet +8 posé, la minuterie repart (FUN_0048c040(0)).
bool ConditionAttackTimer(CActionController &c, float delai, bool relancer, uint32 comparateur, uint32 maintenantMs);
// La minuterie d'attaque que pose une piste AttackTimerReset (FUN_006121d0 → FUN_0048c040) : maintenant moins la durée (s) en ms
// arrondie, 0 si ce n'est pas sous l'horloge.
uint32 MinuterieAttaqueRemise(uint32 maintenantMs, float duree);
