// Les réserves de données de mission du moteur : ce que DATLoad("1_01.DAT") verse dans quatre
// pools depuis DAT/Trigger.img, et que les scripts retrouvent par nom à travers les tables
// POINTLIST, PATH et TRIGGER (docs/trigger.md, « Les listes de points »).
//
// Dans bully.exe : POINTLIST.x appelle FUN_006d6270 (pool 0x20c7c54, nom haché à +8, indices
// à partir de 1), PATH.x FUN_005ed1b0 (pool 0x20c7c50, +8, à partir de 1), TRIGGER.x FUN_006d78c0
// (pool 0x20c7c48, +0x2c, à partir de 0) ; un « _ » en tête du nom est ignoré ; -1 si absent.
// Les points d'une liste sont chaînés dans le pool 0x20c7c88 (premier à +4, suivant à +6) :
// PedCreatePoint, PlayerSetPosPoint et GetPointFromPointList prennent le n-ième (1 par défaut).
// Les points d'intérêt (blocs POI) ont deux pools : les groupes (0x20c7c58, FUN_00447bd0 les lit :
// nom haché à +4, AREACODE à +0xc, premier point à +0x16) et les points (0x20c7c84, un CStaticPOI de
// 0xa4 octets, nom haché à +0x84). POI.x appelle FUN_00448e30 : le nom sans son premier caractère,
// les groupes parcourus du dernier au premier ; un groupe de ce nom rend son premier point, sinon le
// premier point de ce nom dans le groupe ; le handle est l'index dans le pool des points, -1 sinon.
#pragma once
#include "../common.h"
#include "TriggerFile.h"
#include <string>
#include <vector>

class CDatPools
{
public:
	// DATLoad(fichier, emplacement) : lit « 1_01.DAT » (sans la casse) dans DAT\Trigger.img et range
	// ses listes de points, ses trajets et ses déclencheurs sous cet emplacement. Les scripts
	// chargent le monde à l'emplacement 1 (Global, Population, AreaTran…), les portes et tags à 5,
	// une mission à 2 ; DATInit() suit chaque DATLoad. Faux si le fichier manque ou ne se lit pas.
	bool Charger(const char *fichier, int emplacement = 1);
	// DATUnload(emplacement) : libère tout ce qui a été chargé sous cet emplacement (une mission
	// finit par DATUnload(2)) ; les handles des autres emplacements ne bougent pas.
	void Decharger(int emplacement);
	// Tout libérer.
	void Vider(void);

	// Les trois recherches par nom (un « _ » en tête est ignoré) : le handle, ou -1.
	int ListePoints(const char *nom) const;
	int Trajet(const char *nom) const;
	int Declencheur(const char *nom) const;

