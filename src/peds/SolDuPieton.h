// La réponse d'un piéton à la sonde du sol, dans 00481f20 (5 656 octets, ret 8 ; appelée par ProcessCollision 004839c0 et par
// 00483540). Elle est lue à l'assembleur de l'appel de la sonde (0x48294e) à la remise de la référence du contact (0x483156),
// et recréée ici par morceaux, dans l'ordre de l'assembleur. Ce qui précède l'appel (du début de 00481f20 à 0x48294e) n'est lu qu'en
// partie : la montée (0x48240e), la boucle des côtés (de 0x482456 à 0x4827f0, lue le 22.12) et la matrice de la sonde (0x48280b).
// Les fonctions qu'elle appelle passent par `m`.
#pragma once
#include "../objects/Projectiles.h"
#include "../collision/Balayes.h"
#include "ContactPieton.h"
#include <cmath>

struct CSolDuPieton {
	typedef CVolProjectile::ContactBalaye Contact;

	// FUN_0048be00(x) (méthode du composant +0x3bc d'un piéton, lue à l'assembleur de 0x48be00 à 0x48be2b, ret 4) : le rang +0x148
	// monte de 1 (« add ; cmp 5 ; jl », signé) et repart à 0 à 5 ; le mot de ce rang dans les cinq de +0x134 reçoit x.
	struct Anneau { uint32 mots[5] = {0, 0, 0, 0, 0}; int32 rang = 0; };
	static void Retenir(Anneau &a, uint32 x) {
		a.rang++;
		if(a.rang >= 5) a.rang = 0;
		a.mots[a.rang] = x;
	}
	// FUN_004255b0 (lue à l'assembleur de 0x4255b0 à 0x4255b5, 6 octets) : l'octet 0xbceb1e. Il est dans le .bss (0 au départ) et
	// cette lecture est la seule occurrence de son adresse dans le binaire.
	static uint8 Octet4255b0(uint8 bceb1e) { return bceb1e; }
	// FUN_00485930(qui) (méthode du composant +0x2f0 d'un piéton, lue à l'assembleur de 0x485930 à 0x4859a3, ret 4) : e = le mot
	// +0x2f4 du porteur (le premier mot du composant), puis, tant que le +0x2f4 de e n'est pas nul, e = ce mot : le dernier non
	// nul de la chaîne. qui non nul, e non nul et égal à qui : +0x2c à 1 ; puis FUN_00476470 sur le porteur (ecx reste le
	// porteur) vraie, et l'horloge (0xc1a9b4) strictement au-dessus de +0x18 + 500 et strictement sous +0x18 + 10 000 (sans
	// signe) : +0x2c à 2 et FUN_00485900 sur le composant (CScriptPedPool::QuitterSonMeneur) ; +0x18 reçoit l'horloge. Avec qui nul (la réponse au contact) : rien.
	// `m` porte : Suivant(e) (le mot +0x2f4), F476470(porteur), F485900().
	struct Composant2f0 { const void *porteur = nullptr; uint32 o18 = 0, o2c = 0; };
	template<class M>
	static void Noter(Composant2f0 &c, const void *qui, uint32 maintenant, M &m) {
		const void *e = m.Suivant(c.porteur);
		while(e){ const void *s = m.Suivant(e); if(!s) break; e = s; }
		if(!qui || !e || e != qui) return;
		c.o2c = 1;
		if(m.F476470(c.porteur) && maintenant > c.o18 + 500u && maintenant < c.o18 + 10000u){ c.o2c = 2; m.F485900(); }
		c.o18 = maintenant;
	}

