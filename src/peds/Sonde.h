// La sonde d'un piéton contre les entités qui l'entourent : 0047fdb0 (appelée par 00481f20 en 0x48294e, la sonde du sol qui pose
// +0x1324) et les deux parcours qu'elle enchaîne. Le contact rendu est celui du balayage d'un CPhysical
// (CVolProjectile::ContactBalaye, src/objects/Projectiles.h) : la fraction +0x24 la plus petite gagne.
#pragma once
#include "../objects/Projectiles.h"
#include "../core/Pools.h"

struct CSondePieton {
	typedef CVolProjectile::ContactBalaye Contact;

	// Les entités proches d'un piéton, telles que FUN_0047a890 les relève et que FUN_0047ab70 (SondeProches) les parcourt.
	struct Proches {
		float o15e8[3] = {0, 0, 0};       // +0x15e8, +0x15ec, +0x15f0 : la position du dernier relevé
		int32 o15f4 = 0;                  // +0x15f4 : le nombre d'entrées
		bool o15f8 = false;               // +0x15f8 : levé, la sonde (Sonder) balaie les listes des secteurs au lieu de ce tableau
		const void *o1588[24] = {};       // +0x1588 : vingt-quatre références d'entités (0x18, le plafond lu en 0x47ab03)
	};

	// La méthode +0x78 d'une entité (l'emplacement 30 de sa table), que FUN_0047a890 lit : trois corps, lus à l'assembleur.
	// - FUN_0044bea0 (CEntity, et ce qui en hérite sans la redéfinir : CBuilding, CDummy, CPhysical, CPed, CPlayerPed, CVehicle,
	//   CAutomobile, CBike… ; de 0x44bea0 à 0x44beaa) : « cmp [ecx+0xcc],0 ; setne al » : son +0xcc n'est pas nul.
	static bool Methode78Entite(uint32 occ) { return occ != 0; }
	// - FUN_004cf210 (CObject, CCutsceneObject, CProjectile ; de 0x4cf210 à 0x4cf224) : 1 si son +0x48 et son +0x20 sont nuls tous
	//   deux, sinon 0 (eax entier).
	static int Methode78Objet(uint32 o48, uint32 o20) { return o48 == 0 && o20 == 0 ? 1 : 0; }
	// - FUN_0044cbc0 (CPropAnim ; de 0x44cbc0 à 0x44cbca) : son +0x174 n'est pas nul.
	static bool Methode78PropAnim(uint32 o174) { return o174 != 0; }

	// FUN_0050ec20 (ecx = un objet qui porte un rang de 16 bits en +0x10 : la fiche d'un modèle ou un effet ; lue à l'assembleur de
	// 0x50ec20 à 0x50ec49, 42 octets) : l'entrée de ce rang dans le pool 0xa76b28 (un CPool : ses entrées au mot 0xa76b28, ses
	// octets au mot 0xa76b2c, la taille d'une entrée au mot 0xa76b34). Nulle si le rang vaut 0xffff ou si l'octet de l'entrée (le
	// rang signé, movsx) a le bit 0x80 (libre).
	static const void *EntreeDuPool(uint16 rang, const CPool &pool) {
		if(rang == 0xffff) return nullptr;
		return pool.GetAt((int16)rang);
	}
	// FUN_00512610 (ecx = l'entité ; lue à l'assembleur de 0x512610 à 0x51263d, 46 octets) : l'emplacement 31 de la table de CEntity.
	// La fiche de son modèle (le mot signé +0x10e, table 0xc67738) ; sa première entrée par FUN_0050ec20, puis de chaque entrée la
	// suivante par FUN_0050ec20 sur elle (son +0x10). Vrai dès qu'une entrée a l'octet +0x38 non nul ; faux au bout de la chaîne.
	// `entree(rang)` rend l'entrée (FUN_0050ec20), avec `o10` et `o38`.
	template<class F> static bool EffetActif(uint16 premier, F &&entree) {
		for(const auto *e = entree(premier); e; e = entree(e->o10))
			if(e->o38 != 0) return true;
		return false;
	}

