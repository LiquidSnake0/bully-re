#include "DatPools.h"
#include <cmath>
#include "ActionTree.h"
#include "CdStream.h"
#include "FileMgr.h"
#include <cstdlib>
#include <cstring>

static uint32
HachageNom(const char *nom)
{
	if(nom && *nom == '_') nom++;        // FUN_005db130 & co : le « _ » de POINTLIST._NOM n'est pas dans le fichier
	return ActionHash(nom) & 0x7fffffff;
}

template<class T> int
CDatPools::Placer(std::vector<Entree<T>> &pool, const std::string &fichier, int emplacement, uint32 h, T &&d, int premier)
{
	while((int)pool.size() < premier) pool.emplace_back();
	for(size_t i = premier; i < pool.size(); i++)
		if(pool[i].libre){ pool[i] = Entree<T>{fichier, emplacement, h, false, std::move(d)}; return (int)i; }
	pool.push_back(Entree<T>{fichier, emplacement, h, false, std::move(d)});
	return (int)pool.size() - 1;
}

template<class T> int
CDatPools::Chercher(const std::vector<Entree<T>> &pool, uint32 h, int premier)
{
	for(size_t i = premier; i < pool.size(); i++)
		if(!pool[i].libre && pool[i].hachage == h) return (int)i;
	return -1;
}

template<class T> void
CDatPools::Liberer(std::vector<Entree<T>> &pool, int emplacement)
{
	for(Entree<T> &e : pool)
		if(!e.libre && e.emplacement == emplacement){ e.libre = true; e.donnee = T(); }
}

bool
CDatPools::Charger(const char *fichier, int emplacement)
{
	// L'image est ouverte une fois : le moteur n'a qu'un nombre fixe d'images, et DATLoad revient souvent.
	static int32 img = -1;
	if(img < 0) img = CdStream::AddImage("DAT\\Trigger.img");
	if(img < 0) return false;
	const CDirectoryEntry *d = CdStream::ms_images[img].Find(fichier);
	if(d == nil) return false;
	uint32 octets = d->size * CDSTREAM_SECTOR_SIZE;
	uint8 *buf = (uint8*)malloc(octets);
	int32 fd = CFileMgr::OpenFile("DAT\\Trigger.img", "rb", 1);
	CFileMgr::Seek(fd, d->offset * CDSTREAM_SECTOR_SIZE, 0);
	bool ok = CFileMgr::ReadExact(fd, buf, octets);
	CFileMgr::CloseFile(fd);
	CTriggerFile f;
	if(ok) ok = f.Load(buf, octets);
	free(buf);
	if(!ok) return false;
	std::string nom = fichier;
	for(CTriggerPointList &pl : f.pointLists){ uint32 h = HachageNom(pl.nom.c_str()); Placer(listes, nom, emplacement, h, std::move(pl), 1); }
	for(CTriggerPath &p : f.paths){ uint32 h = HachageNom(p.nom.c_str()); Placer(trajets, nom, emplacement, h, std::move(p), 1); }
	// Les zones gardent l'index de leur périmètre dans le fichier : on le décale dans notre table.
	int32 base = (int32)perimetres.size();
	for(CTriggerPerimeter &pe : f.perimetres) perimetres.push_back(std::move(pe));
	for(CTriggerZone &z : f.zones){ if(z.perimetre >= 0) z.perimetre += base; uint32 h = HachageNom(z.nom.c_str()); Placer(zones, nom, emplacement, h, std::move(z), 0); }
	// FUN_00447bd0 : le groupe, puis chaque point dans le pool des points, chaîné au groupe.
	for(CTriggerPoi &poi : f.pois){
		size_t n = poi.points.size();
		std::vector<uint32> hp; for(const CTriggerPoiPoint &pt : poi.points) hp.push_back(HachageNom(pt.nom.c_str()));
		int g = Placer(poiGroupes, nom, emplacement, HachageNom(poi.nom.c_str()), std::move(poi), 0);
		for(size_t i = 0; i < n; i++) Placer(poiPoints, nom, emplacement, hp[i], PoiRef{g, (int)i}, 0);
	}
	fichiersCharges++;
	return true;
}

void
CDatPools::Decharger(int emplacement)
{
	Liberer(listes, emplacement); Liberer(trajets, emplacement); Liberer(zones, emplacement);
	Liberer(poiGroupes, emplacement); Liberer(poiPoints, emplacement);
	fichiersCharges = 0;
	for(const Entree<CTriggerPointList> &e : listes) if(!e.libre) fichiersCharges++;   // approximatif : compte les listes
}

void
CDatPools::Vider(void)
{
	listes.clear(); trajets.clear(); zones.clear(); perimetres.clear(); poiGroupes.clear(); poiPoints.clear();
	fichiersCharges = 0;
}

int CDatPools::ListePoints(const char *nom) const { return Chercher(listes, HachageNom(nom), 1); }
int CDatPools::Trajet(const char *nom) const { return Chercher(trajets, HachageNom(nom), 1); }
int CDatPools::Declencheur(const char *nom) const { return Chercher(zones, HachageNom(nom), 0); }