	// Ce que la réponse lit et écrit du piéton, sous le nom de son offset.
	struct Etat {
		float position[3] = {0, 0, 0};  // la position : la ligne +0x30 de la matrice +0x14 si elle existe, sinon +4, +8, +0xc
		uint8 o1e24 = 0;                // l'octet +0x1e24 (son bit 0 seul est lu ici)
		uint32 o1324 = 0;               // +0x1324 : 1 quand la sonde du sol ne touche rien, 0 sinon
		uint8 o1be = 0;                 // +0x1be : l'octet +0x22 du contact du sol
		float o173c[3] = {0, 0, 0};     // +0x173c, +0x1740, +0x1744 : la normale du contact du sol (+0x1744, lu par le glissement)
		float o174c[3] = {0, 0, 0};     // +0x174c, +0x1750, +0x1754 : son point
		const void *o1758 = nullptr;    // +0x1758 : son entité (une référence, liée et déliée)
		float o175c[3] = {0, 0, 0};     // +0x175c, +0x1760, +0x1764 : la normale du sol gardée (pas sur une pente trop raide)
		uint32 o1768 = 0;               // +0x1768 : le mot +0x1c du contact
		uint8 o176c[4] = {0, 0, 0, 0};  // +0x176c à +0x176f : les octets +0x20 à +0x23 du contact
		float o1770 = 0.0f;             // +0x1770 : sa fraction
		float vitesse[3] = {0, 0, 0};   // +0x124, +0x128, +0x12c : la vitesse de CPhysical
		uint32 o1474 = 0;               // +0x1474 : le déplacement de CPhysical (voir DeplacementPieton.h)
		uint32 o1318 = 0;               // +0x1318 : mis à 0 avant la sonde (0x4827f6), à 1 par la réponse au contact
		uint32 o1490 = 0;               // +0x1490 : mis à 1 sur une surface particulière quand la droite du piéton longe la pente
		int32 type = 0;                 // +0x1310 : 0xd pour le joueur
		uint32 o1344 = 0, o138c = 0;    // +0x1344 (le drapeau 12) et +0x138c (invulnérable, 30)
		uint32 o4cc = 0;                // +0x4cc (+0x110 du composant +0x3bc) : l'instant du dernier atterrissage dur
		uint32 o13c0 = 0;               // +0x13c0 : non nul, la boucle des côtés fait ses quatre passes (écrit à 1 par PedReset)
		uint32 o13a8 = 0, o13ac = 0;    // +0x13a8, +0x13ac : +0x13a8 levé et +0x13ac nul, le contact +0x1864 est oublié
		float o1864[3] = {0, 0, 0};     // +0x1864 à +0x186c, et +0x1874 à +0x187c : remis au vecteur 0xbcc564
		const void *o1870 = nullptr;    // +0x1870 : une référence, déliée et mise à nul avec eux
		float o1874[3] = {0, 0, 0};
		uint8 o15f8 = 0;                // +0x15f8 : levé, la boucle des côtés passe par les secteurs (FUN_0046c970)
		Anneau anneau3bc;               // +0x4f0 à +0x504 (+0x134 à +0x148 du composant +0x3bc)
	};

	// FUN_004735a0(sortie) (méthode du piéton, lue à l'assembleur de 0x4735a0 à 0x4735cf, ret 4) : la droite du piéton. La
	// matrice +0x14 non nulle : ses trois premiers réels (la première ligne) copiés dans la sortie ; sinon FUN_004734b0(sortie) sur
	// son placement (+4 : DroiteParLePlacement). Elle rend la sortie.
	template<class F>
	static float *Droite(float *sortie, const float *matrice14, F &&parLePlacement) {
		if(matrice14){ for(int i = 0; i < 3; i++) sortie[i] = matrice14[i]; return sortie; }
		parLePlacement(sortie);
		return sortie;
	}
	// FUN_004145e0(sortie, a, b) (cdecl, lue à l'assembleur de 0x4145e0 à 0x41461a ; déjà comptée, Balayes.h la cite dans le
	// test général) : le produit vectoriel a × b, dans l'ordre de ses instructions (« fsubp st(1),st », de e9 : le premier produit
	// moins le second) : x = a.y b.z − a.z b.y, y = a.z b.x − b.z a.x, z = b.y a.x − a.y b.x, chacun arrondi en float.
	static void ProduitVectoriel(float *o, const float *a, const float *b) {
		o[0] = (float)((double)a[1] * b[2] - (double)a[2] * b[1]);
		o[1] = (float)((double)a[2] * b[0] - (double)b[2] * a[0]);
		o[2] = (float)((double)b[1] * a[0] - (double)a[1] * b[0]);
	}
	// FUN_004734b0(sortie) (méthode d'un placement, lue à l'assembleur de 0x4734b0 à 0x473513, ret 4 ; FUN_004735a0 l'appelle sur
	// +4 quand le piéton n'a pas de matrice) : sur sa pile, u = (0, 0, 1) (fldz, fst, fld1) et v = (−sin c, cos c, 0), le cap c
	// étant le réel +0xc du placement (0085aec0 puis « fchs », 0085ad50, chacun arrondi en float par fstp / fld) ; puis
	// FUN_004145e0(sortie, &v, &u) (les trois push comptés : la sortie, v en [esp+0x10] du cadre, u en [esp+0x4]) : v × u =
	// (cos c, sin c, 0), la première ligne de la matrice que FUN_00412ad0 tire du même cap. Elle rend la sortie.
	static float *DroiteParLePlacement(float *sortie, float cap) {
		const float u[3] = {0.0f, 0.0f, 1.0f};
		const float sn = (float)std::sin((double)cap), cs = (float)std::cos((double)cap);
		const float v[3] = {-sn, cs, 0.0f};
		ProduitVectoriel(sortie, v, u);
		return sortie;
	}
	// FUN_0088a490(k) (méthode d'un vecteur, lue à l'assembleur de 0x88a490 à 0x88a4ae, ret 4) : chaque composante fois k,
	// arrondie en float.
	static void Multiplier(float *v, float k) {
		v[0] = (float)((double)v[0] * k); v[1] = (float)((double)v[1] * k); v[2] = (float)((double)k * v[2]);
	}

