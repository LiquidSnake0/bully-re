// Le déplacement d'un piéton par ses animations : la vitesse que CPed tire du déplacement que son lecteur d'animations
// rend à chaque image (FUN_00473260) et l'application de la vitesse (CPed::ApplyMoveSpeed, FUN_0047d510, la méthode 37 de
// la table de CPed, celle de CPhysical étant FUN_00469760, CVolProjectile::Deplacer dans src/objects/Projectiles.h).
//
// Le lecteur d'animations d'un piéton est en [piéton+0x114] (pas [piéton+0x18] : c'est le RwObject). SetModelIndex
// (FUN_004788d0, lu de 0x478943 à 0x47898c) lui donne deux adresses dans le piéton : [lecteur+0xa4] = piéton+0x1720 (le
// déplacement de l'image) et [lecteur+0xa8] = piéton+0x172c (la rotation de l'image, un quaternion). L'évaluation de la
// pose (006be730) et l'évaluation sans pose (FUN_006bd150) y écrivent ce qu'elles mêlent (src/anim/AnimTrack.h,
// CLecteurAnim::DeplacementDesRangs et EvaluerSansPose). Le CCutsceneObject fait de même vers son +0x124 (004cedd0, sa méthode 8, lue).
#pragma once
#include "../common.h"
#include "../objects/Projectiles.h"
#include "../anim/MotionTrack.h"
#include "../collision/Balayes.h"
#include <cmath>

struct CDeplacementPieton {
	CVector pos;                      // +0x4 (ou la translation de la matrice +0x14 quand le piéton en a une)
	float capEntite = 0.0f;           // +0x10 : le cap de l'entité, que la matrice suit (FUN_00412ad0)
	CVector vitesse;                  // +0x124 : la vitesse (m par pas de CTimer)
	float echelle = 1.0f;             // +0x154 : l'échelle du pas de CPhysical
	float cap = 0.0f;                 // +0x1700 : le cap voulu, en radians ; l'avant du piéton est (−sin, cos, 0)
	float vitesseZAvant = 0.0f;       // +0x1704 : lu par la branche du bit 2 de +0x1bc (non suivi)
	CVector vitesseAnim;              // +0x1708 : la vitesse tirée des animations (FUN_00473260)
	CVector deplAnim;                 // +0x1720 : [lecteur+0xa4], le déplacement de l'image dans le repère du piéton
	float rotAnim[4] = {0.0f, 0.0f, 0.0f, 1.0f};   // +0x172c : [lecteur+0xa8], la rotation de l'image (x, y, z, w)
	bool capFige = false;             // +0x1324 non nul : le cap +0x10 ne suit pas +0x1700
	bool capFige2 = false;            // l'octet +0x1c98 : de même
	bool parAnimations = true;        // +0x1334 : la vitesse en x et y (et z) est celle des animations
	bool locomotion = false;          // +0x1474 : le déplacement de CPhysical (FUN_00469760) à la place
	bool tourneParAnim = false;       // +0x1484 : avec +0x1474, la rotation de l'image tourne le piéton
	bool sansPlat = false;            // l'octet +0x1558 : ni cap ni déplacement en x et y
	bool pese = false;                // le bit 0x2 de +0x1bc
	bool fige = false;                // le bit 0x1 de +0x1bd : la vitesse tombe à 0, rien ne bouge
	bool chute = false;               // les bits 0x1 et 0x2 de l'octet +0x1e24 (FUN_00473200) ; leur écriture n'est pas lue
	float gravite = 0.0f;             // +0x1d58 : ce que la vitesse en z perd par pas de CTimer (FUN_00473200)
	float glissement = 0.0f;          // +0x18d8 : le temps du glissement sur une pente (FUN_0047a130), remis à 0 dans l'eau (Nage.h)
	bool sol = false;                 // l'octet +0x16cc : le piéton est dans l'eau (TesterEau, FUN_00475650) ; la hauteur +0x16d0
	                                  // (le niveau de l'eau) le tient (Sol)
	float hauteurSol = 0.0f;          // +0x16d0 : le niveau de l'eau (0 dans la mer, −1e6 hors de l'eau)
	int32 genreEau = 0;               // +0x1620 : le genre de l'eau que rend FUN_006d48d0 (1 la mer, −1 aucune)
	CVector posAvant;                 // +0x1564 : la position d'où la vitesse est refaite après une rotation (supposé : celle
	                                  // du début de l'image ; son écriture n'est pas lue)

