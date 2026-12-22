// L'inventaire des armes (src/peds/Armes) : le pool commun de 57 entrées, GiveWeaponToPlayer (FUN_0045ccb0) et ses
// munitions, GiveAmmoToPlayer (FUN_0045cd80), les munitions bornées au maximum du type (FUN_0045c890), les armes aux
// munitions sans fin (FUN_0045cdf0), Changer (FUN_0045cee0) et Retirer (FUN_0045cf70). Des types écrits à la main, comme
// les fiches ObjectButes de Global_Weapons.cat (SLINGSHOT, marble, MarbBag, BRICK). Aucun fichier du jeu.
//   build/tests/test_armes
#include "../src/peds/Armes.h"
#include "../src/objects/Projectiles.h"
#include "../src/peds/Sonde.h"
#include "../src/peds/ContactPieton.h"
#include "../src/entities/Poussee.h"
#include "../src/collision/ModelesTemporaires.h"
#include "../src/entities/Placement.h"
#include "../src/peds/PietonTouche.h"
#include "../src/peds/SpheresPieton.h"
#include "../src/core/Manette.h"
#include "../src/peds/SolDuPieton.h"
#include <cmath>
#include <vector>
#include <cstring>
#include <cstdio>
#include <map>

static int echecs = 0;
#define VERIF(cond) do{ if(!(cond)){ printf("ECHEC : %s\n", #cond); echecs++; } }while(0)

enum { LANCE_PIERRE = 303, BILLE = 304, BRIQUE = 311, SAC_DE_BILLES = 341, PETARD = 350 };

struct CMonde : CMondeArmes {
	std::map<int32, CTypeArme> types;
	CTypeArme defaut;
	const CTypeArme &Type(int32 a) const override { auto it = types.find(a); return it == types.end() ? defaut : it->second; }
};