	// FUN_008dbf60 (un initialiseur du programme, absent de l'index : non compté ; lu à l'assembleur de 0x8dbf60 à 0x8dbf79, 26 octets) : le réel 0xc2b1a8 reçoit
	// le cosinus (0085ad50) du double 0x90d1e8 (0,3490658700466156 : 20°), arrondi en float. 0,9397 : le seuil d'une pente,
	// lu par la réponse au contact et par le glissement (FUN_0047a130, `seuilJoueur`).
	static float SeuilC2b1a8() { return (float)std::cos(0.3490658700466156); }

	// Le passage de 0x482a22 à 0x482c73 : la réponse au contact, sa première partie (la pose au contact).
	// - La position : la différence (FUN_00414a20, chaque composante arrondie) de la position du piéton (la ligne +0x30 de sa
	//   matrice +0x14, sinon +4) et de la ligne +0x30 de la matrice de la sonde ([esp+0xf0] : le point d'où le balayage part) ;
	//   f = la fraction du contact moins le double 0x90c740 (0,004999999888241291), arrondie en float ; chaque composante de la
	//   différence fois f, arrondie ; la somme avec le départ (FUN_00412850). La position est posée là : la ligne +0x30 de la
	//   matrice +0x14 si elle existe (son quatrième mot reçoit [esp+0x30], non suivi), et dans tous les cas +4, +8, +0xc.
	// - L'octet +0x1be reçoit l'octet +0x22 du contact ; +0x174c le point (+0) ; +0x1758 l'entité (+0xc) quand elle change :
	//   l'ancienne, non nulle, déliée (00465690), la nouvelle posée puis, non nulle, liée (00465680) ; +0x1768 le mot +0x1c ; les
	//   octets +0x176c à +0x176f les octets +0x20 à +0x23 ; +0x1770 la fraction ; +0x173c la normale (+0x10).
	// - La méthode +0x14 de l'entité (« call [edx+0x14] » en 0x482c34, appelée sans tester l'entité : touchée, elle n'est pas
	//   nulle) fausse, ou le réel 0xc2b1a8 strictement sous le z de la normale (fld z, fld 0xc2b1a8, fcompp, test ah,5, jp : le
	//   seuil au-dessus ou égal, ou non ordonné, passe) : +0x175c reçoit la normale. Sinon (une pente de plus de 20° sur une
	//   entité dont la méthode +0x14 est vraie) +0x175c garde l'ancienne.
	// `m` porte : Lier(e), Delier(e) et Methode14(e) (la méthode +0x14 de l'entité : 00828240, faux, pour un CObject).
	template<class M>
	static void PoserAuContact(Etat &moi, const float *matrice, const Contact &c, float seuil, M &m) {
		const float *a = matrice + 12;
		float d[3], v[3];
		for(int i = 0; i < 3; i++) d[i] = (float)((double)moi.position[i] - a[i]);
		const float f = (float)((double)c.fraction - 0.004999999888241291);
		for(int i = 0; i < 3; i++) v[i] = (float)((double)f * d[i]);
		for(int i = 0; i < 3; i++) moi.position[i] = (float)((double)a[i] + v[i]);
		moi.o1be = (uint8)(c.o22 & 0xff);
		for(int i = 0; i < 3; i++) moi.o174c[i] = c.point[i];
		if(c.entite != moi.o1758){
			if(moi.o1758) m.Delier(moi.o1758);
			moi.o1758 = c.entite;
			if(c.entite) m.Lier(c.entite);
		}
		moi.o1768 = c.o1c;
		moi.o176c[0] = (uint8)(c.o20 & 0xff); moi.o176c[1] = (uint8)(c.o20 >> 8);
		moi.o176c[2] = (uint8)(c.o22 & 0xff); moi.o176c[3] = (uint8)(c.o22 >> 8);
		moi.o1770 = c.fraction;
		for(int i = 0; i < 3; i++) moi.o173c[i] = c.normale[i];
		if(!m.Methode14(c.entite) || seuil < c.normale[2])
			for(int i = 0; i < 3; i++) moi.o175c[i] = moi.o173c[i];
	}

	// FUN_004747d0 (la méthode +0x70 de CPed, l'emplacement 28 de la table 0x90d0d4 ; lue à l'assembleur de 0x4747d0 à 0x4747e0,
	// 17 octets) : le réel 0xcf311c ajouté à lui-même (fadd st(0),st), arrondi en float par la pile (fstp, fld [esp]). 0xcf311c
	// vaut 0,35 (écrit en 0x571500 par CTempColModels::Initialise) : 0,7.
	static float Methode70(float cf311c) { return (float)((double)cf311c + cf311c); }