	// FUN_00473260 (méthode du piéton, lue en entier à l'assembleur de 0x473260 à 0x473361, 258 octets) : avec +0x1334,
	// le déplacement de l'image tourné du cap +0x1700 (c = cos, s = sin : FUN_0085ad50 et FUN_0085aec0, le _CIcos et le
	// _CIsin du CRT), x = dx·c − s·dy, y = c·dy + dx·s, z = dz, puis multiplié par 1 / dt (dt = CTimer::ms_fTimeStep,
	// 0xc1a9a4) : **la vitesse que les animations donnent**, rangée en +0x1708. Sans +0x1334, +0x1708 reprend la vitesse
	// +0x124. Si dt n'est pas strictement positif, +0x1708 est mis à zéro.
	void VitesseDesAnimations(float dt) {
		if(parAnimations){
			float c = (float)cos((double)cap), s = (float)sin((double)cap);
			float x = deplAnim.x * c - s * deplAnim.y;
			float y = c * deplAnim.y + deplAnim.x * s;
			float z = deplAnim.z;
			float inv = 1.0f / dt;
			vitesseAnim = CVector(x * inv, y * inv, inv * z);
		}else
			vitesseAnim = vitesse;
		if(!(0.0f < dt)) vitesseAnim = CVector(0.0f, 0.0f, 0.0f);
	}

	// La rotation de l'image est-elle l'identité, au sens du jeu : ses trois premiers réels (x, y, z) valent 0.
	bool SansRotation(void) const { return rotAnim[0] == 0.0f && rotAnim[1] == 0.0f && rotAnim[2] == 0.0f; }

