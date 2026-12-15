// La sonde d'un piéton contre les entités qui l'entourent : 0047fdb0 (appelée par 00481f20 en 0x48294e, la sonde du sol qui pose
// +0x1324) et les deux parcours qu'elle enchaîne. Le contact rendu est celui du balayage d'un CPhysical
// (CVolProjectile::ContactBalaye, src/objects/Projectiles.h) : la fraction +0x24 la plus petite gagne.
#pragma once
#include "../objects/Projectiles.h"

struct CSondePieton {
	typedef CVolProjectile::ContactBalaye Contact;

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
};