	// FUN_008b5f90 (lue à l'assembleur de 0x8b5f90 à 0x8b5f93) : « mov eax,[ecx+0x14] ; ret » : le pointeur de la matrice
	// +0x14 d'une entité, sans repli sur son placement.
	static const float *Matrice14(const float *o14) { return o14; }
	// FUN_004125d0(source) (méthode d'une matrice, lue à l'assembleur de 0x4125d0 à 0x41261c, ret 4) : les trois réels des quatre
	// lignes (+0x0, +0x10, +0x20, +0x30) copiés par fld / fstp ; ni les quatrièmes mots ni le mot +0x40 (au contraire de
	// FUN_004128c0, CContactPieton::CopierMatrice).
	static void CopierLignes(float *m, const float *source) {
		for(int l = 0; l < 4; l++) for(int i = 0; i < 3; i++) m[l * 4 + i] = source[l * 4 + i];
	}
	// Le passage de 0x48240e à 0x482456 : la montée [esp+0x44], mise à 0 juste avant (0x482405). A = [esp+0x134], le z de la
	// position copié en 0x48224a ; B = [esp+0xf8], le z de la ligne +0x30 de la matrice de la sonde ([esp+0xc0]), posée en
	// 0x4821bf depuis +0x1564 (la position d'avant le pas, gardée par 0047d510 : CDeplacementPieton::posAvant). « fld A ; fld B ;
	// fcom st(1) ; test ah,0x41 ; jne » : B strictement au-dessus de A (le piéton descend) seulement. Alors « fsubp st(2),st »
	// (de ea) puis « fsub st(2),st » (dc ea) : la montée = (A − B) − le double 0x900c18 (0,05000000074505806), arrondie ; et le z
	// de la position (la ligne +0x30 de la matrice +0x14, sinon +0xc) = B + 0,05, arrondi. Le piéton est donc tenu 5 cm au-dessus
	// de sa hauteur d'avant pendant la boucle des côtés (0046c970), et la montée le rend à A avant la sonde du sol (MatriceDuSol).
	// Rend la montée ; écrit le z de la position.
	static float Montee(float zAvant, float *zPosition) {
		if(!(zAvant > *zPosition)) return 0.0f;
		const float a = *zPosition;
		const float montee = (float)(((double)a - zAvant) - 0.05000000074505806);
		*zPosition = (float)((double)zAvant + 0.05000000074505806);
		return montee;
	}
	// Le passage de 0x48280b à 0x4828cb : la matrice de la sonde du sol. Le z de la ligne +0x30 de [esp+0xc0] est gardé
	// ([esp+0x2c], 0x48282a : B, ou ce que la boucle des côtés en a fait) ; puis [esp+0xc0] reçoit la matrice du piéton
	// (008b5f90, FUN_004125d0) redressée sur (0, 0, 1) (FUN_004134b0, CContactPieton::Redresser) : son x et son y sont ceux du
	// piéton maintenant. « fld [esp+0xf8] ; fld [esp+0x2c] ; fcompp ; test ah,0x41 ; jne » : le z gardé strictement au-dessus du
	// nouveau le remplace (x, y recopiés tels quels, le quatrième mot reçoit [esp+0x30]). Puis le z de la position monte de la
	// montée (« fld ; fadd [esp+0x44] ; fstp », 0x4828c7). Le balayage de la sonde du sol est donc vertical : de (x, y, le plus
	// haut des deux z) à la position du piéton.
	static void MatriceDuSol(float *matrice, const float *matricePieton, float zGarde, float *zPosition, float montee) {
		CopierLignes(matrice, matricePieton);
		const float haut[3] = {0.0f, 0.0f, 1.0f};
		CContactPieton::Redresser(matrice, haut);
		if(zGarde > matrice[14]) matrice[14] = zGarde;
		*zPosition = (float)((double)*zPosition + montee);
	}