	// FUN_00478400(e) (méthode d'une référence, lue à l'assembleur de 0x478400 à 0x478430, 49 octets, ret 4) : la référence reçoit
	// l'entité. Rien si c'est déjà elle ; sinon l'ancienne, non nulle, est déliée (00465690), la nouvelle posée et, non nulle, liée
	// (00465680). Rend la référence.
	template<class D, class L>
	static const void **Affecter(const void **ref, const void *e, D &&delier, L &&lier) {
		if(e == *ref) return ref;
		if(*ref) delier(*ref);
		*ref = e;
		if(e) lier(e);
		return ref;
	}

	// FUN_0047a890() (méthode du piéton, lue à l'assembleur de 0x47a890 à 0x47ab66, 727 octets avec sa fin, sans argument ; appelée
	// par 00481f20 et 0047ace0) : le relevé des entités proches, le tableau +0x1588.
	// - Si FUN_004f11a0 sur 0xc3cc68 (le fondu de la caméra, CAreaManager) ne rend pas 0 : +0x15f8 levé, +0x15e8, +0x15ec et +0x15f0
	//   au réel 0x900f40 (1000), rien d'autre.
	// - D = +0x15e8 − la position (FUN_00414a20 ; la ligne +0x30 de la matrice +0x14, sinon +4) ; d² = (Dy² + Dx²) + Dz², arrondi en
	//   float. Rien de plus si d² est strictement sous le réel 0x8ff1e0 (1 ; fcomp, test ah,5, jnp : le non-ordonné relève) : le
	//   tableau d'avant reste.
	// - +0x15e8 reçoit la position. Le rayon (FUN_00465cc0) est demandé et jeté (fstp st(0)) ; le centre de la sphère du modèle dans
	//   le monde (FUN_00466b50). +0x15f4 à 0, +0x15f8 baissé ; le code de balayage (le mot 0xc1ae88) monte de 1, ou 1 après
	//   FUN_0045d6f0 quand il vaut 0xffff (CVolProjectile::CodeDeBalayage).
	// - Les secteurs de la liste +0x178 (le secteur en +8 du nœud, le suivant en +0x10) ; de chacun, les listes de rang 0 et 1 (les
	//   mots +0 et +4 du secteur). Un nœud : l'entité par FUN_0044a290 (quatre bits de piscine, quatorze d'indice), le suivant (les
	//   quatorze bits hauts, 0x3fff la fin, au mot 0xc0f788 + 4 × suivant) lu avant tout filtre. Pour chaque entité, dans l'ordre :
	//   passée si +0xc4 n'est pas nul, si son genre (+0x108 & 7) vaut 7, si 005ebb10 sur 0xd13730 rend vrai (elle suit un trajet :
	//   le contraire de SondeSecteurs, qui passe celles qui n'y sont pas), si son +0x10a vaut déjà le code ; sinon elle le reçoit.
	//   Puis les données de son modèle de collision (le +0x38 de FUN_0051ae00) : passée si elles sont nulles, si leurs nombres de
	//   triangles (+0x1c, 16 bits), de sphères (+0x1e) et de boîtes (+0x1f) sont tous nuls, ou si leur mot +0x18 n'est pas nul.
	//   Puis sa méthode +0x78 (Methode78Entite, Methode78Objet, Methode78PropAnim selon sa classe) : 1 → gardée si elle est de genre 1 et que FUN_00512610 puis FUN_0041c3f0 (CVolProjectile::Entre)
	//   rendent vrai, ou de genre 6 et que l'octet +0x2c de FUN_00520080 (sur la fiche de son modèle, table 0xc67738) n'est pas nul ;
	//   toute autre réponse que 0 et 1 la passe ; 0 → gardée. Gardée : passée si FUN_00465a50(centre, 4) (le réel 0x900b0c ;
	//   CVolProjectile::SphereTouche) est faux. Puis, avec déjà vingt-quatre entrées (+0x15f4 ≥ 0x18) : +0x15f8 levé et la fonction
	//   rend la main (le reste n'est pas parcouru) ; sinon l'entrée +0x15f4 reçoit l'entité (FUN_00478400, Affecter) et +0x15f4 monte.
	// Les entrées au-delà du nouveau compte ne sont pas déliées. `m` porte Fondu() (FUN_004f11a0 non nul), Position(moi, sortie),
	// Centre(moi, sortie) (FUN_00466b50), Rayon(moi) (FUN_00465cc0), Code(), PoserCode(code), ViderCodes(), NombreSecteurs(moi),
	// Liste(moi, s, rang), Entite(piscine, indice), Noeud(suivant), Recherche(e), Volume(e) (les données +0x38 du modèle,
	// CVolProjectile::VolumeBalaye), Methode78(e), Effets(e) (FUN_00512610, EffetActif), Entre(e) (FUN_0041c3f0), Octet2c(e) (FUN_00520080),
	// Sphere(e, centre, rayon), Lier(e), Delier(e).
	template<class E, class M>
	static void ReleverProches(E *moi, Proches &p, M &m) {
		if(m.Fondu()){
			p.o15f8 = true;
			p.o15e8[0] = p.o15e8[1] = p.o15e8[2] = 1000.0f;
			return;
		}
		float pos[3];
		m.Position(moi, pos);
		float D[3];
		for(int k = 0; k < 3; k++) D[k] = (float)((double)p.o15e8[k] - pos[k]);
		float d2 = (float)(((double)D[1] * D[1] + (double)D[0] * D[0]) + (double)D[2] * D[2]);
		if(d2 < 1.0f) return;
		for(int k = 0; k < 3; k++) p.o15e8[k] = pos[k];
		(void)m.Rayon(moi);
		float centre[3];
		m.Centre(moi, centre);
		p.o15f4 = 0;
		p.o15f8 = false;
		bool remis = false;
		uint16 code = CVolProjectile::CodeDeBalayage(m.Code(), &remis);
		if(remis) m.ViderCodes();
		m.PoserCode(code);
		auto lier = [&](const void *x){ m.Lier(x); };
		auto delier = [&](const void *x){ m.Delier(x); };
		int ns = m.NombreSecteurs(moi);
		for(int s = 0; s < ns; s++)
			for(int rang = 0; rang < 2; rang++){
				const uint32 *noeud = m.Liste(moi, s, rang);
				while(noeud){
					uint32 mot = *noeud;
					E *e = m.Entite((int)(mot & 0xf), (int)((mot >> 4) & 0x3fff));
					uint32 suivant = mot >> 18;
					noeud = suivant == 0x3fff ? nullptr : m.Noeud(suivant);
					int genre = e->o108 & 7;
					if(e->oc4 != 0 || genre == 7 || m.Recherche(e)) continue;
					if(e->o10a == code) continue;
					e->o10a = code;
					const CVolProjectile::VolumeBalaye *d = m.Volume(e);
					if(d == nullptr || (d->o1c == 0 && d->o1e == 0 && d->o1f == 0) || d->o18 != 0) continue;
					int r = m.Methode78(e);
					if(r == 1){
						if(genre == 1){ if(!m.Effets(e) || !m.Entre(e)) continue; }
						else if(genre == 6){ if(m.Octet2c(e) == 0) continue; }
						else continue;
					}else if(r != 0) continue;
					if(!m.Sphere(e, centre, 4.0f)) continue;
					if(p.o15f4 >= 0x18){ p.o15f8 = true; return; }
					Affecter(&p.o1588[p.o15f4], e, delier, lier);
					p.o15f4++;
				}
			}
	}