	// POI.nom (FUN_00448e30) : l'index d'un point d'intérêt dans le pool des points, ou -1.
	int Poi(const char *nom) const;
	// Les pools tels que FUN_00416000 les parcourt : le nombre de cases (libres comprises) et le nom
	// haché d'une case ; 0 pour une case libre.
	int NombreListes(void) const { return (int)listes.size(); }
	int NombreZones(void) const { return (int)zones.size(); }
	uint32 HachageListe(int handle) const { return handle >= 0 && handle < (int)listes.size() && !listes[handle].libre ? listes[handle].hachage : 0; }
	uint32 HachageZone(int handle) const { return handle >= 0 && handle < (int)zones.size() && !zones[handle].libre ? zones[handle].hachage : 0; }
	// Par handle : nil si le handle est libre ou hors du pool.
	const CTriggerPoiPoint *PoiPoint(int handle) const;
	const CTriggerPoi *PoiGroupe(int handle) const;     // le groupe du point
	const CTriggerPointList *Liste(int handle) const;
	const CTriggerPath *TrajetParHandle(int handle) const;
	// Les trajets par case (libres comprises, la case 0 réservée) : le nom haché (+8 du trajet) et l'emplacement de DATLoad
	// (+6), 0 et -1 pour une case libre. FUN_005ecf00 et FUN_005ed010 les parcourent pour les rondes (src/peds/Patrouilles).
	int NombreTrajets(void) const { return (int)trajets.size(); }
	uint32 HachageTrajet(int handle) const { return handle >= 1 && handle < (int)trajets.size() && !trajets[handle].libre ? trajets[handle].hachage : 0; }
	int EmplacementTrajet(int handle) const { return handle >= 1 && handle < (int)trajets.size() && !trajets[handle].libre ? trajets[handle].emplacement : -1; }
	const CTriggerZone *ZoneParHandle(int handle) const;
	// Le périmètre d'un déclencheur (le +0x20 du déclencheur : son PLACEMENT, +0x10 une fois résolu par FUN_006d5450), ou nil ;
	// l'emplacement de DATLoad sous lequel il a été chargé (+0x3d, DAT_020c7e94 au moment de FUN_006d6a60), -1 pour une case libre.
	const CTriggerPerimeter *PerimetreDe(int handle) const;
	int EmplacementZone(int handle) const { return handle >= 0 && handle < (int)zones.size() && !zones[handle].libre ? zones[handle].emplacement : -1; }
	// Le n-ième point (à partir de 1) d'une liste, ou nil.
	const CTriggerPointPoint *Point(int handle, int n) const;
	// PlayerIsInTrigger / PedIsInTrigger (FUN_006d6e50) : la position est dans la zone du déclencheur.
	bool DansDeclencheur(int handle, const CVector &pos) const;
	// FUN_005ff940 (le juge de PlayerInTriggerVolume, l'emplacement 1 de la table de ConditionPlayerInTriggerVolume ; lue à
	// l'assembleur de 0x5ff940 à 0x5ff99d, ret 4) : le nom +4 de la condition cherché dans les déclencheurs (FUN_006d78c0, ecx =
	// 0x20c7e98) ; -1 : faux ; un indice négatif, une case libre (le bit 0x80 de son octet dans le tableau +4 du pool 0x20c7c48)
	// ou une adresse de case nulle (+0 du pool plus l'indice fois la taille +0xc) : faux ; sinon FUN_006d6e50 sur la position du
	// joueur (0xc1aea8 : la ligne +0x30 de sa matrice +0x14, sinon +4) et son octet. `pos` est cette position.
	// FUN_005ff8d0 (le juge d'InTriggerVolume, l'emplacement 1 de la table de ConditionInTriggerVolume ; lue à l'assembleur de
	// 0x5ff8d0 à 0x5ff92e, ret 4) : la même, instruction pour instruction, sauf la position : celle du piéton du contexte (« mov
	// edx,[esp+0x8] ; mov eax,[edx+0x8] » : +8 de l'argument ; la ligne +0x30 de sa matrice +0x14, sinon +4), lue sans tester le
	// piéton.
	bool ConditionDansDeclencheur(const char *nom, const CVector &pos) const;
	// Un point dans la zone d'un déclencheur (pour l'outil, qui y pose le joueur) : la moyenne des sommets de son périmètre, dans
	// le repère du monde (le lacet, puis la position), à mi-hauteur sans dépasser 0,5 m. Faux sans déclencheur ni périmètre.
	bool CentreDeclencheur(int handle, CVector &centre) const;

	int fichiersCharges = 0;
private:
	template<class T> struct Entree { std::string fichier; int emplacement = 0; uint32 hachage = 0; bool libre = true; T donnee; };
	std::vector<Entree<CTriggerPointList>> listes;   // [0] réservé, comme dans le moteur
	std::vector<Entree<CTriggerPath>> trajets;       // [0] réservé
	std::vector<Entree<CTriggerZone>> zones;         // à partir de 0
	struct PoiRef { int groupe = -1; int indice = 0; };
	std::vector<Entree<CTriggerPoi>> poiGroupes;     // à partir de 0 ; les points sont dedans
	std::vector<Entree<PoiRef>> poiPoints;           // à partir de 0 : le handle que POI.x rend
	std::vector<CTriggerPerimeter> perimetres;       // les polygones des zones, par fichier
	template<class T> static int Placer(std::vector<Entree<T>> &pool, const std::string &fichier, int emplacement, uint32 h, T &&d, int premier);
	template<class T> static int Chercher(const std::vector<Entree<T>> &pool, uint32 h, int premier);
	template<class T> static void Liberer(std::vector<Entree<T>> &pool, int emplacement);
};