	// Le passage de 0x482953 à 0x482a1c, et celui de 0x4830fc à 0x483128 : ce que 00481f20 fait de ce que rend la sonde du sol.
	// - La première sonde (0x48294e) : FUN_0047fdb0(matrice, centre, rayon, &contact, 0) (CSondePieton::Sonder, src/peds/Sonde.h).
	//   Touché (« test al,al ; jne 0x482a22 ») : la réponse au contact (plus bas), on rend vrai.
	// - Rien touché, le compte [esp+0x18] nul (« cmp [esp+0x18],0 ; jne 0x4830fc » ; il monte de 1 en 0x482735 à chaque passe de
	//   la boucle d'avant qui touche par 0046c970, et il est remis à 0 en 0x4827de quand elle pose la position ; supposé : les
	//   passes qui ont touché un côté sans se poser) et FUN_00476c20 fausse (SauteOuGrimpe, src/peds/Nage.h) : une seconde sonde
	//   (0x482a15). Le z de la position de la matrice (son +0x38) monte de la méthode +0x70 du piéton (FUN_004747d0) fois le double
	//   0x90cee0 (1,100000023841858), la somme faite sur la pile x87 puis arrondie en float (fmul, fadd, fstp) ; x, y et le
	//   quatrième mot sont recopiés tels quels. Puis FUN_0047fdb0(matrice, centre, rayon, &contact, 1) : avec arg5 levé (« push
	//   0x1 » en 0x4829a5), sans les secteurs (FUN_0047af60), et par les listes, les rangs 0 et 1 seulement. Le centre et le rayon
	//   sont ceux de la première sonde ([esp+0x138] et [esp+0x10], non recalculés) ; le contact n'est pas remis à FLT_MAX entre
	//   les deux. Touché (« test al,al ; je 0x4830fc ») : la réponse au contact, avec la matrice montée.
	// - Ni l'une ni l'autre (0x4830fc) : +0x1324 reçoit 1 (le « mov » de 0x483103 suit le « test BYTE PTR [esi+0x1e24],0x1 » et
	//   ne touche pas aux drapeaux : +0x1324 est posé dans les deux cas) ; le bit 0 de +0x1e24 baissé, le z de la position (la
	//   ligne +0x30 de la matrice +0x14 si elle existe, sinon +0xc) reprend [esp+0x180] : le z de la matrice que la fonction a
	//   copiée en entrant (FUN_008b5f90 puis FUN_004128c0 vers [esp+0x148] en 0x482100 ; sa ligne +0x30 est en [esp+0x178]).
	//   On rend faux.
	// `m` porte : Sonder(matrice, centre, rayon, &contact, arg5) (FUN_0047fdb0), SauteOuGrimpe() (FUN_00476c20) et Methode70() (la
	// méthode +0x70 du piéton).
	template<class M>
	static bool SondeDuSol(Etat &moi, float *matrice, const float *centre, float rayon, Contact *contact, uint32 compte, float zEntree, M &m) {
		if(m.Sonder(matrice, centre, rayon, contact, false)) return true;
		if(compte == 0 && !m.SauteOuGrimpe()){
			matrice[14] = (float)((double)m.Methode70() * 1.100000023841858 + matrice[14]);
			if(m.Sonder(matrice, centre, rayon, contact, true)) return true;
		}
		moi.o1324 = 1;
		if(!(moi.o1e24 & 1)) moi.position[2] = zEntree;
		return false;
	}