	// FUN_0047ab70(arg1, centre, rayon, meilleur, arg5) (méthode du piéton, lue à l'assembleur de 0x47ab70 à 0x47accf, 354 octets,
	// ret 0x14) : les entités proches du piéton, le tableau de pointeurs +0x1588 compté par +0x15f4.
	// - La fraction du meilleur (+0x24) part du réel 0x9009b8 (FLT_MAX) ; ses autres champs ne sont pas touchés.
	// - Pour chaque entrée : passée si le pointeur est nul, si +0x20 est nul, si +0x1c et +0x60 sont nuls tous deux, si le bit
	//   1 << l'octet 0xa147e0 manque à l'octet +0xb de la fiche de son modèle (le mot court signé +0x10e, table 0xc67738), si +0xf4
	//   n'est pas nul (le filtre d'entrée de FUN_0041c3f0, CVolProjectile::Entre, sans le +0x100 de 0046c4b0), ou si
	//   FUN_00465a50(centre, rayon) (CVolProjectile::SphereTouche) est faux. Aucun code de balayage (+0x10a) n'est lu ni posé.
	// - Un contact local mis à zéro à la main (les trois réels de +0x0 et de +0x10, la référence +0xc nulle, la fraction au réel
	//   0x9009b8 ; ni le constructeur 00415e50 ni +0x1c, +0x20, +0x22), puis la méthode +0xa4 du piéton (arg1, l'entité, &local,
	//   arg5). Non nulle, et la fraction du meilleur strictement au-dessus de celle du local (fld local, fld meilleur, fcompp, test
	//   ah,0x41, jne : l'égalité et le non-ordonné passent) : le meilleur copie le local (FUN_0046a920, Copier) et se lie à
	//   l'entité (FUN_0045f0a0, LierEntite) ; la fonction rendra vrai. Le local, lui, n'est pas lié à l'entité (0046c4b0 le fait).
	// - La référence du local, non nulle, est déliée (00465690 ; les deux branches de la comparaison au mot 0xc2a8e8 poussent la
	//   même adresse).
	// `m` porte : NombreProches(moi) (+0x15f4), Proche(moi, i) (l'entrée i de +0x1588), BitDuModele(e), Sphere(e, centre, rayon)
	// (FUN_00465a50), Tester(moi, arg1, e, &local, arg5) (la méthode +0xa4), Lier(e), Delier(e) (00465680, 00465690).
	template<class E, class A, class M>
	static bool SondeProches(E *moi, A arg1, const float *centre, float rayon, Contact *meilleur, bool arg5, M &m) {
		meilleur->fraction = 3.4028234663852886e+38f;
		auto lier = [&](const void *x){ m.Lier(x); };
		auto delier = [&](const void *x){ m.Delier(x); };
		bool touche = false;
		int n = m.NombreProches(moi);
		for(int i = 0; i < n; i++){
			E *e = m.Proche(moi, i);
			if(e == nullptr || e->o20 == 0) continue;
			if(e->o1c == 0 && e->o60 == 0) continue;
			if(!m.BitDuModele(e) || e->of4 != 0) continue;
			if(!m.Sphere(e, centre, rayon)) continue;
			Contact local;
			if(m.Tester(moi, arg1, e, &local, arg5) != 0 && local.fraction < meilleur->fraction){
				meilleur->Copier(local, delier, lier);
				meilleur->LierEntite(e, delier, lier);
				touche = true;
			}
			local.Defaire(delier);
		}
		return touche;
	}