// FUN_00448e30 : du dernier groupe au premier ; le nom d'un groupe rend son premier point, sinon le
// premier point de ce nom dans le groupe (FUN_00447a40 puis FUN_00447a80 pour les suivre).
int
CDatPools::Poi(const char *nom) const
{
	uint32 h = HachageNom(nom);
	for(int g = (int)poiGroupes.size() - 1; g >= 0; g--){
		if(poiGroupes[g].libre) continue;
		if(poiGroupes[g].hachage == h){
			for(size_t i = 0; i < poiPoints.size(); i++)
				if(!poiPoints[i].libre && poiPoints[i].donnee.groupe == g && poiPoints[i].donnee.indice == 0) return (int)i;
			return -1;        // un groupe sans point : le moteur calcule un index depuis un pointeur nul
		}
		for(size_t i = 0; i < poiPoints.size(); i++)
			if(!poiPoints[i].libre && poiPoints[i].donnee.groupe == g && poiPoints[i].hachage == h) return (int)i;
	}
	return -1;
}

const CTriggerPoiPoint *
CDatPools::PoiPoint(int h) const
{
	if(h < 0 || h >= (int)poiPoints.size() || poiPoints[h].libre) return nil;
	const PoiRef &r = poiPoints[h].donnee;
	if(r.groupe < 0 || r.groupe >= (int)poiGroupes.size() || poiGroupes[r.groupe].libre) return nil;
	const CTriggerPoi &g = poiGroupes[r.groupe].donnee;
	return r.indice < (int)g.points.size() ? &g.points[r.indice] : nil;
}

const CTriggerPoi *
CDatPools::PoiGroupe(int h) const
{
	if(h < 0 || h >= (int)poiPoints.size() || poiPoints[h].libre) return nil;
	const PoiRef &r = poiPoints[h].donnee;
	if(r.groupe < 0 || r.groupe >= (int)poiGroupes.size() || poiGroupes[r.groupe].libre) return nil;
	return &poiGroupes[r.groupe].donnee;
}

const CTriggerPointList *
CDatPools::Liste(int h) const
{
	if(h < 1 || h >= (int)listes.size() || listes[h].libre) return nil;
	return &listes[h].donnee;
}

const CTriggerPath *
CDatPools::TrajetParHandle(int h) const
{
	if(h < 1 || h >= (int)trajets.size() || trajets[h].libre) return nil;
	return &trajets[h].donnee;
}

const CTriggerZone *
CDatPools::ZoneParHandle(int h) const
{
	if(h < 0 || h >= (int)zones.size() || zones[h].libre) return nil;
	return &zones[h].donnee;
}

bool
CDatPools::DansDeclencheur(int h, const CVector &pos) const
{
	const CTriggerZone *z = ZoneParHandle(h);
	return z != nil && z->Contient(perimetres, pos.x, pos.y, pos.z);
}

bool
CDatPools::ConditionDansDeclencheur(const char *nom, const CVector &pos) const
{
	const int h = Declencheur(nom);   // FUN_006d78c0
	if(h == -1 || h < 0) return false;
	return DansDeclencheur(h, pos);   // la case libre (ZoneParHandle), puis FUN_006d6e50
}

bool
CDatPools::CentreDeclencheur(int h, CVector &centre) const
{
	const CTriggerZone *z = ZoneParHandle(h);
	if(z == nil || z->perimetre < 0 || z->perimetre >= (int32)perimetres.size() || perimetres[z->perimetre].x.empty()) return false;
	const CTriggerPerimeter &p = perimetres[z->perimetre];
	float mx = 0, my = 0;
	for(size_t i = 0; i < p.x.size(); i++){ mx += p.x[i]; my += p.y[i]; }
	mx /= p.x.size(); my /= p.x.size();
	float a = z->lacet * 3.14159265f / 180, c = cosf(a), s = sinf(a);
	centre = CVector(z->pos.x + mx * c - my * s, z->pos.y + mx * s + my * c, z->pos.z + (z->zHauteur < 1.0f ? z->zHauteur / 2 : 0.5f));
	return true;
}

const CTriggerPointPoint *
CDatPools::Point(int h, int n) const
{
	const CTriggerPointList *l = Liste(h);
	if(l == nil || l->points.empty()) return nil;
	// FUN_006d58a0 : au-delà du dernier point de la chaîne, le moteur garde le dernier.
	if(n < 1) n = 1;
	if(n > (int)l->points.size()) n = (int)l->points.size();
	return &l->points[n - 1];
}

const CTriggerPerimeter *
CDatPools::PerimetreDe(int handle) const
{
	const CTriggerZone *z = ZoneParHandle(handle);
	return z && z->perimetre >= 0 && z->perimetre < (int)perimetres.size() ? &perimetres[z->perimetre] : nil;
}