	// Le passage de 0x482c73 à 0x4830fa : la réponse au contact, sa seconde partie (la vitesse). n est la normale du contact.
	// - La vitesse z (+0x12c) n'est pas strictement négative (« fldz ; fcom [+0x12c] ; test ah,0x41 ; jne 0x4830ee » : nulle,
	//   positive ou non ordonnée) : +0x1324 à 0 et la fin.
	// - +0x1474 nul, ou n.z pas strictement positif (« fcom [esp+0xb0] ; test ah,0x5 ; jp 0x4830d2 ») : la vitesse z à 0 (le 0
	//   de la pile), +0x1318 à 1, +0x1324 à 0, la fin.
	// - +0x1318 nul et la vitesse z strictement sous le réel 0x90cf08 (−0,3 ; fcomp, test ah,0x41, jne) : l'atterrissage dur
	//   (de 0x482cea à 0x482d76, `m.AtterrissageDur()`).
	// - v' = vz − (0,1 × n.z) × vz (le double 0x900128, 0,10000000149011612 ; « fsubp st(2),st », de ea : st(2) moins st(0)),
	//   arrondi en float, écrit dans +0x12c ; a = (0, 0, v') ([esp+0x34]). d = (−0 × n.x + −0 × n.y) + n.z × (−v') (le double
	//   0x90d1d0, −0 ; « fchs » sur v'), arrondi ([esp+0x18]) : la vitesse qui entre dans le sol.
	// - h = (vx, vy, 0) normé (FUN_00414cc0, son facteur jeté) ; k = une copie de n ([esp+0x74]).
	// - L'octet +0x1be vaut 8, 0x23, 0x2a, 0x38 ou 0x3a (0x482e03 à 0x482e2d) : k fois (d × le double 0x900d78, 0,3, arrondi),
	//   chaque composante arrondie ; e = n · h (« fld n.x ; fmul h.x ; fld n.y ; fmul h.y ; faddp ; fld n.z ; fmul h.z ; faddp »,
	//   arrondi) ; e strictement sous le réel 0x900e84 (−0,15 ; fcom, test ah,0x5, jp) : r = la droite (FUN_004735a0) ; si
	//   0,5 × |r · n| (le double 0x8ff1f8 ; r · n arrondi puis sa valeur absolue arrondie) est strictement sous |e|, +0x1490 à 1.
	// - Sinon, le facteur de k (FUN_0088a490 avec d × le facteur, arrondi) : e = h · n (FUN_004144f0) ; e strictement positif (fcom
	//   contre 0, test ah,0x41, je) → 0,3 (le double 0x900d78). Sinon r = la droite et, si |r · n| (FUN_004144f0(r, n), sa valeur
	//   absolue arrondie) est strictement au-dessus de |e| (comparé au double [esp+0x44], « fcomp ; test ah,0x41 ; je ») → 0,3 ;
	//   sinon e2 = h · n de nouveau ; e2 au plus le réel 0x900d48 (−0,707 ; fcom, test ah,0x41, jne : dessous, égal ou non
	//   ordonné) → 0,1 (le double 0x900128) ; sinon, la droite relue, 0,5 × |r · n| strictement sous |e2| (« test ah,0x5 ; jp »)
	//   → 0,005 (le double 0x90c740), sinon 0,1.
	// - 0x483059 : le z de k à 0 ; la vitesse z à 0 ; s = a + k (FUN_00412850) ; la vitesse plus s, chaque composante arrondie
	//   (la vitesse z devient donc v') ; puis la vitesse z gardée si elle est strictement négative, sinon 0 (« fcom st(1) ; test
	//   ah,0x5 ; jp » : nulle, positive ou non ordonnée donne 0) ; +0x1318 à 1, +0x1324 à 0.
	// `m` porte : AtterrissageDur() et Droite(sortie) (FUN_004735a0).
	template<class M>
	static void VitesseAuContact(Etat &moi, const float *n, M &m) {
		float *v = moi.vitesse;
		if(!(v[2] < 0.0f)){ moi.o1324 = 0; return; }
		if(moi.o1474 == 0 || !(0.0f < n[2])){ v[2] = 0.0f; moi.o1318 = 1; moi.o1324 = 0; return; }
		if(moi.o1318 == 0 && -0.30000001192092896f > v[2]) m.AtterrissageDur();
		const float vp = (float)((double)v[2] - (0.10000000149011612 * n[2]) * v[2]);
		v[2] = vp;
		const float a[3] = {0.0f, 0.0f, vp};
		const float mvp = -vp;
		const float d = (float)(((double)n[0] * -0.0 + -0.0 * (double)n[1]) + (double)n[2] * mvp);
		float h[3] = {v[0], v[1], 0.0f};
		CCollisionBalayee::Normaliser(h);
		float k[3] = {n[0], n[1], n[2]};
		const uint8 sol = moi.o1be;
		if(sol == 8 || sol == 0x23 || sol == 0x2a || sol == 0x38 || sol == 0x3a){
			const float s = (float)((double)d * 0.30000001192092896);
			Multiplier(k, s);
			const float e = (float)(((double)n[0] * h[0] + (double)n[1] * h[1]) + (double)n[2] * h[2]);
			if(e < -0.15000000596046448f){
				float r[3]; m.Droite(r);
				const float rn = std::fabs((float)(((double)r[1] * n[1] + (double)n[0] * r[0]) + (double)r[2] * n[2]));
				if(rn * 0.5 < std::fabs(e)) moi.o1490 = 1;
			}
		}else{
			double facteur;
			const float e = CCollisionBalayee::Scalaire(h, n);
			if(e > 0.0f) facteur = 0.30000001192092896;
			else {
				const float ae = std::fabs(e);
				float r[3]; m.Droite(r);
				const float rn = std::fabs(CCollisionBalayee::Scalaire(r, n));
				if(rn > (double)ae) facteur = 0.30000001192092896;
				else {
					const float e2 = CCollisionBalayee::Scalaire(h, n);
					if(!(e2 > -0.7070000171661377f)) facteur = 0.10000000149011612;
					else {
						const float ae2 = std::fabs(e2);
						m.Droite(r);
						const float rn2 = std::fabs(CCollisionBalayee::Scalaire(r, n));
						facteur = rn2 * 0.5 < (double)ae2 ? 0.004999999888241291 : 0.10000000149011612;
					}
				}
			}
			Multiplier(k, (float)((double)d * facteur));
		}
		k[2] = 0.0f;
		v[2] = 0.0f;
		float s[3];
		for(int i = 0; i < 3; i++) s[i] = (float)((double)a[i] + k[i]);
		for(int i = 0; i < 3; i++) v[i] = (float)((double)s[i] + v[i]);
		if(!(v[2] < 0.0f)) v[2] = 0.0f;
		moi.o1318 = 1;
		moi.o1324 = 0;
	}