	// FUN_0047af60(arg1, centre, rayon, meilleur, arg5) (méthode du piéton, lue à l'assembleur de 0x47af60 à 0x47b20b, 686 octets,
	// ret 0x14) : les entités des secteurs du piéton. Rien (faux, le meilleur intact) si son octet +0x1e25 n'est pas nul. Sinon la
	// fraction du meilleur part du réel 0x9009b8 et le code de balayage (le mot 0xc1ae88) est lu une fois. Les secteurs : la liste
	// +0x178 (le secteur en +8 du nœud, le suivant en +0x10) ; de chacun, les trois listes de rang 1 à 3 (les mots +4, +8, +0xc du
	// secteur ; celle de rang 0 n'est pas parcourue). Un nœud de liste est un mot (quatre bits de piscine, quatorze d'indice,
	// quatorze du suivant, 0x3fff la fin ; l'entité par FUN_0044a290, le suivant au mot 0xc0f788 + 4 × suivant, lu avant tout
	// filtre). Pour chaque entité, dans l'ordre :
	// - un piéton (+0x108 & 7 == 3) est passé si c'est lui-même, si l'octet 0xc2b10b vaut 1 ou si arg5 n'est pas nul ; une autre
	//   entité est passée si sa méthode +0x10 rend vrai et que l'octet +0x1c98 du piéton (mort) n'est pas nul ;
	// - passée si son genre vaut 7, si +0xc4 n'est pas nul (un projectile), ou, de genre 6 ou 4, si 005ebb10(entité) sur
	//   0xd13730 rend faux ;
	// - passée si son +0x10a vaut déjà le code ; sinon elle le reçoit (après les filtres du genre, au contraire de 0046c4b0) ;
	// - le filtre d'entrée (+0x20, +0x1c ou +0x60, le bit du modèle, +0xf4 nul) ; puis FUN_00465bc0(centre, rayon), la sphère qui
	//   grandit de la vitesse (CVolProjectile::SpheresSeTouchent) ;
	// - passée si FUN_004760b0 (IgnorePieton), puis FUN_004761a0 (ProjectileIgnore), sont vraies : appelées pour toute entité, ecx
	//   restant le piéton (004760b0 n'écrit pas ecx) ; si le mot +0x13b4 du piéton est nul et que l'entité est la cible de son
	//   composant de visée (FUN_004d5980 sur +0x1c8) ; si FUN_00476160 (IgnoreSonGenre2) ou FUN_00476270 (IgnoreGenre2Lie) est
	//   vraie ; si FUN_006838d0 (le ballon prisonnier actif) est vraie, que l'entité est de genre 4 et que son octet +0x20a vaut 7 ;
	// - un contact neuf (FUN_00415e50), la méthode +0xa4 du piéton (arg1, l'entité, &local, arg5) ; non nulle et « fld local, fld
	//   meilleur, fcompp, test ah,0x41, jnp » : le meilleur est pris quand sa fraction est strictement au-dessus de celle du local
	//   ou non ordonnée (le non-ordonné copie ici, au contraire de 0047ab70) ; il copie le local (FUN_0046a920), se lie à l'entité
	//   (FUN_0045f0a0), et la fonction rendra vrai. Le local est défait (FUN_004153b0) ; il n'est pas lié à l'entité.
	// `m` porte, en plus de ceux de SondeProches : HorsSecteurs(moi) (+0x1e25), Mort(moi) (+0x1c98), Code(), NombreSecteurs(moi),
	// Liste(moi, s, rang) (le premier nœud, nul si vide), Entite(piscine, indice), Noeud(suivant), SansPietons() (0xc2b10b),
	// Methode10(e), Recherche(e) (005ebb10 sur 0xd13730 : l'entité est-elle dans la table des suiveurs de trajet, CSuiveursTrajet::Trouver), Spheres(e, centre, rayon), IgnorePieton(moi, e), ProjectileIgnore(moi, e),
	// SansCibleTenue(moi) (+0x13b4 nul), Cible(moi) (FUN_004d5980), IgnoreSonGenre2(moi, e), IgnoreGenre2Lie(moi, e), BallonActif(),
	// Octet20a(e).
	template<class E, class A, class M>
	static bool SondeSecteurs(E *moi, A arg1, const float *centre, float rayon, Contact *meilleur, bool arg5, M &m) {
		if(m.HorsSecteurs(moi)) return false;
		meilleur->fraction = 3.4028234663852886e+38f;
		uint16 code = m.Code();
		auto lier = [&](const void *x){ m.Lier(x); };
		auto delier = [&](const void *x){ m.Delier(x); };
		bool touche = false;
		int ns = m.NombreSecteurs(moi);
		for(int s = 0; s < ns; s++)
			for(int rang = 1; rang <= 3; rang++){
				const uint32 *noeud = m.Liste(moi, s, rang);
				while(noeud){
					uint32 mot = *noeud;
					E *e = m.Entite((int)(mot & 0xf), (int)((mot >> 4) & 0x3fff));
					uint32 suivant = mot >> 18;
					noeud = suivant == 0x3fff ? nullptr : m.Noeud(suivant);
					int genre = e->o108 & 7;
					if(genre == 3){
						if(e == moi || m.SansPietons() || arg5) continue;
					}else if(m.Methode10(e) && m.Mort(moi)) continue;
					if(genre == 7 || e->oc4 != 0) continue;
					if((genre == 6 || genre == 4) && !m.Recherche(e)) continue;
					if(e->o10a == code) continue;
					e->o10a = code;
					if(e->o20 == 0 || (e->o1c == 0 && e->o60 == 0) || !m.BitDuModele(e) || e->of4 != 0) continue;
					if(!m.Spheres(e, centre, rayon)) continue;
					if(m.IgnorePieton(moi, e) || m.ProjectileIgnore(moi, e)) continue;
					if(m.SansCibleTenue(moi) && m.Cible(moi) == e) continue;
					if(m.IgnoreSonGenre2(moi, e) || m.IgnoreGenre2Lie(moi, e)) continue;
					if(m.BallonActif() && genre == 4 && m.Octet20a(e) == 7) continue;
					Contact local;
					if(m.Tester(moi, arg1, e, &local, arg5) != 0 && !(local.fraction >= meilleur->fraction)){
						meilleur->Copier(local, delier, lier);
						meilleur->LierEntite(e, delier, lier);
						touche = true;
					}
					local.Defaire(delier);
				}
			}
		return touche;
	}

