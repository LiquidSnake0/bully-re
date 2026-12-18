// Les manettes de bully.exe : 0x914 octets chacune, en tableau à partir de 0x20cecf0. Lu à l'assembleur le 09.11.2026
// (FUN_007386f0 de 0x7386f0 à 0x738720, FUN_0050c730 de 0x50c730 à 0x50c7cd).
#pragma once
#include "../common.h"

struct CManette {
	// DAT_00a14810 (seize mots de .data) : le bit de chaque bouton numérique 0 à 15 dans le mot +0x1e8. Ce sont les bits des boutons
	// de XInput (0x1000 A, 0x2000 B, 0x4000 X, 0x8000 Y, 0x100 et 0x200 les boutons de tranche, 0x10 Start, 0x20 Back, 0x40 et 0x80
	// les sticks, 1 à 8 la croix), plus 0x400 (le bouton 10) et 0x800 (le bouton 12), que XInput ne définit pas : les gâchettes,
	// que le jeu y range (supposé). Le bouton 10 est celui que lisent la visée du tir (FUN_00662a40) et l'octet +0x7e du composant de
	// visée (FUN_004d5d50 : le verrou tenu).
	static constexpr uint16 kMasques[16] = {0x4, 0x8, 0x1, 0x2, 0x20, 0x10, 0x4000, 0x1000, 0x2000, 0x8000, 0x400, 0x100, 0x800, 0x200,
	                                        0x40, 0x80};
	bool numerique = false;    // +0 : la manette numérique (les bits +0x1e8) ; à 0, le clavier et la souris par la table des touches
	float valeurs[0x19] = {};  // +0x144 : la valeur brute de chaque bouton (4 octets par bouton)
	uint16 bits = 0;           // +0x1e8 : les boutons numériques enfoncés

	// FUN_0050c730(bouton) (ecx = la manette) : la valeur d'un bouton. Numérique : les boutons 0 à 15, enfoncé si son bit de
	// DAT_00a14810 est dans +0x1e8 (test, setne). Sinon : les boutons 0 à 15 et 0x18 (24, le flottant 3,36312e-44 de Ghidra), enfoncé
	// si la valeur de sa touche (FUN_0050bee0 sur l'entrée du bouton dans la table que rend FUN_00454b80(0), ecx = 0xa14810 : +0x40 ou
	// +0xa4 selon l'octet +0x108 ; `lue` ici) dépasse 0 (fcomp contre _DAT_008ff1f0, test ah,0x41 : ni inférieure ni égale). Un bouton
	// valable rend 1 enfoncé, 0 sinon ; un autre rend sa valeur brute (+0x144 + 4 × bouton ; l'outil, hors du tableau, 0).
	float Valeur(int32 bouton, float lue = 0.0f) const {
		bool valable, enfonce = false;
		if(numerique){
			valable = bouton >= 0 && bouton <= 0xf;
			if(valable) enfonce = (kMasques[bouton] & bits) != 0;
		}else{
			valable = bouton >= 0 && (bouton <= 0xf || bouton == 0x18);
			if(valable) enfonce = lue > 0.0f;
		}
		if(valable) return enfonce ? 1.0f : 0.0f;
		return bouton >= 0 && bouton < 0x19 ? valeurs[bouton] : 0.0f;
	}
	// FUN_007386f0(bouton, joueur) : la manette du joueur 0 est celle de l'index DAT_020cece8, celle du joueur 1 celle de DAT_00bc7490,
	// un autre nombre est pris pour l'index lui-même ; la manette est 0x20cecf0 + 0x914 × l'index, puis FUN_0050c730(bouton).
	static int32 Index(int32 joueur, int32 index0, int32 index1) { return joueur == 0 ? index0 : joueur == 1 ? index1 : joueur; }
	static constexpr uint32 kTaille = 0x914;
	static constexpr uint32 kTable = 0x20cecf0;

	// La vibration. L'octet +0x8ba : la vibration permise ; FUN_0050b5b0 (méthode, lue à l'assembleur de 0x50b5b0 à 0x50b5b6, 7
	// octets) le rend.
	uint8 o8ba = 0;
	bool Vibrante() const { return o8ba != 0; }
	// Ce que FUN_00738530 lit des globales.
	struct GlobalesVibration {
		int32 index0 = 0, index1 = 1;   // les mots 0x20cece8 et 0xbc7490 (les index des manettes des joueurs 0 et 1)
		bool c18700 = true;             // l'octet 0xc18700 : non nul, la vibration passe (son nom n'est pas cherché)
		bool o85d = false;              // l'octet +0x85d de l'objet que pointe le mot 0x9e4f4c : non nul, rien
		bool c1a998 = false, c1a999 = false, c1a99a = false;   // les octets 0xc1a998, 0xc1a999, 0xc1a99a : non nuls, rien
	};
	// FUN_00738530(joueur, a, b, c) (cdecl, lue à l'assembleur de 0x738530 à 0x7385aa, 123 octets) : la manette du joueur (l'index
	// comme FUN_007386f0, Index), puis, dans cet ordre, rien si FUN_0050b5b0 rend faux, si l'octet 0xc18700 est nul, si l'octet
	// +0x85d de [0x9e4f4c] n'est pas nul, si l'un des octets 0xc1a99a, 0xc1a999, 0xc1a998 n'est pas nul ; sinon 0050b5c0(a, b, c)
	// sur la manette (méthode, ret 0xc, non lue ; elle lit un mot court, un octet et un octet : le mot court va en +0x8bc, l'octet b
	// en +0x8be ; `m.Secouer`). `m` porte aussi Manette(index).
	template<class M>
	static void Vibrer(int32 joueur, uint32 a, uint32 b, uint32 c, const GlobalesVibration &g, M &m) {
		int32 i = Index(joueur, g.index0, g.index1);
		if(!m.Manette(i).Vibrante()) return;
		if(!g.c18700 || g.o85d || g.c1a99a || g.c1a999 || g.c1a998) return;
		m.Secouer(i, (uint16)a, (uint8)b, (uint8)c);
	}
};