	// Le passage de 0x482cea à 0x482d76 : l'atterrissage dur (la vitesse z sous −0,3, +0x1318 nul ; VitesseAuContact).
	// - FUN_00485930(0) sur le composant +0x2f0 (« push 0x0 » en 0x482cea) : rien (`m.Noter2f0()`).
	// - Le composant +0x3bc (« lea ecx,[esi+0x3bc] ; test ecx,ecx » : jamais nul) : +0x4cc reçoit l'horloge (0xc1a9b4), puis
	//   FUN_0048be00(0) : un 0 retenu dans son anneau.
	// - +0x1344 et +0x138c nuls tous deux : le joueur (+0x1310 = 0xd) avec le mode de la caméra (0xc3ccf8) à 2, 0xd, 0xa ou 4 :
	//   FUN_004f2ad0 sur 0xc3cc68 avec (1, 0, 1, 0, 0) (le premier mot posé à 1 par « mov [eax],0x1 » sur la place réservée par
	//   « push ecx ») : la demande du mode 1 (CameraReturnToPlayer, src/render/CameraMgr.h) ; puis, pour tout piéton,
	//   FUN_004255b0 (son octet rendu n'est pas lu) et FUN_004782a0(1,0) sur le piéton (« fld1 ; push ecx ; fstp [esp] ») : un
	//   point de santé ôté (la santé ôtée, comme la piste SetHealth en +0x1a : src/core/ActionController.h).
	// `m` porte : Noter2f0(), ModeCamera() (0xc3ccf8), DemanderCamera(a, b, c, d, e) (FUN_004f2ad0), Octet4255b0(), Oter(x)
	// (FUN_004782a0).
	template<class M>
	static void AtterrissageDur(Etat &moi, uint32 maintenant, M &m) {
		m.Noter2f0();
		moi.o4cc = maintenant;
		Retenir(moi.anneau3bc, 0);
		if(moi.o1344 != 0 || moi.o138c != 0) return;
		if(moi.type == 0xd){
			const int32 mode = m.ModeCamera();
			if(mode == 2 || mode == 0xd || mode == 0xa || mode == 4) m.DemanderCamera(1, 0, 1, 0, 0);
		}
		(void)m.Octet4255b0();
		m.Oter(1.0f);
	}
	// Le passage de 0x482456 à 0x4827f0 : la boucle des côtés (lu à l'assembleur le 22.12 ; ebp vaut 0 depuis « xor ebp,ebp » en
	// 0x481f29). Elle vient après la montée (0x48240e) et avant la matrice de la sonde du sol (0x48280b).
	// - Le nombre de passes [esp+0x10] : 4 quand +0x13c0 n'est pas nul (« mov ebx,0x4 ; jne »), sinon 0 (« xor ebx,ebx »). Dans
	//   le désassemblage, +0x13c0 n'est écrit qu'à 1 : par PedReset (006162d0, en 0x616444), par 006ac910 et par 006acba0.
	// - +0x13a8 non nul et +0x13ac nul (0x48246d) : +0x13a8 à 0 ; +0x1864 et +0x1874 reçoivent le vecteur 0xbcc564 (dans le bss :
	//   supposé nul) ; la référence +0x1870, non nulle, est déliée (00465690 avec l'adresse du champ) puis mise à nul.
	// - Le contact [esp+0x104] mis à zéro à la main (0x4824e3) : le point et la normale nuls, la référence nulle, la fraction au
	//   réel 0x9009b8 (FLT_MAX). Sans passe (« jle 0x4827f2 ») : rien d'autre.
	// - Chaque passe (ebp de 0 au nombre, 0x48252b) : le code de balayage (le mot 0xc1ae88) monte de 1, ou repart à 1 après
	//   FUN_0045d6f0 quand il vaut 0xffff ; le centre [esp+0x34] par FUN_00466b50 et le rayon par FUN_00465cc0 (arrondi par
	//   « fstp [esp+0x1c] ») ; bl = 0. Puis :
	//   - +0x15f8 nul (0x482567) : si l'octet [esp+0x17] est levé (posé à 0 en 0x482251, à 1 en 0x48232f, dans le passage de la
	//     caméra proche : non lu), l'octet 0xc2b10b à 1, FUN_0047ab70 puis FUN_0047af60 (la matrice [esp+0xc0], le centre, le
	//     rayon, le contact [esp+0x104], 0), le code de balayage monte encore, 0xc2b10b à 0 ; puis, dans tous les cas, FUN_0047ab70
	//     puis FUN_0047af60 avec les mêmes arguments. Chacune vraie lève bl. Leur arg5 est 0 (« push 0x0 ») : la méthode +0xa4 fait
	//     toute sa réponse (CContactPieton), et FUN_0047af60 teste aussi les piétons.
	//   - +0x15f8 levé (0x482665) : la même chose, l'appel des deux parcours remplacé par, pour chaque secteur de la liste +0x178
	//     (le secteur en +8 du nœud, le suivant en +0x10), la fraction du contact remise à FLT_MAX (« fstp [esp+0x130] » après deux
	//     push : +0x24 du contact) et FUN_0046c970(la matrice, le secteur, le contact, 0, 1) (« push 0x1 ; push 0x0 »).
	//   - bl nul (0x48272b) : la boucle s'arrête.
	//   - bl levé : le compte [esp+0x18] monte de 1 (0x482735). À la dernière passe (ebp = nombre − 1), ou pour le joueur
	//     (+0x1310 = 0xd) quand le mot 0xc2b110 est strictement au-dessus du mot 0xa33944 (12 dans le fichier ; cette lecture est la seule occurrence
	//     de son adresse ; « jbe » : sans signe), que le mot
	//     0xc2b10c n'est pas nul (« jbe ») et que FUN_00476c20 (SauteOuGrimpe) est fausse : la position reçoit la ligne +0x30 de
	//     [esp+0xc0] (0x482779 : la position d'avant le pas, +0x1564) : la ligne +0x30 de la matrice +0x14 si elle existe (son
	//     quatrième mot reçoit [esp+0x30], non suivi) et, dans tous les cas, +4, +8, +0xc ; le compte est remis à 0 ; la boucle
	//     s'arrête. Sinon la passe suivante.
	// 0xc2b110 compte (de 1, « add eax,ebx ») dans 00483540 (0x483453) et y est remis à 0 (0x4834b4, 0x4834de, 0x4834ec) ; mis à 0
	// avec 0xc2b10c par 004750b3 (le joueur). Rend le nombre de passes faites.
	// `m` porte : Delier(e) (00465690), Code(), PoserCode(c), ViderCodes() (FUN_0045d6f0), Centre(c) (FUN_00466b50), Rayon()
	// (FUN_00465cc0), PoserC2b10b(o), Proches(matrice, centre, rayon, contact) et Secteurs(matrice, centre, rayon, contact)
	// (FUN_0047ab70 et FUN_0047af60 avec arg5 = 0), NombreSecteurs(), BalayerSecteur(matrice, s, contact) (FUN_0046c970 avec 0 et 1),
	// C2b110(), C2b10c(), SauteOuGrimpe() (FUN_00476c20).
	template<class M>
	static int BoucleDesCotes(Etat &moi, const float *matrice, Contact *contact, uint32 *compte, bool procheCamera, M &m) {
		const int passes = moi.o13c0 != 0 ? 4 : 0;
		if(moi.o13a8 != 0 && moi.o13ac == 0){
			moi.o13a8 = 0;
			for(int i = 0; i < 3; i++){ moi.o1864[i] = 0.0f; moi.o1874[i] = 0.0f; }
			if(moi.o1870){ m.Delier(moi.o1870); moi.o1870 = nullptr; }
		}
		for(int i = 0; i < 3; i++){ contact->point[i] = 0.0f; contact->normale[i] = 0.0f; }
		contact->entite = nullptr;
		contact->fraction = 3.4028234663852886e+38f;
		auto monterCode = [&]{ bool remis = false; const uint16 c = CVolProjectile::CodeDeBalayage(m.Code(), &remis); if(remis) m.ViderCodes(); m.PoserCode(c); };
		int faites = 0;
		for(int p = 0; p < passes; p++){
			faites++;
			monterCode();
			float centre[3];
			m.Centre(centre);
			const float rayon = m.Rayon();
			bool touche = false;
			auto parcourir = [&]{
				if(!moi.o15f8){
					if(m.Proches(matrice, centre, rayon, contact)) touche = true;
					if(m.Secteurs(matrice, centre, rayon, contact)) touche = true;
				}else{
					const int ns = m.NombreSecteurs();
					for(int s = 0; s < ns; s++){
						contact->fraction = 3.4028234663852886e+38f;
						if(m.BalayerSecteur(matrice, s, contact)) touche = true;
					}
				}
			};
			if(procheCamera){ m.PoserC2b10b(1); parcourir(); monterCode(); m.PoserC2b10b(0); }
			parcourir();
			if(!touche) break;
			(*compte)++;
			if(p == passes - 1 || (moi.type == 0xd && m.C2b110() > 12u && m.C2b10c() != 0 && !m.SauteOuGrimpe())){
				for(int i = 0; i < 3; i++) moi.position[i] = matrice[12 + i];
				*compte = 0;
				break;
			}
		}
		return faites;
	}
};