	// FUN_00468300 (ecx = le piéton ; la rotation de l'image puis son déplacement en arguments ; lue à l'assembleur de 0x468300
	// à 0x46850c, ret 8) : la matrice du piéton (0046dbd0 : la sienne, +0x14, sinon une matrice tournée du cap +0x10,
	// 0046db50 et 00412ad0 : la droite (cos, sin, 0), l'avant (−sin, cos, 0)) tourne le déplacement (dx, dy, 0) (00414560 :
	// dx × la droite + dy × l'avant + 0 × le haut), ajouté à la position ; dz s'y ajoute tel quel (0x46839b). Puis
	// l'orientation : le quaternion de la matrice (004654d0, NiQuaternion::FromRotation) multiplié par celui de l'image
	// (00465370, le produit de Hamilton q(piéton) ⊗ q(image), quaternions rangés x, y, z, w), remis en matrice (00413d10 :
	// 00775a40 puis 00413b00, la matrice NiMatrix3 standard, m01 = 2xy − 2wz, m11 = 1 − 2x² − 2z²), recopiée transposée
	// dans la matrice du piéton (00412920 : la colonne 1 devient l'avant). Sans matrice, le cap +0x10 prend
	// atan2(−avant.x, avant.y) (0x4684c2, le _CIatan2 0085ceea). Enfin la position (0041c390).
	// Ici : le cap de l'entité tient lieu de matrice (le piéton tourne autour de z) ; avec matrice, supposé le même cap.
	void TournerParImage(void) {
		float c = cosf(capEntite), s = sinf(capEntite);
		pos.x += deplAnim.x * c - deplAnim.y * s;
		pos.y += deplAnim.x * s + deplAnim.y * c;
		pos.z += deplAnim.z;
		float x = rotAnim[0], y = rotAnim[1], z = rotAnim[2], w = rotAnim[3];
		float m01 = 2.0f * x * y - 2.0f * w * z, m11 = 1.0f - 2.0f * x * x - 2.0f * z * z;
		float ax = c * m01 - s * m11, ay = s * m01 + c * m11;   // l'avant : Rz(cap) × la colonne 1
		capEntite = atan2f(-ax, ay);
	}
	// FUN_00473200 (la méthode 36 de CPed, +0x90 de sa table 0x90c804, lue en entier de 0x473200 à 0x473254, 85 octets) :
	// avec le bit 0x2 de +0x1bc (pese) et les bits 0x1 et 0x2 de l'octet +0x1e24 : avec +0x1474, celle de CPhysical
	// (0046aa90, non lue) ; sans, la vitesse en z d'avant est gardée en +0x1704 et la vitesse en z (+0x12c) perd
	// +0x1d58 × CTimer::ms_fTimeStep (0xc1a9a4). Rend vrai quand la branche de CPhysical, non refaite, serait prise.
	bool Chute(float dt) {
		if(!pese || !chute) return false;
		if(locomotion) return true;
		vitesseZAvant = vitesse.z;
		vitesse.z -= gravite * dt;
		return false;
	}
	// FUN_00475650 (ecx = le piéton, appelée par 004812d0 ; lue à l'assembleur de 0x475650 à 0x4756c9, la suite depuis 0x4756c9
	// non lue : ce que le piéton fait dans l'eau) : **l'octet +0x16cc est l'eau, pas le sol**. Si la zone visible (l'entier
	// 0xbd1008) n'est pas 0, l'octet tombe et c'est tout. Sinon, pour le joueur (+0x1310 = 13) ou au tirage de FUN_00465910(16)
	// (une image sur seize au plus), FUN_006d48d0 (CPlacesProjectiles::DansLaMer, déjà lue) sur sa position (la matrice +0x30,
	// sinon +4), avec +0x16d0 pour le niveau et le genre +0x1620 : son résultat devient l'octet +0x16cc et le genre +0x1620 ;
	// dans l'eau, +0x16d0 est remis à 0 (fldz, fstp). Hors du tirage, l'octet garde sa valeur. `tirage` : le joueur, ou le tirage.
	void TesterEau(int32 zoneVisible, bool tirage, bool zoneDehors) {
		if(zoneVisible != 0){ sol = false; return; }
		if(!tirage) return;
		int32 genre = genreEau;
		sol = CPlacesProjectiles::DansLaMer(pos.z, zoneDehors, &hauteurSol, &genre);
		genreEau = genre;
		if(sol) hauteurSol = 0.0f;
	}
	// La fin de FUN_0047d510 sans le bit 0x2 de +0x1bc (lue à l'assembleur de 0x47d916 à 0x47d9e8) : rien si l'octet
	// +0x16cc est nul. Sinon, avec e = z − (+0x16d0) (de la matrice +0x14 quand le piéton en a une, sinon +0x4) :
	// e < −1,45 (le réel 0x90d068) pose z = (+0x16d0) − 1,44 (le double 0x90d060) ; sinon e < −1,25 (0x90d05c) : la
	// vitesse en z est gardée en +0x1704, **augmentée** de +0x1d58 × CTimer::ms_fTimeStep (fadd, là où FUN_00473200 la
	// retire), et z += (vz + +0x1704) × 0,5 (le double 0x8ff1f8) × dt ; sinon rien.
	void Sol(float dt) {
		if(!sol) return;
		float e = pos.z - hauteurSol;
		if(e < -1.45f){ pos.z = (float)((double)hauteurSol - 1.440000057220459); return; }
		if(!(e < -1.25f)) return;
		float f = gravite * dt;
		vitesseZAvant = vitesse.z;
		vitesse.z = vitesse.z + f;
		pos.z = (float)((double)(vitesse.z + vitesseZAvant) * 0.5 * dt + pos.z);
	}
	// FUN_00472cd0 (lue en entier, 52 octets) : le quaternion remis à l'identité (0, 0, 0, 1).
	void RotationIdentite(void) { rotAnim[0] = rotAnim[1] = rotAnim[2] = 0.0f; rotAnim[3] = 1.0f; }
	// FUN_00432bc0(x1, y1, x2, y2) (lue en entier de 0x432bc0 à 0x432c9d) : l'angle de (dx, dy) = (x2 − x1, y2 − y1), dans
	// le sens des caps du jeu (φ tel que (dx, dy) suive (sin φ, −cos φ), l'opposé de l'avant d'un cap φ) : dy nul, π/2 (le réel 0x903348) si dx est
	// strictement positif, sinon −π/2 (0x900fb8) ; dy négatif, −atan(dx / dy) (le _CIatan 0085cf40) ; dy positif,
	// π − atan(dx / dy) (le double 0x900160) si dx est strictement positif, sinon −π − atan(dx / dy) (0x900cf8).
	static float AngleEntrePoints(float x1, float y1, float x2, float y2) {
		float dx = x2 - x1, dy = y2 - y1;
		if(dy == 0.0f) return 0.0f < dx ? 1.5707964f : -1.5707964f;
		if(dy < 0.0f) return -atanf(dx / dy);
		return 0.0f < dx ? (float)(3.1415927410125732 - atanf(dx / dy)) : (float)(-3.1415927410125732 - atanf(dx / dy));
	}
	// FUN_00608220(avant, cible, pas, vmax, acc, &w) (cdecl, dix arguments : deux vecteurs par valeur, trois réels et l'adresse
	// d'un réel ; lue en entier à l'assembleur de 0x608220 à 0x6084c7, 680 octets) : **le virage**, le cap que la piste
	// Locomotion à l'octet +0x28 (40) pose sur le piéton (son appel en 0x61527b, dans 00613480). Dans l'ordre :
	// - h = FUN_00432bc0(avant.x, avant.y, 0, 0), le cap de l'avant ; si la cible vaut le vecteur 0xbcc564 (dans .bss, lu ailleurs
	//   comme un vecteur ; supposé nul), h est rendu ;
	// - le côté (avant.y, −avant.x, 0) normé (FUN_00414cc0) ; c = avant · cible (les trois composantes), d = côté · cible ;
	// - c borné à −1..1 (le réel 0x9009ac et fld1) ; l'angle a = FUN_00413c10(c) (ArcCosinus), sauf si |c − 1| est sous 1e-5
	//   (le double 0x8ff1d8, le réel 0x8ff230) : a = 0 ;
	// - le sens s = −1 si d est strictement positif (fcom, test ah,5, jp), +1 sinon ;
	// - le réel pointé w devient w + s × pas × acc ; si |w| atteint vmax (fcom, test ah,0x41), w = ±vmax du signe de w (−1 s'il
	//   est strictement négatif). Ce w n'entre pas dans le cap rendu ;
	// - le pas de rotation r = s × pas × vmax ; si |r| n'est pas sous a, r = s × a ;
	// - Hc = FUN_00432bc0(cible.x, cible.y, 0, 0) ; si |Hc − h| est sous |r| (sans ramener l'écart dans −π..π), Hc est rendu,
	//   sinon h + r.
	// À l'appel (0x615215 à 0x61527b) : avant = celui du piéton (FUN_00415350, normé ; retourné avec l'octet +0x3a), cible = le cap
	// mis à plat et normé, pas = l'argument de 00613480 (+0x130 de son cadre), vmax = le réel +0x2c de la piste (44) ou, avec
	// l'octet du cadre +0x47, +0x34 (52) multiplié (non suivi), acc = le réel +0x30 (48) ou, avec l'octet +0x3a, le produit
	// de l'avant retourné et du cap, w = +0x88 de la piste.
	static float Virage(const float avant[3], const float cible[3], float pas, float vmax, float acc, float *w) {
		float h = AngleEntrePoints(avant[0], avant[1], 0.0f, 0.0f);
		if(cible[0] == 0.0f && cible[1] == 0.0f && cible[2] == 0.0f) return h;
		float cote[3] = { avant[1], -avant[0], 0.0f };
		CCollisionBalayee::Normaliser(cote);
		float c = avant[0] * cible[0] + avant[1] * cible[1] + avant[2] * cible[2];
		float d = cote[0] * cible[0] + cote[1] * cible[1] + cote[2] * cible[2];
		if(c < -1.0f) c = -1.0f;
		else if(1.0f < c) c = 1.0f;
		float a = std::fabs(c - 1.0f) < 1e-5f ? 0.0f : CMotionTrack::ArcCosinus(c);
		float sens = 0.0f < d ? -1.0f : 1.0f;
		float nw = *w + sens * acc * pas;
		*w = nw;
		if(!(vmax > std::fabs(nw))) *w = (nw < 0.0f ? -1.0f : 1.0f) * vmax;
		float r = vmax * sens * pas;
		if(!(std::fabs(r) < a)) r = sens * a;
		float hc = AngleEntrePoints(cible[0], cible[1], 0.0f, 0.0f);
		float ecart = hc - h;
		return std::fabs(ecart) < std::fabs(r) ? h + ecart : h + r;
	}
	// Le cap +0x1700 que la fin des deux branches tire de l'avant (FUN_00415350, puis FUN_00432bc0(avant.x, avant.y, 0, 0) :
	// l'angle de (0 − avant.x, 0 − avant.y) = (sin h, −cos h), soit h).
	void CapDeLAvant(void) { cap = AngleEntrePoints(-sinf(capEntite), cosf(capEntite), 0.0f, 0.0f); }

