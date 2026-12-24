#include "Brannhjelp.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::brannhjelp
{
bool Tenn(Brann& b, int hjem, int inne)
{
	if (b.hjem >= 0 || hjem < 0 || inne < -1) return false;
	b.hjem = hjem; b.inne = inne;
	return true;
}

static bool KanHjelpe(const Brann& b, int person)
{
	return b.hjem >= 0 && !b.slukket && person >= 0 && person != b.inne && person != b.hjelper &&
		std::find(b.reddet.begin(),b.reddet.end(),person) == b.reddet.end();
}

bool Hent(Brann& b, int hjelper, int mot, bool vilInn, uint32_t slump)
{
	if (b.inne < 0 || b.hjelper >= 0 || !vilInn || mot < MIN_MOT || mot > GRENSE || !KanHjelpe(b,hjelper)) return false;
	b.hjelper = hjelper;
	b.ute = int(slump%GRENSE) < GRUNN+mot/2;
	return true;
}

bool Berg(Brann& b, int person, Skatt valg)
{
	if (!KanHjelpe(b,person) || int(valg) < 0 || valg >= Skatt::Antall || b.reddet[int(valg)] >= 0) return false;
	b.reddet[int(valg)] = person;
	return true;
}

bool Slukk(Brann& b)
{
	if (b.hjem < 0 || b.slukket) return false;
	b.slukket = true;
	return true;
}

bool Husly(Brann& b, int vert, int ledig, int trenger, bool inviterer, bool takkerJa)
{
	if (!b.slukket || b.vert >= 0 || vert < 0 || vert == b.hjem || trenger < 1 || ledig < trenger || !inviterer || !takkerJa) return false;
	b.vert = vert;
	return true;
}

void Morgen(Brann& b, bool trives)
{
	if (b.vert >= 0) b.samliv = std::clamp(b.samliv + (trives ? 1 : -1),-MAKS_SAMLIV,MAKS_SAMLIV);
}

void Skriv(std::ostream& o, const Brann& b)
{
	o << UTGAVE << ' ' << b.hjem << ' ' << b.inne << ' ' << b.hjelper << ' ' << int(b.ute);
	for (int id : b.reddet) o << ' ' << id;
	o << ' ' << int(b.slukket) << ' ' << b.vert << ' ' << b.samliv << '\n';
}

bool Les(std::istream& i, Brann& b)
{
	Brann ny;
	int v, ute, slukket;
	if (!(i >> v >> ny.hjem >> ny.inne >> ny.hjelper >> ute) || v != UTGAVE || ute < 0 || ute > 1) return false;
	for (int& id : ny.reddet) if (!(i >> id)) return false;
	if (!(i >> slukket >> ny.vert >> ny.samliv) || slukket < 0 || slukket > 1 ||
		ny.samliv < -MAKS_SAMLIV || ny.samliv > MAKS_SAMLIV || (ny.vert < 0 && ny.samliv)) return false;
	ny.ute = ute != 0; ny.slukket = slukket != 0;
	if (ny.hjem < 0 && ny != Brann{}) return false;
	if (ny.inne < -1 || ny.hjelper < -1 || (ny.hjelper >= 0 && (ny.inne < 0 || ny.inne == ny.hjelper)) ||
		(ny.ute && ny.hjelper < 0) || ny.vert < -1 || (ny.vert >= 0 && (!ny.slukket || ny.vert == ny.hjem))) return false;
	for (int id : ny.reddet)
		if (id < -1 || (id >= 0 && (id == ny.inne || id == ny.hjelper || std::count(ny.reddet.begin(),ny.reddet.end(),id) != 1))) return false;
	b = ny;
	return true;
}
}