int
main(void)
{
	CMonde m;
	m.defaut.maximum = 10;
	CTypeArme t;
	t.lu = true; t.maximum = 1; t.inventaire = 1; t.munition = BILLE; m.types[LANCE_PIERRE] = t;   // 52=1, 84='marble', 100=1
	t = CTypeArme(); t.lu = true; t.maximum = 1; m.types[BILLE] = t;                                 // 100=0, genre 0
	t = CTypeArme(); t.lu = true; t.maximum = 1; m.types[BRIQUE] = t;
	t = CTypeArme(); t.lu = true; t.maximum = 20; t.genre = 1; m.types[SAC_DE_BILLES] = t;          // genre 1 : rangé
	t = CTypeArme(); t.lu = true; t.maximum = 5; t.inventaire = 1; m.types[PETARD] = t;
	m.sansFin[0] = BILLE;

	CInventaireArmes inv;
	// GiveWeaponToPlayer(303) : le lance-pierre avec 1 ; ses munitions (« marble », sans +0x64, du genre 0) ne se rangent pas,
	// mais FUN_0045cdf0 en rend toujours 1.
	inv.Donner(m, 0, LANCE_PIERRE);
	VERIF(inv.Trouver(0, LANCE_PIERRE) >= 0 && inv.Munitions(m, 0, LANCE_PIERRE) == 1);
	VERIF(inv.Trouver(0, BILLE) == -1 && inv.Munitions(m, 0, BILLE) == 1);
	// GiveAmmoToPlayer(303, 30) : 1 + 30, borné au maximum de la fiche (1).
	inv.AjouterMunitions(m, 0, LANCE_PIERRE, 30);
	VERIF(inv.Munitions(m, 0, LANCE_PIERRE) == 1);
	// Une seconde fois : sans `force`, pas de seconde entrée.
	inv.Donner(m, 0, LANCE_PIERRE);
	int n = 0;
	for(int i = 0; i < CInventaireArmes::kTaille; i++) if(!inv.libre[i]) n++;
	VERIF(n == 1);
	// Une brique (+0x64 nul, genre 0) n'entre pas ; un sac de billes (genre 1) si, borné à 20.
	VERIF(!inv.Ajouter(m, 0, BRIQUE, 1) && inv.Munitions(m, 0, BRIQUE) == 0);
	inv.AjouterMunitions(m, 0, SAC_DE_BILLES, 25);
	VERIF(inv.Munitions(m, 0, SAC_DE_BILLES) == 20);
	// Les entrées d'un autre piéton sont à lui.
	inv.AjouterMunitions(m, 3, PETARD, 2);
	VERIF(inv.Munitions(m, 3, PETARD) == 2 && inv.Munitions(m, 0, PETARD) == 0);
	// Changer : - 2 vide et libère l'entrée ; une arme absente est ajoutée, même avec un compte négatif (bornée à 0).
	inv.Changer(m, 3, PETARD, -2);
	VERIF(inv.Trouver(3, PETARD) == -1);
	inv.Changer(m, 3, PETARD, -4);
	VERIF(inv.Trouver(3, PETARD) >= 0 && inv.Munitions(m, 3, PETARD) == 0);
	// Retirer : 1000 vide (PedClearWeapon) et libère.
	inv.Retirer(m, 0, SAC_DE_BILLES, 1000);
	VERIF(inv.Trouver(0, SAC_DE_BILLES) == -1);
	// Le pool est commun : 57 entrées au plus, puis plus rien.
	CInventaireArmes plein;
	int prises = 0;
	for(int p = 0; p < 60; p++) if(plein.Ajouter(m, p, PETARD, 1)) prises++;
	VERIF(prises == CInventaireArmes::kTaille);
	plein.Vider(5);
	VERIF(plein.Ajouter(m, 70, PETARD, 1) && plein.Trouver(70, PETARD) == 5);

	// ItemSetCurrentNum sur une arme (FUN_0045d0f0) : posée si présente, libérée sous 1, rien si elle manque.
	VERIF(plein.PoserMunitions(m, 70, PETARD, 3) == 5 && plein.Munitions(m, 70, PETARD) == 3);
	VERIF(plein.PoserMunitions(m, 70, PETARD, 0) == 5 && plein.Trouver(70, PETARD) == -1);
	VERIF(plein.PoserMunitions(m, 70, PETARD, 2) == -1 && plein.Trouver(70, PETARD) == -1);

	// Les objets du joueur (DAT_00cf0060) : le transistor (Radio, 476, un item de maximum 10), le BigGulp jamais compté.
	enum { PREMIER_ITEM = 460, RADIO = 476, BIG_GULP = 470 };
	t = CTypeArme(); t.lu = true; t.maximum = 10; t.genre = 4; m.types[RADIO] = t;
	CObjetsJoueur o;
	o.premier = PREMIER_ITEM; o.bigGulp = BIG_GULP;
	VERIF(o.Case(RADIO) == 16 && o.Case(PREMIER_ITEM) == 0 && o.Case(PREMIER_ITEM + 0x50) == 0 && o.Case(12) == 12 && o.Case(-1) == 0);
	VERIF(o.Nombre(RADIO) == 0);
	VERIF(o.Ajouter(m, RADIO, 1) && o.Nombre(RADIO) == 1);   // FUN_00541ae0(476, 1, 1, 0) : le transistor ramassé
	o.Ajouter(m, RADIO, 30);
	VERIF(o.Nombre(RADIO) == 10);                             // borné au maximum de la fiche
	VERIF(o.Poser(m, RADIO, -4) == 10 && o.Nombre(RADIO) == 0);   // FUN_00541c10 : borné à 0
	VERIF(!o.Ajouter(m, BIG_GULP, 1) && o.Nombre(BIG_GULP) == 0);

	// Les drapeaux d'une entrée (FUN_00661d40, FUN_0065bb20) : posés et lus par l'arme, une arme absente n'est pas trouvée.
	{
		CInventaireArmes inv; CMonde mm; CTypeArme ta; ta.lu = true; ta.maximum = 10; ta.genre = 1; mm.types[400] = ta;
		inv.Ajouter(mm, 3, 400, 1);
		bool t = false;
		inv.PoserDrapeau(3, 400, 1, 1);
		VERIF(inv.LireDrapeau(3, 400, 1, t) && t && !inv.LireDrapeau(3, 400, 2, t) && t && !inv.LireDrapeau(3, 401, 1, t) && !t);
		inv.PoserDrapeau(3, 400, 9, 1);
		VERIF(!inv.LireDrapeau(3, 400, 9, t));
	}
	// La charge (FUN_0065e810, FUN_00661f10) : le lance-pierre charge deux fois moins vite ; au tir, bornée à [0, 1], × le facteur.
	VERIF(CChargeArme::Augmenter(0.0f, 0.5f, true) == 0.25f && CChargeArme::Augmenter(0.0f, 0.5f, false) == 0.5f);
	VERIF(CChargeArme::AuTir(CChargeArme::kVide, 1.0f) == 0.0f && CChargeArme::AuTir(0.4f, 2.0f) == 0.8f && CChargeArme::AuTir(0.7f, 2.0f) == 1.0f);
	VERIF(CChargeArme::AuTir(0.3f, 0.0f) == 0.3f && CChargeArme::AuTir(1.5f, -1.0f) == 1.0f);

	// HasRangedWeapon (FUN_00486ae0, FUN_00486130) : le lance-pierre (+0x68) et ses billes sans fin ; une arme de contact ne compte
	// pas ; une arme de l'inventaire avec l'octet +0x69 non plus ; une arme tenue sans munitions compte pour 1.
	{
		CMonde w;
		CTypeArme a; a.lu = true; a.maximum = 1; a.inventaire = 1; a.munition = BILLE; a.tir68 = true; w.types[LANCE_PIERRE] = a;
		a = CTypeArme(); a.lu = true; a.maximum = 1; w.types[BILLE] = a;
		a = CTypeArme(); a.lu = true; a.maximum = 5; a.inventaire = 1; a.tir68 = true; a.tir69 = true; w.types[BRIQUE] = a;
		a = CTypeArme(); a.lu = true; a.maximum = 5; a.inventaire = 1; a.tir68 = true; w.types[PETARD] = a;
		w.sansFin[0] = BILLE;
		CInventaireArmes v;
		VERIF(!v.ArmeADistance(w, 0, -1) && v.MunitionsPour(w, 0, -1, -1) == 0 && v.MunitionsPour(w, 0, 0, -1) == 0);
		v.Donner(w, 0, LANCE_PIERRE);
		VERIF(v.MunitionsPour(w, 0, LANCE_PIERRE, -1) == 1 && v.ArmeADistance(w, 0, -1) && v.ArmeADistance(w, 0, LANCE_PIERRE));
		VERIF(!v.ArmeADistance(w, 1, -1));                       // l'inventaire d'un autre piéton
		v.Vider(0);
		v.Ajouter(w, 0, BRIQUE, 3);                              // +0x69 : pas dans l'inventaire
		VERIF(!v.ArmeADistance(w, 0, -1) && v.ArmeADistance(w, 0, BRIQUE));   // tenue, elle compte (FUN_004d9560 ne lit que +0x68)
		v.Ajouter(w, 0, PETARD, 0);
		VERIF(v.MunitionsPour(w, 0, PETARD, -1) == 0 && !v.ArmeADistance(w, 0, -1));
		VERIF(v.MunitionsPour(w, 0, PETARD, PETARD) == 1 && v.ArmeADistance(w, 0, PETARD));   // tenue sans munitions : 1
	}

	// Les dégâts du tir (FUN_00664710) : la bille (9 sans charge, la fiche) ; la piste qui impose les siens ; l'échelle du tireur.
	VERIF(CChargeArme::Degats(true, 9.0f, 25.0f, 0.0f, -1.0f, 100) == 9.0f && CChargeArme::Degats(true, 9.0f, 25.0f, 0.5f, -1.0f, 100) == 17.0f);
	VERIF(CChargeArme::Degats(true, 9.0f, 25.0f, 0.5f, 40.0f, 100) == 20.0f && CChargeArme::Degats(true, 9.0f, 25.0f, 1.0f, -1.0f, 50) == 12.5f);
	VERIF(CChargeArme::Degats(false, 9.0f, 25.0f, 1.0f, -1.0f, 100) == 0.0f && CChargeArme::Degats(true, 9.0f, 25.0f, 1.0f, -1.0f, 0) == 0.0f);

	// Les réglages du tir (FUN_0065d3f0, FUN_0065d430, FUN_0065d350, FUN_0065d160) : le lance-pierre pose 0,2 puis 0 en hauteur, le
	// dernier l'emporte ; le décalage vise plus haut, devant et de côté dans le repère du tireur, le départ tourne avec lui.
	{
		CReglagesTir r;
		VERIF(r.munition == -1 && r.decalage[2] == 0.0f);
		r.PoserDecalage(0.0f, 0.0f, 0.2f);
		r.PoserDecalage(0.0f, 0.0f, 0.0f);
		CVector v = r.Viser(CVector(1.0f, 2.0f, 3.0f), 1.8f, CVector(1.0f, 0.0f, 0.0f));
		VERIF(v.x == 1.0f && v.y == 2.0f && v.z == 3.0f);
		r.PoserDecalage(0.5f, 2.0f, 0.5f);      // tireur tourné vers +y : sa droite est +x
		v = r.Viser(CVector(0.0f, 0.0f, 1.0f), 1.8f, CVector(0.0f, 1.0f, 0.0f));
		VERIF(fabsf(v.x - 0.5f) < 1e-6f && fabsf(v.y - 2.0f) < 1e-6f && fabsf(v.z - 1.9f) < 1e-6f);
		r.PoserDepart(1.0f, 2.0f, 0.5f);
		v = r.Partir(CVector(10.0f, 0.0f, 1.0f), CVector(1.0f, 0.0f, 0.0f), CVector(0.0f, 1.0f, 0.0f), CVector(0.0f, 0.0f, 1.0f));
		VERIF(v.x == 11.0f && v.y == 2.0f && v.z == 1.5f);
		r.PoserRotation(180.0f, 90.0f, 0.0f);
		VERIF(fabsf(r.rotation[0] - 3.1415927f) < 1e-6f && fabsf(r.rotation[1] - 1.5707964f) < 1e-6f && r.rotation[2] == 0.0f);
		r.munition = 304;
		r.Remettre();
		VERIF(r.munition == -1 && r.decalage[0] == 0.0f && r.depart[1] == 0.0f && r.rotation[0] == 0.0f);
	}
	// L'avance sur une cible qui bouge (FUN_0065ecb0) : la bille (0,65 m par pas sans charge), le facteur +0x28 à 1.
	{
		auto pres = [](float a, float b){ return fabsf(a - b) < 1e-3f; };
		CVector o(0, 0, 0), c(10, 0, 1);
		CVector r = CViseeTir::AvanceSurCible(o, c, CVector(0, 0, 0), 0.65f, 1.0f, false, 1.0f, 1.0f);
		VERIF(r.x == 10.0f && r.y == 0.0f && r.z == 1.0f);       // immobile : la cible
		r = CViseeTir::AvanceSurCible(o, c, CVector(0, 0.1f, 0), 0.65f, 1.0f, false, 1.0f, 1.0f);
		VERIF(pres(r.x, 10.0f) && pres(r.y, 10.0f / 0.65f * 0.1f) && pres(r.z, 1.0f));   // de côté : la vitesse × d / v
		r = CViseeTir::AvanceSurCible(o, c, CVector(0.1f, 0, 0), 0.65f, 1.0f, false, 1.0f, 1.0f);
		VERIF(pres(r.x, 10.0f + 0.1f * 10.0f / (0.65f - 0.1f)));   // qui s'éloigne : la durée refaite, d / (v − 0,1)
		r = CViseeTir::AvanceSurCible(o, c, CVector(0, 0.1f, 0.05f), 0.65f, 1.0f, false, 1.0f, 0.5f);
		VERIF(pres(r.y, 0.5f * 10.0f / 0.65f * 0.1f) && pres(r.z, 1.0f + 0.5f * 10.0f / 0.65f * 0.05f));   // × +0x84 de la fiche
		r = CViseeTir::AvanceSurCible(o, CVector(100, 0, 0), CVector(0.1f, 0, 0), 0.65f, 1.0f, true, 4.0f, 1.0f);
		// l'octet +0x124 : T = 153,8, T' = 89,4, T = √(64,4² / 4) + T' = 121,6 ; puis k = (100 / (0,65 − 0,1 × 121,6 / 121,6)) / 121,6
		float t = 100.0f / 0.65f, tp = 0.5f * t + 12.5f; t = sqrtf((t - tp) * (t - tp) / 4.0f) + tp;
		VERIF(pres(r.x, 100.0f + 0.1f * t * ((100.0f / (0.65f - 0.1f)) / t)));
		r = CViseeTir::AvanceSurCible(o, CVector(0, 0, 5), CVector(0.1f, 0, 0), 0.65f, 1.0f, false, 1.0f, 1.0f);
		VERIF(r.x == 0.0f && r.z == 5.0f);                        // à la verticale : la cible gardée
	}
	// La table des projectiles (src/objects/Projectiles.h : FUN_004d4590, FUN_004d3f60) : la première place libre ; pleine, la plus
	// vieille cède la sienne (la première à égalité).
	{
		CPlacesProjectiles t;
		int ev = 0;
		VERIF(t.Prendre(100, &ev) == 0 && ev == -1 && t.Prendre(100) == 1 && t.Prendre(150) == 2);
		t.Liberer(1);
		VERIF(t.Prendre(200) == 1 && t.creation[1] == 200);       // la place libérée d'abord
		for(int i = 3; i < 32; i++) VERIF(t.Prendre(300 + i) == i);
		VERIF(t.Prendre(1000, &ev) == 0 && ev == 0 && t.creation[0] == 1000);   // pleine : la 0 (100) cède sa place
		VERIF(t.Prendre(1001, &ev) == 2 && ev == 2);              // puis la 2 (150)
		t.Vider();
		VERIF(t.Prendre(5, &ev) == 0 && ev == -1);
	}
	// Les décalages de visée (FUN_00662760) : nuls, le point visé ; le côté × d, l'avant × v, la hauteur en z ; l'avant de la cible.
	{
		CVector o(0, 0, 0), c(10, 0, 1), av(0, 1, 0);
		CVector r = CViseeTir::DecalageVisee(o, c, av, 0, 0, 0, 0);
		VERIF(r.x == 10.0f && r.y == 0.0f && r.z == 1.0f);
		r = CViseeTir::DecalageVisee(o, c, av, 0.1f, 0, 0, 0);    // le côté de (10, 0) : (0, −1), × 0,1 × 10
		VERIF(fabsf(r.x - 10.0f) < 1e-5f && fabsf(r.y + 1.0f) < 1e-5f && r.z == 1.0f);
		r = CViseeTir::DecalageVisee(o, c, av, 0, 0.5f, 0.3f, 0);   // l'avant : 0,5 × (10, 0, 0) ; la hauteur : 0,3 en z seul
		VERIF(fabsf(r.x - 15.0f) < 1e-5f && r.y == 0.0f && fabsf(r.z - 1.3f) < 1e-5f);
		r = CViseeTir::DecalageVisee(o, c, av, 0, 0, 0, 2.0f);    // +0x24 × l'avant de la cible
		VERIF(r.x == 10.0f && r.y == 2.0f && r.z == 1.0f);
	}
	// Les destinations forcées du tir (PedSetProjDest FUN_0048bd40, FUN_0048bd90, FUN_0048bdb0, FUN_0048c430) : trois places, la
	// première vide reçoit ; on prend la première, les autres avancent et seul le x de la troisième redevient 1e11.
	{
		CDestinationsTir d;
		VERIF(!d.EnAttente());
		VERIF(d.Poser(1, 2, 3) && d.Poser(4, 5, 6) && d.Poser(7, 8, 9) && !d.Poser(10, 11, 12));
		CVector r = d.Prendre();
		VERIF(r.x == 1.0f && r.y == 2.0f && r.z == 3.0f && d.EnAttente());
		VERIF(d.place[2].x == CDestinationsTir::kVide && d.place[2].y == 8.0f && d.place[2].z == 9.0f);
		VERIF(d.Poser(13, 14, 15) && d.place[2].x == 13.0f);   // la troisième, vide de nouveau
		d.ViderPremiere();                                      // FUN_0048c430 : seul le x de la première
		VERIF(!d.EnAttente() && d.place[1].x == 7.0f && d.place[2].x == 13.0f);
		VERIF(d.Poser(16, 17, 18) && d.place[0].x == 16.0f);    // la première vide reçoit, la deuxième garde 7
		r = d.Prendre();
		VERIF(r.x == 16.0f && d.EnAttente() && d.place[0].x == 7.0f);
		d.Vider();
		VERIF(!d.EnAttente() && d.place[0].y == 0.0f);
	}
	// D'où vient la cible du tir (FUN_00662a40) et le repli du composant de visée (FUN_004d7630).
	{
		typedef CViseeTir V;
		VERIF(V::SourceCible(true, 1, true, false, 0, 0, true, true) == V::SOURCE_OBJET_VISE);   // l'octet +0x31 d'abord
		VERIF(V::SourceCible(true, 1, false, false, 0, 0, true, true) == V::SOURCE_AUCUNE);      // le joueur sans rien : devant lui
		VERIF(V::SourceCible(false, 1, false, false, 0, 0, false, true) == V::SOURCE_VISEE);     // un autre piéton cherche toujours
		VERIF(V::SourceCible(true, 1, false, true, 0, 0, false, false) == V::SOURCE_REPLI);      // la visée automatique
		VERIF(V::SourceCible(true, 1, false, false, 0.5f, 0, true, true) == V::SOURCE_54C);      // le bouton 10, +0x54c d'abord
		VERIF(V::SourceCible(true, 1, false, false, 0, 2, false, true) == V::SOURCE_VISEE);      // le mode 2 du composant de visée
		VERIF(V::SourceCible(true, 0xd, false, false, 0, 0, false, true) == V::SOURCE_VISEE);    // la caméra de visée 0xd
		VERIF(V::SourceCible(true, 2, false, false, 0, 0, false, false) == V::SOURCE_REPLI);     // ou 2
		VERIF(!V::CameraDeVisee(false, 2) && V::CameraDeVisee(true, 2) && !V::CameraDeVisee(true, 1));
		int gardee = -1;
		VERIF(V::CibleOuRepli(4, gardee, 5, 6, 7) == 4 && gardee == -1);   // +0xa0 : rien n'est gardé
		VERIF(V::CibleOuRepli(-1, gardee, 5, 6, 7) == 5 && gardee == 5);   // +0x9c, gardée en +0xa8
		VERIF(V::CibleOuRepli(-1, gardee, -1, 6, 7) == 5);                 // la gardée tant qu'elle vit
		gardee = -1;
		VERIF(V::CibleOuRepli(-1, gardee, -1, 6, 7) == 6 && gardee == 6);  // le partenaire de prise (+0x155c)
		gardee = -1;
		VERIF(V::CibleOuRepli(-1, gardee, -1, -1, 7) == 7 && gardee == 7); // FUN_004d6dc0
		gardee = -1;
		VERIF(V::CibleOuRepli(-1, gardee, -1, -1, -1) == -1 && gardee == -1);
	}
	// La manette (FUN_0050c730, FUN_007386f0) : numérique, le bit du bouton dans +0x1e8 ; sinon la valeur lue de la touche ; un bouton
	// hors des valables rend sa valeur brute.
	{
		CManette m;
		m.numerique = true;
		VERIF(m.Valeur(10) == 0.0f);
		m.bits = 0x400;                                            // le bouton 10
		VERIF(m.Valeur(10) == 1.0f && m.Valeur(12) == 0.0f);
		m.bits = 0x2000;                                           // le bouton 8 (le tir chargé du lance-pierre)
		VERIF(m.Valeur(8) == 1.0f && m.Valeur(10) == 0.0f);
		m.valeurs[0x18] = 0.25f;
		VERIF(m.Valeur(0x18) == 0.25f && m.Valeur(-1) == 0.0f);   // numérique : 24 n'est pas valable
		m.numerique = false;
		VERIF(m.Valeur(0x18, 0.5f) == 1.0f && m.Valeur(0x18, 0.0f) == 0.0f && m.Valeur(3, -1.0f) == 0.0f);
		m.valeurs[0x10] = 0.75f;
		VERIF(m.Valeur(0x10, 1.0f) == 0.75f);                      // 16 : hors des valables, la valeur brute
		VERIF(CManette::Index(0, 2, 3) == 2 && CManette::Index(1, 2, 3) == 3 && CManette::Index(5, 2, 3) == 5);
	}
	// Le point devant le tireur sans cible (FUN_0065ea50) : au-delà de 0,9 m, à la hauteur de ses pieds ; le véhicule du joueur.
	{
		CVector d(1, 2, 3), av(0, 1, 0), v(10, 0, 0);
		CVector r = CViseeTir::PointDevant(d, av, 0.5f, 2.0f);
		VERIF(r.x == 1.0f && r.y == 2.5f && r.z == 3.0f);
		r = CViseeTir::PointDevant(d, av, 0.9f, 2.0f);              // 0,9f (0,89999998) ne dépasse pas le double 0,9
		VERIF(r.z == 3.0f);
		r = CViseeTir::PointDevant(d, av, 0.91f, 2.0f);             // au-delà : les pieds
		VERIF(r.z == 2.0f);
		r = CViseeTir::PointDevant(d, av, 20.0f, 2.0f, &v, 0.5f);
		VERIF(r.x == 6.0f && r.y == 22.0f && r.z == 2.0f);
	}
	// La vitesse de départ (FUN_0065f050) : la durée du vol à plat, la parabole, les bornes de la fiche et la dispersion.
	{
		typedef CViseeTir V;
		int n = 0; float T = 0.0f; int tires = 0;
		auto zero = [&]{ tires++; return 0.5f; };
		CVector d(0, 0, 0), c(8, 6, 3);
		CVector v = V::VitesseDepart(d, c, 0.0f, nullptr, false, 0.0f, zero, &n, &T);   // sans fiche : 0,4 m par pas, G = −0,008, un essai
		VERIF(n == 1 && T == 25.0f && tires == 0);                                       // 10 m à plat (le z n'y entre pas) / 0,4
		VERIF(fabsf(v.x - 0.32f) < 1e-6f && fabsf(v.y - 0.24f) < 1e-6f && fabsf(v.z - (3.0f + 0.004f * 625.0f) / 25.0f) < 1e-6f);
		V::FicheVitesse f; f.allureMin = 0.5f; f.allureMax = 1.0f; f.gravite = 0.5f;
		v = V::VitesseDepart(d, c, 1.0f, &f, false, 0.0f, zero, &n, &T);                 // la charge pleine : 1 m par pas, T = 10
		VERIF(n == 1 && T == 10.0f && fabsf(v.x - 0.8f) < 1e-6f && fabsf(v.z - (3.0f + 0.002f * 100.0f) / 10.0f) < 1e-6f && tires == 0);
		f.allureMin = f.allureMax = 0.001f;                                              // sous 0,01 : 0,01
		v = V::VitesseDepart(d, c, 0.0f, &f, false, 0.0f, zero, &n, &T);
		VERIF(n == 1 && fabsf(T - 1000.0f) < 0.01f);
		v = V::VitesseDepart(d, CVector(0, 0, 5), 0.0f, nullptr, false, 0.0f, zero, &n, &T);   // à la verticale : T = 0,01 au moins
		VERIF(T == 0.01f && v.x == 0.0f && v.z > 499.0f);
		// l'angle d'arrivée : à 1 m par pas sur 10 m, w.z = 0,32 − 0,04 = 0,28 (le tir monte encore) ; avec 10° demandés, T s'allonge
		// de (T + 1) × 1,06 jusqu'à ce que la plongée y soit
		f = V::FicheVitesse(); f.allureMin = f.allureMax = 1.0f; f.gravite = 0.5f; f.angle = 10.0f;
		v = V::VitesseDepart(d, c, 0.0f, &f, false, 0.0f, zero, &n, &T);
		VERIF(n > 1 && n < 20 && T > 10.0f);
		{
			float wz = v.z + T * -0.004f, plat = sqrtf(v.x * v.x + v.y * v.y);
			VERIF(atanf(-wz / plat) * 180.0f / 3.1415927f >= 10.0f);
			float T0 = 10.0f; for(int k = 1; k < n; k++){ T0 = (float)((double)T0 + 1.0); T0 = (float)((double)T0 * 1.059999942779541); }
			VERIF(T == T0);
		}
		f.angle = 89.99f; f.arriveeMin = 5.0f;                                           // jamais bon : le vingtième essai est gardé
		v = V::VitesseDepart(d, c, 0.0f, &f, false, 0.0f, zero, &n, &T);
		VERIF(n == 20);
		f = V::FicheVitesse(); f.allureMin = f.allureMax = 1.0f; f.monteeMax = 0.3f;     // v.z = 0,3 + 0,02 = 0,32 dépasse +0x6c
		v = V::VitesseDepart(d, c, 0.0f, &f, false, 0.0f, zero, &n, &T);
		VERIF(n > 1 && v.z <= 0.3f);
		f = V::FicheVitesse(); f.allureMin = f.allureMax = 1.0f; f.monteeMin = 0.1f;     // v.z sous +0x68 : le vol s'allonge
		v = V::VitesseDepart(d, CVector(8, 6, 0), 0.0f, &f, false, 0.0f, zero, &n, &T);   // à plat : v.z = 0,004 T, 0,04 à T = 10
		VERIF(n == 9 && v.z >= 0.1f && T > 25.0f && tires == 0);
		// la dispersion : trois tirages, le premier en z, le troisième en x ; le joueur × (1 − la précision)
		f = V::FicheVitesse(); f.allureMin = f.allureMax = 1.0f; f.gravite = 0.0f; f.dispersion = 0.1f;
		float suite[3] = {1.0f, -1.0f, 0.5f}; int k = 0;
		auto tir = [&]{ return suite[k++]; };
		v = V::VitesseDepart(d, c, 0.0f, &f, false, 0.0f, tir, &n, &T);
		VERIF(k == 3 && fabsf(v.x - 0.85f) < 1e-6f && fabsf(v.y - 0.5f) < 1e-6f && fabsf(v.z - 0.4f) < 1e-6f);
		k = 0;
		v = V::VitesseDepart(d, c, 0.0f, &f, true, 0.75f, tir, &n, &T);
		VERIF(k == 3 && fabsf(v.x - 0.8125f) < 1e-6f && fabsf(v.y - 0.575f) < 1e-6f && fabsf(v.z - 0.325f) < 1e-6f);
	}
	// L'imprécision (FUN_0065eb40) et la précision du verrou (FUN_004d5cd0).
	{
		typedef CViseeTir V;
		VERIF(V::Tirage(0) == -1.0f && V::Tirage(32767) == 1.0f);
		CVector t(0, 0, 0), q(30, 40, 9);                          // d = 50 à plat (le z ne compte pas)
		CVector e = V::Imprecision(t, q, 95, true, 0.5f, false, 0.0f, 1.0f, -1.0f, 0.5f);   // s = 50 / 20 × 5 / 50 = 0,25
		VERIF(fabsf(e.x - 0.125f) < 1e-6f && fabsf(e.y + 0.25f) < 1e-6f && fabsf(e.z - 0.25f) < 1e-6f);
		e = V::Imprecision(t, q, 95, false, 0.5f, true, 0.5f, 1.0f, 0.0f, 0.0f);            // hors de l'écran × 0,5, joueur × 0,5
		VERIF(fabsf(e.z - 0.0625f) < 1e-6f && e.x == 0.0f && e.y == 0.0f);
		e = V::Imprecision(t, q, 100, true, 1.0f, false, 0.0f, 1.0f, 1.0f, 1.0f);            // la statistique à 100 : aucun écart
		VERIF(e.x == 0.0f && e.y == 0.0f && e.z == 0.0f);
		VERIF(V::PrecisionVerrou(500.0f, 2.0f, false, 0.0f) == 0.25f);    // 500 ms sur 2 s
		VERIF(V::PrecisionVerrou(5000.0f, 2.0f, false, 0.0f) == 1.0f);    // borné au plein
		VERIF(V::PrecisionVerrou(500.0f, 2.0f, true, 0.5f) == 0.75f);     // le +0x1ec4 du joueur
		VERIF(V::PrecisionVerrou(1500.0f, 2.0f, true, 0.5f) == 1.0f);     // 1 au plus
	}
	// La vie d'un projectile à sa création (FUN_004d4c40) et ce que le tir lui passe (FUN_00664710).
	{
		typedef CPlacesProjectiles P;
		VERIF(P::Vie(0, 3000, 0) == 3000 && P::Vie(1500, 3000, 0) == 1500);   // la vie du tireur d'abord
		VERIF(P::Vie(0, 0, 500) == 0);                                        // sans vie : sans fin, la mèche n'y fait rien
		VERIF(P::Vie(0, 3000, 1000) == 2000 && P::Vie(0, 3000, 3000) == 1);   // la mèche ; une vie nulle devient 1
		VERIF(P::Vie(0, 3000, 3500) == -500);                                 // la mèche plus longue : négative
		VERIF(P::EcouleMeche(5000, 0) == 0 && P::EcouleMeche(5000, 4200) == 800);
		VERIF(P::VieDuTireur(0.0f) == 0 && P::VieDuTireur(2.5f) == 2500 && P::VieDuTireur(0.0019f) == 1);   // tronquée
	}
	// Le test d'eau (FUN_006d48d0) et le fondu de la fin de vie (FUN_004d45e0).
	{
		typedef CPlacesProjectiles P;
		float n = 5.0f; int32 g = 5;
		VERIF(!P::DansLaMer(0.5f, true, &n, &g) && n == -1000000.0f && g == -1);
		VERIF(P::DansLaMer(0.0f, true, &n, &g) && n == 0.0f && g == 1);    // 0 n'est pas au-dessus
		VERIF(P::DansLaMer(-3.0f, true) && !P::DansLaMer(-3.0f, false));   // dedans, pas de mer
		VERIF(P::Alpha(1000, 3000, 2000, 0) == 255 && P::Alpha(1000, 0, 2000, 500) == 255);
		VERIF(P::Alpha(1000, 3000, 2000, 500) == 255);                     // reste 2000
		VERIF(P::Alpha(1000, 3000, 3750, 500) == 127);                     // reste 250 : 250 × 255 / 500
		VERIF(P::Alpha(1000, 3000, 4100, 500) == 0);                       // passé : 0 au moins
	}
	// Le choc d'un projectile (FUN_004d3860) et son explosion (FUN_004d37d0).
	{
		typedef CChocProjectile C;
		VERIF(!C::Explose(false, false, false, 1.0f, 3, true));                 // aucun des trois octets
		VERIF(C::Explose(true, false, false, -1.0f, 1, false));                 // +0x8c : partout
		VERIF(C::Explose(false, true, false, 0.5f, 1, false) && !C::Explose(false, true, false, 0.49f, 1, false));   // +0x8d : au sol
		VERIF(!C::Explose(false, true, false, 1.0f, 3, false));                 // +0x8d : pas sur un piéton
		VERIF(C::Explose(false, false, true, 0.0f, 3, false) && C::Explose(false, false, true, 0.0f, 2, true));      // +0x8e
		VERIF(!C::Explose(false, false, true, 1.0f, 4, false) && !C::Explose(false, true, true, 1.0f, 1, false));    // +0x8e efface +0x8d
		VERIF(C::StimulusDeLObjet(true, 9.0f, 4, 0, false) && C::StimulusDeLObjet(true, 9.0f, 1, 0xf, false));
		VERIF(!C::StimulusDeLObjet(true, 0.0f, 4, 0, false) && !C::StimulusDeLObjet(false, 9.0f, 4, 0, false));
		VERIF(!C::StimulusDeLObjet(true, 9.0f, 3, 0, false) && !C::StimulusDeLObjet(true, 9.0f, 4, 0, true));
		VERIF(C::Compter(0) == 1 && C::Compter(4) == 5 && C::Compter(5) == 5 && C::Compter(0xf8) == 0xf9 && C::Compter(0xfd) == 0xfd);
		bool c = true;
		VERIF(C::Effet("Slingshot_Hit", false, false, true, 4, 0, &c) == nil && !c);
		VERIF(C::Effet("Slingshot_Hit", true, false, false, 0, 0, &c) != nil && c);
		VERIF(C::Effet(nil, true, false, true, 4, 8, &c) == nil && !c);          // sans nom, pas la balle de baseball
		VERIF(std::string(C::Effet(nil, false, true, true, 4, 8, &c)) == "BsBallMiss" && c);
		VERIF(std::string(C::Effet(nil, false, true, true, 4, 0xd, &c)) == "DunkBallMiss" && c);
		VERIF(C::Effet(nil, true, true, true, 4, 3, &c) == nil && c);            // le compteur monte, pas d'effet
		VERIF(C::Effet(nil, true, true, true, 6, 8, &c) == nil && !c && C::Effet(nil, true, true, false, 0, 8, &c) == nil && !c);
		VERIF(C::PremierSol(false, 0.51f) && !C::PremierSol(false, 0.5f) && !C::PremierSol(true, 1.0f));
		CPlacesProjectiles t;
		int i = t.Prendre(1000);
		VERIF(i == 0 && t.Exploser(i) && !t.Exploser(i) && t.explose[i]);        // une seule fois
		t.auSol[i] = true; t.Liberer(i);
		VERIF(t.Prendre(2000) == 0 && !t.explose[0] && !t.auSol[0] && t.Exploser(0) && !t.Exploser(-1) && !t.Exploser(32));
		// Le contact d'un projectile en vol (FUN_0046ad90).
		typedef CContactProjectile K;
		VERIF(K::Coup(3, 0, false) && K::Coup(2, 0, false) && !K::Coup(3, 1, false) && K::Coup(3, 5, true) && !K::Coup(4, 0, false));
		VERIF(K::TireurEpargne(true, 1199, 1000) && !K::TireurEpargne(true, 1200, 1000) && !K::TireurEpargne(false, 1000, 1000));
		VERIF(K::Fort(3, 0, false, 0.5f) && !K::Fort(3, 1, false, 0.5f) && K::Fort(3, 1, true, 0.5f));   // le coup sauté
		VERIF(K::Fort(4, 3, false, 0.03f) && !K::Fort(4, 0, false, 0.029f) && !K::Fort(3, 0, false, 0.01f));
		VERIF(K::AuRepos(0.5e-4f, 0.81f, false) && !K::AuRepos(1e-4f, 0.81f, false) && !K::AuRepos(0.5e-4f, 0.8f, false));
		VERIF(!K::AuRepos(0.5e-4f, 0.9f, true) && K::AuRepos(0.5e-10f, 0.9f, true));
		// Les explosions (FUN_004d2b40, FUN_004d2aa0, FUN_004d2690).
		typedef CPlacesExplosions X;
		X x; int ev = 0; bool vite = false;
		VERIF(x.Prendre(1000, 0.001f, 0, 0, 0.0f, false, &ev, &vite) == 0 && vite && ev == -1 && x.depart[0] == 0 && x.fin[0] == 1000);
		VERIF(x.Avancer(0, 1000, 1.0f) == X::kFin && !x.actif[0] && x.Avancer(0, 1001, 1.0f) == X::kRien);   // une bille : finie à l'image suivante
		VERIF(x.Prendre(2000, 3.0f, 500, 7000, 0.5f, true, &ev, &vite) == 0 && !vite && x.depart[0] == 2500 && x.fin[0] == 9500);
		VERIF(x.Avancer(0, 2500, 1.0f) == X::kRien && x.Avancer(0, 2501, 1.0f) == X::kDepart && x.depart[0] == 0 && x.rayon[0] == 3.0f);
		VERIF(x.Avancer(0, 2534, 2.0f) == X::kDure && x.rayon[0] == 4.0f);
		x.Toucher(0, 3000, false, 100);
		VERIF(x.fin[0] == 9500);
		x.Toucher(0, 3000, true, 100);
		VERIF(x.fin[0] == 3100 && x.actif[0] && x.Avancer(0, 3099, 0.0f) == X::kDure);
		x.Toucher(0, 3099, true, 9000);
		VERIF(x.fin[0] == 3100 && x.Avancer(0, 3100, 0.0f) == X::kFin);
		VERIF(x.Prendre(4000, 1.0f, 0, 5000, 0.0f, false) == 0);
		x.Toucher(0, 4100, true, 0);
		VERIF(!x.actif[0]);
		X y;   // la table pleine : la plus vieille des évinçables, ou rien
		for(int k = 0; k < 15; k++) VERIF(y.Prendre(100 + k, 1.0f, 0, 9000, 0.0f, false) == k);
		VERIF(y.Prendre(500, 1.0f, 0, 9000, 0.0f, true, &ev) == -1);
		y.evincable[7] = true; y.evincable[3] = true; y.heure[3] = y.heure[7];
		VERIF(y.Prendre(500, 2.0f, 0, 9000, 0.0f, false, &ev) == 3 && ev == 3 && y.rayon[3] == 2.0f && !y.evincable[3]);
		VERIF(y.Prendre(501, 2.0f, 0, 9000, 0.0f, false, &ev) == 7 && ev == 7 && y.Prendre(502, 2.0f, 0, 9000, 0.0f, false) == -1);
		VERIF(X::AutreFiche(true, 0.95f) && X::AutreFiche(true, -0.5f) && !X::AutreFiche(true, 0.97f) && !X::AutreFiche(false, 0.0f));
		// Le vol (FUN_004494d0, FUN_004d1510, FUN_00469760) : la gravité d'un facteur 1 est 0,008 par pas ; un pas de 1,65.
		typedef CVolProjectile V;
		VERIF(V::Gravite(1.0f) == 0.008f && V::Gravite(0.0f) == 0.0f && fabsf(V::Gravite(2.5f) - 0.02f) < 1e-7f);
		VERIF(V::Peser(0.5f, false, 0.008f, 1.65f) == 0.5f && fabsf(V::Peser(0.5f, true, 0.008f, 1.65f) - (0.5f - 0.0132f)) < 1e-6f);
		VERIF(fabsf(V::Peser(0.5f, true, 0.008f, 1.65f, 0.5f) - (0.5f - 0.0066f)) < 1e-6f);
		float vp[3] = {10.0f, 20.0f, 30.0f}, vv[3] = {1.0f, -2.0f, 0.5f};
		VERIF(!V::Deplacer(vp, vv, true, true, 0.008f, 1.65f) && vv[0] == 0.0f && vv[1] == 0.0f && vv[2] == 0.0f && vp[0] == 10.0f && vp[2] == 30.0f);
		vv[0] = 1.0f; vv[1] = -2.0f; vv[2] = 0.5f;
		VERIF(V::Deplacer(vp, vv, false, false, 0.008f, 1.65f) && fabsf(vp[0] - 11.65f) < 1e-5f && fabsf(vp[1] - 16.7f) < 1e-5f && fabsf(vp[2] - 30.825f) < 1e-5f && vv[2] == 0.5f);
		// Pesant : la vitesse perd 0,0132 avant de déplacer, et la position perd encore ½ × 0,008 × 1,65² = 0,01089.
		vp[0] = 0.0f; vp[1] = 0.0f; vp[2] = 0.0f;
		VERIF(V::Deplacer(vp, vv, false, true, 0.008f, 1.65f) && fabsf(vv[2] - 0.4868f) < 1e-6f && fabsf(vp[2] - (0.4868f * 1.65f - 0.01089f)) < 1e-5f);
		// L'air (FUN_004698c0) : au-dessus de 0,1, le facteur est la résistance puissance le pas, sur les deux vitesses.
		float av[3] = {1.0f, -2.0f, 4.0f}, aw[3] = {0.5f, 0.0f, -1.0f};
		V::Air(av, aw, 0.5f, 2.0f);
		VERIF(av[0] == 0.25f && av[1] == -0.5f && av[2] == 1.0f && aw[0] == 0.125f && aw[1] == 0.0f && aw[2] == -0.25f);
		av[0] = 1.0f; av[1] = 0.0f; av[2] = 0.0f;
		V::Air(av, aw, V::kAir, 1.65f);
		VERIF(av[0] < 1.0f && fabsf(av[0] - 0.9999835f) < 1e-6f);
		// Sous 0,1 : la traînée 1 / |1 + r × 0,5 × |v|²| puissance le pas, et 0,99 sur la vitesse angulaire.
		av[0] = 2.0f; av[1] = 0.0f; av[2] = 0.0f; aw[0] = 1.0f; aw[1] = 2.0f; aw[2] = -1.0f;
		V::Air(av, aw, 0.05f, 1.0f);
		VERIF(fabsf(av[0] - 2.0f / 1.1f) < 1e-6f && fabsf(aw[0] - 0.99f) < 1e-7f && fabsf(aw[1] - 1.98f) < 1e-6f && fabsf(aw[2] + 0.99f) < 1e-7f);
		av[0] = 0.0f; av[1] = 3.0f; av[2] = 4.0f;
		V::Air(av, aw, 0.08f, 2.0f);
		VERIF(fabsf(av[1] - 3.0f / 4.0f) < 1e-6f && fabsf(av[2] - 1.0f) < 1e-6f);
		// Le repos (FUN_00469a20) : le seuil est 0,003 × le pas (0,00495 pour 1,65), sur la moyenne glissante des vitesses.
		float rv[3] = {1.0f, 0.0f, 0.0f}, rw[3] = {0.0f, 0.0f, 0.0f}, rmv[3] = {0.0f, 0.0f, 0.0f}, rmw[3] = {0.0f, 0.0f, 0.0f};
		unsigned char rc = 7;
		// En vol : la moyenne prend la moitié de la vitesse, le compteur retombe à 0, l'air passe.
		VERIF(!V::Controler(rv, rw, rmv, rmw, &rc, true, false, 0.5f, 1.0f) && rc == 0 && rmv[0] == 0.5f && rv[0] == 0.5f);
		// Sans mesure (un +0x34, ou un autre genre) : ni moyenne ni compteur, l'air seul.
		rc = 7;
		VERIF(!V::Controler(rv, rw, rmv, rmw, &rc, false, false, 0.5f, 1.0f) && rc == 7 && rmv[0] == 0.5f && rv[0] == 0.25f);
		// Immobile : la moyenne se divise par deux à chaque image (0,5 → sous 0,00495 à la septième), puis le compteur monte ;
		// à onze, les vitesses tombent à 0 et la fonction rend vrai, le compteur gardé à 10.
		rv[0] = 0.0f; rw[1] = 0.001f; rc = 0;
		int images = 0, sousLeSeuil = 0;
		bool pose = false;
		while(!pose && images < 100){ pose = V::Controler(rv, rw, rmv, rmw, &rc, true, false, V::kAir, 1.65f); images++; if(!pose && rc == 1 && sousLeSeuil == 0) sousLeSeuil = images; }
		VERIF(pose && sousLeSeuil == 7 && images == 17 && rc == 10 && rw[1] == 0.0f && rv[0] == 0.0f);
		// Tenu (+0xb0) : le compteur ne monte pas. Une vitesse angulaire au-dessus du seuil le remet à 0. Le seuil juste aussi.
		rc = 3; rmv[0] = 0.0f; rmw[1] = 0.0f; rw[1] = 0.0f;
		VERIF(!V::Controler(rv, rw, rmv, rmw, &rc, true, true, V::kAir, 1.65f) && rc == 3);
		rw[2] = 1.0f;
		VERIF(!V::Controler(rv, rw, rmv, rmw, &rc, true, false, V::kAir, 1.65f) && rc == 0);
		rw[2] = 0.0f; rmw[2] = 0.0f; rc = 3; rv[0] = 0.006f; rmv[0] = 0.0f;
		VERIF(!V::Controler(rv, rw, rmv, rmw, &rc, true, false, V::kAir, 1.0f) && rc == 0 && rmv[0] == 0.003f);
		// Le rebond (FUN_0046ca40) : le recul au contact, puis la vitesse renversée le long de la normale.
		VERIF(fabsf(V::Recul(0.5f) - 0.495f) < 1e-7f && V::Recul(0.0f) < 0.0f);
		// Le début du déplacement : l'entité immobile, le partage de la chute ; le balayage d'un secteur (FUN_0046c970) et des
		// secteurs ; la sortie : la pose après la chute et la distance parcourue.
		{
			float nul[3] = {0, 0, 0}, vz[3] = {0, 0, -0.01f};
			VERIF(V::Immobile(nul, nul, 0x08) && !V::Immobile(nul, nul, 0x03) && !V::Immobile(vz, nul, 0x08) && !V::Immobile(nul, vz, 0xf8));
			float z = 4.0f;
			VERIF(V::PartagerChute(4.0f, &z, 0) == 0.0f && z == 4.0f);                    // à plat : pas de partage
			z = 4.5f; VERIF(V::PartagerChute(4.0f, &z, 0) == 0.0f && z == 4.5f);          // en montée non plus
			z = 3.0f; VERIF(V::PartagerChute(4.0f, &z, 1) == 0.0f && z == 3.0f);          // ni pour un projectile (+0xc4)
			float chute = V::PartagerChute(4.0f, &z, 0);
			VERIF(fabsf(chute + 1.05f) < 1e-6f && fabsf(z - 4.05f) < 1e-6f);
			VERIF(V::Recul(1.0f) == (float)(1.0 - (double)0.005f));
			{
				// le recul et la glissade d'une entité qui n'est pas un projectile (0046ca40, de 0x46cd98 à 0x46cf6a)
				float anc[3] = {0.0f, 0.0f, 0.0f}, pos[3] = {1.0f, 1.0f, 0.0f}, reste[3], mur[3] = {-1.0f, 0.0f, 0.0f};
				V::Reculer(anc, pos, 0.5f, reste);
				VERIF(fabsf(pos[0] - 0.495f) < 1e-6f && fabsf(pos[1] - 0.495f) < 1e-6f && pos[2] == 0.0f);
				VERIF(fabsf(reste[0] - 0.505f) < 1e-6f && fabsf(reste[1] - 0.505f) < 1e-6f && reste[2] == 0.0f);
				VERIF(fabsf(pos[0] + reste[0] - 1.0f) < 1e-6f);                                            // la part gardée et le reste font l'écart
				V::Glisser(reste, mur);
				// ce qui allait dans le mur est retiré, un millimètre l'en écarte, le long du mur rien ne change
				VERIF(fabsf(reste[0] + 0.001f) < 1e-6f && fabsf(reste[1] - 0.505f) < 1e-6f && reste[2] == 0.0f);
				float r2[3] = {0.0f, 0.0f, -1.0f}, sol[3] = {0.0f, 0.0f, 1.0f};
				V::Glisser(r2, sol); VERIF(r2[0] == 0.0f && r2[1] == 0.0f && fabsf(r2[2] - 0.001f) < 1e-7f);
				float r3[3] = {0.25f, 0.0f, 0.0f};                                            // parallèle au sol : le millimètre seul
				V::Glisser(r3, sol); VERIF(r3[0] == 0.25f && r3[2] == (float)(double)0.001f);
				float r4[3] = {3.0f, 0.0f, -4.0f}, pente[3] = {0.6f, 0.0f, 0.8f};             // une pente : le reste suit le plan
				V::Glisser(r4, pente);
				VERIF(fabsf(r4[0] * pente[0] + r4[2] * pente[2] - 0.001f) < 1e-5f);
				// un tour entier : le long du mur jusqu'au bout, un millimètre et le recul en deçà
				float p2[3] = {1.0f, 1.0f, 0.0f};
				VERIF(V::TourDeGlissade(anc, p2, mur, 0.5f, 0) && fabsf(p2[0] - 0.494f) < 1e-6f && fabsf(p2[1] - 1.0f) < 1e-6f);
				float p3[3] = {1.0f, 1.0f, 0.0f};
				VERIF(V::TourDeGlissade(anc, p3, mur, 0.5f, 1) && fabsf(p3[0] - 0.494f) < 1e-6f);    // deuxième tour : elle glisse encore
				float mat[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 7, 8, 9, 1}, plc[4] = {7, 8, 9, 0.5f};
				V::PoserPosition(mat, plc, 1.0f, 2.0f, 3.0f);                                 // FUN_0041c390 : la matrice et le placement
				VERIF(mat[12] == 1.0f && mat[13] == 2.0f && mat[14] == 3.0f && mat[15] == 1.0f && mat[0] == 1.0f);
				VERIF(plc[0] == 1.0f && plc[1] == 2.0f && plc[2] == 3.0f && plc[3] == 0.5f);
				V::PoserPosition(nullptr, plc, 4.0f, 5.0f, 6.0f); VERIF(plc[0] == 4.0f && plc[2] == 6.0f && mat[12] == 1.0f);
				float p4[3] = {1.0f, 1.0f, 0.0f};
				VERIF(!V::TourDeGlissade(anc, p4, mur, 0.5f, 2) && fabsf(p4[0] - 0.495f) < 1e-6f && fabsf(p4[1] - 0.495f) < 1e-6f);   // troisième : le recul seul
			}
			V::ContactBalaye m;
			VERIF(m.fraction == 3.4028234663852886e+38f && sizeof(float) * 3 == sizeof(m.point));
			float fr[4] = {0.8f, 0.3f, 0.5f, 0.1f}; int vus = 0;
			auto liste = [&](int i, V::ContactBalaye *c){ vus |= 1 << i; if(i == 0) return false; c->fraction = fr[i]; c->point[0] = (float)i; return true; };
			VERIF(V::BalayerSecteur(&m, false, liste) && vus == 7 && m.fraction == 0.3f && m.point[0] == 1.0f);   // sans la quatrième liste
			vus = 0;
			VERIF(V::BalayerSecteur(&m, true, liste) && vus == 15 && m.fraction == 0.1f && m.point[0] == 3.0f);   // avec elle
			VERIF(!V::BalayerSecteur(&m, true, liste) && m.fraction == 0.1f);            // l'égalité ne remplace pas
			V::ContactBalaye m2; float fs[3] = {0.6f, 0.2f, 0.2f};
			auto sect = [&](int i, V::ContactBalaye *c){ if(i == 0) return false; if(fs[i] < c->fraction){ c->fraction = fs[i]; c->point[1] = (float)i; return true; } return false; };
			VERIF(V::BalayerSecteurs(3, &m2, sect) && m2.fraction == 0.2f && m2.point[1] == 1.0f);
			V::ContactBalaye m3;
			VERIF(!V::BalayerSecteurs(1, &m3, sect) && m3.fraction == 3.4028234663852886e+38f);
			{
				V::ContactBalaye a, b; int e1 = 1, e2 = 2; std::string liens;
				auto del = [&](const void *e){ liens += e == &e1 ? "-1" : "-2"; };
				auto lie = [&](const void *e){ liens += e == &e1 ? "+1" : "+2"; };
				b.entite = &e1; b.point[2] = 3.0f; b.normale[1] = -1.0f; b.o1c = 7; b.o20 = 8; b.o22 = 9; b.fraction = 0.25f;
				VERIF(&a.Copier(b, del, lie) == &a && liens == "+1" && a.entite == &e1 && a.point[2] == 3.0f && a.normale[1] == -1.0f);
				VERIF(a.o1c == 7 && a.o20 == 8 && a.o22 == 9 && a.fraction == 0.25f);
				a.Copier(b, del, lie); VERIF(liens == "+1");                               // la même référence : ni déliée ni liée
				b.entite = &e2; a.Copier(b, del, lie); VERIF(liens == "+1-1+2");           // l'ancienne déliée, puis la nouvelle liée
				b.entite = nullptr; a.Copier(b, del, lie); VERIF(liens == "+1-1+2-2" && a.entite == nullptr);
			}
			{
				// la sphère englobante d'une entité contre celle d'un balayage (FUN_00465bc0)
				float c1[3] = {0.0f, 0.0f, 0.0f}, c2[3] = {3.0f, 4.0f, 0.0f}, v0[3] = {0.0f, 0.0f, 0.0f}, v1[3] = {-0.25f, 0.5f, -0.25f};
				VERIF(!V::SpheresSeTouchent(c1, 2.0f, false, v0, c2, 3.0f));                // 5 m d'écart, 5 m de rayons : l'égalité rend faux
				VERIF(V::SpheresSeTouchent(c1, 2.0f, false, v0, c2, 3.01f));
				VERIF(!V::SpheresSeTouchent(c1, 2.0f, false, v1, c2, 3.0f));                // la vitesse d'une entité immobile ne compte pas
				VERIF(V::SpheresSeTouchent(c1, 2.0f, true, v1, c2, 3.0f));                  // mobile : le rayon grandit de 1 (0,5 + 0,25 + 0,25)
				VERIF(!V::SpheresSeTouchent(c1, 1.0f, true, v1, c2, 3.0f));                 // 1 + 3 + 1 = 5 : l'égalité encore
				float c3[3] = {0.0f, 0.0f, 12.0f};
				VERIF(V::SpheresSeTouchent(c3, 6.0f, false, v0, c2, 7.01f) && !V::SpheresSeTouchent(c3, 6.0f, false, v0, c2, 6.99f));   // 13 m, avec le z
				// le test des sphères du lancer (FUN_00465a50) : le même, sans la vitesse
				VERIF(!V::SphereTouche(c1, 2.0f, c2, 3.0f) && V::SphereTouche(c1, 2.0f, c2, 3.01f));                     // l'égalité rend faux
				VERIF(V::SphereTouche(c3, 6.0f, c2, 7.01f) && !V::SphereTouche(c3, 6.0f, c2, 6.99f));
				VERIF(V::SpheresSeTouchent(c1, 2.0f, true, v1, c2, 3.0f) && !V::SphereTouche(c1, 2.0f, c2, 3.0f));         // la vitesse qui comptait pour 00465bc0 ne compte pas
				printf("  le test des sphères du lancer (FUN_00465a50) : 5 m d'écart, 2 + 3 m de rayons rendent faux, 2 + 3,01 m vrai, sans la vitesse\n");
			}
			{
				// les trois filtres de piéton du balayage d'une liste (FUN_004760b0, FUN_00476160, FUN_00476270)
				typedef V::EntiteFiltree E;
				E p, q, v;                                                                   // deux piétons et une entité de genre 2
				p.o108 = 3; q.o108 = 0x1b; v.o108 = 2; p.o133c = 1; q.o133c = 1;
				VERIF(!V::IgnorePieton(p, v, nullptr));                                      // l'autre n'est pas un piéton
				VERIF(!V::IgnorePieton(p, q, nullptr));                                      // deux piétons ordinaires : ils se touchent
				VERIF(V::IgnorePieton(p, p, nullptr) && V::IgnorePieton(p, q, &q));          // lui-même ; le piéton de 0xc2b118
				p.o1e25 = true; VERIF(V::IgnorePieton(p, v, nullptr)); p.o1e25 = false;      // l'octet +0x1e25 passe avant le genre
				q.o1e25 = true; VERIF(V::IgnorePieton(p, q, nullptr)); q.o1e25 = false;
				p.o1520 = 1; VERIF(V::IgnorePieton(p, q, nullptr)); p.o1520 = 0;
				q.o1c98 = true; VERIF(V::IgnorePieton(p, q, nullptr)); q.o1c98 = false;
				q.o133c = 0; VERIF(V::IgnorePieton(p, q, nullptr)); q.o133c = 1;
				q.o1554 = &v; VERIF(V::IgnorePieton(p, q, nullptr)); q.o1554 = nullptr;
				p.o155c = &q; VERIF(!V::IgnorePieton(p, q, nullptr));                        // le lien +0x155c d'un seul côté
				q.o155c = &p; VERIF(V::IgnorePieton(p, q, nullptr));                         // des deux côtés
				q.o1500 = 1; VERIF(!V::IgnorePieton(p, q, nullptr)); q.o1500 = 0;            // sauf si un +0x1500 n'est pas nul
				VERIF(!V::IgnoreSonGenre2(p, &v) && V::IgnoreSonGenre2(p, nullptr));         // +0x1554 nul : l'entité nulle « égale »
				p.o1554 = &v; VERIF(V::IgnoreSonGenre2(p, &v) && !V::IgnoreSonGenre2(p, nullptr)); p.o1554 = &q;
				v.o450 = &p; VERIF(!V::IgnoreSonGenre2(p, &v)); v.o454 = 1; VERIF(V::IgnoreSonGenre2(p, &v));
				v.o454 = -1; VERIF(!V::IgnoreSonGenre2(p, &v)); v.o454 = 1; v.o108 = 3; VERIF(!V::IgnoreSonGenre2(p, &v)); v.o108 = 2;
				p.o430 = &v; VERIF(V::IgnoreGenre2Lie(p, &v));                               // +0x13b8 nul et +0x430 == l'entité
				p.o13b8 = 1; VERIF(!V::IgnoreGenre2Lie(p, &v));
				v.o46c = 1; v.o108 = 0x3a; VERIF(V::IgnoreGenre2Lie(p, &v)); v.o108 = 0x42; VERIF(!V::IgnoreGenre2Lie(p, &v));
				p.o1310 = 0xd; p.o1e94 = &q; VERIF(V::IgnoreGenre2Lie(p, &q) && !V::IgnoreGenre2Lie(p, &v));
				E w; VERIF(V::IgnoreGenre2Lie(w, nullptr));                                  // +0x13b8 nul, +0x430 nul et entité nulle : vrai
			}
			{
				// la référence d'un contact seule (FUN_0045f0a0) et la règle des deux projectiles de même modèle (une part de 0046c4b0)
				V::ContactBalaye a; int e1 = 1, e2 = 2; std::string liens;
				auto del = [&](const void *e){ liens += e == &e1 ? "-1" : "-2"; };
				auto lie = [&](const void *e){ liens += e == &e1 ? "+1" : "+2"; };
				a.point[0] = 4.0f; a.fraction = 0.25f;
				a.LierEntite(nullptr, del, lie); VERIF(liens.empty());                       // déjà nulle : rien
				a.LierEntite(&e1, del, lie); VERIF(liens == "+1" && a.entite == &e1 && a.point[0] == 4.0f && a.fraction == 0.25f);
				a.LierEntite(&e1, del, lie); VERIF(liens == "+1");                           // la même : ni déliée ni liée
				a.LierEntite(&e2, del, lie); VERIF(liens == "+1-1+2" && a.entite == &e2);
				a.LierEntite(nullptr, del, lie); VERIF(liens == "+1-1+2-2" && a.entite == nullptr);
				float v[3] = {0.0f, 1.0f, 0.0f}, v29[3] = {0.4848096f, 0.8746197f, 0.0f}, v31[3] = {0.5150381f, 0.8571673f, 0.0f};
				float oppose[3] = {0.0f, -1.0f, 0.0f}, nul[3] = {0.0f, 0.0f, 0.0f}, v2[3] = {0.0f, 3.0f, 0.0f};
				VERIF(V::MemeSens(v, v) && V::MemeSens(v, v2));                              // parallèles, quelle que soit la norme
				VERIF(V::MemeSens(v, v29) && !V::MemeSens(v, v31));                          // 29° : 0,8746 ; 31° : 0,8572 ; le seuil : 0,866
				VERIF(!V::MemeSens(v, oppose) && !V::MemeSens(v, nul));                      // opposés ; 0 / 0, non ordonné : le contact reste
			}
			{
				// les deux filtres d'un projectile (FUN_004761a0, FUN_00469f10), le ballon prisonnier (FUN_006838d0, FUN_0067b0f0,
				// FUN_00683a10, FUN_00680b60) et l'adresse d'une entrée de la table (FUN_004d3360)
				VERIF(CPlacesProjectiles::AdresseEntree(0) == 0xc3a038u && CPlacesProjectiles::AdresseEntree(1) == 0xc3a06cu);
				VERIF(CPlacesProjectiles::AdresseEntree(31) + 0x34 == 0xc3a6b8u);            // la fin de la table : l'objet de la première
				VERIF(!V::BallonActif(false, 0x100) && V::BallonActif(true, 0x100) && !V::BallonActif(true, 0xfffffeffu) && V::BallonActif(true, 0x1ff));
				V::EntiteFiltree pieton, vehicule; pieton.o108 = 3; vehicule.o108 = 2;
				VERIF(V::JoueurDeBallon(true, &pieton, 0.51f) && !V::JoueurDeBallon(true, &pieton, 0.5f));   // 0,5 strictement sous la valeur
				VERIF(!V::JoueurDeBallon(false, &pieton, 1.0f) && !V::JoueurDeBallon(true, nullptr, 1.0f) && !V::JoueurDeBallon(true, &vehicule, 1.0f));
				VERIF(V::JoueurDeBallon(true, &pieton, std::nanf("")));                      // non ordonné : vrai
				{
					// les neuf emplacements des joueurs (FUN_0067b0b0, FUN_0067b100) : 0x28c octets chacun, à partir de +0x28
					std::vector<uint8> ballon(0x17e0, 0);
					auto poser = [&](int rang, uint32 p, float reel){
						memcpy(&ballon[0x28 + rang * 0x28c], &p, 4); memcpy(&ballon[0x28 + rang * 0x28c + 8], &reel, 4); };
					poser(0, 0x1000u, 0.25f); poser(3, 0x2000u, 0.75f); poser(8, 0x3000u, 0.5f);
					VERIF(V::PlaceDeBallon(ballon.data(), 0x1000u) == 0x28 && V::PlaceDeBallon(ballon.data(), 0x2000u) == 0x28 + 3 * 0x28c);
					VERIF(V::PlaceDeBallon(ballon.data(), 0x3000u) == 0x28 + 8 * 0x28c && 0x28 + 9 * 0x28c == 0x1714);   // le dernier, sous +0x17dc
					VERIF(V::PlaceDeBallon(ballon.data(), 0x4000u) == 0x28 - 0x28c);          // absent : le rang −1, sans test
					VERIF(V::ValeurDeBallon(ballon.data(), 0x1000u) == 0.25f && V::ValeurDeBallon(ballon.data(), 0x2000u) == 0.75f);
					VERIF(V::ValeurDeBallon(ballon.data(), 0x3000u) == 0.5f && V::ValeurDeBallon(ballon.data(), 0x4000u) == 0.0f);   // absent : 0,0
					poser(5, 0x1000u, 0.9f);                                                  // deux fois le même piéton : le premier rang gagne
					VERIF(V::ValeurDeBallon(ballon.data(), 0x1000u) == 0.25f);
					VERIF(V::PlaceDeBallon(ballon.data(), 0) == 0x28 + 0x28c);                // un piéton nul trouve le premier emplacement vide
					// la chaîne entière de FUN_00680b60 : seul le joueur dont le réel passe 0,5 est un joueur de ballon
					VERIF(V::JoueurDeBallon(true, &pieton, V::ValeurDeBallon(ballon.data(), 0x2000u)));
					VERIF(!V::JoueurDeBallon(true, &pieton, V::ValeurDeBallon(ballon.data(), 0x1000u)));
					VERIF(!V::JoueurDeBallon(true, &pieton, V::ValeurDeBallon(ballon.data(), 0x3000u)));   // 0,5 juste : non
					VERIF(!V::JoueurDeBallon(true, &pieton, V::ValeurDeBallon(ballon.data(), 0x4000u)));   // pas un joueur
				}
				float lent[3] = {0.05f, 0.0f, 0.0f}, vif[3] = {0.0f, 0.3f, 0.0f};
				VERIF(!V::ProjectileIgnore(false, true, true, 10.0f, 10.0f, lent, true, true));   // +0xc4 nul : jamais
				VERIF(V::ProjectileIgnore(true, true, false, 12.0f, 10.0f, vif, false, false));  // le +0xfc du piéton
				VERIF(!V::ProjectileIgnore(true, false, false, 10.0f, 10.0f, lent, true, false)); // hors ballon : ni bas et lent, ni joueur de ballon
				VERIF(V::ProjectileIgnore(true, false, false, 12.0f, 10.0f, vif, false, true));  // le tireur, hors ballon
				VERIF(V::ProjectileIgnore(true, false, true, 10.5f, 10.0f, lent, false, false)); // ballon : bas et lent
				VERIF(!V::ProjectileIgnore(true, false, true, 10.5f, 10.0f, vif, false, false)); //          bas et vif
				VERIF(!V::ProjectileIgnore(true, false, true, 10.69f, 10.0f, lent, false, false) && V::ProjectileIgnore(true, false, true, 10.68f, 10.0f, lent, false, false));
				VERIF(V::ProjectileIgnore(true, false, true, 12.0f, 10.0f, vif, true, false));   //          le joueur de ballon
				VERIF(V::ProjectileIgnore(true, false, true, 12.0f, 10.0f, vif, false, true));   //          le tireur, pendant le ballon
				int a1 = 0, a2 = 0;
				VERIF(!V::VehiculeIgnore(3, true, &a1, &a1, true) && !V::VehiculeIgnore(2, false, &a1, &a1, true));
				VERIF(V::VehiculeIgnore(2, true, &a1, &a1, false) && !V::VehiculeIgnore(2, true, &a1, &a2, false) && V::VehiculeIgnore(2, true, &a1, &a2, true));
				VERIF(V::VehiculeIgnore(2, true, nullptr, nullptr, false));                  // sans tireur et place vide : « égaux »
			}
			{
				// la méthode +0xa4 d'un CProjectile (FUN_0046a340) et les trois chiens (FUN_00447290)
				VERIF(V::EstUnChien(7, 7, 8, 9) && V::EstUnChien(8, 7, 8, 9) && V::EstUnChien(9, 7, 8, 9) && !V::EstUnChien(10, 7, 8, 9));
				V::ContactBalaye c; std::string qui;
				auto fin = [&]{ qui += "p"; return 1; };
				auto gen = [&]{ qui += "m"; return 3; };
				VERIF(V::TesterCollision(true, 3, 0, false, false, &c, fin, gen) == 1 && qui == "p");      // projectile contre piéton : le test fin
				VERIF(V::TesterCollision(false, 3, 0, false, false, &c, fin, gen) == 3 && qui == "pm");    // pas un projectile : le test général
				VERIF(V::TesterCollision(true, 1, 0, false, false, &c, fin, gen) == 3 && qui == "pmm");    // contre un bâtiment
				VERIF(V::TesterCollision(true, 3, 1, false, false, &c, fin, gen) == 3 && qui == "pmmm");   // un piéton au +0xa4 non nul
				VERIF(V::TesterCollision(true, 3, 0, true, false, &c, fin, gen) == 3 && qui == "pmmmm");   // le rat
				VERIF(V::TesterCollision(true, 3, 0, false, true, &c, fin, gen) == 3 && qui == "pmmmmm");  // un chien
				c.o22 = 0x41;
				VERIF(V::TesterCollision(true, 3, 0, false, false, &c, fin, gen) == 0);                    // la surface 0x41 : un projectile la traverse
				VERIF(V::TesterCollision(true, 1, 0, false, false, &c, fin, gen) == 0);
				VERIF(V::TesterCollision(false, 1, 0, false, false, &c, fin, gen) == 3);                   // pas les autres entités
				c.o22 = 0x341; VERIF(V::TesterCollision(true, 1, 0, false, false, &c, fin, gen) == 0);     // l'octet +0x22 seul, pas le +0x23
				c.o22 = 0x40; VERIF(V::TesterCollision(true, 1, 0, false, false, &c, fin, gen) == 3);
				VERIF(V::TesterCollision(true, 1, 0, false, false, &c, fin, [&]{ return 0x100; }) == 0);  // l'octet bas seul (movzx eax,al)
				VERIF(V::TesterCollision(true, 1, 0, false, false, &c, fin, [&]{ return 0; }) == 0);
			}
			{
				// le centre du balayage (FUN_00466b50, FUN_004660b0, FUN_0046d700), le modèle de collision (FUN_0051ae00, FUN_004ea210),
				// le vecteur « avant » (FUN_00415350), le contact neuf et sa fin (FUN_00415e50, FUN_004153b0)
				float pl[4] = {10.0f, 20.0f, 30.0f, 0.0f}, pt[3] = {1.0f, 2.0f, 3.0f}, o[3];
				V::PlacerSansMatrice(o, pl, pt); VERIF(o[0] == 11.0f && o[1] == 22.0f && o[2] == 33.0f);            // cap nul : la somme
				pl[3] = 1.5707964f; V::PlacerSansMatrice(o, pl, pt);                                                 // un quart de tour : (x, y) → (−y, x)
				VERIF(fabsf(o[0] - 8.0f) < 1e-5f && fabsf(o[1] - 21.0f) < 1e-5f && o[2] == 33.0f);
				V::PlacerSansMatrice(pt, pl, pt); VERIF(fabsf(pt[0] - 8.0f) < 1e-5f && fabsf(pt[1] - 21.0f) < 1e-5f);  // la sortie peut être le point
				float q[3] = {1.0f, 2.0f, 3.0f}; int appels = 0;
				V::DansLeMonde(true, pl, q, o, [&](float *l, const float *p0){ appels++; l[0] = p0[0] * 2; l[1] = p0[1] * 2; l[2] = p0[2] * 2; });
				VERIF(appels == 1 && o[0] == 2.0f && o[1] == 4.0f && o[2] == 6.0f);
				V::DansLeMonde(false, pl, q, o, [&](float *, const float *){ appels++; });
				VERIF(appels == 1 && fabsf(o[0] - 8.0f) < 1e-5f && o[2] == 33.0f);
				int oc = 0, o80 = 0;
				VERIF(V::ModeleDeCollision(6, 1, &oc, &o80) == &o80 && V::ModeleDeCollision(6, 0, &oc, &o80) == &oc);
				VERIF(V::ModeleDeCollision(4, 1, &oc, &o80) == &oc && V::ModeleDeCollision(6, 1, &oc, (int *)nullptr) == &oc);
				float m[16] = {1, 2, 3, 0, 4, 5, 6, 0, 7, 8, 9, 0, 10, 11, 12, 1}, av[3];
				V::Avant(m, 99.0f, av); VERIF(av[0] == 4.0f && av[1] == 5.0f && av[2] == 6.0f);                      // la deuxième ligne de la matrice
				V::Avant(nullptr, 0.0f, av); VERIF(av[0] == 0.0f && av[1] == 1.0f && av[2] == 0.0f);                  // sans matrice, cap nul : +y
				V::Avant(nullptr, 1.5707964f, av); VERIF(fabsf(av[0] + 1.0f) < 1e-6f && fabsf(av[1]) < 1e-6f && av[2] == 0.0f);
				V::ContactBalaye neuf; int delies = 0;
				VERIF(neuf.entite == nullptr && neuf.fraction == 3.4028234663852886e+38f && neuf.point[2] == 0.0f && neuf.normale[2] == 0.0f);
				neuf.Defaire([&](const void *){ delies++; }); VERIF(delies == 0);
				neuf.entite = &oc; neuf.Defaire([&](const void *e){ if(e == &oc) delies++; }); VERIF(delies == 1 && neuf.entite == &oc);
			}
			{
				// le balayage d'une liste de secteur (FUN_0046c4b0) sur un monde d'essai
				struct Ent : V::EntiteBalayee { V::VolumeBalaye vol; bool aVol = true; float fraction = 0.5f; int touche = 1; float avant[3] = {0, 1, 0}; };
				struct Monde {
					Ent *piscines[10][8] = {}; uint32 noeuds[8] = {}; uint16 code = 7; float pas = 2.0f;
					bool sansPietons = false, ignPieton = false, ignG2 = false, ignLie = false, bit = true, spheres = true;
					bool projIgnore = false, vehIgnore = false; int serre = -1;
					std::string j; float rayonVu = 0.0f; int arg4Vu = -1, arg1Vu = -1;
					uint16 Code(){ return code; } float Pas(){ return pas; }
					float Rayon(Ent *){ return 1.0f; }
					void Centre(Ent *, float *c){ c[0] = 1; c[1] = 2; c[2] = 3; }
					Ent *Entite(int p, int i){ return piscines[p][i]; }
					const uint32 *Noeud(uint32 n){ return &noeuds[n]; }
					bool SansPietons(){ return sansPietons; }
					bool IgnorePieton(Ent *, Ent *){ j += "P"; return ignPieton; }
					bool IgnoreSonGenre2(Ent *, Ent *){ j += "G"; return ignG2; }
					bool IgnoreGenre2Lie(Ent *, Ent *){ j += "L"; return ignLie; }
					bool BitDuModele(Ent *){ return bit; }
					const V::VolumeBalaye *Volume(Ent *e){ return e->aVol ? &e->vol : nullptr; }
					bool Spheres(Ent *, const float *c, float r){ rayonVu = r; return spheres && c[0] == 1 && c[2] == 3; }
					bool ProjectileIgnore(Ent *, Ent *){ j += "p"; return projIgnore; }
					bool VehiculeIgnore(Ent *, Ent *){ j += "v"; return vehIgnore; }
					bool ModeleSerre(int mo){ return mo == serre; }
					void Avant(Ent *e, float *a){ a[0] = e->avant[0]; a[1] = e->avant[1]; a[2] = e->avant[2]; }
					int Tester(Ent *, int a1, Ent *e, V::ContactBalaye *c, bool a4){ j += "T"; arg1Vu = a1; arg4Vu = a4; c->fraction = e->fraction; return e->touche; }
					void Lier(const void *){ j += "+"; } void Delier(const void *){ j += "-"; }
				};
				auto entite = [](int genre){ Ent e; e.o108 = (uint8)(0x40 | genre); e.o20 = 1; e.o1c = 1; e.vol.o1c = 1; return e; };
				auto mot = [](int piscine, int indice, int suivant){ return (uint32)piscine | (uint32)indice << 4 | (uint32)suivant << 18; };
				Monde m; Ent moi = entite(4), a = entite(1), b = entite(1), c = entite(1);
				moi.oc4 = 1; moi.o28 = 1; a.fraction = 0.6f; b.fraction = 0.25f; c.fraction = 0.25f;
				m.piscines[7][5] = &a; m.piscines[7][6] = &b; m.piscines[2][1] = &c; m.piscines[3][0] = &moi;
				// la liste : le nœud 0 (a) → 3 (b) → 1 (moi) → 2 (c) → fin
				m.noeuds[0] = mot(7, 5, 3); m.noeuds[3] = mot(7, 6, 1); m.noeuds[1] = mot(3, 0, 2); m.noeuds[2] = mot(2, 1, 0x3fff);
				V::ContactBalaye meilleur;
				VERIF(!V::BalayerListe(&moi, 42, (const uint32 *)nullptr, &meilleur, false, m) && m.j.empty());   // liste vide
				VERIF(V::BalayerListe(&moi, 42, &m.noeuds[0], &meilleur, true, m));
				// a touche (0,6 < FLT_MAX : lié au local, puis au meilleur par la copie ; le second lien du meilleur, déjà elle, ne fait
				// rien ; le local défait), b touche (0,25 < 0,6 : a délié du meilleur, b lié), moi passée, c à égalité : lié au local seulement
				VERIF(m.j == "T++-T+-+-T+-" && meilleur.entite == &b && meilleur.fraction == 0.25f && m.arg1Vu == 42 && m.arg4Vu == 1);
				VERIF(a.o10a == 7 && b.o10a == 7 && c.o10a == 7 && moi.o10a == 7 && m.rayonVu == 1.0f);
				m.j.clear(); V::ContactBalaye m2;
				VERIF(!V::BalayerListe(&moi, 42, &m.noeuds[0], &m2, false, m) && m.j.empty());                    // le même code : toutes déjà vues
				auto relance = [&](V::ContactBalaye *best, bool a4 = false){ m.code++; m.j.clear(); return V::BalayerListe(&moi, 42, &m.noeuds[2], best, a4, m); };
				// le rayon : +0x28 nul, la norme de la vitesse (5) fois le pas (2)
				moi.o28 = 0; moi.vitesse[0] = 3.0f; moi.vitesse[1] = 4.0f; { V::ContactBalaye k; VERIF(relance(&k) && m.rayonVu == 11.0f); } moi.o28 = 1;
				// le filtre d'entrée
				{ V::ContactBalaye k; c.o20 = 0; VERIF(!relance(&k)); c.o100 = 1; VERIF(relance(&k)); c.o100 = 0; c.o20 = 1; }
				{ V::ContactBalaye k; c.o1c = 0; VERIF(!relance(&k)); c.o60 = 1; VERIF(relance(&k)); c.o60 = 0; c.o1c = 1; }
				{ V::ContactBalaye k; m.bit = false; VERIF(!relance(&k)); m.bit = true; c.of4 = 1; VERIF(!relance(&k)); c.o100 = 1; VERIF(relance(&k)); c.of4 = 0; c.o100 = 0; }
				// le volume du modèle de collision, puis les sphères
				{ V::ContactBalaye k; c.aVol = false; VERIF(!relance(&k)); c.aVol = true; c.vol.o1c = 0; VERIF(!relance(&k)); c.vol.o1e = 1; VERIF(relance(&k)); }
				{ V::ContactBalaye k; c.vol.o1e = 0; c.vol.o1f = 1; VERIF(relance(&k)); c.vol.o18 = 1; VERIF(!relance(&k)); c.vol.o18 = 0; }
				{ V::ContactBalaye k; m.spheres = false; VERIF(!relance(&k) && m.j.empty()); m.spheres = true; }
				// la méthode +0xa4 rend 0 : rien de lié, rien de touché
				{ V::ContactBalaye k; c.touche = 0; VERIF(!relance(&k) && m.j == "T" && k.entite == nullptr); c.touche = 1; }
				// un projectile qui balaie : le piéton écarté par son filtre, le véhicule par le sien, le modèle serré tourné du même côté
				{ V::ContactBalaye k; c.o108 = 3; VERIF(relance(&k) && m.j == "pT++-"); m.projIgnore = true; V::ContactBalaye k2; VERIF(!relance(&k2) && m.j == "p"); m.projIgnore = false; }
				{ V::ContactBalaye k; c.o108 = 2; VERIF(relance(&k) && m.j == "vT++-"); m.vehIgnore = true; V::ContactBalaye k2; VERIF(!relance(&k2) && m.j == "v"); m.vehIgnore = false; c.o108 = 1; }
				{ V::ContactBalaye k; moi.o10e = 300; c.o10e = 300; VERIF(relance(&k)); m.serre = 300; V::ContactBalaye k2; VERIF(!relance(&k2) && m.j.empty());
				  c.avant[0] = 1; c.avant[1] = 0; V::ContactBalaye k3; VERIF(relance(&k3)); c.o10e = 301; c.avant[0] = 0; c.avant[1] = 1; V::ContactBalaye k4; VERIF(relance(&k4)); m.serre = -1; }
				// un piéton qui balaie : jamais un projectile ; un piéton selon l'octet, arg4 et son filtre ; une entité de genre 2 selon les deux siens
				moi.oc4 = 0; moi.o108 = 3;
				{ V::ContactBalaye k; c.oc4 = 1; VERIF(!relance(&k) && m.j.empty()); c.oc4 = 0; c.o108 = 3; VERIF(relance(&k) && m.j == "PT++-"); }
				{ V::ContactBalaye k; m.sansPietons = true; VERIF(!relance(&k) && m.j.empty()); m.sansPietons = false; VERIF(!relance(&k, true) && m.j.empty());
				  m.ignPieton = true; VERIF(!relance(&k) && m.j == "P"); m.ignPieton = false; }
				{ V::ContactBalaye k; c.o108 = 2; VERIF(relance(&k) && m.j == "GLT++-"); m.ignG2 = true; V::ContactBalaye k2; VERIF(!relance(&k2) && m.j == "G");
				  m.ignG2 = false; m.ignLie = true; VERIF(!relance(&k2) && m.j == "GL"); m.ignLie = false; }
				// une entité de genre 2 qui balaie : jamais un projectile
				moi.o108 = 2; { V::ContactBalaye k; c.o108 = 1; c.oc4 = 1; VERIF(!relance(&k) && m.j.empty()); c.oc4 = 0; VERIF(relance(&k) && m.j == "T++-"); }
				// l'entité qui balaie elle-même
				{ V::ContactBalaye k; m.code++; m.j.clear(); VERIF(!V::BalayerListe(&c, 42, &m.noeuds[2], &k, false, m) && m.j.empty()); }
			}
			{
				// la sonde des entités proches d'un piéton (FUN_0047ab70) sur un monde d'essai
				typedef CSondePieton S;
				struct Ent : V::EntiteBalayee { float fraction = 0.5f; int touche = 1; bool sphere = true; };
				struct Monde {
					std::vector<Ent *> proches; std::string j; bool bit = true; int arg5Vu = -1, arg1Vu = -1; float rayonVu = 0.0f;
					int NombreProches(Ent *){ return (int)proches.size(); }
					Ent *Proche(Ent *, int i){ return proches[i]; }
					bool BitDuModele(Ent *){ return bit; }
					bool Sphere(Ent *e, const float *c, float r){ rayonVu = r; return e->sphere && c[1] == 2; }
					int Tester(Ent *, int a1, Ent *e, V::ContactBalaye *c, bool a5){
						j += "T"; arg1Vu = a1; arg5Vu = a5;
						VERIF(c->entite == nullptr && c->fraction == 3.4028234663852886e+38f && c->point[0] == 0.0f && c->normale[2] == 0.0f);
						c->fraction = e->fraction; return e->touche; }
					void Lier(const void *){ j += "+"; } void Delier(const void *){ j += "-"; }
				};
				auto entite = [](){ Ent e; e.o108 = 1; e.o20 = 1; e.o1c = 1; return e; };
				Monde m; Ent moi = entite(), a = entite(), b = entite(), c = entite(), d = entite();
				a.fraction = 0.6f; b.fraction = 0.25f; c.fraction = 0.25f; d.fraction = 0.1f; d.touche = 0;
				m.proches = {&a, nullptr, &b, &c, &d};
				float centre[3] = {1, 2, 3};
				V::ContactBalaye meilleur; meilleur.fraction = 0.0f; meilleur.point[0] = 9.0f;
				// la fraction du meilleur repart de FLT_MAX ; a (0,6) puis b (0,25) gagnent, c à égalité ne gagne pas, d rend 0 ; le local
				// n'est jamais lié (pas de « + » avant la copie, rien à délier : sa référence reste nulle) ; le point du meilleur, copié
				VERIF(S::SondeProches(&moi, 42, centre, 1.5f, &meilleur, true, m));
				VERIF(m.j == "T+T-+TT" && meilleur.entite == &b && meilleur.fraction == 0.25f && meilleur.point[0] == 0.0f);
				VERIF(m.arg1Vu == 42 && m.arg5Vu == 1 && m.rayonVu == 1.5f && a.o10a == 0 && b.o10a == 0);   // aucun code de balayage
				// rien ne touche : faux, la fraction remise à FLT_MAX quand même
				{ Monde m2; m2.proches = {&d}; V::ContactBalaye k; k.fraction = 0.0f; VERIF(!S::SondeProches(&moi, 1, centre, 1.0f, &k, false, m2) && k.fraction == 3.4028234663852886e+38f && m2.arg5Vu == 0); }
				// le filtre d'entrée, puis la sphère (00465a50)
				auto seul = [&](Ent &e){ Monde m2; m2.proches = {&e}; V::ContactBalaye k; return S::SondeProches(&moi, 1, centre, 1.0f, &k, false, m2); };
				{ Ent e = entite(); VERIF(seul(e)); e.o20 = 0; VERIF(!seul(e)); e.o20 = 1; e.o1c = 0; VERIF(!seul(e)); e.o60 = 1; VERIF(seul(e));
				  e.of4 = 1; VERIF(!seul(e)); e.of4 = 0; e.o100 = 1; e.o1c = 0; e.o60 = 0; VERIF(!seul(e)); e.o60 = 1; e.sphere = false; VERIF(!seul(e)); }
				{ Monde m2; m2.bit = false; m2.proches = {&a}; V::ContactBalaye k; VERIF(!S::SondeProches(&moi, 1, centre, 1.0f, &k, false, m2) && m2.j.empty()); }
				// un contact que la méthode +0xa4 a lié est délié à la fin
				{ struct M2 : Monde { int Tester(Ent *, int, Ent *e, V::ContactBalaye *c, bool){ j += "T"; c->entite = e; c->fraction = 0.9f; return 1; } };
				  M2 m2; m2.proches = {&a}; V::ContactBalaye k; k.fraction = 0.5f;
				  VERIF(S::SondeProches(&moi, 1, centre, 1.0f, &k, false, m2) && m2.j == "T+-" && k.entite == &a); }
				printf("  la sonde des proches (FUN_0047ab70) : le plus proche des quatre à %.2f, le local jamais lié, aucun code de balayage\n", meilleur.fraction);
			}
			{
				// le relevé des entités proches d'un piéton (FUN_0047a890) et la référence (FUN_00478400) sur un monde d'essai
				typedef CSondePieton S;
				struct Ent : V::EntiteBalayee { V::VolumeBalaye vol; bool avecVol = true, recherche = false, effets = true, entre = true, sphere = true; int m78 = 0; uint8 o2c = 1; };
				struct Monde {
					Ent *piscines[2][8] = {}; uint32 noeuds[40] = {}; const uint32 *listes[4] = {}; uint16 code = 7; bool fondu = false, vide = false;
					float pos[3] = {0, 0, 0}; std::string j; float rayonSphere = 0.0f;
					bool Fondu(){ return fondu; } void Position(Ent *, float *o){ o[0] = pos[0]; o[1] = pos[1]; o[2] = pos[2]; }
					void Centre(Ent *, float *o){ o[0] = pos[0]; o[1] = pos[1] + 1.0f; o[2] = pos[2]; } float Rayon(Ent *){ j += "r"; return 1.0f; }
					uint16 Code(){ return code; } void PoserCode(uint16 c){ code = c; } void ViderCodes(){ vide = true; }
					int NombreSecteurs(Ent *){ return 2; }
					const uint32 *Liste(Ent *, int s, int r){ return listes[s * 2 + r]; }
					Ent *Entite(int p, int i){ return piscines[p][i]; } const uint32 *Noeud(uint32 n){ return &noeuds[n]; }
					bool Recherche(Ent *e){ return e->recherche; } const V::VolumeBalaye *Volume(Ent *e){ return e->avecVol ? &e->vol : nullptr; }
					int Methode78(Ent *e){ return e->m78; } bool Effets(Ent *e){ return e->effets; } bool Entre(Ent *e){ return e->entre; }
					uint8 Octet2c(Ent *e){ return e->o2c; }
					bool Sphere(Ent *e, const float *c, float r){ rayonSphere = r; return e->sphere && c[1] == pos[1] + 1.0f; }
					void Lier(const void *){ j += "+"; } void Delier(const void *){ j += "-"; }
				};
				auto mot = [](int piscine, int indice, int suivant){ return (uint32)piscine | (uint32)indice << 4 | (uint32)suivant << 18; };
				auto entite = [](int genre){ Ent e; e.o108 = (uint8)genre; e.vol.o1c = 1; return e; };
				Monde m; Ent moi = entite(3), a = entite(1), b = entite(3), c = entite(1), d = entite(6), e = entite(1);
				// a : le secteur 0, rang 0 ; b et c : rang 1 ; d et e : le secteur 1, rang 0 ; la liste de rang 1 du secteur 1 non lue
				m.piscines[0][1] = &a; m.piscines[0][2] = &b; m.piscines[1][3] = &c; m.piscines[0][4] = &d; m.piscines[1][5] = &e;
				m.noeuds[0] = mot(0, 1, 0x3fff); m.noeuds[1] = mot(0, 2, 2); m.noeuds[2] = mot(1, 3, 0x3fff); m.noeuds[3] = mot(0, 4, 4); m.noeuds[4] = mot(1, 5, 0x3fff);
				m.listes[0] = &m.noeuds[0]; m.listes[1] = &m.noeuds[1]; m.listes[2] = &m.noeuds[3];
				c.recherche = true; d.m78 = 1; d.o2c = 0; e.m78 = 1;
				S::Proches p; p.o15e8[0] = 5.0f; p.o15f8 = true;
				m.pos[0] = 4.0f; m.pos[1] = 0.5f;
				// d² = 1 + 0,25 : relevé ; a, b gardés (genre 1 et 3 avec la méthode +0x78 à 0), c suit un trajet, d de genre 6 sans
				// l'octet +0x2c, e de genre 1 avec la méthode +0x78 à 1, ses effets et son entrée : gardé ; le rayon demandé
				S::ReleverProches(&moi, p, m);
				VERIF(p.o15f4 == 3 && !p.o15f8 && p.o1588[0] == &a && p.o1588[1] == &b && p.o1588[2] == &e && m.j == "r+++" && m.code == 8);
				VERIF(p.o15e8[0] == 4.0f && p.o15e8[1] == 0.5f && m.rayonSphere == 4.0f && a.o10a == 8 && c.o10a == 0 && d.o10a == 8);
				// moins d'un mètre : rien ne change, le code non plus
				m.pos[0] = 4.5f; m.j.clear(); S::ReleverProches(&moi, p, m); VERIF(p.o15f4 == 3 && m.code == 8 && m.j.empty() && p.o15e8[0] == 4.0f);
				// d² = 1 tout juste : relevé ; e n'a plus d'entrée (FUN_0041c3f0) ; a et b à la même place, rien de délié ; l'entrée 2 reste e
				m.pos[0] = 5.0f; e.entre = false; m.j.clear(); S::ReleverProches(&moi, p, m);
				VERIF(p.o15f4 == 2 && p.o1588[1] == &b && p.o1588[2] == &e && m.j == "r" && m.code == 9);
				// les données du modèle : nulles, ou tous les comptes nuls, ou le mot +0x18 ; la sphère (00465a50) ; la méthode +0x78 à 2
				m.pos[0] = 7.0f; a.avecVol = false; b.vol.o1c = 0; e.entre = true; e.vol.o18 = 1; S::ReleverProches(&moi, p, m); VERIF(p.o15f4 == 0);
				m.pos[0] = 9.0f; a.avecVol = true; b.vol.o1f = 1; e.vol.o18 = 0; e.sphere = false; a.m78 = 2; m.j.clear(); S::ReleverProches(&moi, p, m);
				VERIF(p.o15f4 == 1 && p.o1588[0] == &b && m.j == "r-+");
				// une entité déjà vue par ce code est passée ; le code au plafond repart de 1 après FUN_0045d6f0
				m.pos[0] = 11.0f; m.code = 0xffff; b.o10a = 1; S::ReleverProches(&moi, p, m); VERIF(m.vide && m.code == 1 && p.o15f4 == 0);
				// le fondu : +0x15f8 levé, la position à 1000, le tableau intact
				m.fondu = true; p.o15f4 = 1; S::ReleverProches(&moi, p, m); VERIF(p.o15f8 && p.o15e8[0] == 1000.0f && p.o15e8[2] == 1000.0f && p.o15f4 == 1);
				// le plafond de vingt-quatre : la vingt-cinquième lève +0x15f8 et arrête le relevé
				{ struct M4 : Monde { Ent *grand[30]; uint32 n4[30]; Ent *Entite(int, int i){ return grand[i]; } const uint32 *Noeud(uint32 n){ return &n4[n]; } };
				  static Ent beaucoup[30]; M4 m2; S::Proches q;
				  for(int i = 0; i < 30; i++){ beaucoup[i] = entite(1); m2.grand[i] = &beaucoup[i]; m2.n4[i] = mot(0, i, i + 1 < 30 ? i + 1 : 0x3fff); }
				  m2.listes[0] = &m2.n4[0]; m2.pos[0] = 3.0f; S::ReleverProches(&moi, q, m2);
				  VERIF(q.o15f4 == 24 && q.o15f8 && q.o1588[23] == &beaucoup[23] && beaucoup[24].o10a == 8 && beaucoup[25].o10a == 0); }
				printf("  le relevé des proches (FUN_0047a890) : trois des cinq gardées, rien sous un mètre, le fondu, le plafond de vingt-quatre\n");
				// la méthode +0x78 (FUN_0044bea0, FUN_004cf210, FUN_0044cbc0) et les effets d'une fiche (FUN_00512610, FUN_0050ec20)
				VERIF(S::Methode78Entite(1) && !S::Methode78Entite(0) && S::Methode78PropAnim(5) && !S::Methode78PropAnim(0));
				VERIF(S::Methode78Objet(0, 0) == 1 && S::Methode78Objet(1, 0) == 0 && S::Methode78Objet(0, 1) == 0);
				{ struct Effet { uint8 pad[0x10]; uint16 o10; uint8 pad2[0x26]; uint8 o38; uint8 pad3[3]; };
				  static Effet effets[4]; uint8 octets[4] = {0, 0, 0x80, 0};
				  CPool pool; pool.m_entries = (uint8 *)effets; pool.m_flags = octets; pool.m_size = 4; pool.m_entrySize = sizeof(Effet);
				  VERIF(sizeof(Effet) == 0x3c && S::EntreeDuPool(0xffff, pool) == nullptr && S::EntreeDuPool(2, pool) == nullptr && S::EntreeDuPool(3, pool) == &effets[3]);
				  auto entree = [&](uint16 r){ return (const Effet *)S::EntreeDuPool(r, pool); };
				  // la chaîne 0 → 1 → 3 → fin : l'octet +0x38 de 3 ; puis 0 → 1 → 2 (libre) : faux
				  effets[0].o10 = 1; effets[1].o10 = 3; effets[3].o10 = 0xffff; effets[3].o38 = 1;
				  VERIF(S::EffetActif(0, entree) && !S::EffetActif(0xffff, entree));
				  effets[1].o10 = 2; VERIF(!S::EffetActif(0, entree)); effets[0].o38 = 2; VERIF(S::EffetActif(0, entree)); }
			}
			{
				// la sonde des secteurs d'un piéton (FUN_0047af60) sur un monde d'essai
				typedef CSondePieton S;
				struct Ent : V::EntiteBalayee { float fraction = 0.5f; int touche = 1; uint8 o20a = 0; bool m10 = false, recherche = true; };
				struct Monde {
					Ent *piscines[10][8] = {}; uint32 noeuds[16] = {}; const uint32 *listes[2][4] = {}; int secteurs = 2; uint16 code = 5;
					bool hors = false, mort = false, sansPietons = false, bit = true, spheres = true, ballon = false, sansCible = true;
					Ent *ignP = nullptr, *ignProj = nullptr, *ignG2 = nullptr, *ignLie = nullptr, *cible = nullptr;
					std::string j; int arg5Vu = -1;
					bool HorsSecteurs(Ent *){ return hors; } bool Mort(Ent *){ return mort; } uint16 Code(){ return code; }
					int NombreSecteurs(Ent *){ return secteurs; }
					const uint32 *Liste(Ent *, int s, int r){ j += (char)('a' + s * 4 + r); return listes[s][r]; }
					Ent *Entite(int p, int i){ return piscines[p][i]; }
					const uint32 *Noeud(uint32 n){ return &noeuds[n]; }
					bool SansPietons(){ return sansPietons; }
					bool Methode10(Ent *e){ return e->m10; } bool Recherche(Ent *e){ j += "R"; return e->recherche; }
					bool BitDuModele(Ent *){ return bit; }
					bool Spheres(Ent *, const float *c, float r){ return spheres && c[1] == 2 && r == 1.5f; }
					bool IgnorePieton(Ent *, Ent *e){ return e == ignP; } bool ProjectileIgnore(Ent *, Ent *e){ return e == ignProj; }
					bool SansCibleTenue(Ent *){ return sansCible; } Ent *Cible(Ent *){ return cible; }
					bool IgnoreSonGenre2(Ent *, Ent *e){ return e == ignG2; } bool IgnoreGenre2Lie(Ent *, Ent *e){ return e == ignLie; }
					bool BallonActif(){ return ballon; } uint8 Octet20a(Ent *e){ return e->o20a; }
					int Tester(Ent *, int, Ent *e, V::ContactBalaye *c, bool a5){ j += "T"; arg5Vu = a5; c->fraction = e->fraction; return e->touche; }
					void Lier(const void *){ j += "+"; } void Delier(const void *){ j += "-"; }
				};
				auto entite = [](int genre){ Ent e; e.o108 = (uint8)(0x40 | genre); e.o20 = 1; e.o1c = 1; return e; };
				auto mot = [](int piscine, int indice, int suivant){ return (uint32)piscine | (uint32)indice << 4 | (uint32)suivant << 18; };
				Monde m; Ent moi = entite(3), a = entite(1), b = entite(1), c = entite(1);
				a.fraction = 0.6f; b.fraction = 0.25f; c.fraction = 0.25f;
				m.piscines[1][1] = &a; m.piscines[1][2] = &b; m.piscines[1][3] = &c; m.piscines[3][0] = &moi;
				// secteur 0, rang 1 : a → moi ; rang 0 : c (jamais lu) ; secteur 1, rang 3 : b → a (déjà vue)
				m.noeuds[0] = mot(1, 1, 1); m.noeuds[1] = mot(3, 0, 0x3fff); m.noeuds[2] = mot(1, 3, 0x3fff);
				m.noeuds[3] = mot(1, 2, 4); m.noeuds[4] = mot(1, 1, 0x3fff);
				m.listes[0][1] = &m.noeuds[0]; m.listes[0][0] = &m.noeuds[2]; m.listes[1][3] = &m.noeuds[3];
				float centre[3] = {1, 2, 3};
				V::ContactBalaye meilleur; meilleur.fraction = 0.0f;
				VERIF(S::SondeSecteurs(&moi, 7, centre, 1.5f, &meilleur, false, m));
				// les rangs 1, 2, 3 des deux secteurs (b c d, f g h) ; a touche, moi passée, b gagne, a déjà vue ; c au rang 0 jamais vue
				VERIF(m.j == "bT+cdfghT-+" && meilleur.entite == &b && meilleur.fraction == 0.25f && m.arg5Vu == 0);
				VERIF(a.o10a == 5 && b.o10a == 5 && c.o10a == 0 && moi.o10a == 0);
				// +0x1e25 : rien, le meilleur intact
				{ V::ContactBalaye k; k.fraction = 0.1f; m.hors = true; m.j.clear(); VERIF(!S::SondeSecteurs(&moi, 7, centre, 1.5f, &k, false, m) && k.fraction == 0.1f && m.j.empty()); m.hors = false; }
				// une seule entité dans le secteur 0, rang 1 ; le code change à chaque essai
				m.secteurs = 1;
				auto essai = [&](Ent &e, bool a5 = false){ m.piscines[1][4] = &e; m.noeuds[5] = mot(1, 4, 0x3fff); m.listes[0][1] = &m.noeuds[5];
				                                         m.code++; m.j.clear(); V::ContactBalaye k; return S::SondeSecteurs(&moi, 7, centre, 1.5f, &k, a5, m); };
				{ Ent p = entite(3); VERIF(essai(p)); VERIF(!essai(p, true)); m.sansPietons = true; VERIF(!essai(p)); m.sansPietons = false;
				  m.mort = true; VERIF(essai(p)); p.m10 = true; VERIF(essai(p)); m.mort = false; }                    // un piéton : ni +0x10 ni la mort
				{ Ent e = entite(1); e.m10 = true; VERIF(essai(e)); m.mort = true; VERIF(!essai(e) && e.o10a != m.code); m.mort = false; }
				{ Ent e = entite(7); VERIF(!essai(e)); e = entite(1); e.oc4 = 1; VERIF(!essai(e)); }
				{ Ent e = entite(6); VERIF(essai(e) && m.j == "bRT+cd"); e.recherche = false; VERIF(!essai(e) && m.j == "bRcd" && e.o10a != m.code);
				  e.o108 = 4; VERIF(!essai(e)); e.o108 = 2; VERIF(essai(e) && m.j == "bT+cd"); }
				{ Ent e = entite(1); e.o20 = 0; VERIF(!essai(e) && e.o10a == m.code); e.o20 = 1; e.o1c = 0; VERIF(!essai(e)); e.o60 = 1; VERIF(essai(e));
				  e.of4 = 1; VERIF(!essai(e)); e.of4 = 0; m.bit = false; VERIF(!essai(e)); m.bit = true; m.spheres = false; VERIF(!essai(e)); m.spheres = true;
				  m.ignP = &e; VERIF(!essai(e)); m.ignP = nullptr; m.ignProj = &e; VERIF(!essai(e)); m.ignProj = nullptr;
				  m.cible = &e; VERIF(!essai(e)); m.sansCible = false; VERIF(essai(e)); m.sansCible = true; m.cible = nullptr;
				  m.ignG2 = &e; VERIF(!essai(e)); m.ignG2 = nullptr; m.ignLie = &e; VERIF(!essai(e)); m.ignLie = nullptr; }
				{ Ent e = entite(4); e.o20a = 7; VERIF(essai(e)); m.ballon = true; VERIF(!essai(e)); e.o20a = 6; VERIF(essai(e)); e.o108 = 1; e.o20a = 7; VERIF(essai(e)); m.ballon = false; }
				// le non-ordonné prend le meilleur, l'égalité non
				{ Ent e = entite(1); e.fraction = std::nanf(""); VERIF(essai(e)); }
				{ m.piscines[1][4] = &b; m.noeuds[5] = mot(1, 4, 0x3fff); m.code++; V::ContactBalaye k; k.fraction = 0.25f;
				  struct M2 : Monde { int Tester(Ent *, int, Ent *, V::ContactBalaye *c, bool){ c->fraction = 3.4028234663852886e+38f; return 1; } } m2; m2.secteurs = 1;
				  m2.piscines[1][4] = &b; m2.noeuds[0] = mot(1, 4, 0x3fff); m2.listes[0][1] = &m2.noeuds[0]; m2.code = 99;
				  VERIF(!S::SondeSecteurs(&moi, 7, centre, 1.5f, &k, false, m2) && k.entite == nullptr); }               // FLT_MAX contre FLT_MAX : l'égalité
				printf("  la sonde des secteurs (FUN_0047af60) : les listes de rang 1 à 3, le plus proche à %.2f, le non-ordonné pris\n", meilleur.fraction);
			}
			{
				// la sonde d'un piéton (FUN_0047fdb0) : ses deux chemins, sur un monde d'essai
				typedef CSondePieton S;
				struct Ent : V::EntiteBalayee { float fraction = 0.5f; };
				struct Monde {
					std::vector<Ent *> proches; Ent *secteur = nullptr; uint32 noeud = 0; uint16 code = 5; bool vides = false, parListes = false;
					float fr[2][4] = {{0.7f, -1.0f, 0.3f, 0.2f}, {0.9f, 0.4f, -1.0f, -1.0f}};
					std::string j;
					uint16 Code(){ return code; } void PoserCode(uint16 c){ code = c; } void ViderCodes(){ vides = true; }
					bool ParListes(Ent *){ return parListes; }
					int NombreProches(Ent *){ return (int)proches.size(); } Ent *Proche(Ent *, int i){ return proches[i]; }
					bool BitDuModele(Ent *){ return true; } bool Sphere(Ent *, const float *, float){ return true; }
					bool HorsSecteurs(Ent *){ return false; } bool Mort(Ent *){ return false; } int NombreSecteurs(Ent *){ return 2; }
					const uint32 *Liste(Ent *, int s, int r){ j += (char)('a' + s * 4 + r); return (parListes || (s == 0 && r == 1 && secteur)) ? &noeud : nullptr; }
					Ent *Entite(int, int){ return secteur; } const uint32 *Noeud(uint32){ return nullptr; }
					bool SansPietons(){ return false; } bool Methode10(Ent *){ return false; } bool Recherche(Ent *){ return true; }
					bool Spheres(Ent *, const float *, float){ return true; }
					bool IgnorePieton(Ent *, Ent *){ return false; } bool ProjectileIgnore(Ent *, Ent *){ return false; }
					bool SansCibleTenue(Ent *){ return true; } Ent *Cible(Ent *){ return nullptr; }
					bool IgnoreSonGenre2(Ent *, Ent *){ return false; } bool IgnoreGenre2Lie(Ent *, Ent *){ return false; }
					bool BallonActif(){ return false; } uint8 Octet20a(Ent *){ return 0; }
					int Tester(Ent *, int, Ent *e, V::ContactBalaye *c, bool a5){ j += a5 ? "T" : "t"; c->fraction = e->fraction; return 1; }
					bool BalayerListe(Ent *, int, const uint32 *, V::ContactBalaye *c){
						int s = (int)(j.size() > 0 ? j.back() - 'a' : 0) / 4, r = (j.back() - 'a') % 4; j += "B";
						if(fr[s][r] < 0.0f) return false;
						if(fr[s][r] < c->fraction) c->fraction = fr[s][r];
						return true; }
					void Lier(const void *){ j += "+"; } void Delier(const void *){ j += "-"; }
				};
				auto entite = [](int genre){ Ent e; e.o108 = (uint8)(0x40 | genre); e.o20 = 1; e.o1c = 1; return e; };
				Ent moi = entite(3), a = entite(1), b = entite(1); a.fraction = 0.6f; b.fraction = 0.3f;
				float centre[3] = {1, 2, 3};
				// +0x15f8 nul : les proches (a, 0,6) puis les secteurs (b, 0,3, au rang 1 du secteur 0), chacun avec 1 ; le meilleur
				// (0,5 au départ, jamais remis à FLT_MAX) garde 0,3
				{ Monde m; m.proches = {&a}; m.secteur = &b; V::ContactBalaye k; k.fraction = 0.5f;
				  VERIF(S::Sonder(&moi, 7, centre, 1.0f, &k, false, m) && k.fraction == 0.3f && m.code == 6 && !m.vides);
				  VERIF(m.j == "T+bT-+cdfgh+-" && k.entite == &b && b.o10a == 6); }
				// le 5e argument : les secteurs ne sont pas sondés ; 0,6 au-dessus de 0,5 : touché mais pas copié ; le code à 0xffff repart à 1
				{ Monde m; m.proches = {&a}; m.secteur = &b; m.code = 0xffff; V::ContactBalaye k; k.fraction = 0.5f;
				  VERIF(S::Sonder(&moi, 7, centre, 1.0f, &k, true, m) && k.fraction == 0.5f && k.entite == nullptr && m.j == "T+-" && m.code == 1 && m.vides); }
				{ Monde m; V::ContactBalaye k; VERIF(!S::Sonder(&moi, 7, centre, 1.0f, &k, false, m) && m.j == "bcdfgh"); }   // rien
				// +0x15f8 levé : les listes 0 à 3 de chaque secteur (0 et 1 avec le 5e argument), le local remis à FLT_MAX par secteur
				{ Monde m; m.parListes = true; V::ContactBalaye k;
				  VERIF(S::Sonder(&moi, 7, centre, 1.0f, &k, false, m) && m.j == "aBbBcBdBeBfBgBhB" && k.fraction == 0.2f); }
				{ Monde m; m.parListes = true; V::ContactBalaye k; k.fraction = 0.5f;
				  VERIF(S::Sonder(&moi, 7, centre, 1.0f, &k, true, m) && m.j == "aBbBeBfB" && k.fraction == 0.4f); }
				printf("  la sonde d'un piéton (FUN_0047fdb0) : les proches puis les secteurs (0,30), ou les listes 0 à 3 par secteur (0,20)\n");
			}
			{
				// la méthode +0xa4 d'un piéton (0047ef50) : l'entrée, le test général et arg5, sur un monde d'essai
				typedef CContactPieton P;
				struct Ent { uint8 o108 = 1; int32 type = 0; uint32 o13f4 = 0, o46c = 0, o28 = 0, oac = 0; bool m14 = false, m7c = false; };
				struct Monde {
					float mp[16], me[16]; std::string j; bool touche = true, reponse = true, a8 = false, jcp = false, mjb = false;
					uint8 code = 0; float m2c[16], m4c[16]; const float *m2 = nullptr, *m4 = nullptr; float nz = 0.3f; uint8 o0 = 0, o1 = 0, o2 = 1; int finVue = -1;
					Monde(){ for(int i = 0; i < 16; i++){ mp[i] = 0; me[i] = 0; }
					         mp[0] = 0.8f; mp[1] = 0.6f; mp[4] = -0.6f; mp[5] = 0.8f; mp[6] = 0.1f; mp[10] = 1; mp[12] = 5; mp[13] = 6; mp[14] = 7;
					         me[0] = me[5] = me[10] = 1; me[12] = 9; }
					const float *MatricePieton(){ return mp; } const float *MatriceEntite(Ent *){ return me; }
					CCollisionBalayee::SphereCol sph[2] = {}; float nS[3] = {0.6f, 0.0f, -0.8f}, frS = 0.25f, posee[3] = {0, 0, 0}; const float *mcS = nullptr; bool toucheS = true;
					CCollisionBalayee::SphereCol *SpheresCf3128(){ return sph; }
					int TestDeuxSpheres(const float *, const float *mc, const float *m4, const float *m5, bool mjb_, P::Contact *c, bool a8_, bool a9,
					                    bool a10, bool a11, bool a12, uint8 code_, uint8 *oct, bool a15){
						j += "S"; mcS = mc; mjb = mjb_; code = code_;
						VERIF(m4 == m5 && m4[12] == 9.0f && !a8_ && !a9 && !a10 && !a11 && a12 && oct == nullptr && !a15 && c->fraction == 3.4028234663852886e+38f);
						if(!toucheS) return 0;
						for(int i = 0; i < 3; i++) c->normale[i] = nS[i];
						c->fraction = frS; c->entite = this; return 1; }
					void PoserPosition(const float *p){ j += "p"; for(int i = 0; i < 3; i++) posee[i] = p[i]; }
					void OctetVehicule(Ent *){ j += "V"; } bool Methode14(Ent *e){ return e->m14; }
					int TestGeneral(const float *, const float *m2_, bool jcp_, const float *m4_, const float *m5, bool mjb_, P::Contact *c, bool a8_,
					                bool a9, bool a10, bool a11, bool a12, uint8 code_, uint8 *oct, bool a15){
						j += "T"; for(int i = 0; i < 16; i++){ m2c[i] = m2_[i]; m4c[i] = m4_[i]; } m2 = m2c; m4 = m4c; jcp = jcp_; mjb = mjb_; a8 = a8_; code = code_;
						VERIF(m4_ == m5 && !a9 && !a10 && !a11 && a12 && a15 && oct[0] == 0 && oct[2] == 0);
						if(touche){ oct[0] = o0; oct[1] = o1; oct[2] = o2; memcpy(oct + 12, &nz, 4); c->normale[2] = 1.0f; }
						return touche; }
					void PietonTouche(Ent *){ j += "P"; } void Lier(const void *){ j += "+"; } void Delier(const void *){ j += "-"; }
					void Paire(Ent *, P::Contact *c, float a){ j += "A"; VERIF(a == 0.0f && c->entite != nullptr); }
					bool ReponseSuite(Ent *, P::Contact *, const float *){ j += "R"; return reponse; }
					bool EstPieton(const void *){ return false; } void PositionEntite(const void *, float *o){ o[0] = o[1] = o[2] = 0.0f; } bool SauteOuGrimpe(){ return false; }
					float ab[2] = {0, 0}, pP[3] = {0, 0, 0};
					void Methode46b880(P::Contact *, float *, float a, float b, const float *p){ j += "b"; ab[0] = a; ab[1] = b; for(int i = 0; i < 3; i++) pP[i] = p[i]; }
					bool Methode7c(Ent *e){ return e->m7c; } float av[3] = {0.0f, 1.0f, 0.0f}; void Avant(float *o){ for(int i = 0; i < 3; i++) o[i] = av[i]; }
					int vib = -1; void Vibrer(int a, int b, uint32 v, uint32 d){ VERIF(a == 0 && b == 0x4b && d == 1); vib = (int)v; }
					float reels = -1.0f, mat[16] = {}; bool mjbC = false;
					void OctetCf3124(int v){ j += v == 2 ? "F" : v == 0 ? "f" : "?"; } void ReelsCf3124(float r){ reels = r; }
					void Methode4786d0(float *o, const float *v){ float n = std::sqrt(v[0] * v[0] + v[1] * v[1]); o[0] = v[0] / n; o[1] = v[1] / n; o[2] = 0.0f; o[3] = 7.0f; }
					void Test569c70(const float *mt, const float *me_, bool mjb_){ j += "C"; for(int i = 0; i < 16; i++) mat[i] = mt[i]; mjbC = mjb_; VERIF(me_[12] == 9.0f); }
				};
				P::Globales g; g.c2b1a4 = 0.5f;
				float arg1[16] = {};
				auto essai = [&](Monde &m, P::Etat &moi, Ent &e, bool arg5, P::Contact *c = nullptr){ P::Contact k; return P::Tester(moi, g, arg1, &e, c ? c : &k, arg5, m); };
				// un bâtiment (genre 1), un piéton qui n'est pas le joueur : a8, 0xf, la réponse sans la fin ; la matrice redressée
				{ Monde m; P::Etat moi; Ent e; VERIF(essai(m, moi, e, false) == 1 && m.j == "T+Ap" && m.finVue == -1 && moi.o24 == 1 && m.a8 && m.code == 0xf);
				  VERIF(m.m2[8] == 0.0f && m.m2[10] == 1.0f && m.m2[6] == 0.0f && std::fabs(m.m2[4] + 0.6f) < 1e-6f && m.m2[12] == 5 && m.m4[12] == 9);
				  VERIF(!m.jcp && !m.mjb); }
				// le joueur va à la fin (0xc2b10c à 1) ; rien ne touche : la fin seule, 0
				{ Monde m; P::Etat moi; moi.type = 0xd; Ent e; VERIF(essai(m, moi, e, false) == 1 && m.j == "T+ApFCf" && g.c2b10c == 1); g.c2b10c = 0; }
				{ Monde m; m.touche = false; P::Etat moi; Ent e; VERIF(essai(m, moi, e, false) == 0 && m.j == "T" && m.finVue == -1); }
				// le joueur contre un piéton au +0x13f4 nul : le modèle 0xcf3124 des deux côtés quand l'entité est elle aussi le joueur ; pas de a8
				{ Monde m; P::Etat moi; moi.type = 0xd; Ent e; e.o108 = 3; e.type = 0xd;
				  VERIF(essai(m, moi, e, false) == 1 && m.j == "TP+Ap" && m.jcp && m.mjb && !m.a8); }
				{ Monde m; P::Etat moi; moi.type = 0xd; moi.o13f4 = 1; Ent e; e.o108 = 3; e.o13f4 = 1; e.type = 0xd;
				  VERIF(essai(m, moi, e, false) == 1 && !m.jcp && !m.mjb); g.c2b109 = true; VERIF(essai(m, moi, e, false) == 1 && m.jcp && !m.mjb); g.c2b109 = false; }
				// le code 10 : la méthode +0x14 de l'entité et +0x1554 nul ; un véhicule au +0x46c de 1
				{ Monde m; P::Etat moi; Ent e; e.m14 = true; essai(m, moi, e, false); VERIF(m.code == 10); moi.o1554 = 1; essai(m, moi, e, false); VERIF(m.code == 0xf); }
				{ Monde m; P::Etat moi; Ent e; e.o108 = 2; e.o46c = 1; essai(m, moi, e, false); VERIF(m.j == "VT+Ap"); }
				// la référence du contact : déliée puis reprise quand elle change, rien quand c'est déjà l'entité
				{ Monde m; P::Etat moi; Ent e, autre; P::Contact k; k.entite = &autre; essai(m, moi, e, false, &k); VERIF(m.j == "T-+Ap" && k.entite == &e);
				  m.j.clear(); essai(m, moi, e, false, &k); VERIF(m.j == "TAp"); }
				// arg5 : +0x130d sous le seuil 0xc2b1a4 (strictement), +0x130c sans les octets +0 et +1 ; sans l'octet +2, rien
				{ Monde m; P::Etat moi; Ent e; VERIF(essai(m, moi, e, true) == 1 && m.j == "T+A" && moi.o130d && moi.o130c);
				  m.nz = 0.5f; m.o1 = 1; essai(m, moi, e, true); VERIF(!moi.o130d && !moi.o130c);
				  m.nz = 0.2f; m.o1 = 0; m.o2 = 0; essai(m, moi, e, true); VERIF(!moi.o130d && !moi.o130c); }
				// l'octet 0xc2b10b : un piéton ou le genre 7 rendent 0 sans rien tester, les autres passent par l'autre test
				{ Monde m; P::Etat moi; g.c2b10b = true; Ent e; e.o108 = 3; VERIF(essai(m, moi, e, false) == 0 && m.j.empty() && moi.o24 == 1);
				  e.o108 = 7; VERIF(essai(m, moi, e, false) == 0 && m.j.empty()); g.c2b10b = false; }
				// le morceau de l'octet 0xc2b10b : le centre (le point +0x160c par arg1, au z de arg1 moins 0,025), les deux sphères, le piéton
				// reposé à pos − (centre − pos) × ((1 − f) − fraction), la normale gardée puis moyennée, 0xc2b10c pour le joueur
				{ Monde m; P::Etat moi; moi.o160c[0] = 1.0f; moi.o160c[1] = 2.0f; moi.o160c[2] = 1.5f; moi.o1604 = 0.4f; moi.o1608 = 0.3f; moi.o1618 = 0.35f;
				  g.c2b10b = true; g.c2b1a0 = 0.9f; g.c2b10c = 0; Ent e; float a1[16] = {}; a1[0] = a1[5] = a1[10] = 1.0f; a1[12] = 10.0f; a1[13] = 20.0f; a1[14] = 3.0f;
				  P::Contact k; VERIF(P::Tester(moi, g, a1, &e, &k, false, m) == 1 && m.j == "Sp-" && m.code == 0xf && k.entite == nullptr);
				  VERIF(m.mcS[12] == 11.0f && m.mcS[13] == 22.0f && m.mcS[14] == (float)(3.0 - 0.02500000037252903) && m.mcS[10] == 1.0f);
				  VERIF(m.sph[0].centre[2] == 0.4f && m.sph[0].rayon == 0.3f && m.sph[1].centre[2] == 1.5f && m.sph[1].rayon == 0.35f);
				  // t = 1 − 0,25 = 0,75 : 10 − 1 × 0,75, 20 − 2 × 0,75, 3 − (−0,025) × 0,75
				  VERIF(m.posee[0] == 9.25f && m.posee[1] == 18.5f && std::fabs(m.posee[2] - 3.01875f) < 1e-6f && moi.o18a5 && moi.o1898[0] == 0.6f && g.c2b10c == 0);
				  // la seconde fois : la normale moyennée puis normée ; le joueur au +0x131c levé : f = 0,05 et 0xc2b10c à 1, sauf par FUN_00473cc0
				  m.nS[0] = 0.0f; m.nS[2] = 0.8f; moi.type = 0xd; moi.o131c = 1; moi.o1470 = 1; m.j.clear();
				  VERIF(P::Tester(moi, g, a1, &e, &k, false, m) == 1 && std::fabs(moi.o1898[0] - 1.0f) < 1e-6f && moi.o1898[2] == 0.0f && g.c2b10c == 0);
				  VERIF(m.posee[0] == (float)(10.0f - (float)(1.0 * (float)((1.0 - (double)0.05f) - 0.25)))); 
				  moi.o1470 = 0; moi.modele1d0 = 7; g.bf4330 = 7; P::Tester(moi, g, a1, &e, &k, false, m); VERIF(g.c2b10c == 0);
				  g.bf4330 = 8; P::Tester(moi, g, a1, &e, &k, false, m); VERIF(g.c2b10c == 1); g.c2b10c = 0;
				  // une normale trop droite (|z| au seuil) ou rien : 0, le piéton n'est pas reposé
				  m.nS[2] = 0.9f; m.j.clear(); VERIF(P::Tester(moi, g, a1, &e, &k, false, m) == 0 && m.j == "S-");
				  m.toucheS = false; m.j.clear(); VERIF(P::Tester(moi, g, a1, &e, &k, false, m) == 0 && m.j == "S"); g.c2b10b = false; }
				// le contact de côté : une normale presque à plat face à l'avant, le contact +0x1864 pris et lié, +0x13a8 et +0x7c à 1
				{ struct M3 : Monde { int TestGeneral(const float *, const float *, bool, const float *, const float *, bool, P::Contact *c, bool, bool, bool, bool,
				                                       bool, uint8, uint8 *, bool){ j += "T"; c->point[0] = 4.0f; c->normale[0] = 0.1f; c->normale[1] = -0.9f; c->normale[2] = nz; return 1; } };
				  auto cote = [&](M3 &m, P::Etat &moi, Ent &e){ m.j.clear(); P::Contact k; return P::Tester(moi, g, arg1, &e, &k, false, m); };
				  M3 m; m.nz = 0.2f; P::Etat moi; Ent e; cote(m, moi, e);
				  VERIF(moi.o7c == 1 && moi.o13a8 == 1 && moi.c1864.entite == &e && moi.c1864.point[0] == 4.0f && moi.c1864.normale[1] == -0.9f && moi.c1864.normale[2] == 0.2f);
				  VERIF(m.j == "T+A+p" && m.vib == -1);                    // la référence du contact, puis celle de +0x1864
				  // +0x13a8 déjà pris : +0x7c seul ; |n.z| à 0,3 : rien ; l'avant de côté (|H · avant| ≤ 0,707) : rien
				  { P::Etat q; q.o13a8 = 1; cote(m, q, e); VERIF(q.o7c == 1 && q.c1864.entite == nullptr); }
				  { P::Etat q; m.nz = 0.3f; cote(m, q, e); VERIF(q.o7c == 0); m.nz = 0.2f; }
				  { P::Etat q; m.av[0] = 1.0f; m.av[1] = 0.0f; cote(m, q, e); VERIF(q.o7c == 1 && q.o13a8 == 0); m.av[0] = 0.0f; m.av[1] = 1.0f; }
				  // le ballon, la méthode +0x7c, un genre 4 sans +0x28 ni +0xac
				  { P::Etat q; g.ballon = true; cote(m, q, e); VERIF(q.o7c == 0); g.ballon = false; Ent f; f.m7c = true; cote(m, q, f); VERIF(q.o7c == 0);
				    Ent h; h.o108 = 4; cote(m, q, h); VERIF(q.o7c == 0); h.oac = 1; cote(m, q, h); VERIF(q.o13a8 == 1); }
				  // avec +0x1474 : la vitesse doit aller contre le mur (v · H < −0,15) et sa longueur en x, y atteindre 0,16 ; le joueur vibre
				  { P::Etat q; q.o1474 = true; q.vitesse[1] = 0.5f; cote(m, q, e); VERIF(q.o7c == 1 && q.o13a8 == 1 && m.vib == -1); }
				  { P::Etat q; q.o1474 = true; q.vitesse[1] = 0.1f; cote(m, q, e); VERIF(q.o13a8 == 0); }
				  { P::Etat q; q.o1474 = true; q.vitesse[1] = -0.5f; cote(m, q, e); VERIF(q.o13a8 == 0); }
				  { P::Etat q; q.o1474 = true; q.type = 0xd; q.vitesse[1] = 0.5f; q.vitesse[2] = 0.25f; cote(m, q, e);
				    VERIF(q.o13a8 == 1 && m.vib == 62 * 25); }             // (0,25 + 0,0625) × 200 = 62,5 tronqué à 62, fois 0x19
				  { P::Etat q; q.o1474 = true; q.type = 0xd; q.vitesse[0] = 0.8f; cote(m, q, e); VERIF(m.vib == (uint16)(int16)(-128 * 25)); }   // 128 : l'octet signé
				}
				// le déplacement : sans +0x1474, 0047a5b0 seul ; tenu (+0x148c, +0x16c8), le piéton ramené vers arg1 ; sinon 0046b880 et la vitesse
				{ struct M4 : Monde { float fr = 0.5f, pz = 3.0f, n[3] = {0.0f, -1.0f, 0.1f};
				    int TestGeneral(const float *, const float *, bool, const float *, const float *, bool, P::Contact *c, bool, bool, bool, bool,
				                    bool, uint8, uint8 *, bool){ j += "T"; c->fraction = fr; c->point[2] = pz; for(int i = 0; i < 3; i++) c->normale[i] = n[i]; return 1; } };
				  auto dep = [&](M4 &m, P::Etat &moi, Ent &e, const float *a1){ m.j.clear(); P::Contact k; return P::Tester(moi, g, a1, &e, &k, false, m); };
				  float a1[16] = {}; a1[12] = 1.0f; a1[13] = 1.0f; a1[14] = 1.0f;
				  { M4 m; P::Etat q; Ent e; dep(m, q, e, a1); VERIF(m.j == "T+A+p"); }   // le contact de côté pris (+), puis 0047a5b0
				  { M4 m; P::Etat q; Ent e; q.o1474 = true; q.o148c = 1; q.o16c8 = &e; q.position[0] = 3.0f; q.position[1] = 1.0f; q.position[2] = 1.0f; dep(m, q, e, a1);
				    VERIF(m.j == "T+Ap" && std::fabs(m.posee[0] - (1.0f + 2.0f * (float)(0.5 - 0.10000000149011612))) < 1e-6f && m.posee[1] == 1.0f); }
				  { M4 m; m.fr = 0.05f; P::Etat q; Ent e; q.o1474 = true; q.o148c = 1; q.o16c8 = &e; q.position[0] = 3.0f; dep(m, q, e, a1); VERIF(m.posee[0] == 1.0f); }   // r = max(0, −0,05)
				  // pas tenu : 0047a5b0 seulement pour une fraction positive ; P = avant × 1,2 contre la marche, −avant × 1,2 avec elle ; P.z = le point − le piéton
				  { M4 m; P::Etat q; Ent e; q.o1474 = true; q.position[2] = 1.0f; dep(m, q, e, a1);
				    VERIF(m.j == "T+Apb" && m.ab[0] == 0.3499999940395355f && m.ab[1] == 7.0f && m.pP[1] == 1.2f && m.pP[2] == 2.0f); }
				  { M4 m; m.fr = 0.0f; P::Etat q; Ent e; q.o1474 = true; q.vitesse[1] = 0.5f; dep(m, q, e, a1);
				    VERIF(m.j == "T+A+b" && m.pP[1] == (float)(-1.0 * 1.2000000476837158) && m.pP[2] == 3.0f); }
				  // +0x13a8 et la marche lente (≤ 0,19) : 1,1 et 1,0, rien d'autre
				  { M4 m; P::Etat q; Ent e; q.o1474 = true; q.o13a8 = 1; q.vitesse[0] = 0.19f; dep(m, q, e, a1); VERIF(m.ab[0] == 1.100000023841858f && m.ab[1] == 1.0f && q.vitesse[0] == 0.19f); }
				  // la vitesse contre le mur (|n.z| < 0,2, |v|² > 0,0005) : v − 0,3 × borné((−v̂) · n, 0, 0,999) × (vx, vy, 0)
				  { M4 m; P::Etat q; Ent e; q.o1474 = true; q.vitesse[1] = 0.5f; q.vitesse[2] = -0.25f; dep(m, q, e, a1);
				    float sc = (float)(1.0 * 1.0 + 0.0); VERIF(std::fabs(q.vitesse[1] - (0.5f - 0.3f * 0.999f * 0.5f)) < 1e-6f && q.vitesse[2] == -0.25f && q.vitesse[0] == 0.0f && sc == 1.0f); }
				  { M4 m; m.n[2] = 0.2f; P::Etat q; Ent e; q.o1474 = true; q.vitesse[1] = 0.5f; dep(m, q, e, a1); VERIF(q.vitesse[1] == 0.5f); }
				  { M4 m; P::Etat q; Ent e; q.o1474 = true; q.vitesse[1] = -0.5f; dep(m, q, e, a1); VERIF(q.vitesse[1] == -0.5f); }   // en s'éloignant : borné à 0
				}
				// la normale gardée +0x188c (moyennée et normée la seconde fois) et les compteurs du joueur 0xc2b10c, 0xc2b114
				{ P::Etat q; float n1[3] = {1.0f, 0.0f, 0.0f}, n2[3] = {0.0f, 1.0f, 0.0f}; g.c2b10c = 0;
				  VERIF(!P::NormaleEtCompteurs(q, g, n1) && q.o18a4 && q.o188c[0] == 1.0f && g.c2b10c == 0);
				  VERIF(!P::NormaleEtCompteurs(q, g, n2) && std::fabs(q.o188c[0] - 0.70710677f) < 1e-6f && std::fabs(q.o188c[1] - 0.70710677f) < 1e-6f);
				  q.type = 0xd; g.c2b1a0 = 0.5f; g.c2b114 = 0;
				  VERIF(P::NormaleEtCompteurs(q, g, n1) && g.c2b10c == 1 && g.c2b114 == 1);          // n.z = 0 sous 0,5 : le compteur monte
				  float n3[3] = {0.0f, 0.0f, 0.5f}; VERIF(P::NormaleEtCompteurs(q, g, n3) && g.c2b114 == 1);   // au seuil : non
				  g.c2b114 = 0xfffffffeu; VERIF(P::NormaleEtCompteurs(q, g, n1) && g.c2b114 == 1);        // 0xffffffff revient à 1
				  g.c2b10c = 0; g.c2b109 = true; VERIF(P::NormaleEtCompteurs(q, g, n1) && g.c2b10c == 0); g.c2b109 = false;
				  q.o1470 = 1; VERIF(P::NormaleEtCompteurs(q, g, n1) && g.c2b10c == 0); g.c2b1a0 = 0.0f; }
				// la fin du joueur : l'octet +0x20 du modèle 0xcf3124 à 2 puis 0, le réel du rang de la sphère, la matrice droite, avant, haut, arg1
				{ g.cf3110 = 0.1f; g.cf310c = 0.2f; g.cf311c = 0.35f; g.c2b10c = 1;
				  struct M5 : Monde { uint32 rang = 1; int TestGeneral(const float *, const float *, bool, const float *, const float *, bool, P::Contact *c, bool, bool, bool, bool,
				                    bool, uint8, uint8 *, bool){ j += "T"; c->o1c = rang; return touche; } };
				  float a1[16] = {}; a1[12] = 4.0f; a1[13] = 5.0f; a1[14] = 6.0f; a1[15] = 1.0f;
				  auto fin = [&](M5 &m, P::Etat &q, Ent &e, bool a5 = false){ m.j.clear(); P::Contact k; return P::Tester(q, g, a1, &e, &k, a5, m); };
				  { M5 m; P::Etat q; q.type = 0xd; q.vitesse[1] = 2.0f; Ent e; fin(m, q, e);
				    VERIF(m.j == "T+ApFCf" && m.reels == 0.1f && m.mat[4] == 0.0f && m.mat[5] == 1.0f && m.mat[0] == 1.0f && m.mat[1] == 0.0f && m.mat[10] == 1.0f);
				    VERIF(m.mat[7] == 7.0f && m.mat[12] == 4.0f && m.mat[14] == 6.0f && m.mat[15] == 1.0f && !m.mjbC);
				    m.rang = 2; fin(m, q, e); VERIF(m.reels == 0.2f); m.rang = 5; fin(m, q, e); VERIF(m.reels == 0.35f);
				    m.touche = false; m.reels = -1.0f; fin(m, q, e); VERIF(m.j == "TFCf" && m.reels == -1.0f); m.touche = true;
				    fin(m, q, e, true); VERIF(m.j == "T+A"); }                                      // arg5 : rien
				  { M5 m; P::Etat q; q.type = 0xd; q.vitesse[1] = 2.0f; Ent e; e.o108 = 2; fin(m, q, e); VERIF(m.j == "T+Ap"); e.o108 = 7; fin(m, q, e); VERIF(m.j == "T+Ap"); }
				  { M5 m; m.touche = false; P::Etat q; q.type = 0xd; q.vitesse[1] = 2.0f; Ent e; g.c2b10c = 0; fin(m, q, e); VERIF(m.j == "T");
				    g.c2b10c = 1; q.o1470 = 1; fin(m, q, e); VERIF(m.j == "T"); q.o1470 = 0; q.type = 0; fin(m, q, e); VERIF(m.j == "T"); }
				  g.c2b10c = 0; }
				// FUN_0047a5b0 : le piéton reposé à P − n (n · D(1 − f)) + 0,02 n ; écarté d'un piéton proche (+0x1318) ; le z de arg1 pour le joueur
				{ struct M6 { std::string j; bool pieton = false, saute = false; float q[3] = {0, 0, 0}, posee[3] = {0, 0, 0};
				    bool EstPieton(const void *){ return pieton; } void PositionEntite(const void *, float *o){ for(int i = 0; i < 3; i++) o[i] = q[i]; }
				    bool SauteOuGrimpe(){ j += "s"; return saute; } void PoserPosition(const float *p){ j += "p"; for(int i = 0; i < 3; i++) posee[i] = p[i]; } };
				  float a1[16] = {}; a1[12] = 0.0f; a1[13] = 0.0f; a1[14] = 1.0f;
				  P::Contact k; k.fraction = 0.505f; k.normale[0] = -1.0f; int autre = 0; k.entite = &autre;
				  { M6 m; P::Etat q; q.position[0] = 2.0f; q.position[1] = 1.0f; q.position[2] = 1.0f; P::Repousser(q, g, &k, a1, m);
				    // D = (2, 1, 0), f = 0,5, D(1 − f) = (1, 0,5, 0) : x = 2 − 1 − 0,02, y = 1, z = 1
				    VERIF(m.j == "p" && std::fabs(m.posee[0] - 0.98f) < 1e-5f && std::fabs(m.posee[1] - 1.0f) < 1e-6f && m.posee[2] == 1.0f && g.c2b118 == nullptr); }
				  { M6 m; m.pieton = true; m.q[0] = 2.0f; m.q[1] = 1.2f; P::Etat q; q.o1318 = 1; q.position[0] = 2.0f; q.position[1] = 1.0f; q.position[2] = 1.0f;
				    g.cf311c = 0.35f; P::Repousser(q, g, &k, a1, m);
				    // W = (0, −0,2, 0), sous 0,75 × 0,35 : D.y += 0,25 × 0,35 × (−1), tout D s’en trouve décalé
				    VERIF(g.c2b118 == &autre && std::fabs(m.posee[1] - (1.0f - 0.0875f)) < 1e-5f);
				    g.c2b118 = nullptr; m.q[1] = 1.3f; P::Repousser(q, g, &k, a1, m); VERIF(g.c2b118 == nullptr); g.a339c8 = 0; m.q[1] = 1.2f; P::Repousser(q, g, &k, a1, m); VERIF(g.c2b118 == nullptr); g.a339c8 = 1; }
				  { M6 m; P::Etat q; q.type = 0xd; q.position[2] = 3.0f; k.normale[0] = 0.0f; k.normale[2] = 0.3f; g.c2b109 = true; g.c2b1a4 = 0.5f; P::Repousser(q, g, &k, a1, m);
				    VERIF(m.j == "sp" && m.posee[2] == 1.0f); m.saute = true; P::Repousser(q, g, &k, a1, m); VERIF(m.posee[2] != 1.0f); g.c2b109 = false; g.c2b1a4 = 0.5f; }
				  g.cf311c = 0.35f; }
				printf("  la méthode +0xa4 d'un piéton (0047ef50) : l'entrée, le test général, la référence, arg5 (+0x130c, +0x130d), l'octet 0xc2b10b (le piéton reposé), le contact de côté +0x1864, le déplacement, la normale +0x188c et les compteurs, la fin du joueur, le piéton reposé (FUN_0047a5b0)\n");
			}
			{
				// la matrice d'un placement : FUN_00412ad0, FUN_0046db50, FUN_0046dbd0
				typedef CPlacementMatrice M;
				float m[16]; for(float &x : m) x = 9.0f;
				M::TournerZ(m, 0.0f);
				VERIF(m[0] == 1.0f && m[1] == 0.0f && m[4] == -0.0f && m[5] == 1.0f && m[10] == 1.0f && m[8] == 0.0f && m[12] == 9.0f && m[3] == 9.0f);
				const float pl[4] = {1.0f, 2.0f, 3.0f, 1.5707963267948966f};
				M::Matrice(pl, m);
				VERIF(fabsf(m[0]) < 1e-6f && m[1] == 1.0f && m[4] == -1.0f && fabsf(m[5]) < 1e-6f && m[12] == 1.0f && m[13] == 2.0f && m[14] == 3.0f && m[15] == 9.0f);
				float g[16] = {}, propre[16] = {}; propre[12] = 7.0f;
				VERIF(M::MatriceEntite(propre, pl, g) == propre && g[12] == 0.0f && M::MatriceEntite(nullptr, pl, g) == g && g[13] == 2.0f && g[1] == 1.0f);
				printf("  la matrice d'un placement (FUN_0046db50 par FUN_00412ad0) et celle d'une entité (FUN_0046dbd0)\n");
			}
			{
				// les modèles 0xcf3124, 0xcf3128 et 0xcf312c de CTempColModels::Initialise (005712f0)
				typedef CModelesTemporaires T;
				T::Reels r; T::Joueur j; T::Deux d; T::Trois t;
				memset(&j, 0x55, sizeof j); memset(&d, 0x55, sizeof d); memset(&t, 0x55, sizeof t);
				T::PoserCf3124(&j, r); T::PoserCf3128(&d, r); T::PoserCf312c(&t, r);
				VERIF(sizeof(T::Sphere) == 0x14 && sizeof(T::Ligne) == 0x20);   // le modèle et ses données portent des pointeurs : leur taille dépend de l'hôte
				VERIF(r.cf311c == 0.35f && r.cf3110 == 0.95f && r.cf310c == 1.55f && r.cf3118 == 0.54f);
				for(const T::Modele *m : {&j.m, &d.m, &t.m})
					VERIF(m->centre[2] == 1.0f && m->centre[0] == 0.0f && m->rayon == 1.0f && m->min[0] == -0.35f && m->min[2] == 0.0f &&
					      m->max[1] == 0.35f && m->max[2] == 1.9f && m->o30 == 0 && m->o32 == 0 && m->o34 == 0 && m->o3c == 0);
				VERIF(j.m.donnees == &j.d && j.d.nSpheres == 4 && j.d.spheres == j.s && j.d.lignes == j.l && j.d.nLignes == 0 && j.d.nTriangles == 0 && j.d.nBoites == 0);
				VERIF(j.s[0].centre[2] == 0.35f && j.s[1].centre[2] == 0.95f && j.s[2].centre[2] == 1.55f && j.s[3].centre[2] == 1.1f);
				VERIF(j.s[0].rayon == 0.35f && j.s[3].rayon == 0.54f && j.s[2].surface == 0x1a && j.s[2].o11 == 0);
				VERIF(j.l[0].a[2] == 0.95f && j.l[0].b[0] == -0.707f && j.l[0].b[1] == 0.707f && j.l[0].b[2] == 0.95f && j.l[1].b[0] == 0.707f);
				VERIF(d.d.nSpheres == 2 && d.d.lignes == nullptr && d.s[0].centre[2] == 0.95f && d.s[1].centre[2] == 1.55f && d.s[1].rayon == 0.35f);
				VERIF(t.d.nSpheres == 3 && t.s[0].centre[2] == 0.35f && t.s[2].centre[2] == 1.55f && t.d.spheres == t.s);
				printf("  les modèles du joueur (0xcf3124 : 4 sphères, 2 lignes), 0xcf3128 et des piétons (0xcf312c) : englobante (0, 0, 1) de rayon 1, boîte de 0 à %.2f\n", j.m.max[2]);
			}
			{
				// la poussée d'un CPhysical par un contact (FUN_0046b880), la force (FUN_0046a690) et le couple (FUN_0046a800)
				typedef CPousseePhysique Q;
				struct M { bool m14 = false, c1ae76 = false; float mat[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
				  bool Methode14(){ return m14; } const float *Matrice(){ return mat; } };
				auto etat = [](){ Q::Etat s; s.vitesse[0] = 1.0f; s.masse = 2.0f; s.inertie = 4.0f; s.elasticite = 0.5f; s.o108 = 1; return s; };
				CVolProjectile::ContactBalaye k; k.point[0] = 1.0f; k.point[1] = 1.0f; k.normale[0] = -1.0f;
				// r = (1, 1, 0), v = −1, c = r × n = (0, 0, 1) : Me = 1 / (1/2 + 1/4), J = 1,5 × 4/3 = 2 ; F = (−2, 0, 0) × 0,5 → la vitesse
				// perd 0,5 ; le couple prend x et y de F × b = 2 : t = (1, 1, 0) × (−2, 0, 0) = (0, 0, 2), sur l'inertie 4.
				{ M m; Q::Etat s = etat(); float J = 0.0f; VERIF(Q::Pousser(s, &k, &J, 0.5f, 2.0f, (const float *)nullptr, m));
				  VERIF(J == 2.0f && s.vitesse[0] == 0.5f && s.vitesse[1] == 0.0f && s.rotation[0] == 0.0f && s.rotation[1] == 0.0f && s.rotation[2] == 0.5f); }
				// le centre de masse en (0, 1, 0) : d = r − C = (1, 0, 0), plus de couple ; la force inchangée
				{ M m; Q::Etat s = etat(); s.centre[1] = 1.0f; float J = 0.0f; VERIF(Q::Pousser(s, &k, &J, 0.5f, 2.0f, (const float *)nullptr, m));
				  VERIF(J == 2.0f && s.vitesse[0] == 0.5f && s.rotation[2] == 0.0f); }
				// avec P = (0, 1, 0) : r = (1, 0, 0), L = 0, Me = 2, J = 3
				{ M m; Q::Etat s = etat(); float J = 0.0f; const float P[3] = {0.0f, 1.0f, 0.0f}; VERIF(Q::Pousser(s, &k, &J, 0.5f, 2.0f, P, m));
				  VERIF(J == 3.0f && s.vitesse[0] == 0.25f && s.rotation[2] == 0.0f); }
				// le point s'éloigne (v = 1) : faux, rien d'écrit
				{ M m; Q::Etat s = etat(); s.vitesse[0] = -1.0f; float J = 7.0f; VERIF(!Q::Pousser(s, &k, &J, 0.5f, 2.0f, (const float *)nullptr, m));
				  VERIF(J == 7.0f && s.vitesse[0] == -1.0f && s.rotation[2] == 0.0f); }
				// le bit 2 de +0x1bc : l'impulsion seule ; l'octet 0xc1ae76 : la force sans le couple
				{ M m; Q::Etat s = etat(); s.o1bc = 4; float J = 0.0f; VERIF(Q::Pousser(s, &k, &J, 0.5f, 2.0f, (const float *)nullptr, m));
				  VERIF(J == 2.0f && s.vitesse[0] == 1.0f && s.rotation[2] == 0.0f); }
				{ M m; m.c1ae76 = true; Q::Etat s = etat(); float J = 0.0f; VERIF(Q::Pousser(s, &k, &J, 0.5f, 2.0f, (const float *)nullptr, m));
				  VERIF(J == 2.0f && s.vitesse[0] == 0.5f && s.rotation[2] == 0.0f); }
				// le genre 2 et nz = 0,6 (sous 0,7) : F.z × 0,3 ; le genre 1 non. r = 0, J = −1,5 × (−1,4) × 2 = 4,2, F.z = 2,52
				{ CVolProjectile::ContactBalaye c; c.normale[0] = -0.8f; c.normale[2] = 0.6f;
				  M m; Q::Etat s = etat(); s.vitesse[2] = -1.0f; float J = 0.0f; VERIF(Q::Pousser(s, &c, &J, 1.0f, 1.0f, (const float *)nullptr, m));
				  VERIF(fabsf(J - 4.2f) < 1e-5f && fabsf(s.vitesse[2] - 0.26f) < 1e-5f);
				  s = etat(); s.vitesse[2] = -1.0f; s.o108 = 2; VERIF(Q::Pousser(s, &c, &J, 1.0f, 1.0f, (const float *)nullptr, m));
				  VERIF(fabsf(s.vitesse[2] - (-1.0f + 0.378f)) < 1e-5f); }
				// la méthode +0x14 vraie : le centre perd x × 0 et y × 0, il ne bouge pas
				{ M m; m.m14 = true; Q::Etat s = etat(); s.centre[0] = 0.1f; s.centre[1] = 0.2f; s.centre[2] = 0.3f; float f[3] = {-1.0f, 0.02f, 0.0f};
				  Q::Force(s, f, m); VERIF(s.vitesse[0] == 0.5f && s.vitesse[1] == 0.01f && s.centre[0] == 0.1f && s.centre[1] == 0.2f && s.centre[2] == 0.3f); }
				printf("  la poussée d'un CPhysical par un contact (FUN_0046b880) : l'impulsion, la force (FUN_0046a690), le couple (FUN_0046a800)\n");
			}
			{
				// un piéton touché par un autre (FUN_0047c980) : les drapeaux, 004853e0, le ballon, le stimulus, la bousculade (FUN_0047c6d0), l'événement, le cri
				typedef CPietonTouche T;
				struct M { std::string j; bool r48 = false, r4748 = false, chien = false, r4853 = false, ballon = false, r485 = false;
				  int stim = 0; const void *ex = nullptr, *ey = nullptr; std::string nom, joue, nom3c; const float *pos = nullptr; float R[3] = {0, 0, 0};
				  bool Composant48f9f0(const void *){ j += "a"; return r48; } bool Methode4748e0(const void *){ j += "b"; return r4748; }
				  bool Chien(const void *){ j += "c"; return chien; } bool Methode4853e0(const void *){ j += "d"; return r4853; }
				  bool Ballon(){ j += "B"; return ballon; } int Stimulus(const void *, int t, int n){ j += "s"; return t == 0x12 && n == -1 ? stim : 9; }
				  void CreerStimulus(int t, const void *, const void *, int z, float u, float v){ j += (t == 0x12 && z == 0 && u == -1.0f && v == -1.0f) ? "S" : "?"; }
				  bool Methode485440(const void *, const void *){ j += "x"; return r485; } bool Joue(const void *, const char *n){ j += n[0]; return joue == n; }
				  void Methode3c(const void *, const char *n, const float *r){ j += "3"; nom3c = n; for(int k = 0; k < 3; k++) R[k] = r[k]; }
				  void Methode4950d0(const void *, const void *){ j += "W"; }
				  void Evenement(const void *x, const void *y){ j += "E"; ex = x; ey = y; }
				  uint32 Son(const char *n){ j += "V"; nom = n; return 77; } void Jouer(uint32 s, const float *p){ j += s == 77 ? "J" : "?"; pos = p; } };
				int x1 = 0, x2 = 0;
				T::Globales g; g.bf42dc = 50; g.bf42d8 = 60;
				T::Pieton moi, o; moi.id = &x1; o.id = &x2; moi.o14d0 = o.o14d0 = 1; moi.modele = 10; o.modele = 11; moi.position[0] = 1.0f; o.position[0] = 2.0f;
				{ M m; T::Toucher(moi, (const T::Pieton *)nullptr, g, m); VERIF(m.j.empty()); }
				{ M m; T::Toucher(moi, &o, g, m); VERIF(m.j == "abccxBxB"); }                  // A sans drapeau : la suite ; ni l'un ni l'autre n'est le joueur
				{ M m; T::Pieton p = o; p.o14d0 = 0; T::Toucher(moi, &p, g, m); VERIF(m.j == "abccdB"); }   // sans A : 004853e0 puis le ballon
				{ M m; m.r4853 = true; T::Pieton p = o; p.o14d0 = 0; T::Toucher(moi, &p, g, m); VERIF(m.j == "abccdxBxB"); }
				{ M m; T::Pieton p = o; p.modele = 50; T::Toucher(moi, &p, g, m); VERIF(m.j == "abdB"); }   // le rat : pas de test du chien
				{ M m; T::Pieton p = o; p.o1348 = 1; m.ballon = true; T::Toucher(moi, &p, g, m); VERIF(m.j == "abccdBxBxB"); }
				{ M m; T::Pieton p = o; p.type = 3; p.o1570 = 2; T::Toucher(moi, &p, g, m); VERIF(m.j == "abccdB"); }   // g
				{ M m; T::Pieton p = o; p.type = 0xd; p.o1570 = 2; T::Toucher(moi, &p, g, m); VERIF(m.j == "abccxBxB"); }   // le joueur : pas g ; moi derrière lui
				{ M m; T::Pieton p = o, q = moi; p.o153c = q.o153c = 1; m.ballon = true; T::Toucher(q, &p, g, m); VERIF(m.j == "abccBxBxB"); }   // k : le ballon seul
				{ M m; T::Globales h = g; h.c2c1a0 = true; T::Toucher(moi, &o, h, m); VERIF(m.j == "abccsSxBxB"); m.j.clear(); m.stim = 1; T::Toucher(moi, &o, h, m); VERIF(m.j == "abccsxBxB"); }
				// moi est le joueur, o devant lui à 1 m, la vitesse +0x1720 de 0,5 : BUMPSHOVE, cri et A ; R = o − (moi + avant × 1 × 0,4)
				T::Pieton j = moi; j.type = 0xd; j.avant[0] = 1.0f; j.avant[1] = 0.0f; j.o1720[0] = 0.5f;
				{ M m; T::Toucher(j, &o, g, m); VERIF(m.j == "abccxBHO3WxBEVJ" && m.nom3c == "BUMPSHOVE" && fabsf(m.R[0] - 0.6f) < 1e-6f && m.R[1] == 0.0f && m.R[2] == 0.0f
				  && m.ex == &x2 && m.ey == &x1 && m.nom == "MaleHitVox" && m.pos == o.position); }
				{ M m; T::Pieton p = o; p.fiche50 = 1; T::Toucher(j, &p, g, m); VERIF(m.nom == "FemaleHitVox"); }
				{ M m; T::Pieton p = o; p.type = 0xd; T::Toucher(j, &p, g, m); VERIF(m.ex == &x1 && m.ey == &x2 && m.pos == j.position); }
				{ M m; T::Pieton q = j; q.o1720[0] = 0.25f; T::Toucher(q, &o, g, m); VERIF(m.j == "abccxBHO3xB" && m.nom3c == "SLIGHTBUMP"); }   // entre 0,2 et 0,28
				{ M m; T::Pieton q = j; q.o1720[0] = 0.15f; T::Toucher(q, &o, g, m); VERIF(m.j == "abccxBHOxB"); }                             // sous 0,2
				{ M m; m.joue = "HitTree"; T::Toucher(j, &o, g, m); VERIF(m.j == "abccxBHxB"); m.j.clear(); m.joue = "Offense"; T::Toucher(j, &o, g, m); VERIF(m.j == "abccxBHOxB"); }
				{ M m; T::Pieton q = j; q.avant[0] = -1.0f; T::Toucher(q, &o, g, m); VERIF(m.j == "abccxBxB"); }                                // o derrière
				{ M m; T::Pieton q = j; q.o1474 = true; q.vitesse[0] = 0.07f; T::Toucher(q, &o, g, m); VERIF(m.nom3c == "SLIGHTBUMP");          // +0x1474 : 0,06 et 0,09
				  m.nom3c.clear(); q.vitesse[0] = 0.1f; T::Toucher(q, &o, g, m); VERIF(m.nom3c == "BUMPSHOVE"); }
				{ M m; m.r485 = true; T::Pieton q = j; q.o1720[0] = 0.08f; T::Toucher(q, &o, g, m); VERIF(m.j == "abccxHOx");                   // 00485440 : 0,1 et 0,1
				  m.j.clear(); q.o1720[0] = 0.12f; T::Toucher(q, &o, g, m); VERIF(m.j == "abccxHO3WxEVJ"); }
				printf("  un piéton touché par un autre (FUN_0047c980) : les drapeaux, 004853e0, le ballon, le stimulus 0x12, la bousculade du joueur (FUN_0047c6d0 : BUMPSHOVE, SLIGHTBUMP), l'événement, le cri\n");
			}
			{
				// la vibration d'une manette (FUN_00738530) : l'index du joueur, FUN_0050b5b0, les octets qui l'empêchent, 0050b5c0
				struct M { CManette p[3]; std::string j; int i = -1; uint32 a = 0, b = 0, c = 0;
				  const CManette &Manette(int k){ j += "m"; return p[k]; } void Secouer(int k, uint16 x, uint8 y, uint8 z){ j += "S"; i = k; a = x; b = y; c = z; } };
				CManette::GlobalesVibration g; g.index0 = 2; g.index1 = 0;
				{ M m; m.p[2].o8ba = 1; CManette::Vibrer(0, 0x4b, 0x5dc, 1, g, m); VERIF(m.j == "mS" && m.i == 2 && m.a == 0x4b && m.b == 0xdc && m.c == 1); }   // l'octet bas du mot
				{ M m; m.p[0].o8ba = 1; CManette::Vibrer(1, 1, 2, 3, g, m); VERIF(m.j == "mS" && m.i == 0); m.j.clear(); m.p[1].o8ba = 1; CManette::Vibrer(1, 1, 2, 3, g, m); VERIF(m.i == 0); }
				{ M m; m.p[1].o8ba = 1; CManette::Vibrer(1, 1, 2, 3, g, m); VERIF(m.j == "m"); CManette::Vibrer(2, 1, 2, 3, g, m); VERIF(m.j == "mm"); }   // 2 : l'index lui-même
				{ M m; m.p[2].o8ba = 1; CManette::GlobalesVibration h = g; h.c18700 = false; CManette::Vibrer(0, 1, 2, 3, h, m); VERIF(m.j == "m");
				  h = g; h.o85d = true; CManette::Vibrer(0, 1, 2, 3, h, m); h = g; h.c1a998 = true; CManette::Vibrer(0, 1, 2, 3, h, m);
				  h = g; h.c1a999 = true; CManette::Vibrer(0, 1, 2, 3, h, m); h = g; h.c1a99a = true; CManette::Vibrer(0, 1, 2, 3, h, m); VERIF(m.j == "mmmmm"); }
				printf("  la vibration d'une manette (FUN_00738530) : l'index du joueur, FUN_0050b5b0, les octets 0xc18700, +0x85d, 0xc1a998 à 0xc1a99a\n");
			}
			{
				// le vecteur normé (FUN_00429350, FUN_004786d0) ; les places d'un véhicule (FUN_004ce410) et ses sphères (FUN_004c0d70)
				typedef CContactPieton P;
				{ float v[3] = {3.0f, 0.0f, 4.0f}; VERIF(P::Normer(v) == 5.0f && v[0] == 0.6f && v[1] == 0.0f && v[2] == 0.8f); }
				{ float v[3] = {0.0f, 0.0f, 0.0f}; VERIF(P::Normer(v) == 0.0f && v[0] == 0.0f && v[1] == 0.0f && v[2] == 0.0f); }
				{ const float v[3] = {0.0f, -2.0f, 0.0f}; float o[4] = {9, 9, 9, 7}; VERIF(P::Normee(o, v) == o && o[0] == 0.0f && o[1] == -1.0f && o[2] == 0.0f && o[3] == 7.0f && v[1] == -2.0f); }
				P::PlacesVehicule pv; pv.places[0].oc = 0x1234; pv.places[3].o0 = 1; pv.places[3].oc = 0x55;
				VERIF(P::Place(pv, 0) == 0 && P::Place(pv, 3) == 0x55 && P::Place(pv, 4) == 0 && P::Place(pv, 0xffffffffu) == 0 && P::SpheresVehicule(pv) == 5);
				pv.places[0].o0 = 1; VERIF(P::Place(pv, 0) == 0x1234 && P::SpheresVehicule(pv) == 8);
				pv.places[0].oc = 0; VERIF(P::SpheresVehicule(pv) == 5);   // occupée, mais le mot +0xc nul
				printf("  le vecteur normé (FUN_00429350, FUN_004786d0), les places d'un véhicule (FUN_004ce410) et ses sphères (FUN_004c0d70)\n");
			}
			{
				// le lancer sur une liste de secteur (FUN_00563aa0) sur un monde d'essai
				struct Ent : V::EntiteBalayee { uint32 oa4 = 0; float d = 5.0f; bool touche = true; uint8 surface = 0; const void *lie = nullptr; };
				struct Lancer {
					const void *o0 = nullptr; float o4[3] = {1, 2, 3}, o10[3] = {0, 1, 0}, o1c = 30.0f; uint32 o20 = 0x15;
					float o24 = 0, o28 = 0, o2c = 0, o30 = 1;
					V::ContactBalaye *o34 = nullptr; uint32 o38 = 0; float o3c = 3.4028234663852886e+38f; uint8 o41 = 0, o42 = 0; bool o44 = false;
				};
				struct Monde {
					Ent *piscines[10][8] = {}; uint32 noeuds[8] = {}; uint16 code = 9;
					bool bit = true, spheres = true, filtre = false, ignore = false, rat = false, chien = false;
					std::string j; float rayonVu = 0.0f, longueurVue = 0.0f; uint32 drapeauxVus = 0; int a9 = 0, a10 = 0; bool departVu = false;
					uint16 Code(){ return code; }
					Ent *Entite(int p, int i){ return piscines[p][i]; }
					const uint32 *Noeud(uint32 n){ return &noeuds[n]; }
					bool BitDuModele(Ent *){ return bit; }
					bool Filtre(Lancer *, Ent *){ j += "F"; return filtre; }
					bool Spheres(Ent *, const float *c, float r){ rayonVu = r; return spheres && c[0] == 1 && c[2] == 3; }
					bool ProjectileIgnore(Ent *, const void *){ j += "p"; return ignore; }
					bool Rat(Ent *){ return rat; }
					bool Chien(Ent *){ return chien; }
					int ModelePieton(Ent *){ j += "6"; return 6; }
					int Modele(Ent *){ j += "m"; return 1; }
					Ent *Matrice(Ent *e){ return e; }
					bool Tester(const float *o4, const float *o10, float o1c, Ent *e, int, V::ContactBalaye *c, float *d, uint32 dr, int x9, int x10){
						j += "T"; departVu = o4[1] == 2 && o10[1] == 1; longueurVue = o1c; drapeauxVus = dr; a9 = x9; a10 = x10;
						*d = e->d; c->o22 = e->surface; c->entite = e->lie; return e->touche;
					}
					void Lier(const void *){ j += "+"; } void Delier(const void *){ j += "-"; }
					// pour FUN_00563f30 : les secteurs demandés, une seule liste non vide
					std::string listes; int lx = -1, ly = -1, lr = -1; const uint32 *liste = nullptr;
					void PoserCode(uint16 c){ code = c; } void EffacerCodes(){ listes += "E"; }
					const uint32 *Liste(int x, int y, int r){ listes += std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(r) + ";"; return x == lx && y == ly && r == lr ? liste : nullptr; }
				};
				auto entite = [](int genre){ Ent e; e.o108 = (uint8)(0x40 | genre); e.o20 = 1; e.o1c = 1; return e; };
				auto mot = [](int piscine, int indice, int suivant){ return (uint32)piscine | (uint32)indice << 4 | (uint32)suivant << 18; };
				Monde m; Ent a = entite(1), b = entite(1), c = entite(1);
				a.d = 5.0f; b.d = 2.0f; c.d = 2.0f;
				m.piscines[7][5] = &a; m.piscines[7][6] = &b; m.piscines[2][1] = &c;
				// la liste : le nœud 0 (a) → 3 (b) → 2 (c) → fin
				m.noeuds[0] = mot(7, 5, 3); m.noeuds[3] = mot(7, 6, 2); m.noeuds[2] = mot(2, 1, 0x3fff);
				V::ContactBalaye meilleur; Lancer l; l.o34 = &meilleur;
				V::LancerSurListe(&l, (const uint32 *)nullptr, 4.0f, m); VERIF(m.j.empty() && l.o38 == 0);            // liste vide
				V::LancerSurListe(&l, &m.noeuds[0], 4.0f, m);
				// a touche à 5 (sous FLT_MAX : le meilleur la prend et se lie à elle), b à 2 (a déliée, b liée), c à égalité : rien
				VERIF(m.j == "mT+mT-+mT" && meilleur.entite == &b && l.o3c == 2.0f && l.o38 == 1);
				VERIF(m.rayonVu == 4.0f && m.departVu && m.longueurVue == 30.0f && m.drapeauxVus == 0x15 && m.a9 == 0xf && m.a10 == 1);
				VERIF(a.o10a == 9 && b.o10a == 9 && c.o10a == 9);
				m.j.clear(); V::LancerSurListe(&l, &m.noeuds[0], 4.0f, m); VERIF(m.j.empty());                        // le même code : toutes déjà vues
				auto relance = [&](Lancer &x){ m.code++; m.j.clear(); x.o38 = 0; x.o3c = 3.4028234663852886e+38f; V::LancerSurListe(&x, &m.noeuds[2], 4.0f, m); return x.o38 == 1; };
				// le filtre d'entrée : sans lui, il faut le +0x42 du lancer et le +0x100 de l'entité
				c.o20 = 0; VERIF(!relance(l)); c.o100 = 1; VERIF(!relance(l)); l.o42 = 1; VERIF(relance(l) && m.j == "mT-+"); l.o42 = 0; c.o100 = 0; c.o20 = 1;
				m.bit = false; VERIF(!relance(l)); m.bit = true; c.of4 = 1; VERIF(!relance(l)); c.of4 = 0;
				// le filtre +0x44 : appelé avec le bit 0x80 seulement
				l.o44 = true; VERIF(relance(l) && m.j == "mT-+"); l.o20 = 0x95; VERIF(relance(l) && m.j == "FmT-+" && m.drapeauxVus == 0x95);
				m.filtre = true; VERIF(!relance(l) && m.j == "F"); m.filtre = false; l.o44 = false; VERIF(relance(l) && m.j == "mT-+"); l.o20 = 0x15;
				// les sphères
				m.spheres = false; VERIF(!relance(l) && m.j.empty()); m.spheres = true;
				// un piéton : écarté pour l'entité du lancer ; ses six sphères avec le +0x42, sauf +0xa4, le rat et les chiens
				c.o108 = 3; VERIF(relance(l) && m.j == "mT-+"); l.o0 = &a; VERIF(relance(l) && m.j == "pmT-+"); m.ignore = true; VERIF(!relance(l) && m.j == "p"); m.ignore = false;
				l.o42 = 1; VERIF(relance(l) && m.j == "p6T-+"); c.oa4 = 1; VERIF(relance(l) && m.j == "pmT-+"); c.oa4 = 0;
				m.rat = true; VERIF(relance(l) && m.j == "pmT-+"); m.rat = false; m.chien = true; VERIF(relance(l) && m.j == "pmT-+"); m.chien = false;
				c.o108 = 1; VERIF(relance(l) && m.j == "mT-+"); l.o42 = 0; l.o0 = nullptr;
				// la surface 0x41 d'un lancer au +0x41 non nul ; le test faux ; la référence du contact local déliée à la fin
				c.surface = 0x41; VERIF(relance(l)); l.o41 = 1; VERIF(!relance(l) && m.j == "mT"); c.surface = 0x40; VERIF(relance(l)); l.o41 = 0; c.surface = 0;
				c.touche = false; VERIF(!relance(l) && m.j == "mT"); c.touche = true;
				// le meilleur tient déjà c : la copie délie c et lie l'entité du contact local (a), puis la référence revient à c ; le local est délié
				c.lie = &a; VERIF(relance(l) && m.j == "mT-+-+-" && meilleur.entite == &c); c.lie = nullptr;
				printf("  le lancer sur une liste (FUN_00563aa0) : la plus proche des trois entités à %.1f, les six sphères d'un piéton quand le lancer le demande\n", 2.0);
				{
					// le lancer sur les secteurs (FUN_00563f30)
					V::ContactBalaye k; Lancer s; s.o34 = &k; s.o38 = 7; s.o3c = 1.0f;
					s.o4[0] = 1; s.o4[1] = 2; s.o4[2] = 3; s.o10[0] = 4; s.o10[1] = 6; s.o10[2] = 3; s.o1c = 30.0f;  // l'écart (3, 4, 0) : 5 m
					s.o24 = 10; s.o28 = -30; s.o30 = 5; s.o20 = 0x15;                                                 // un seul secteur, (18, 17)
					m.code = 20; m.listes.clear(); m.j.clear(); m.lx = 18; m.ly = 17; m.lr = 3; m.liste = &m.noeuds[0];
					VERIF(V::LancerSurSecteurs(&s, m) == 1 && m.code == 21 && m.listes == "18,17,0;18,17,3;18,17,4;");
					VERIF(m.j == "mT+mT-+mT" && k.entite == &b && s.o3c == 2.0f && m.rayonVu == 35.0f);                // remis à FLT_MAX : b à 2, le rayon 5 + 30
					s.o24 = 0; s.o28 = 0; s.o30 = 30; s.o20 = 2; m.listes.clear();                                      // quatre secteurs, les rangées en y dehors
					VERIF(V::LancerSurSecteurs(&s, m) == 0 && s.o3c == 3.4028234663852886e+38f && m.listes == "17,17,2;18,17,2;17,18,2;18,18,2;");
					s.o24 = 10; s.o28 = 10; s.o20 = 0x1f; s.o30 = 1; m.listes.clear();                                                          // les cinq bits : l'ordre +0, +8, +0xc, +4, +0x10
					VERIF(V::LancerSurSecteurs(&s, m) == 0 && m.listes == "18,18,0;18,18,2;18,18,3;18,18,1;18,18,4;");
					s.o24 = -910; s.o28 = 890; s.o30 = 20; s.o20 = 8; m.listes.clear();                                 // bornés à 0 et à 35
					VERIF(V::LancerSurSecteurs(&s, m) == 0 && m.listes == "0,35,1;");
					s.o24 = -2000; s.o28 = 2000; s.o30 = 1; m.listes.clear();                                           // hors du monde : le bas n'est borné
					VERIF(V::LancerSurSecteurs(&s, m) == 0 && m.listes.empty());                                        // qu'en bas, le haut qu'en haut : rien
					s.o20 = 0; m.listes.clear(); m.code = 0xffff;                                                       // aucun bit ; le code repart à 1
					VERIF(V::LancerSurSecteurs(&s, m) == 0 && m.listes == "E" && m.code == 1);
					// le constructeur (FUN_00562f10) : la sphère englobe la boîte du trajet élargie du rayon
					V::ContactBalaye k2; Lancer n; float de[3] = {3, 4, 0}, fi[3] = {0, 0, 0};
					VERIF(V::ConstruireLancer(&n, de, fi, 1.0f, 0x8bu, &k2, true, (uint8)1, (uint8)2, &a) == &n);
					VERIF(n.o4[0] == 3 && n.o10[1] == 0 && n.o1c == 1.0f && n.o20 == 0x8b && n.o34 == &k2 && n.o44 && n.o41 == 1 && n.o42 == 2 && n.o0 == &a);
					VERIF(n.o24 == 1.5f && n.o28 == 2.0f && n.o2c == 0.0f && fabsf(n.o30 - sqrtf(65.0f) * 0.5f) < 1e-6f);   // (−1, −1, −1) à (4, 5, 1)
					Lancer n2; V::ConstruireLancer(&n2, fi, de, 1.0f, 0u, &k2, false, (uint8)0, (uint8)0, (Ent *)nullptr);
					VERIF(n2.o24 == n.o24 && n2.o28 == n.o28 && n2.o30 == n.o30 && n2.o4[0] == 0 && n2.o10[0] == 3);                   // le sens ne change pas la boîte
					// le filtre du lancer de 00507b10 (FUN_0045ed40) : l'octet +0x8 de la fiche à 1 et le bit 19 de son +0x28
					VERIF(V::FiltreDuChemin(1, 0x80000u) && V::FiltreDuChemin(1, 0xffffffffu) && !V::FiltreDuChemin(1, 0xfff7ffffu));
					VERIF(!V::FiltreDuChemin(2, 0x80000u) && !V::FiltreDuChemin(0, 0xffffffffu) && !V::FiltreDuChemin(1, 0u));
					printf("  le filtre du chemin (FUN_0045ed40) : une fiche de genre 1 au bit 0x80000 passée, les autres non\n");
					printf("  le lancer construit (FUN_00562f10) : de (3, 4, 0) à (0, 0, 0), rayon 1, la sphère au centre (%.1f, %.1f, %.1f) de rayon %.2f\n", n.o24, n.o28, n.o2c, n.o30);
					printf("  le lancer sur les secteurs (FUN_00563f30) : le carré de la sphère du lancer, les cinq listes par les bits, le rayon %.0f = 5 + 30\n", 35.0);
				}
			}
			{
				// la ligne sur une liste de secteur (FUN_0045f520) et le filtre d'entrée (FUN_0041c3f0) sur un monde d'essai
				struct Veh { uint32 o46c = 1; };
				struct Ent : V::EntiteBalayee { uint32 oa4 = 0; bool o1c98 = false; const Veh *o1554 = nullptr; float d = 5.0f; bool touche = true; int modele = 1; };
				struct Monde {
					Ent *piscines[10][8] = {}; uint32 noeuds[8] = {}; uint16 code = 11;
					bool morts = false, montes = false, bit = true, sansProjectiles = false, rat = false, chien = false;
					const Ent *ignoree = nullptr; int modeleIgnore = -1; uint8 fiche8 = 0; uint32 fiche28 = 0, drapeauxVus = 0; int a2 = 0, a3 = 0, octetVu = 0;
					std::string j, etats;
					bool Morts(){ return morts; } bool Montes(){ return montes; } uint16 Code(){ return code; }
					void PoserMorts(bool b){ morts = b; } void PoserMontes(bool b){ montes = b; }
					Ent *Entite(int p, int i){ return piscines[p][i]; }
					const uint32 *Noeud(uint32 n){ return &noeuds[n]; }
					bool Ignoree(Ent *e){ return e == ignoree; }
					bool ModeleIgnore(int mo){ return mo == modeleIgnore; }
					bool BitDuModele(Ent *){ return bit; }
					bool SansProjectiles(){ return sansProjectiles; }
					uint8 OctetFiche8(Ent *){ return fiche8; } uint32 MotFiche28(Ent *){ return fiche28; }
					bool Rat(Ent *){ return rat; } bool Chien(Ent *){ return chien; }
					int ModelePieton(Ent *){ j += "6"; return 6; }
					int Modele(Ent *e){ j += "m"; return e->modele; }
					Ent *Matrice(Ent *e){ return e; }
					int Octet82(){ return 0x82; }
					bool Tester(int x2, Ent *e, int, int x3, float *d, uint32 dr, int octet){
						j += "T"; a2 = x2; a3 = x3; drapeauxVus = dr; octetVu = octet;
						etats += morts ? 'M' : '-'; etats += montes ? 'N' : '-';
						if(e->touche) *d = e->d;
						return e->touche;
					}
				};
				auto entite = [](int genre){ Ent e; e.o108 = (uint8)(0x40 | genre); e.o20 = 1; e.o1c = 1; e.o10e = 300; return e; };
				auto mot = [](int piscine, int indice, int suivant){ return (uint32)piscine | (uint32)indice << 4 | (uint32)suivant << 18; };
				Monde m; Ent a = entite(1), b = entite(1), c = entite(1);
				a.d = 5.0f; b.d = 2.0f; c.d = 2.0f;
				m.piscines[7][5] = &a; m.piscines[7][6] = &b; m.piscines[2][1] = &c;
				m.noeuds[0] = mot(7, 5, 3); m.noeuds[3] = mot(7, 6, 2); m.noeuds[2] = mot(2, 1, 0x3fff);
				// le filtre d'entrée seul
				VERIF(V::Entre(&c, m)); c.o20 = 0; VERIF(!V::Entre(&c, m)); c.o20 = 1; c.o1c = 0; VERIF(!V::Entre(&c, m)); c.o60 = 1; VERIF(V::Entre(&c, m)); c.o60 = 0; c.o1c = 1;
				m.bit = false; VERIF(!V::Entre(&c, m)); m.bit = true; c.of4 = 1; VERIF(!V::Entre(&c, m)); c.of4 = 0;
				float dist = 100.0f; Ent *vue = nullptr;
				VERIF(!V::VueSurListe((const uint32 *)nullptr, 7, 8, &dist, &vue, 0x15, false, m) && m.j.empty());   // liste vide
				// a à 5 (sous 100 : prise), b à 2 (prise), c à égalité : rien
				VERIF(V::VueSurListe(&m.noeuds[0], 7, 8, &dist, &vue, 0x15, false, m) && m.j == "mTmTmT" && dist == 2.0f && vue == &b);
				VERIF(m.a2 == 7 && m.a3 == 8 && m.drapeauxVus == 0x15 && m.octetVu == 0x82 && a.o10a == 11 && b.o10a == 11 && c.o10a == 11);
				m.j.clear(); dist = 100.0f; VERIF(!V::VueSurListe(&m.noeuds[0], 7, 8, &dist, &vue, 0x15, false, m) && m.j.empty());   // le même code
				auto relance = [&](uint32 dr = 0x15, bool six = false){ m.code++; m.j.clear(); dist = 100.0f; vue = nullptr; return V::VueSurListe(&m.noeuds[2], 7, 8, &dist, &vue, dr, six, m); };
				VERIF(relance() && m.j == "mT" && vue == &c && dist == 2.0f);
				// l'entité et les modèles écartés ne reçoivent pas le code
				m.ignoree = &c; VERIF(!relance() && m.j.empty() && c.o10a != m.code); m.ignoree = nullptr;
				m.modeleIgnore = 300; VERIF(!relance() && c.o10a != m.code); m.modeleIgnore = -1;
				// une entité qui n'entre pas ; les octets du monde ne valent que pour une liste de piétons
				c.o20 = 0; VERIF(!relance() && c.o10a != m.code); m.morts = true; m.montes = true; VERIF(!relance() && c.o10a != m.code);
				// un piéton qui n'entre pas : mort avec `morts`, ou monté sur un véhicule au +0x46c à 1 avec `montes`
				c.o108 = 3; m.montes = false; VERIF(!relance() && m.j.empty() && c.o10a == m.code); c.o1c98 = true; VERIF(relance() && m.j == "mT");
				m.morts = false; VERIF(!relance()); m.montes = true; VERIF(!relance() && c.o10a == m.code); Veh veh; c.o1554 = &veh; VERIF(relance() && m.j == "mT");
				veh.o46c = 2; VERIF(!relance()); c.o1554 = nullptr; c.o1c98 = false; m.montes = false; c.o20 = 1;
				// les six sphères d'un piéton avec le septième argument, sauf +0xa4, le rat et les chiens
				VERIF(relance() && m.j == "mT"); VERIF(relance(0x15, true) && m.j == "6T"); c.oa4 = 1; VERIF(relance(0x15, true) && m.j == "mT"); c.oa4 = 0;
				m.rat = true; VERIF(relance(0x15, true) && m.j == "mT"); m.rat = false; m.chien = true; VERIF(relance(0x15, true) && m.j == "mT"); m.chien = false;
				c.o108 = 1; VERIF(relance(0x15, true) && m.j == "mT");
				// un projectile quand l'octet du monde le demande ; la fiche du modèle avec le bit 0x80 des drapeaux
				c.oc4 = 1; VERIF(relance()); m.sansProjectiles = true; VERIF(!relance() && m.j.empty() && c.o10a == m.code); m.sansProjectiles = false; c.oc4 = 0;
				m.fiche8 = 1; m.fiche28 = 1u << 19; VERIF(relance()); VERIF(!relance(0x95) && m.j.empty()); m.fiche8 = 2; VERIF(relance(0x95) && m.drapeauxVus == 0x95);
				m.fiche8 = 1; m.fiche28 = 1u << 18; VERIF(relance(0x95)); m.fiche8 = 0; m.fiche28 = 0;
				// sans modèle, pas de test ; le test faux ; une distance qui n'est pas plus courte
				c.modele = 0; VERIF(!relance() && m.j == "m"); c.modele = 1; c.touche = false; VERIF(!relance() && m.j == "mT" && dist == 100.0f && vue == nullptr); c.touche = true;
				c.d = 100.0f; VERIF(!relance() && m.j == "mT"); c.d = 2.0f;
				// le secteur (FUN_00460f60) : cinq listes choisies par les drapeaux, parcourues dans l'ordre +0, +8, +0xc, +4, +0x10
				Ent p = entite(3), q = entite(1), r = entite(1);
				a.d = 5.0f; b.d = 4.0f; p.d = 1.0f; q.d = 0.5f; r.d = 0.25f;
				m.piscines[3][0] = &p; m.piscines[3][1] = &q; m.piscines[3][2] = &r;
				m.noeuds[4] = mot(7, 5, 0x3fff); m.noeuds[5] = mot(7, 6, 0x3fff); m.noeuds[6] = mot(3, 0, 0x3fff); m.noeuds[7] = mot(3, 1, 0x3fff); m.noeuds[1] = mot(3, 2, 0x3fff);
				const uint32 *listes[5] = {&m.noeuds[4], &m.noeuds[7], &m.noeuds[5], &m.noeuds[6], &m.noeuds[1]};   // a, q, b, p (un piéton), r
				auto secteur = [&](uint32 dr, bool six = false){ m.code++; m.j.clear(); m.etats.clear(); dist = 100.0f; vue = nullptr; return V::VueSurSecteur(listes, 7, 8, &dist, &vue, dr, six, m); };
				VERIF(secteur(0x1f, true) && m.j == "mTmT6TmTmT" && dist == 0.25f && vue == &r && m.etats == "----------");
				VERIF(secteur(0x1) && m.j == "mT" && dist == 5.0f && vue == &a); VERIF(secteur(0x2) && dist == 4.0f && vue == &b);
				VERIF(secteur(0x4) && m.j == "mT" && dist == 1.0f && vue == &p); VERIF(secteur(0x8) && dist == 0.5f && vue == &q); VERIF(secteur(0x10) && dist == 0.25f && vue == &r);
				VERIF(secteur(0x7) && m.j == "mTmTmT" && dist == 1.0f && vue == &p); VERIF(!secteur(0) && m.j.empty() && dist == 100.0f && vue == nullptr);
				a.d = 100.0f; VERIF(!secteur(0x1) && m.j == "mT" && dist == 100.0f); a.d = 5.0f;
				// les deux octets du monde : nuls hors de la liste +0xc, rendus pour elle, repris à la sortie
				m.morts = true; m.montes = true; VERIF(secteur(0x1f) && m.etats == "----MN----" && m.morts && m.montes);
				m.montes = false; VERIF(secteur(0x1f) && m.etats == "----M-----" && m.morts && !m.montes);
				VERIF(secteur(0x1b) && m.etats == "--------" && m.morts && !m.montes);
				// un piéton mort que le filtre refuse : vu dans la liste +0xc avec `morts`, pas sans
				p.o20 = 0; p.o1c98 = true; VERIF(secteur(0x4) && vue == &p); m.morts = false; VERIF(!secteur(0x4) && m.j.empty()); p.o20 = 1; p.o1c98 = false;
				printf("  le secteur (FUN_00460f60) : cinq listes par les drapeaux, la plus proche à %.2f, les octets du monde rendus à la seule liste des piétons\n", 0.25);
				printf("  la ligne sur une liste (FUN_0045f520) : la plus proche des trois entités à %.1f, un piéton mort ou monté selon les octets du monde\n", 2.0);
			}
			{
				// les références vers une entité (FUN_00450730, FUN_00450780, FUN_00465680, FUN_00465690)
				struct Ent { CReferenceEntite *o118 = nullptr; };
				CReferenceEntite maillons[3]; maillons[0].suivant = &maillons[1]; maillons[1].suivant = &maillons[2];
				CReferenceEntite *libres = &maillons[0];
				Ent e; void *ch1 = &e, *ch2 = &e, *ch3 = &e, *ch4 = &e;
				CReferencesEntite::LierEntite(&e, &libres, &ch1);
				VERIF(e.o118 == &maillons[0] && maillons[0].champ == &ch1 && maillons[0].suivant == nullptr && libres == &maillons[1]);
				CReferencesEntite::LierEntite(&e, &libres, &ch1);                             // déjà lié : rien
				VERIF(e.o118 == &maillons[0] && libres == &maillons[1]);
				CReferencesEntite::LierEntite(&e, &libres, &ch2);                             // le nouveau passe en tête
				VERIF(e.o118 == &maillons[1] && maillons[1].suivant == &maillons[0] && libres == &maillons[2]);
				CReferencesEntite::LierEntite(&e, &libres, &ch3);
				VERIF(e.o118 == &maillons[2] && libres == nullptr);
				CReferencesEntite::LierEntite(&e, &libres, &ch4);                             // plus de maillon libre : rien, sans erreur
				VERIF(e.o118 == &maillons[2] && libres == nullptr);
				CReferencesEntite::DelierEntite(&e, &libres, &ch4);                           // un champ absent : rien
				VERIF(e.o118 == &maillons[2] && libres == nullptr);
				CReferencesEntite::DelierEntite(&e, &libres, &ch2);                           // au milieu : le lien d'avant le saute
				VERIF(e.o118 == &maillons[2] && maillons[2].suivant == &maillons[0] && libres == &maillons[1] && maillons[1].suivant == nullptr);
				VERIF(maillons[1].champ == &ch2);                                             // le +0x4 du maillon rendu n'est pas effacé
				CReferencesEntite::DelierEntite(&e, &libres, &ch3);                           // en tête
				VERIF(e.o118 == &maillons[0] && libres == &maillons[2] && maillons[2].suivant == &maillons[1]);
				CReferencesEntite::DelierEntite(&e, &libres, &ch1);                           // le dernier : la liste est vide
				VERIF(e.o118 == nullptr && libres == &maillons[0] && maillons[0].suivant == &maillons[2]);
				// le contact d'un balayage par ces deux fonctions : lié à l'entité touchée, délié à sa fin
				V::ContactBalaye k;
				auto lier = [&](const void *x){ CReferencesEntite::LierEntite((Ent *)x, &libres, (void **)&k.entite); };
				auto delier = [&](const void *x){ CReferencesEntite::DelierEntite((Ent *)x, &libres, (void **)&k.entite); };
				k.LierEntite(&e, delier, lier);
				VERIF(k.entite == &e && e.o118 == &maillons[0] && e.o118->champ == (void **)&k.entite);
				k.Defaire(delier); VERIF(e.o118 == nullptr && libres == &maillons[0]);
			}
			bool remis = false;
			VERIF(V::CodeDeBalayage(7, &remis) == 8 && !remis && V::CodeDeBalayage(0xfffe) == 0xffff && V::CodeDeBalayage(0xffff, &remis) == 1 && remis);
			float avantChute[3] = {1.0f, 2.0f, 4.05f}, pos[3] = {1.0f, 2.0f, 3.0f};
			VERIF(!V::PoserApresChute(avantChute, pos, false, 0.5f) && pos[2] == 3.0f);
			VERIF(V::PoserApresChute(avantChute, pos, true, 0.5f) && fabsf(pos[2] - (4.05f - 1.05f * 0.495f)) < 1e-6f && pos[0] == 1.0f);
			float debut[3] = {0, 0, 0}, fin[3] = {2.0f, 3.0f, 6.0f};
			VERIF(V::Distance(debut, fin) == 7.0f && V::Distance(fin, fin) == 0.0f);
		}
		// Sur un sol (normale en z), élasticité 0,5 : la chute de 2 devient une montée de 1, le glissement de 4 tombe à 2.
		float bv[3] = {4.0f, 0.0f, -2.0f}, bn[3] = {0.0f, 0.0f, 3.0f};
		V::Rebondir(bv, bn, false, false, 0.5f);
		VERIF(bv[0] == 2.0f && bv[1] == 0.0f && bv[2] == 1.0f);
		// Contre un piéton : 0,75 et 0,75, quelle que soit l'élasticité. Un mur en x.
		bv[0] = -4.0f; bv[1] = 2.0f; bv[2] = 0.0f; bn[0] = 1.0f; bn[1] = 0.0f; bn[2] = 0.0f;
		V::Rebondir(bv, bn, true, false, 0.1f);
		VERIF(bv[0] == 3.0f && bv[1] == 1.5f && bv[2] == 0.0f);
		// L'entité à plat (+0xf0) : le z positif de la normale est effacé avant de normaliser ; un z négatif reste.
		bv[0] = -1.0f; bv[1] = 0.0f; bv[2] = -1.0f; bn[0] = 3.0f; bn[1] = 0.0f; bn[2] = 4.0f;
		V::Rebondir(bv, bn, false, true, 1.0f);
		VERIF(bv[0] == 1.0f && bv[1] == 0.0f && bv[2] == -1.0f);
		bv[0] = 0.0f; bv[1] = 0.0f; bv[2] = 2.0f; bn[0] = 0.0f; bn[1] = 0.0f; bn[2] = -1.0f;
		V::Rebondir(bv, bn, false, true, 1.0f);
		VERIF(bv[0] == 0.0f && bv[2] == -2.0f);
		// Une élasticité de 1 garde la norme ; de 0,75 (le constructeur), une vitesse de face revient aux trois quarts.
		bv[0] = 0.0f; bv[1] = -0.4f; bv[2] = 0.0f; bn[0] = 0.0f; bn[1] = 1.0f; bn[2] = 0.0f;
		V::Rebondir(bv, bn, false, false, V::kElasticite);
		VERIF(fabsf(bv[1] - 0.3f) < 1e-7f);
		// La paire du contact (FUN_0046b720) : pas de contact entre un projectile bas et lent et un piéton.
		typedef CContactProjectile K;
		float lent[3] = {0.05f, 0.0f, 0.05f}, vif[3] = {0.2f, 0.0f, 0.0f}, juste[3] = {0.0f, 0.099f, 0.0f};
		VERIF(K::SansContact(true, 0, false, 10.5f, 10.0f, lent) && !K::SansContact(false, 0, false, 10.5f, 10.0f, lent));
		VERIF(!K::SansContact(true, 0, false, 10.5f, 10.0f, vif) && K::SansContact(true, 0, false, 10.5f, 10.0f, juste));
		// La hauteur : 0,5 + 0,1847944 au-dessus du piéton, strictement.
		VERIF(K::SansContact(true, 0, false, 10.68f, 10.0f, lent) && !K::SansContact(true, 0, false, 10.69f, 10.0f, lent) && K::SansContact(true, 0, false, 5.0f, 10.0f, lent));
		// Le tireur dans le jeu 0xd n'est jamais touché par son projectile, à toute vitesse et à toute hauteur.
		VERIF(K::SansContact(true, 0xd, true, 12.0f, 10.0f, vif) && !K::SansContact(true, 0xd, false, 12.0f, 10.0f, vif) && !K::SansContact(true, 8, true, 12.0f, 10.0f, vif));
		// Le contrôle d'un projectile (FUN_004d2290) : tenu, l'autre vol, la poussée, la chute refaite, sinon les déclencheurs.
		VERIF(V::Controle(true, true, 5, true) == V::CONTROLE_AUCUN && V::Controle(false, true, 5, true) == V::CONTROLE_AUTRE_VOL);
		VERIF(V::Controle(false, false, 5, true) == V::CONTROLE_POUSSEE && V::Controle(false, false, 0, true) == V::CONTROLE_CHUTE && V::Controle(false, false, 0, false) == V::CONTROLE_DECLENCHEURS);
		// Près du joueur : 2 m autour d'un point 1,5 m au-dessus de sa position, le bord compris.
		float pj[3] = {10.0f, 20.0f, 5.0f}, pq1[3] = {10.0f, 20.0f, 8.5f}, pq2[3] = {10.0f, 20.0f, 8.6f}, pq3[3] = {12.0f, 20.0f, 6.5f}, pq4[3] = {11.5f, 21.5f, 6.5f};
		VERIF(V::PresDuJoueur(pj, pq1) && !V::PresDuJoueur(pj, pq2) && V::PresDuJoueur(pj, pq3) && !V::PresDuJoueur(pj, pq4) && V::PresDuJoueur(pj, pj));
		// L'échelle de la chute (FUN_004d2090) : le +0x128 de la fiche sous -0,1 m par pas, strictement ; 1 sinon.
		VERIF(V::EchelleDeChute(-0.2f, 0.5f) == 0.5f && V::EchelleDeChute(-0.1f, 0.5f) == 1.0f && V::EchelleDeChute(0.3f, 0.5f) == 1.0f && V::EchelleDeChute(-0.1000001f, 0.5f) == 0.5f);
		// La poussée (FUN_004d1ec0) : pleine jusqu'au délai, puis éteinte en ligne droite jusqu'à la fin de la durée.
		float pv[3] = {1.0f, 0.0f, 2.0f};
		VERIF(V::Pousser(pv, 1000, 1000, 2000, 0.5f, 0.25f, 0.5f, 2.0f) && pv[0] == 1.5f && pv[1] == 0.0f && pv[2] == 4.0f);
		pv[0] = 1.0f; pv[1] = 0.0f; pv[2] = 2.0f;
		VERIF(V::Pousser(pv, 2000, 1000, 2000, 0.5f, 0.25f, 0.5f, 2.0f) && pv[0] == 1.5f && pv[2] == 4.0f);   // au délai compris, f = 0
		pv[0] = 1.0f; pv[1] = 0.0f; pv[2] = 2.0f;
		VERIF(V::Pousser(pv, 2500, 1000, 2000, 0.5f, 0.25f, 0.5f, 2.0f) && pv[0] == 1.25f && pv[2] == 3.0f);  // f = 0,5
		pv[0] = 1.0f; pv[1] = 0.0f; pv[2] = 2.0f;
		VERIF(!V::Pousser(pv, 3000, 1000, 2000, 0.5f, 0.25f, 0.5f, 2.0f) && !V::Pousser(pv, 4000, 1000, 2000, 0.5f, 0.25f, 0.5f, 2.0f) && pv[0] == 1.0f && pv[2] == 2.0f);
		VERIF(V::Pousser(pv, 2999, 1000, 2000, 0.5f, 0.25f, 0.5f, 2.0f) && pv[0] > 1.0f && pv[0] < 1.001f);
		// Le freinage d'un objet (FUN_004cf350) : au-dessus du seuil haut un facteur, dessous l'autre, et l'arrêt sous le seuil bas.
		float fv[3] = {3.0f, 0.0f, 4.0f}, fw[3] = {1.0f, 2.0f, 0.0f};
		VERIF(V::Norme(fv) == 5.0f);
		V::Freiner(fv, fw, 1.0f, 5.0f, 0.5f, 0.25f);       // la norme atteint le seuil haut : le facteur des vitesses hautes
		VERIF(fv[0] == 1.5f && fv[2] == 2.0f && fw[0] == 0.5f && fw[1] == 1.0f);
		V::Freiner(fv, fw, 1.0f, 5.0f, 0.5f, 0.25f);       // 2,5 : sous le seuil haut, au-dessus du seuil bas
		VERIF(fv[0] == 0.375f && fv[2] == 0.5f && fw[0] == 0.125f && fw[1] == 0.25f);
		V::Freiner(fv, fw, 1.0f, 5.0f, 0.5f, 0.25f);       // 0,625 : sous le seuil bas, tout s'arrête
		VERIF(fv[0] == 0.0f && fv[1] == 0.0f && fv[2] == 0.0f && fw[0] == 0.0f && fw[1] == 0.0f && fw[2] == 0.0f);
		fv[0] = 1.0f; fv[1] = 0.0f; fv[2] = 0.0f; fw[0] = 1.0f;
		V::Freiner(fv, fw, 1.0f, 5.0f, 0.5f, 0.25f);       // au seuil bas compris : pas d'arrêt
		VERIF(fv[0] == 0.25f && fw[0] == 0.25f);
		// La mise au repos d'un objet (FUN_004cf190) : +0x28, ou +0xb0 pour l'octet +0x20a à 7 ; le compteur à 10 ou à 0.
		uint32 r28 = 5, rb0 = 5; unsigned char rcpt = 3;
		V::Reposer(1, false, &r28, &rb0, &rcpt);
		VERIF(r28 == 1 && rb0 == 5 && rcpt == 10);
		V::Reposer(0, true, &r28, &rb0, &rcpt);
		VERIF(r28 == 1 && rb0 == 0 && rcpt == 0);
		// La fléchette se plante : la vitesse à 0, la position avancée de 0,1 le long de la direction du vol.
		float dp[3] = {1.0f, 2.0f, 3.0f}, dv[3] = {0.0f, 3.0f, 4.0f};
		V::Planter(dp, dv);
		VERIF(dv[0] == 0.0f && dv[1] == 0.0f && dv[2] == 0.0f && dp[0] == 1.0f && fabsf(dp[1] - 2.06f) < 1e-6f && fabsf(dp[2] - 3.08f) < 1e-6f);
		// Le frisbee dévié : contre un mur droit, 0,03 le long de la normale et 0,03 vers le bas ; rien sur un sol ni au-dessus de 0,7.
		float fn[3] = {2.0f, 0.0f, 0.0f}, fz[3] = {0.0f, 0.0f, 1.0f}, fp[3] = {0.6f, 0.0f, 0.8f}, fq[3] = {0.8f, 0.0f, 0.6f}, fr[3] = {0.0f, 0.0f, 0.0f};
		VERIF(V::Devier(fr, fn, false) && fabsf(fr[0] - 0.03f) < 1e-8f && fr[1] == 0.0f && fabsf(fr[2] + 0.03f) < 1e-8f);
		fr[0] = fr[1] = fr[2] = 0.0f;
		VERIF(!V::Devier(fr, fz, false) && !V::Devier(fr, fp, false) && fr[0] == 0.0f && fr[2] == 0.0f);
		VERIF(V::Devier(fr, fq, false) && fabsf(fr[0] - 0.8f * 0.03f / 7.0f) < 1e-7f && fabsf(fr[2] - (0.6f * 0.03f - 0.03f) / 7.0f) < 1e-7f);
		// Un sol sous une entité à plat (+0xf0) devient une normale nulle : la poussée vers le bas seule, entière.
		fr[0] = fr[1] = fr[2] = 0.0f;
		VERIF(V::Devier(fr, fz, true) && fr[0] == 0.0f && fabsf(fr[2] + 0.03f) < 1e-8f);
		// La fin d'un projectile (FUN_004d45e0, FUN_004d3dc0).
		CPlacesProjectiles f;
		VERIF(f.Prendre(1000) == 0 && f.Vit(0, 1000, 0) && f.Vit(0, 999999, 0) && f.Vit(0, 1500, 500) && !f.Vit(0, 1501, 500) && !f.Vit(1, 1000, 0));
		VERIF(f.Exploser(0) && !f.Vit(0, 1000, 0) && !f.Detruire(0, true) && !f.actif[0] && !f.Detruire(0, true));
		VERIF(f.Prendre(2000) == 0 && f.Vit(0, 2000, 0) && f.Detruire(0, true) && !f.actif[0] && f.explose[0]);
		VERIF(f.Prendre(3000) == 0 && !f.Detruire(0, false) && !f.explose[0] && !f.Detruire(5, true));
		VERIF(CPlacesProjectiles::ExploseDansLEau(true, false) && CPlacesProjectiles::ExploseDansLEau(false, true) && !CPlacesProjectiles::ExploseDansLEau(false, false));
		// Les marques d'impact (FUN_00560f70, FUN_00560f10) et celle du contact avec un bâtiment (FUN_0046ad90).
		CPlacesMarques m;
		const float pt[3] = {1.0f, 2.0f, 3.0f}, nz[3] = {0.0f, 0.0f, 1.0f};
		auto partout = [](const float *) { return true; };
		auto haut = [](const float *p) { return p[2] > 3.005f; };
		m.Poser(7, pt, nz);
		VERIF(m.indice == 1 && m.genre[0] == 7 && m.pos[0][2] > 3.0099f && m.pos[0][2] < 3.0101f && m.pos[0][0] == 1.0f);
		VERIF(m.Compter(7, partout) == 1 && m.Compter(7, haut) == 1 && m.Compter(8, partout) == 0);
		for(int k = 0; k < 31; k++) m.Poser(8, pt, nz);
		VERIF(m.indice == 0 && m.Compter(8, partout) == 31 && m.Compter(7, partout) == 1);
		m.Poser(9, pt, nz);   // l'anneau : la place 0 cède
		VERIF(m.indice == 1 && m.Compter(7, partout) == 0 && m.Compter(9, partout) == 1 && m.Compter(8, partout) == 31);
		VERIF(K::MarqueDuBatiment(1.0f) == 0 && K::MarqueDuBatiment(-0.3f) == 0 && K::MarqueDuBatiment(0.29f) == 1 && K::MarqueDuBatiment(0.0f) == 1);
	}
	{
		// Les sphères d'un piéton (FUN_004744e0) et la condition TargetRelativePedCollisionSpheres (FUN_005ff1d0).
		const float pos[3] = {10.0f, 20.0f, 1.0f};
		const int32 rangs[6] = {4, 7, 9, 12, 15, 20};
		const float rayons[6] = {0.3f, 0.25f, 0.2f, 0.2f, 0.15f, 0.15f};
		const float unique[3][3] = {{0.0f, 0.0f, 0.5f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.5f}};
		auto os = [](int32 rang, float *o){ o[0] = (float)rang; o[1] = 0.0f; o[2] = 1.0f; };
		float c[3], r = 0.0f;
		VERIF(SphereDuPieton(false, 2, false, pos, rangs, rayons, os, unique, 0.4f, c, &r) && c[0] == 9.0f && r == 0.2f);   // l'os de la fiche
		VERIF(SphereDuPieton(true, 2, false, pos, rangs, rayons, os, unique, 0.4f, c, &r) && c[0] == 10.0f && c[1] == 20.0f && r == 0.4f);   // un modèle sans sphères
		VERIF(SphereDuPieton(false, 6, false, pos, rangs, rayons, os, unique, 0.4f, c, &r) && c[0] == 10.0f && r == 0.4f);   // au-delà de la sixième
		VERIF(!SphereDuPieton(false, 0, true, pos, rangs, rayons, os, unique, 0.4f, c, &r) && !SphereDuPieton(false, 3, true, pos, rangs, rayons, os, unique, 0.4f, c, &r)
		      && !SphereDuPieton(false, 5, true, pos, rangs, rayons, os, unique, 0.4f, c, &r));
		VERIF(SphereDuPieton(false, 1, true, pos, rangs, rayons, os, unique, 0.4f, c, &r) && c[2] == 2.0f && r == 0.4f);
		VERIF(SphereDuPieton(false, 2, true, pos, rangs, rayons, os, unique, 0.4f, c, &r) && c[2] == 2.5f);
		VERIF(SphereDuPieton(false, 4, true, pos, rangs, rayons, os, unique, 0.4f, c, &r) && c[2] == 1.5f);

		// L'écart de deux angles : b − a, ramené entre −π et π.
		const float pi = 3.14159265f;
		VERIF(fabsf(EcartDesAngles(0.5f, 1.0f) - 0.5f) < 1e-6f && fabsf(EcartDesAngles(1.0f, 0.5f) + 0.5f) < 1e-6f);
		VERIF(fabsf(EcartDesAngles(0.1f, 6.2f) - (6.2f - 0.1f - 2.0f * pi)) < 1e-5f);        // 6,1 : au-dessus de π, moins 2π
		VERIF(fabsf(EcartDesAngles(6.2f, 0.1f) - (0.1f - 6.2f + 2.0f * pi)) < 1e-5f);        // −6,1 : sous −π, plus 2π
		VERIF(fabsf(EcartDesAngles(-0.5f, 0.0f) - 0.5f) < 1e-5f && fabsf(EcartDesAngles(7.0f, 0.0f) + (7.0f - 2.0f * pi)) < 1e-5f);
		VERIF(fabsf(RamenerAutourDePi(1.0f) - 1.0f) < 1e-6f && fabsf(RamenerAutourDePi(0.0f)) < 1e-6f && fabsf(RamenerAutourDePi(pi) - pi) < 1e-6f);
		VERIF(fabsf(RamenerAutourDePi(7.0f) - (7.0f - 2.0f * pi)) < 1e-5f);

		// Le piéton en (0, 0, 0), l'avant vers +x, la droite vers −y. La cible couchée devant lui : son centre à 2 m, sa tête
		// (la sphère 5) à 0,9 m. Seuil 1 m, direction 0 à π/2 près (les mots du coup au sol de TrainingPlayer.cat).
		const float moi[3] = {0.0f, 0.0f, 0.0f}, avant[3] = {1.0f, 0.0f, 0.0f}, droite[3] = {0.0f, -1.0f, 0.0f};
		float cible[3] = {2.0f, 0.0f, 0.0f};
		int vues = 0;
		auto couchee = [&](int32 i, float *ce, float *ra){ vues++; ce[0] = 2.0f - 0.22f * (float)i; ce[1] = 0.0f; ce[2] = 0.2f; *ra = 0.15f; return true; };
		VERIF(PresDesSpheresDeLaCible(moi, avant, droite, cible, couchee, 1.0f, 0.0f, pi / 2.0f));
		VERIF(vues == 5);   // la sphère 4, à 1,12 m (moins de 1 + 0,15), décide : la 5 n'est pas lue
		// La même, derrière lui : la sphère est assez proche mais la direction est à π : faux, et les sphères suivantes ne sont pas lues.
		const float arriere[3] = {-1.0f, 0.0f, 0.0f}, gauche[3] = {0.0f, 1.0f, 0.0f};
		vues = 0;
		VERIF(!PresDesSpheresDeLaCible(moi, arriere, gauche, cible, couchee, 1.0f, 0.0f, pi / 2.0f) && vues == 5);
		// À gauche (la droite · d strictement négative) : l'angle devient 2π moins lui, l'écart à 0 reste π/2 : vrai à π/2 près, faux à 1 près.
		const float versY[3] = {0.0f, -1.0f, 0.0f}, droiteY[3] = {-1.0f, 0.0f, 0.0f};
		VERIF(PresDesSpheresDeLaCible(moi, versY, droiteY, cible, couchee, 1.0f, 0.0f, 1.5709f));
		VERIF(!PresDesSpheresDeLaCible(moi, versY, droiteY, cible, couchee, 1.0f, 0.0f, 1.0f));
		// Trop loin : aucune sphère à moins du seuil plus son rayon. Une sphère absente est passée.
		VERIF(!PresDesSpheresDeLaCible(moi, avant, droite, cible, couchee, 0.5f, 0.0f, pi / 2.0f));
		auto uneSeule = [&](int32 i, float *ce, float *ra){ if(i != 5) return false; ce[0] = 0.9f; ce[1] = 0.0f; ce[2] = 0.0f; *ra = 0.15f; return true; };
		VERIF(PresDesSpheresDeLaCible(moi, avant, droite, cible, uneSeule, 1.0f, 0.0f, pi / 2.0f));
		// La distance est stricte : une sphère juste à seuil + rayon ne compte pas.
		auto juste = [&](int32 i, float *ce, float *ra){ if(i != 0) return false; ce[0] = 1.5f; ce[1] = 0.0f; ce[2] = 0.0f; *ra = 0.5f; return true; };
		VERIF(!PresDesSpheresDeLaCible(moi, avant, droite, cible, juste, 1.0f, 0.0f, pi / 2.0f));
		printf("TargetRelativePedCollisionSpheres : la première sphère à moins du seuil plus son rayon décide, par la direction de la cible\n");
	}
	{
		// La réponse d'un piéton à la sonde du sol (00481f20, de 0x482953 à 0x482a1c et de 0x4830fc à 0x483128).
		typedef CSolDuPieton S;
		struct Monde {
			std::string j; bool t[2] = {false, false}, saute = false; float z[2] = {0, 0};
			bool Sonder(float *mat, const float *, float, S::Contact *, bool a5){ j += a5 ? "S" : "s"; z[a5] = mat[14]; return t[a5]; }
			bool SauteOuGrimpe(){ j += "g"; return saute; }
			float Methode70(){ return S::Methode70(0.35f); }
		};
		VERIF(S::Methode70(0.35f) == 0.7f);
		float centre[3] = {0, 0, 1};
		auto essai = [&](Monde &m, uint32 compte, uint8 o1e24, S::Etat &e, float *mat){
			for(int i = 0; i < 16; i++) mat[i] = 0.0f;
			mat[14] = 5.0f; e.position[2] = 4.5f; e.o1e24 = o1e24; e.o1324 = 7;
			S::Contact c; return S::SondeDuSol(e, mat, centre, 1.0f, &c, compte, 4.0f, m); };
		float mat[16]; S::Etat e;
		// la première touche : rien d'autre
		{ Monde m; m.t[0] = true; VERIF(essai(m, 0, 0, e, mat) && m.j == "s" && e.o1324 == 7 && e.position[2] == 4.5f); }
		// la seconde touche : la matrice montée de 0,7 × 1,1 (5,77 arrondi en float), arg5 levé
		{ Monde m; m.t[1] = true; VERIF(essai(m, 0, 0, e, mat) && m.j == "sgS" && m.z[1] == (float)(0.7 * 1.100000023841858 + 5.0) && mat[14] == m.z[1] && e.o1324 == 7); }
		// rien : +0x1324 à 1, le z reprend celui d'entrée (4), sauf le bit 0 de +0x1e24 levé
		{ Monde m; VERIF(!essai(m, 0, 0, e, mat) && m.j == "sgS" && e.o1324 == 1 && e.position[2] == 4.0f); }
		{ Monde m; VERIF(!essai(m, 0, 3, e, mat) && e.o1324 == 1 && e.position[2] == 4.5f); }
		// le compte non nul, ou le saut : pas de seconde sonde
		{ Monde m; VERIF(!essai(m, 2, 0, e, mat) && m.j == "s" && mat[14] == 5.0f && e.o1324 == 1); }
		{ Monde m; m.saute = true; VERIF(!essai(m, 0, 0, e, mat) && m.j == "sg" && e.o1324 == 1); }
		printf("la sonde du sol (00481f20) : la seconde sonde à 0,77 m plus haut avec arg5, +0x1324 et le z d'entrée quand rien ne touche\n");
		// la montée (de 0x48240e à 0x482456) et la matrice de la sonde du sol (de 0x48280b à 0x4828cb)
		{ float z = 4.0f; VERIF(S::Montee(5.0f, &z) == (float)((4.0 - 5.0) - 0.05000000074505806) && z == (float)(5.0 + 0.05000000074505806));
		  float z2 = 4.0f; VERIF(S::Montee(4.0f, &z2) == 0.0f && z2 == 4.0f && S::Montee(3.0f, &z2) == 0.0f && z2 == 4.0f);
		  float src[17], dst[17]; for(int i = 0; i < 17; i++){ src[i] = (float)(i + 1); dst[i] = -1.0f; }
		  S::CopierLignes(dst, src); VERIF(dst[0] == 1.0f && dst[14] == 15.0f && dst[3] == -1.0f && dst[15] == -1.0f && dst[16] == -1.0f);
		  VERIF(S::Matrice14(src) == src);
		  // le piéton descend de 5 à 4 : tenu à 5,05, la matrice part de 5,05 (le z gardé 5 est dessous), la position rendue à 4
		  float pieton[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 2, 3, 0, 0}, mz[16];
		  float zp = 4.0f; const float mt = S::Montee(5.0f, &zp); pieton[14] = zp;
		  S::MatriceDuSol(mz, pieton, 5.0f, &zp, mt);
		  VERIF(mz[12] == 2.0f && mz[13] == 3.0f && mz[14] == (float)(5.0 + 0.05000000074505806) && fabsf(zp - 4.0f) < 1e-6f);
		  // sur le plat : le balayage a une longueur nulle ; il monte de 4 à 4,5 : la matrice part de 4,5 (le z gardé 4 est dessous) ;
		  // un z gardé plus haut (6) la remplace
		  pieton[14] = 4.0f; float z3 = 4.0f; S::MatriceDuSol(mz, pieton, 4.0f, &z3, S::Montee(4.0f, &z3)); VERIF(mz[14] == 4.0f && z3 == 4.0f);
		  pieton[14] = 4.5f; float z4 = 4.5f; S::MatriceDuSol(mz, pieton, 4.0f, &z4, S::Montee(4.0f, &z4)); VERIF(mz[14] == 4.5f && z4 == 4.5f);
		  S::MatriceDuSol(mz, pieton, 6.0f, &z4, 0.0f); VERIF(mz[14] == 6.0f && z4 == 4.5f); }
		printf("la montée et la matrice de la sonde du sol (00481f20) : 5 cm au-dessus de la hauteur d'avant quand il descend, un balayage vertical\n");
		// la boucle des côtés (de 0x482456 à 0x4827f0)
		{
			struct Cotes {
				std::string j; int touches = 0; uint16 code = 0xfffe; uint32 c2b110 = 0, c2b10c = 0; bool saute = false; int ns = 2;
				void Delier(const void *){ j += "d"; }
				uint16 Code(){ return code; } void PoserCode(uint16 c){ code = c; } void ViderCodes(){ j += "v"; }
				void Centre(float *c){ c[0] = 1; c[1] = 2; c[2] = 3; } float Rayon(){ return 1.0f; }
				void PoserC2b10b(uint8 o){ j += o ? "[" : "]"; }
				bool Un(){ if(touches > 0){ touches--; return true; } return false; }
				bool Proches(const float *, const float *ce, float r, S::Contact *){ j += "p"; return ce[2] == 3.0f && r == 1.0f && Un(); }
				bool Secteurs(const float *, const float *, float, S::Contact *){ j += "s"; return false; }
				int NombreSecteurs(){ return ns; }
				bool BalayerSecteur(const float *, int, S::Contact *c){ VERIF(c->fraction == 3.4028234663852886e+38f); c->fraction = 0.5f; j += "B"; return Un(); }
				uint32 C2b110(){ return c2b110; } uint32 C2b10c(){ return c2b10c; } bool SauteOuGrimpe(){ j += "g"; return saute; }
			};
			float mc[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 7, 8, 9, 0};
			auto boucle = [&](Cotes &m, S::Etat &e, uint32 &compte, bool camera){
				e.position[0] = 1; e.position[1] = 2; e.position[2] = 3;
				S::Contact c; c.fraction = 0.25f; c.normale[2] = 1.0f;
				const int n = S::BoucleDesCotes(e, mc, &c, &compte, camera, m);
				VERIF(c.normale[2] == 0.0f && c.entite == nullptr);
				return n; };
			// +0x13c0 nul : aucune passe ; +0x13a8 levé et +0x13ac nul : le contact +0x1864 oublié, la référence déliée
			{ Cotes m; S::Etat e; uint32 k = 5; e.o13a8 = 3; e.o1864[1] = 2.0f; e.o1874[2] = 4.0f; e.o1870 = &e;
			  VERIF(boucle(m, e, k, false) == 0 && m.j == "d" && e.o13a8 == 0 && e.o1864[1] == 0.0f && e.o1874[2] == 0.0f && e.o1870 == nullptr && k == 5 && m.code == 0xfffe); }
			{ Cotes m; S::Etat e; uint32 k = 0; e.o13a8 = 3; e.o13ac = 1; e.o1870 = &e; VERIF(boucle(m, e, k, false) == 0 && m.j.empty() && e.o13a8 == 3 && e.o1870 == &e); }
			// rien touché : une passe, le code de balayage monté (0xffff, puis 1 après 0045d6f0 à la passe suivante)
			{ Cotes m; S::Etat e; e.o13c0 = 1; uint32 k = 5; VERIF(boucle(m, e, k, false) == 1 && m.j == "ps" && k == 5 && m.code == 0xffff && e.position[0] == 1.0f); }
			// deux passes qui touchent, la troisième non : le compte monte de 2, la position reste
			{ Cotes m; S::Etat e; e.o13c0 = 1; m.touches = 2; uint32 k = 0; VERIF(boucle(m, e, k, false) == 3 && m.j == "psvpsps" && k == 2 && e.position[2] == 3.0f && m.code == 2); }
			// toujours touché : quatre passes, la position reposée sur la ligne +0x30 de la matrice, le compte remis à 0
			{ Cotes m; S::Etat e; e.o13c0 = 1; m.touches = 99; uint32 k = 0; VERIF(boucle(m, e, k, false) == 4 && k == 0 && e.position[0] == 7.0f && e.position[1] == 8.0f && e.position[2] == 9.0f); }
			// le joueur, 0xc2b110 au-dessus de 12, 0xc2b10c non nul, pas de saut : reposé dès la première passe ; 12 ne suffit pas
			{ Cotes m; S::Etat e; e.o13c0 = 1; e.type = 0xd; m.touches = 99; m.c2b110 = 13; m.c2b10c = 1; uint32 k = 3; VERIF(boucle(m, e, k, false) == 1 && m.j == "psg" && k == 0 && e.position[0] == 7.0f); }
			{ Cotes m; S::Etat e; e.o13c0 = 1; e.type = 0xd; m.touches = 99; m.c2b110 = 12; m.c2b10c = 1; uint32 k = 0; VERIF(boucle(m, e, k, false) == 4 && m.j.find('g') == std::string::npos); }
			{ Cotes m; S::Etat e; e.o13c0 = 1; e.type = 0xd; m.touches = 99; m.c2b110 = 13; m.c2b10c = 1; m.saute = true; uint32 k = 0; VERIF(boucle(m, e, k, false) == 4); }
			// +0x15f8 levé : chaque secteur par 0046c970, la fraction remise à FLT_MAX avant chacun
			{ Cotes m; S::Etat e; e.o13c0 = 1; e.o15f8 = 1; uint32 k = 0; VERIF(boucle(m, e, k, false) == 1 && m.j == "BB"); }
			// la caméra proche ([esp+0x17]) : les deux parcours sous 0xc2b10b levé, le code qui monte, puis les deux encore
			{ Cotes m; S::Etat e; e.o13c0 = 1; m.code = 3; uint32 k = 0; VERIF(boucle(m, e, k, true) == 1 && m.j == "[ps]ps" && m.code == 5); }
		}
		printf("la boucle des côtés (00481f20) : quatre passes au plus tant que les parcours touchent, puis la position d'avant le pas\n");
		// la pose au contact (de 0x482a22 à 0x482c73)
		VERIF(fabsf(S::SeuilC2b1a8() - 0.9396926f) < 1e-6f);
		struct Liens {
			std::string j; bool m14 = false;
			void Lier(const void *e){ j += "+"; j += *(const char *)e; } void Delier(const void *e){ j += "-"; j += *(const char *)e; }
			bool Methode14(const void *){ return m14; }
		};
		const char ea = 'a', eb = 'b';
		for(int i = 0; i < 16; i++) mat[i] = 0.0f;
		mat[12] = 1.0f; mat[13] = 2.0f; mat[14] = 3.0f;   // le départ du balayage
		S::Etat p; p.position[0] = 3.0f; p.position[1] = 2.0f; p.position[2] = 1.0f; p.o1758 = &ea;
		S::Contact c; c.point[0] = 7.0f; c.entite = &eb; c.normale[2] = 0.9f; c.o1c = 0x11; c.o20 = 0x2221; c.o22 = 0x2423; c.fraction = 0.505f;
		{ Liens l; S::PoserAuContact(p, mat, c, S::SeuilC2b1a8(), l);
		  const float f = (float)(0.505f - 0.004999999888241291);
		  VERIF(p.position[0] == (float)(1.0 + (float)(f * 2.0f)) && p.position[1] == 2.0f && p.position[2] == (float)(3.0 + (float)(f * -2.0f)));
		  VERIF(l.j == "-a+b" && p.o1758 == &eb && p.o1be == 0x23 && p.o174c[0] == 7.0f && p.o1768 == 0x11 && p.o1770 == 0.505f);
		  VERIF(p.o176c[0] == 0x21 && p.o176c[1] == 0x22 && p.o176c[2] == 0x23 && p.o176c[3] == 0x24 && p.o173c[2] == 0.9f && p.o175c[2] == 0.9f); }
		// la même entité : ni liée ni déliée ; sa méthode +0x14 vraie sur une pente de plus de 20° : +0x175c garde l'ancienne normale
		{ Liens l; l.m14 = true; c.normale[2] = 0.5f; S::PoserAuContact(p, mat, c, S::SeuilC2b1a8(), l);
		  VERIF(l.j == "" && p.o173c[2] == 0.5f && p.o175c[2] == 0.9f); }
		{ Liens l; l.m14 = true; c.normale[2] = 0.95f; S::PoserAuContact(p, mat, c, S::SeuilC2b1a8(), l); VERIF(p.o175c[2] == 0.95f); }
		printf("la pose au contact (00481f20) : la position à la fraction moins 0,005 du balayage, le contact du sol en +0x173c à +0x1770, la normale gardée sous 20°\n");
		// la vitesse au contact (de 0x482c73 à 0x4830fa)
		{ float r[3]; const float m14[16] = {0.0f, -1.0f, 0.0f};
		  VERIF(S::Droite(r, m14, [](float *){}) == r && r[1] == -1.0f);
		  bool place = false; S::Droite(r, nullptr, [&](float *){ place = true; }); VERIF(place);
		  float w[3] = {1.0f, 2.0f, 3.0f}; S::Multiplier(w, 0.5f); VERIF(w[0] == 0.5f && w[1] == 1.0f && w[2] == 1.5f); }
		// FUN_004734b0 : la droite tirée du cap, la première ligne de la matrice de FUN_0046db50 pour le même cap
		{ float r[3], pl[4] = {1.0f, 2.0f, 3.0f, 0.7f}, mp[16]; CPlacementMatrice::Matrice(pl, mp);
		  S::Droite(r, nullptr, [&](float *o){ S::DroiteParLePlacement(o, pl[3]); });
		  VERIF(fabsf(r[0] - mp[0]) < 1e-6f && fabsf(r[1] - mp[1]) < 1e-6f && r[2] == 0.0f);
		  const float a[3] = {1.0f, 2.0f, 3.0f}, b[3] = {4.0f, 5.0f, 6.0f}; float o[3]; S::ProduitVectoriel(o, a, b);
		  VERIF(o[0] == -3.0f && o[1] == 6.0f && o[2] == -3.0f); }
		struct Chute {
			int durs = 0; int droites = 0; float r[3] = {0.0f, -1.0f, 0.0f};
			void AtterrissageDur(){ durs++; } void Droite(float *o){ droites++; for(int i = 0; i < 3; i++) o[i] = r[i]; }
		};
		const float plat[3] = {0.0f, 0.0f, 1.0f};
		auto chute = [](float vx, float vy, float vz, uint32 o1474, uint32 o1318, uint8 sol){
			S::Etat e; e.vitesse[0] = vx; e.vitesse[1] = vy; e.vitesse[2] = vz; e.o1474 = o1474; e.o1318 = o1318; e.o1324 = 7; e.o1be = sol; return e; };
		// la vitesse z positive : +0x1324 à 0 seulement
		{ Chute m; S::Etat e = chute(1, 0, 0.5f, 1, 0, 0); S::VitesseAuContact(e, plat, m); VERIF(e.o1324 == 0 && e.vitesse[2] == 0.5f && e.o1318 == 0 && m.durs == 0); }
		// sans +0x1474 : la vitesse z à 0, +0x1318 à 1
		{ Chute m; S::Etat e = chute(1, 0, -1.0f, 0, 0, 0); S::VitesseAuContact(e, plat, m); VERIF(e.vitesse[2] == 0.0f && e.o1318 == 1 && e.o1324 == 0 && m.durs == 0); }
		// sur le plat, en tombant vite : l'atterrissage dur, v' = −1 × 0,9 gardé, la vitesse horizontale intacte (k horizontal nul)
		{ Chute m; S::Etat e = chute(1, 0, -1.0f, 1, 0, 0); S::VitesseAuContact(e, plat, m);
		  VERIF(m.durs == 1 && e.vitesse[2] == (float)(-1.0 - (0.10000000149011612 * 1.0f) * -1.0) && e.vitesse[0] == 1.0f && e.vitesse[1] == 0.0f && e.o1318 == 1); }
		// +0x1318 déjà levé, ou −0,3 juste : pas d'atterrissage dur
		{ Chute m; S::Etat e = chute(1, 0, -1.0f, 1, 1, 0); S::VitesseAuContact(e, plat, m); VERIF(m.durs == 0); }
		{ Chute m; S::Etat e = chute(1, 0, -0.30000001192092896f, 1, 0, 0); S::VitesseAuContact(e, plat, m); VERIF(m.durs == 0); }
		// une pente qui monte devant lui (n · h = −0,6, au-dessus de −0,707), la droite (0, −1, 0) perpendiculaire à n :
		// 0,5 × |r · n| = 0 sous 0,6 : le facteur 0,005
		{ Chute m; const float n[3] = {-0.6f, 0.0f, 0.8f}; S::Etat e = chute(2, 0, -0.5f, 1, 1, 0); S::VitesseAuContact(e, n, m);
		  const float vp = (float)(-0.5 - (0.10000000149011612 * 0.8f) * -0.5), d = (float)(0.8f * -vp);
		  const float kx = (float)(-0.6f * (float)(d * 0.004999999888241291));
		  VERIF(m.droites == 2 && e.vitesse[2] == vp && e.vitesse[0] == (float)(kx + 2.0f)); }
		// la même pente plus raide (n · h = −0,8, sous −0,707) : 0,1 ; une pente qui descend devant lui (n · h > 0) : 0,3 sans la droite
		{ Chute m; const float n[3] = {-0.8f, 0.0f, 0.6f}; S::Etat e = chute(2, 0, -0.5f, 1, 1, 0); S::VitesseAuContact(e, n, m);
		  const float vp = (float)(-0.5 - (0.10000000149011612 * 0.6f) * -0.5), d = (float)(0.6f * -vp);
		  VERIF(m.droites == 1 && e.vitesse[0] == (float)((float)(-0.8f * (float)(d * 0.10000000149011612)) + 2.0f)); }
		{ Chute m; const float n[3] = {0.6f, 0.0f, 0.8f}; S::Etat e = chute(2, 0, -0.5f, 1, 1, 0); S::VitesseAuContact(e, n, m);
		  const float vp = (float)(-0.5 - (0.10000000149011612 * 0.8f) * -0.5), d = (float)(0.8f * -vp);
		  VERIF(m.droites == 0 && e.vitesse[0] == (float)((float)(0.6f * (float)(d * 0.30000001192092896)) + 2.0f)); }
		// une surface particulière (8) : 0,3, et +0x1490 levé quand la droite longe la pente (n · h = −0,6 sous −0,15)
		{ Chute m; const float n[3] = {-0.6f, 0.0f, 0.8f}; S::Etat e = chute(2, 0, -0.5f, 1, 1, 8); S::VitesseAuContact(e, n, m);
		  VERIF(m.droites == 1 && e.o1490 == 1); }
		{ Chute m; m.r[1] = 0.0f; m.r[2] = 1.0f; const float n[3] = {-0.2f, 0.0f, 0.98f}; S::Etat e = chute(2, 0, -0.5f, 1, 1, 0x3a); S::VitesseAuContact(e, n, m);
		  VERIF(m.droites == 1 && e.o1490 == 0); }
		printf("la vitesse au contact (00481f20) : la chute amortie de 0,1 × n.z, la poussée le long de la pente (0,3, 0,1 ou 0,005), l'atterrissage dur sous −0,3\n");
		// l'atterrissage dur (de 0x482cea à 0x482d76), ses appelées
		{ S::Anneau a; for(uint32 x = 1; x <= 6; x++) S::Retenir(a, x); VERIF(a.rang == 1 && a.mots[0] == 5 && a.mots[1] == 6 && a.mots[4] == 4);
		  VERIF(S::Octet4255b0(0) == 0); }
		{ struct Chaine { const void *suivants[4]; int n476 = 0, n485 = 0; bool amb = true;
		    const void *Suivant(const void *e){ return suivants[*(const int *)e]; } bool F476470(const void *){ n476++; return amb; } void F485900(){ n485++; } };
		  const int p0 = 0, p1 = 1, p2 = 2, p3 = 3;
		  Chaine ch; ch.suivants[0] = &p1; ch.suivants[1] = &p2; ch.suivants[2] = nullptr; ch.suivants[3] = nullptr;
		  S::Composant2f0 c; c.porteur = &p0; c.o18 = 1000;
		  S::Noter(c, nullptr, 2000, ch); VERIF(c.o2c == 0 && c.o18 == 1000 && ch.n476 == 0);         // qui nul : rien
		  S::Noter(c, &p1, 2000, ch); VERIF(c.o2c == 0 && c.o18 == 1000);                           // p1 n'est pas le bout de la chaîne
		  S::Noter(c, &p2, 2000, ch); VERIF(c.o2c == 2 && ch.n485 == 1 && c.o18 == 2000);           // p2 l'est : 1 000 ms après, entre 500 et 10 000
		  S::Noter(c, &p2, 2300, ch); VERIF(c.o2c == 1 && ch.n485 == 1 && c.o18 == 2300);           // 300 ms : pas assez
		  S::Composant2f0 seul; seul.porteur = &p3; S::Noter(seul, &p3, 5000, ch); VERIF(seul.o2c == 0); }   // une chaîne vide
		struct Dur {
			std::string j; int32 mode = 2;
			void Noter2f0(){ j += "n"; } int32 ModeCamera(){ j += "c"; return mode; }
			void DemanderCamera(int32 a, int32 b, int32 c, int32 d, int32 e){ j += "D" + std::to_string(a) + std::to_string(b) + std::to_string(c) + std::to_string(d) + std::to_string(e); }
			uint8 Octet4255b0(){ j += "o"; return 0; } void Oter(float x){ j += x == 1.0f ? "-1" : "?"; }
		};
		{ Dur m; S::Etat e; e.type = 0xd; S::AtterrissageDur(e, 1234, m); VERIF(m.j == "ncD10100o-1" && e.o4cc == 1234 && e.anneau3bc.rang == 1); }
		{ Dur m; m.mode = 1; S::Etat e; e.type = 0xd; S::AtterrissageDur(e, 1, m); VERIF(m.j == "nco-1"); }
		{ Dur m; S::Etat e; e.type = 4; S::AtterrissageDur(e, 1, m); VERIF(m.j == "no-1"); }
		{ Dur m; S::Etat e; e.type = 0xd; e.o138c = 1; S::AtterrissageDur(e, 1, m); VERIF(m.j == "n" && e.o4cc == 1); }
		printf("l'atterrissage dur (00481f20) : un point de santé ôté, le retour de la caméra au joueur depuis une caméra de visée\n");
	}
	printf(echecs ? "test_armes : %d échec(s)\n" : "test_armes : tout passe\n", echecs);
	return echecs != 0;
}