	// FUN_0047d510 (CPed::ApplyMoveSpeed, lue à l'assembleur de 0x47d510 à 0x47d9e8 ; 1 247 octets) :
	// - FUN_00473260 d'abord ; puis, si +0x1324 est nul et l'octet +0x1c98 aussi, le cap de l'entité +0x10 prend +0x1700 ;
	// - **avec +0x1474** : le déplacement de CPhysical (FUN_00469760) ; puis, avec +0x1484 et une rotation de l'image qui
	//   n'est pas l'identité (de 0x47d59e à 0x47d610) : le déplacement de l'image mis à zéro, la rotation tourne le piéton
	//   (TournerParImage), le quaternion revient à l'identité, le cap +0x1700 prend celui de l'avant, et la fin ;
	// - **sans +0x1474** : la méthode +0x90 du piéton (Chute) et FUN_0047a130 (GlisserSurPente, plus bas, non branchée), puis, avec le bit 0x1
	//   de +0x1bd, la vitesse à zéro et la sortie. Sans rotation de l'image (de 0x47d6b3 à 0x47d788) : si l'octet +0x1558
	//   est nul, le cap +0x10 prend +0x1700, **la vitesse en x et y prend celle des animations** (+0x1708, avec +0x1334)
	//   et la position avance de vitesse × dt en x et en y. Puis, sans le bit 0x2 de +0x1bc et avec +0x1334, la vitesse
	//   en z prend celle des animations et la position monte de vz × dt (de 0x47d795 à 0x47d7d8) ; avec le bit 0x2,
	//   z += (+0x1704 + vz) × 0,5 (le double 0x8ff1f8) × dt (de 0x47d8e6 à 0x47d90c). Avec une rotation de l'image (de
	//   0x47d7df à 0x47d8d6, lue le 26.11) : la position +0x1564 gardée, TournerParImage, le déplacement de l'image à zéro,
	//   le quaternion à l'identité (00472cd0), **la vitesse +0x1708, puis +0x124 en x et y, prend la position moins
	//   +0x1564** (FUN_00414a20, sans division par dt), le cap +0x1700 celui de l'avant ; puis la suite commune (0x47d8dd :
	//   le bit 0x2 de +0x1bc), sans la vitesse en z des animations ni l'octet +0x1558.
	// - sans le bit 0x2 de +0x1bc, à la fin des deux branches : Sol (de 0x47d916 à 0x47d9e6).
	// Rend faux quand une branche non refaite est prise (rien n'est alors bougé de plus).
	bool Appliquer(float dt) {
		VitesseDesAnimations(dt);
		if(!capFige && !capFige2) capEntite = cap;
		if(locomotion){
			float p[3] = {pos.x, pos.y, pos.z}, v[3] = {vitesse.x, vitesse.y, vitesse.z};
			CVolProjectile::Deplacer(p, v, fige, false, 0.0f, dt, echelle);
			pos = CVector(p[0], p[1], p[2]); vitesse = CVector(v[0], v[1], v[2]);
			if(tourneParAnim && !SansRotation()){
				deplAnim = CVector(0.0f, 0.0f, 0.0f);
				TournerParImage();
				RotationIdentite();
				CapDeLAvant();
			}
			return true;
		}
		Chute(dt);
		if(fige){ vitesse = CVector(0.0f, 0.0f, 0.0f); return true; }
		if(!SansRotation()){
			CVector avant = posAvant;
			TournerParImage();
			deplAnim = CVector(0.0f, 0.0f, 0.0f);
			RotationIdentite();
			vitesseAnim = CVector(pos.x - avant.x, pos.y - avant.y, pos.z - avant.z);
			vitesse.x = vitesseAnim.x; vitesse.y = vitesseAnim.y;
			CapDeLAvant();
			if(pese) pos.z = (vitesseZAvant + vitesse.z) * 0.5f * dt + pos.z;
			else Sol(dt);
			return true;
		}
		if(!sansPlat){
			capEntite = cap;
			if(parAnimations){ vitesse.x = vitesseAnim.x; vitesse.y = vitesseAnim.y; }
			pos.x = vitesse.x * dt + pos.x;
			pos.y = vitesse.y * dt + pos.y;
		}
		if(pese){
			pos.z = (vitesseZAvant + vitesse.z) * 0.5f * dt + pos.z;
			return true;
		}
		if(parAnimations){
			vitesse.z = vitesseAnim.z;
			pos.z = vitesse.z * dt + pos.z;
		}
		Sol(dt);
		return true;
	}

