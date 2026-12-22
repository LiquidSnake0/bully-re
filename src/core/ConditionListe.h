// Une liste de conditions, comme FUN_005fb9b0 la juge (celle d'un nœud d'action, d'une mission, ou d'un groupe :
// ConditionGroup). Chaque élément est une condition (genre 0), un NOT (genre 1) ou un OR (genre 2), dans l'ordre :
//   - une condition après une condition (ou en tête) donne le résultat ; après un NOT, son contraire ;
//   - un OR après une condition fausse est sauté : la condition suivante décide ; après une vraie, la condition
//     qui suit l'OR est encore jugée, mais sa valeur ne compte pas (seule une condition inconnue y change tout) ;
//   - le premier résultat faux qui n'est pas suivi d'un OR rend la liste fausse.
// juge(i) : 1 vrai, 0 faux, -1 inconnu (la liste devient inconnue) ; genre(i) : 0, 1 ou 2.
#pragma once

template<class Juge, class Genre>
int
EvaluerListe(int n, Juge juge, Genre genre)
{
	bool resultat = true, saute = false;
	int precedent = 0;
	for(int i = 0; i < n; i++){
		if(!saute){
			int v = juge(i);
			if(v < 0) return -1;
			if(precedent == 0) resultat = v != 0;
			else if(precedent == 1) resultat = v == 0;
			else saute = true;
		}
		int g = genre(i);
		precedent = g;
		if(saute && g != 0){ saute = false; continue; }
		if(resultat) continue;
		if(i + 1 >= n) break;
		if(genre(i + 1) != 2) break;
		i++;                                         // le OR qui suit un faux est sauté
	}
	return resultat;
}

// FUN_005fb750, le comparateur des conditions à seuil (ActionNodePlayTime, ActionRequest, Health…) : a comparé à b par
// l'opérateur op ; « ≈ » est FUN_00432910, |a − b| ≤ 1e-5 (DAT_008ff230).
//   0 : a ≈ b ; 1 : a ≉ b ; 2 : a < b ; 3 : a > b ; 4 : a < b ou a ≈ b ; 5 : a > b ou a ≈ b ; autre : faux.
inline bool
ComparerCondition(float a, float b, unsigned op)
{
	bool proche = (a - b <= 1e-5f) && (b - a <= 1e-5f);
	switch(op){
	case 0: return proche;
	case 1: return !proche;
	case 2: return a < b;
	case 3: return b < a;
	case 4: return a < b || proche;
	case 5: return b < a || proche;
	default: return false;
	}
}

// FUN_005fb850 (cdecl, lue à l'assembleur de 0x5fb850 à 0x5fb8ad ; FUN_005fbb50 n'est qu'un « jmp 0x5fb850 », appelé par
// quatorze juges), le comparateur entier des conditions : « cmp eax,0x5 ; ja » : un opérateur au-dessus de 5 (sans signe) rend
// faux ; sinon la table 0x5fb8b0 (six adresses, lues dans le fichier) : 0 a = b ; 1 a ≠ b ; 2 a < b (« jge » : signé) ;
// 3 a > b (« jle ») ; 4 a ≤ b (« jg ») ; 5 a ≥ b (« jge » vers « mov al,0x1 »).
inline bool
ComparerEntiers(int a, int b, unsigned op)
{
	switch(op){
	case 0: return a == b;
	case 1: return a != b;
	case 2: return a < b;
	case 3: return a > b;
	case 4: return a <= b;
	case 5: return a >= b;
	default: return false;
	}
}

// FUN_005fdab0 (le juge de SpecialPoints, l'emplacement 1 de la table de ConditionSpecialPoints ; lue à l'assembleur de
// 0x5fdab0 à 0x5fdace, ret 4) : le mot +0x18c8 du piéton du contexte (+8 de l'argument, lu sans le tester) comparé au mot +4 de
// la condition par l'opérateur +8 (« push [ecx+0x8] ; push [ecx+0x4] ; push eax ; call 0x5fbb50 »). +0x18c8 : les points
// « spéciaux » du piéton (le nom de la condition), écrits à 4 en 0x4803ff (dans 0047ffe0), par 00478e30 (un mot +0x78, non
// lu), par PedSetSpecial (00474200), par 00472c80 et par 00476fa0 ; l'outil ne les suit pas.
inline bool
ConditionPointsSpeciaux(int o18c8, int seuil, unsigned op)
{
	return ComparerEntiers(o18c8, seuil, op);
}

// FUN_00606b00 (le juge d'IsUsingDoor, l'emplacement 1 de la table de ConditionIsUsingDoor ; lue à l'assembleur de 0x606b00 à
// 0x606b33, ret 4) : faux sans piéton (+8 de l'argument) ; faux si son mot +0x1dd4 (une entité) est nul ; faux si le genre de
// cette entité (l'octet +0x108 & 7) n'est pas 6 ; vrai si son mot +0x184 n'est pas nul. `porte` est l'entité +0x1dd4 (nulle :
// aucune), `genre` son +0x108 & 7, `o184` son +0x184.
inline bool
ConditionUtiliseUnePorte(bool pieton, bool porte, int genre, unsigned o184)
{
	if(!pieton || !porte) return false;
	if(genre != 6) return false;
	return o184 != 0;
}

// FUN_0065ab60 (le juge de DamageFromBurningFire, l'emplacement 1 de la table de ConditionDamageFromBurningFire ; lue à
// l'assembleur de 0x65ab60 à 0x65ab71, ret 4) : « mov ecx,[eax+0x10] » : l'objet +0x10 de l'argument (le relevé du dernier coup
// reçu), lu sans le tester ; « cmp word [ecx+0x5e],0xfff9 ; sete al » : vrai quand le mot +0x5e (l'arme du coup) vaut −7.
inline bool
ConditionBruleParLeFeu(short o5e)
{
	return (unsigned short)o5e == 0xfff9;
}

// FUN_005fd650 (ConditionActionRequestButton), l'état du bouton d'une action : l'octet de son état (bit 0, bit 1) lu
// selon le mode +8 : 3 : aucun des deux bits ; 2 : l'un des deux ; sinon : le bit 0.
inline bool
EtatBoutonCondition(unsigned char etat, unsigned mode)
{
	if(mode == 3) return (etat & 3) == 0;
	if(mode == 2) return (etat & 3) != 0;
	return (etat & 1) != 0;
}
