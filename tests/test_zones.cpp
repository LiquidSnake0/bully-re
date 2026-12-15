// Le gestionnaire de zones (src/core/AreaManager.h), sans fichier du jeu : la table des scripts de
// zone, la demande de FUN_00415640, et la machine à états de FUN_00416e30 image par image, dans
// les trois cas qu'elle connaît : la même zone sans script chargé (la nouvelle partie), une autre
// zone demandée par un script (fondu immédiat), une autre zone par une porte (14 images d'attente).
//   build/tests/test_zones
#include "../src/core/AreaManager.h"
#include "../src/core/PavesDeZones.h"
#include <cstdio>
#include <cstring>

static int echecs = 0;
#define VERIF(cond) do{ if(!(cond)){ printf("ECHEC : %s\n", #cond); echecs++; } }while(0)

int
main(void)
{
	CAreaManager z;
	// AreaRegisterAreaScript : 45 appels dans gamemain, codes 0 à 62 ; un nom de 100 caractères ou plus est ignoré.
	z.EnregistrerScript(0, "AreaScripts/MainMap.lua");
	z.EnregistrerScript(2, "AreaScripts/SchoolHallways.lua");
	z.EnregistrerScript(5, "AreaScripts/PrincipalOffice.lua");
	z.EnregistrerScript(62, "AreaScripts/BMXTrack.lua");
	char trop[AREA_SCRIPT_MAX + 1]; memset(trop, 'a', AREA_SCRIPT_MAX); trop[AREA_SCRIPT_MAX] = 0;
	z.EnregistrerScript(3, trop);
	char juste[AREA_SCRIPT_MAX]; memset(juste, 'b', AREA_SCRIPT_MAX - 1); juste[AREA_SCRIPT_MAX - 1] = 0;
	z.EnregistrerScript(4, juste);
	VERIF(strcmp(z.Script(2), "AreaScripts/SchoolHallways.lua") == 0 && strcmp(z.Script(62), "AreaScripts/BMXTrack.lua") == 0);
	VERIF(z.Script(3)[0] == 0 && strlen(z.Script(4)) == AREA_SCRIPT_MAX - 1 && z.Script(1)[0] == 0 && z.Script(64)[0] == 0 && z.Script(-1)[0] == 0);
	VERIF(z.zoneVisible == 0 && !z.EnChargement() && z.attenteImages == 14);

	// 1. La nouvelle partie : gamemain fait PlayerSetPosXYZArea(272.68, -73.13, 6.97, 0) ; la zone 0 est déjà
	//    visible mais son script n'est pas chargé : 1 → 5 → 6, le script de zone est demandé, puis 8, 9, 0xb, 0xc, 0xd.
	CVector grille(272.68f, -73.13f, 6.97f);
	VERIF(z.Demander(grille, 0, 0));
	VERIF(z.EnChargement() && !z.Demander(grille, 0, 2));      // une seconde demande est ignorée tant que ça charge
	z.AvancerImage(FONDU_RENDU, false, false);                   // même zone, pas de fondu : 1 → 5 → 6
	VERIF(z.etat == AREA_CHARGER && z.evenements.decharger && z.evenements.charger == nil && !z.evenements.joueurPose && !z.evenements.fonduNoir);
	z.AvancerImage(FONDU_RENDU, false, false);                   // les scripts de zone ne sont pas encore partis
	VERIF(z.etat == AREA_CHARGER && !z.evenements.decharger);
	z.AvancerImage(FONDU_RENDU, true, false);
	VERIF(z.etat == AREA_PRET && z.evenements.charger != nil && strcmp(z.evenements.charger, "AreaScripts/MainMap.lua") == 0);
	z.AvancerImage(FONDU_RENDU, true, true);                     // pas encore prêt
	VERIF(z.etat == AREA_PRET && !z.evenements.joueurPose && z.zoneVisible == 0);
	z.SignalerPret();
	z.AvancerImage(FONDU_RENDU, true, true);                     // 9 : zone et joueur posés ; 0xb : le fondu revient ; 0xc, 0xd, 0
	VERIF(z.etat == AREA_REPOS && z.evenements.joueurPose && z.evenements.zoneChangee && z.evenements.fonduRetour && z.zoneVisible == 0);
	VERIF(z.demande.pos.x == grille.x && z.demande.zone == 0);
	VERIF(!z.EnChargement());

	// 2. Un script téléporte le joueur dans le hall de l'école (PlayerSetPosPointArea(2, …), l'octet +0x8dc posé) :
	//    1 → 2 (une image), 2 → 3 avec le fondu au noir, 3 attend le fondu, puis une image de plus, 5, 6, 8, 9…
	CVector hall(-633.9f, -292.4f, 5.5f);
	VERIF(z.Demander(hall, -90, 2, nil, true));
	z.AvancerImage(FONDU_RENDU, false, true);
	VERIF(z.etat == AREA_FONDU_DEMANDE && !z.evenements.fonduNoir);
	z.AvancerImage(FONDU_RENDU, false, true);
	VERIF(z.etat == AREA_FONDU && z.evenements.fonduNoir);
	for(int i = 0; i < 5; i++) z.AvancerImage(FONDU_EN_COURS, false, true);
	VERIF(z.etat == AREA_FONDU && z.zoneVisible == 0 && z.EnChargement());   // tant que l'écran n'est pas noir
	z.AvancerImage(FONDU_NOIR, false, true);                     // l'écran est noir : une image pour FUN_0055e700
	VERIF(z.etat == AREA_FONDU);
	z.AvancerImage(FONDU_NOIR, false, true);                     // 5 : les scripts de zone sont à retirer ; 6 attend
	VERIF(z.etat == AREA_CHARGER && z.evenements.decharger && !z.immediat);
	z.AvancerImage(FONDU_NOIR, true, false);
	VERIF(z.etat == AREA_PRET && z.evenements.charger && strcmp(z.evenements.charger, "AreaScripts/SchoolHallways.lua") == 0);
	z.SignalerPret();
	z.AvancerImage(FONDU_NOIR, true, true);                      // 9 → 0xb (le fondu revient) → 0xc → 0xd → 0 dans la même image
	VERIF(z.etat == AREA_REPOS && z.zoneVisible == 2 && z.evenements.zoneChangee && z.evenements.joueurPose && z.evenements.fonduRetour);
	VERIF(z.demande.pos.x == hall.x && z.demande.cap == -90);
	// Si le fondu de retour est encore en cours, 0xc attend.
	VERIF(z.Demander(grille, 0, 0, nil, true));
	z.AvancerImage(FONDU_NOIR, false, false);                    // l'écran est resté noir : 1 → 5 → 6 sans nouveau fondu
	VERIF(z.etat == AREA_CHARGER && !z.evenements.fonduNoir && z.evenements.decharger);
	z.AvancerImage(FONDU_NOIR, true, false); z.SignalerPret();
	z.AvancerImage(FONDU_EN_COURS, true, true);
	VERIF(z.etat == AREA_FONDU_RETOUR_FINI && z.zoneVisible == 0 && z.evenements.fonduRetour);
	z.AvancerImage(FONDU_RENDU, true, true);
	VERIF(z.etat == AREA_REPOS);

	// 3. Une porte (FUN_00416e30, état 0, sans +0x8dc) : 14 images d'attente avant un fondu immédiat.
	VERIF(z.Demander(hall, -90, 2, nil, true)); z.AvancerImage(FONDU_RENDU, false, true); z.AvancerImage(FONDU_RENDU, false, true);
	z.AvancerImage(FONDU_NOIR, false, true); z.AvancerImage(FONDU_NOIR, false, true); z.AvancerImage(FONDU_NOIR, true, false);
	z.SignalerPret(); z.AvancerImage(FONDU_NOIR, true, true);
	VERIF(z.etat == AREA_REPOS && z.zoneVisible == 2);           // retour dans le hall, pour repartir par une porte
	VERIF(z.Demander(grille, 180, 0, nil, false));
	z.AvancerImage(FONDU_RENDU, false, true);                    // 0 → 1 → 2 : une autre zone, l'écran n'est pas noir
	VERIF(z.etat == AREA_FONDU_DEMANDE);
	z.AvancerImage(FONDU_RENDU, false, true);                    // 2 : pas immédiat, le compte à rebours part
	VERIF(z.etat == AREA_ATTENTE && z.compteARebours == 14 && !z.evenements.fonduNoir);
	int images = 0;
	while(z.etat == AREA_ATTENTE && images < 100){ z.AvancerImage(FONDU_RENDU, false, true); images++; }
	VERIF(images == 14 && z.etat == AREA_FONDU && z.evenements.fonduNoir);
	z.AvancerImage(FONDU_NOIR, false, true); z.AvancerImage(FONDU_NOIR, false, true);
	VERIF(z.etat == AREA_CHARGER && z.evenements.decharger);
	z.AvancerImage(FONDU_NOIR, true, false);
	VERIF(z.etat == AREA_PRET && strcmp(z.evenements.charger, "AreaScripts/MainMap.lua") == 0);
	z.SignalerPret();
	z.AvancerImage(FONDU_NOIR, true, true);
	VERIF(z.etat == AREA_REPOS && z.zoneVisible == 0 && z.evenements.joueurPose && z.demande.cap == 180);

	// 4. Même zone, script déjà chargé : 1 → 7 → 10 → 0xd → 0 dans l'image, sans fondu ni script.
	VERIF(z.Demander(hall, 0, 0, nil, true));
	z.AvancerImage(FONDU_RENDU, false, true);
	VERIF(z.etat == AREA_REPOS && z.evenements.joueurPose && !z.evenements.zoneChangee && !z.evenements.fonduNoir && !z.evenements.decharger && z.evenements.charger == nil);
	// Le pavé fermé de FUN_005c2910 (PlayerIsInAreaXYZ, le corona) : les bornes comptent, z seulement en trois dimensions,
	// un demi-côté négatif vaut le même pavé.
	CVector c(10, 20, 30);
	VERIF(PaveContient(CVector(10, 20, 30), c, 1, 1, 1, true) && PaveContient(CVector(11, 21, 31), c, 1, 1, 1, true) && PaveContient(CVector(9, 19, 29), c, 1, 1, 1, true));
	VERIF(!PaveContient(CVector(11.01f, 20, 30), c, 1, 1, 1, true) && !PaveContient(CVector(10, 18.9f, 30), c, 1, 1, 1, true) && !PaveContient(CVector(10, 20, 31.5f), c, 1, 1, 1, true));
	VERIF(PaveContient(CVector(10, 20, 99), c, 1, 1, 1, false) && !PaveContient(CVector(12, 20, 30), c, 1, 1, 1, false));
	VERIF(PaveContient(CVector(10.5f, 20, 30), c, -1, -1, -1, true) && PaveContient(CVector(10, 22, 30), c, 1, 2, 1, true) && !PaveContient(CVector(10, 22, 30), c, 1, 1, 1, true));
	// Le corona de 1_01 : un pavé de 2 m autour de (297.3, −71.5, 4.9) ; la grille (272.7, −73.1, 7.0) est dehors.
	CVector corona(297.334f, -71.4814f, 4.91838f);
	VERIF(PaveContient(CVector(298.5f, -72.0f, 6.0f), corona, 2, 2, 2, true) && !PaveContient(CVector(272.68f, -73.13f, 6.97f), corona, 2, 2, 2, true));
	printf("  nouvelle partie, téléportation par un script, porte, même zone : la zone visible ne change qu'à l'état 9 ; le pavé fermé de FUN_005c2910\n");
	{
		// L'état des portes nommées (0xc3b808) : un nom absent s'ajoute avec son seul bit, se lit faux ; 400 paires au plus.
		CEtatPortes e;
		VERIF(!e.Lire(545, CEtatPortes::VERROUILLEE_PIETONS));
		e.Poser(545, CEtatPortes::VERROUILLEE_PIETONS, true);
		VERIF(e.paires.size() == 1 && e.paires[0].bits == 2 && e.Lire(545, CEtatPortes::VERROUILLEE_PIETONS) && !e.Lire(545, CEtatPortes::OUVERTE));
		e.Poser(545, CEtatPortes::OUVERTE, true); e.Poser(545, CEtatPortes::VERROUILLEE_PIETONS, false);
		VERIF(e.paires[0].bits == 4);
		e.Poser(546, CEtatPortes::VERROUILLEE, false);
		VERIF(e.paires.size() == 2 && e.paires[1].bits == 0);
		for(uint32 i = 0; i < 500; i++) e.Poser(1000 + i, CEtatPortes::OUVERTE, true);
		VERIF(e.paires.size() == CEtatPortes::MAX);
	}
	// Le pool 0xcf306c (src/core/PavesDeZones.h) : FUN_0056eca0, FUN_0056f6f0 et FUN_005701e0.
	{
		static uint8 entrees[500 * 0x30], drapeaux[500];
		CPool p; memset(&p, 0, sizeof(p));
		p.m_entries = entrees; p.m_flags = drapeaux; p.m_size = 500; p.m_entrySize = 0x30;
		for(int i = 0; i < 500; i++) drapeaux[i] = 0x80;
		VERIF(AjouterPave(p, "generic") == 0 && drapeaux[0] == 1);
		CPaveDeZone *g = (CPaveDeZone *)entrees;
		VERIF(g->nom == ActionHash("generic") && g->zones[0] == 0xffffffffu && g->xMin == 1000000.0f && g->yMax == -1000000.0f && g->champ26 == (int16)0x8000);
		int32 z = -7;
		const float pt[2] = {10.0f, 20.0f};
		g->zones[0] = 0x10; g->zones[1] = 0; g->charge = 1; g->xMin = g->yMin = 0.0f; g->xMax = g->yMax = 100.0f;
		VERIF(!ZoneDuPoint(p, pt, &z) && z == -7);          // l'entrée 0 n'est jamais lue
		VERIF(AjouterPave(p, "a") == 1);
		CPaveDeZone *a = (CPaveDeZone *)(entrees + 0x30);
		VERIF(!ZoneDuPoint(p, pt, &z));                     // masques à -1, rectangle vide, octet +0x28 baissé
		a->zones[0] = 0x10; a->zones[1] = 0; a->xMin = 10.0f; a->xMax = 50.0f; a->yMin = 0.0f; a->yMax = 20.0f;
		VERIF(!ZoneDuPoint(p, pt, &z));                     // octet +0x28 baissé
		a->charge = 1;
		VERIF(ZoneDuPoint(p, pt, &z) && z == 4);            // bords compris
		a->zones[0] = 0x30; VERIF(ZoneDuPoint(p, pt, &z) && z == 5);   // deux bits d'un même groupe : le plus haut
		a->zones[0] = 0x11; VERIF(!ZoneDuPoint(p, pt, &z)); // deux groupes
		a->zones[0] = 0; a->zones[1] = 0x100; VERIF(ZoneDuPoint(p, pt, &z) && z == 8);   // le rang dans le second mot
		const float dehors[2] = {50.5f, 20.0f};
		VERIF(!ZoneDuPoint(p, dehors, &z));
		drapeaux[1] |= 0x80; VERIF(!ZoneDuPoint(p, pt, &z)); // entrée libre
		for(int i = 2; i < 500; i++) drapeaux[i] = 0;
		p.m_allocPtr = 2; VERIF(AjouterPave(p, "b") == 1); // la seule libre, après un retour à 0
		drapeaux[1] = 0; VERIF(AjouterPave(p, "c") == -1);
		printf("  0xcf306c : la zone d'un point par le seul groupe de bits de son pavé, bords compris\n");
	}
	printf("test_zones : %s\n", echecs ? "ECHEC" : "ok");
	return echecs ? 1 : 0;
}