	// FUN_00472bf0(sortie, v) (cdecl, lue à l'assembleur de 0x472bf0 à 0x472c15, 38 octets) : les trois mots de v copiés dans la
	// sortie, puis la sortie normée (FUN_00414cc0, CCollisionBalayee::Normaliser ; le facteur rendu sur la pile x87 est jeté) ;
	// elle rend la sortie.
	static float *Normalisee(float *sortie, const float *v) {
		sortie[0] = v[0]; sortie[1] = v[1]; sortie[2] = v[2];
		CCollisionBalayee::Normaliser(sortie);
		return sortie;
	}
	// Ce que FUN_0047a130 lit du piéton, sous le nom de son offset.
	struct EtatPente {
		bool o1530 = false;         // le mot +0x1530 non nul
		float normaleZ = 1.0f;      // +0x1744 : le z de la normale du sol
		bool joueur = false;        // +0x1310 vaut 0xd
		bool o130c = false, o130d = false;   // les octets +0x130c et +0x130d
		bool entiteSol = false;     // +0x1758 : l'entité du sol, non nulle
		bool eau = false;           // l'octet +0x16cc (l'eau, TesterEau)
		uint32 c2b10c = 0;          // le mot 0xc2b10c (comparé sans signe)
		float composant1c = 0.0f;   // le réel +0x1c du composant +0x2e0
	};
	// FUN_0047a130(dt) (méthode du piéton, lue à l'assembleur de 0x47a130 à 0x47a363, 570 octets, ret 4 ; appelée par 0047d510
	// sans +0x1474) : le glissement sur une pente, le temps +0x18d8 (`glissement`).
	// - Le mot +0x1530 non nul : +0x18d8 à 0 et la fin.
	// - Le seuil : le réel 0xc2b1a8 (`seuilJoueur`) quand +0x1310 vaut 0xd et que l'octet +0x130c est levé, sinon 0xc2b1a4 (`seuil`) ;
	//   deux globales du .bss, posées ailleurs (non cherché).
	// - Sur une pente : l'entité du sol +0x1758 non nulle, le seuil strictement au-dessus du z de la normale +0x1744 (fld z, fld seuil,
	//   fcompp, test ah,0x41, jne : l'égalité et le non-ordonné n'en sont pas) et l'octet +0x16cc baissé. Alors l'essai se fait
	//   quand l'octet +0x130c est levé et que, soit le piéton n'est pas celui de +0x1310 = 0xd, soit le mot 0xc2b10c est non nul
	//   (ja), soit le réel +0x1c du composant +0x2e0 est sous le double 0x900128 (0,1 ; fcomp, test ah,1, je : le non-ordonné
	//   essaie) ; ou, l'octet +0x130c baissé, quand l'octet +0x130d est levé. Sans essai : +0x18d8 à 0. L'essai : l'avant du
	//   piéton (FUN_00415350) normé (FUN_00472bf0), chaque composante fois le double 0x8ff1f8 (0,5) arrondie en float, puis
	//   00479e70(position (la matrice +0x30, sinon +4), ce vecteur, &octet) (`lignes`, non lue : trois lignes dans le monde par
	//   00461d50). L'octet levé : +0x18d8 = (float)(dt + +0x18d8), ramené au réel 0x900c14 (3,0) s'il le dépasse strictement (fcom,
	//   test ah,5, jp) ; baissé : +0x18d8 à 0.
	// - Hors d'une pente : +0x18d8 décroît, (float)(t − (t / 3,0 (le double 0x900988) + 1,0 (le double 0x8ff1d8)) × dt), ramené à 0
	//   s'il passe dessous.
	// - Puis, +0x18d8 strictement positif (fldz, fcomp, test ah,5, jp) : une LocomotionSlideTrack sur la pile (0061a720, la table
	//   0x90ce38, 006085e0), installée sur le contexte +0x300 du composant (0061a940) et mise à jour une fois avec dt (00615410), puis
	//   défaite (007ffc70, 00608600) : `glisser(dt)`, non lue. Rend vrai quand elle est jouée.
	template<class L, class G>
	static bool GlisserSurPente(float &glissement, float dt, const EtatPente &e, float seuil, float seuilJoueur, const float *avant,
	                            const float *pos, L &&lignes, G &&glisser) {
		if(e.o1530){ glissement = 0.0f; return false; }
		float s = e.joueur && e.o130c ? seuilJoueur : seuil;
		if(e.entiteSol && s > e.normaleZ && !e.eau){
			bool essai;
			if(e.o130c) essai = !e.joueur || e.c2b10c > 0 || !((double)e.composant1c >= 0.10000000149011612);
			else essai = e.o130d;
			bool touche = false;
			if(essai){
				float n[3], d[3];
				Normalisee(n, avant);
				for(int i = 0; i < 3; i++) d[i] = (float)((double)n[i] * 0.5);
				touche = lignes(pos, d);
			}
			if(touche){
				glissement = (float)((double)dt + (double)glissement);
				if(3.0f < glissement) glissement = 3.0f;
			}else glissement = 0.0f;
		}else{
			double g = glissement;
			glissement = (float)(g - (g / 3.0 + 1.0) * (double)dt);
			if(glissement < 0.0f) glissement = 0.0f;
		}
		if(!(0.0f < glissement)) return false;
		glisser(dt);
		return true;
	}
};