	// FUN_0047fdb0(arg1, centre, rayon, meilleur, arg5) (méthode du piéton, lue à l'assembleur de 0x47fdb0 à 0x47ff72, 453 octets,
	// ret 0x14 ; 00481f20 l'appelle en 0x48294e, la sonde du sol) :
	// - un contact local mis à zéro à la main (0x47fdbc à 0x47fdef : six réels nuls, la référence +0xc nulle, la fraction au réel
	//   0x9009b8) ; l'octet rendu à 0 ;
	// - le code de balayage (le mot 0xc1ae88) monte de 1, ou, quand il vaut 0xffff (cmp, jae), FUN_0045d6f0 puis 1
	//   (CVolProjectile::CodeDeBalayage) ;
	// - l'octet +0x15f8 du piéton nul : FUN_0047ab70(arg1, centre, rayon, &local, 1) (SondeProches) puis, si l'octet du 5e argument
	//   est nul, FUN_0047af60(arg1, centre, rayon, &local, 1) (SondeSecteurs) ; après chacune qui rend vrai, l'octet rendu passe à 1
	//   et, la fraction du meilleur strictement au-dessus de celle du local (fcompp, test ah,0x41, jne), le meilleur copie le local
	//   (FUN_0046a920) ; le meilleur n'est pas remis à FLT_MAX : c'est à l'appelante ;
	// - l'octet +0x15f8 levé : pour chaque secteur de la liste +0x178 (le secteur en +8 du nœud, le suivant en +0x10), la fraction
	//   du local remise au réel 0x9009b8, puis les listes de rang 0 et 1 du secteur, et aussi 2 et 3 si l'octet du 5e argument est
	//   nul (« sete cl ; lea ecx,[ecx+ecx*1+2] » en 0x47fec5), chacune par FUN_0046c4b0(arg1, &liste, &local, 1)
	//   (CVolProjectile::BalayerListe, son 4e argument à 1 : les piétons passés) ; même règle après chaque liste qui rend vrai ;
	// - la référence du local, non nulle, déliée (00465690) ; rend l'octet.
	// `m` porte, en plus de ceux des deux parcours : Code(), PoserCode(code), ViderCodes() (FUN_0045d6f0), ParListes(moi) (+0x15f8),
	// Liste(moi, s, rang) (ici aussi le rang 0) et BalayerListe(moi, arg1, nœud, &local) (FUN_0046c4b0 avec 1).
	template<class E, class A, class M>
	static bool Sonder(E *moi, A arg1, const float *centre, float rayon, Contact *meilleur, bool arg5, M &m) {
		Contact local;
		bool touche = false;
		auto lier = [&](const void *x){ m.Lier(x); };
		auto delier = [&](const void *x){ m.Delier(x); };
		bool remis = false;
		uint16 code = CVolProjectile::CodeDeBalayage(m.Code(), &remis);
		if(remis) m.ViderCodes();
		m.PoserCode(code);
		auto garder = [&]{ touche = true; if(local.fraction < meilleur->fraction) meilleur->Copier(local, delier, lier); };
		if(!m.ParListes(moi)){
			if(SondeProches(moi, arg1, centre, rayon, &local, true, m)) garder();
			if(!arg5 && SondeSecteurs(moi, arg1, centre, rayon, &local, true, m)) garder();
		}else{
			int listes = arg5 ? 2 : 4;
			int ns = m.NombreSecteurs(moi);
			for(int s = 0; s < ns; s++){
				local.fraction = 3.4028234663852886e+38f;
				for(int rang = 0; rang < listes; rang++)
					if(m.BalayerListe(moi, arg1, m.Liste(moi, s, rang), &local)) garder();
			}
		}
		local.Defaire(delier);
		return touche;
	}
};
