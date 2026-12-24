#include "Husbygg.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::husbygg
{
static_assert(SLITT < LEKK && LEKK < HELT && TREKK[0] <= TREKK[1] && TREKK[1] <= TREKK[2], "et slitt hus skal aldri være bedre enn et helt");
static_assert(VEGG_VARME[1] <= VEGG_VARME[0] && VEGG_VARME[2] <= VEGG_VARME[1] && SLIT[1] <= SLIT[0] && SLIT[2] <= SLIT[1], "dyrere vegger skal aldri være dårligere");
static_assert(VED + VED_ROM < 2 * VED && (BYGGERE - 1) * FELLES < 100, "å bygge ut skal spare ved, og en bygger til skal alltid hjelpe");

static int Opp(long long n, long long d) { return int((n + d - 1) / d); }
static int Rom(const Hus& h) { return h.hoyre + h.venstre; }

Hus Nytt(uint32_t slump) { Hus h; const uint32_t t = slump % 5; h.tak = t < 4 ? Tak(t) : Tak::Brun; h.dor = Dor(slump / 5 % uint32_t(Dor::Antall)); h.speilvendt = slump / 35 % 3 == 0; return h; } // lilla og rosa må velges
Hus Gammelt() { Hus h; h.gammelt = true; return h; }

int Senger(const Hus& h) { return (h.gammelt ? SENGER_GAMMELT : SENGER) + Rom(h) * SENGER_ROM + h.etasje * SENGER_ETASJE; }
int Storrelse(const Hus& h) { return 100 + Rom(h) * STOR_ROM + h.etasje * STOR_ETASJE; }
Stand Standen(const Hus& h) { return h.slitt >= LEKK ? Stand::Lekk : h.slitt >= SLITT ? Stand::Slitt : Stand::Helt; }
int VedPerNatt(const Hus& h)
{
	const int n = (h.gammelt ? VED_GAMMELT : VED) + Rom(h) * VED_ROM + h.etasje * VED_ETASJE;
	return Opp((long long)(n) * VEGG_VARME[int(h.vegg)] * TREKK[int(Standen(h))], 10000);
}

std::vector<person::Grunn> Trivsel(const Hus& h, int bor, int dag)
{
	std::vector<person::Grunn> g; if (bor <= 0) return g; const int ledig = Senger(h) - bor;
	if (const Stand s = Standen(h); s == Stand::Lekk) g.push_back({-8, "The roof leaks"}); else if (s == Stand::Slitt) g.push_back({-3, "The house is worn"});
	if (bor > 2 && ledig <= 0 && (!h.gammelt || Storrelse(h) > 100) /* et gammelt hus er som før til det bygges ut */) g.push_back({-4, "Crowded at home"}); else if (ledig >= 2) g.push_back({4, "Plenty of room at home"});
	if (h.vegg == Vegg::Stein) g.push_back({4, "Solid stone walls"}); else if (h.vegg == Vegg::Puss) g.push_back({2, "Neat plastered walls"});
	if (dag >= h.nytt && dag - h.nytt < NYTT_DAGER) g.push_back({5, h.siste == Del::Etasje ? "A whole new floor" : h.siste == Del::Reparasjon ? "The house is mended" : h.siste == Del::Puss || h.siste == Del::Stein ? "New walls" : "A new room"});
	return g;
}

// ------------------------------------------------ å bygge
Kost Koster(const Hus& h, Del d)
{
	const auto med = [&](Kost k, int stor, Vegg v) { const int i = int(v); return Kost{k.ved + Opp(VEGG_VED[i] * stor, 100), k.stein + Opp(VEGG_STEIN[i] * stor, 100), k.arbeid + ARBEID_VEGG[i] / 100 * stor}; };
	switch (d)
	{
	case Del::RomHoyre: case Del::RomVenstre: return med({ROM_VED, ROM_STEIN, ARBEID_ROM}, STOR_ROM, h.vegg); // det nye får de samme veggene som resten
	case Del::Etasje: return med({ETASJE_VED, ETASJE_STEIN, ARBEID_ETASJE}, STOR_ETASJE, h.vegg);
	case Del::Puss: return med({}, Storrelse(h), Vegg::Puss);
	case Del::Stein: return med({}, Storrelse(h), Vegg::Stein);
	case Del::Reparasjon:
	{
		const long long s = (long long)(Storrelse(h)) * (h.bygger == Del::Reparasjon ? h.fra : h.slitt); const int n = Opp(REP_VARER * s, 100 * HELT), stein = h.vegg == Vegg::Stein ? n / 2 : 0;
		return {n - stein, stein, int(REP_ARBEID * s / (100 * HELT))};
	}
	default: return {};
	}
}

Feil Hindring(const Hus& h, Del d)
{
	if (h.bygger != Del::Ingen) return Feil::Opptatt;
	switch (d)
	{
	case Del::RomHoyre: return h.hoyre ? Feil::Finnes : Feil::Ingen;
	case Del::RomVenstre: return h.venstre ? Feil::Finnes : Feil::Ingen;
	case Del::Etasje: return h.etasje ? Feil::Finnes : Feil::Ingen;
	case Del::Puss: return h.vegg != Vegg::Tommer ? Feil::Finnes : Feil::Ingen; // stein er bedre enn puss, så det går ikke an å gå tilbake
	case Del::Stein: return h.vegg == Vegg::Stein ? Feil::Finnes : Feil::Ingen;
	case Del::Reparasjon: return Standen(h) == Stand::Helt ? Feil::IkkeSlitt : Feil::Ingen;
	default: return Feil::Finnes;
	}
}

Rute Plass(const Hus& h, Del d, int x, int y)
{
	const int b = HUS_B + Rom(h) * ROM_B;
	return d == Del::RomHoyre ? Rute{x + b, y, ROM_B, HUS_H} : d == Del::RomVenstre ? Rute{x - ROM_B, y, ROM_B, HUS_H} : Rute{};
}
Rute Grunn(const Hus& h, int x, int y) { return {x - h.venstre * ROM_B, y, HUS_B + Rom(h) * ROM_B, HUS_H}; }

bool Start(Hus& h, Del d)
{
	if (Hindring(h, d) != Feil::Ingen) return false;
	h.igjen = Koster(h, d).arbeid; h.bygger = d; h.fra = d == Del::Reparasjon ? h.slitt : 0; return true;
}
bool Stans(Hus& h) { if (h.bygger == Del::Ingen) return false; h.bygger = Del::Ingen; h.igjen = h.fra = 0; return true; }
int Fart(int byggere) { return 100 - FELLES * (std::clamp(byggere, 1, BYGGERE) - 1); }

bool Bygg(Hus& h, int poeng, int dag)
{
	if (h.bygger == Del::Ingen || poeng <= 0) return false;
	if (poeng < h.igjen) { h.igjen -= poeng; return false; }
	switch (h.bygger)
	{
	case Del::RomHoyre: h.hoyre = true; break;
	case Del::RomVenstre: h.venstre = true; break;
	case Del::Etasje: h.etasje = true; break;
	case Del::Puss: h.vegg = Vegg::Puss; break;
	case Del::Stein: h.vegg = Vegg::Stein; break;
	case Del::Reparasjon: h.slitt = std::max(0, h.slitt - h.fra); break; // det som ble slitt mens de holdt på, må vente til neste gang
	default: break;
	}
	h.siste = h.bygger; h.nytt = dag; return Stans(h);
}

Del Raad(const Hus& h, int bor, int venter, bool hoyre, bool venstre)
{
	if (h.bygger != Del::Ingen) return Del::Ingen;
	if (Standen(h) != Stand::Helt) return Del::Reparasjon;
	if (bor <= 0 || bor + venter <= Senger(h)) return Del::Ingen;
	return !h.hoyre && hoyre ? Del::RomHoyre : !h.venstre && venstre ? Del::RomVenstre : !h.etasje ? Del::Etasje : Del::Ingen;
}

bool NyDag(Hus& h, bool vinter, bool uvaer, bool bebodd)
{
	const Stand foer = Standen(h); int n = SLIT[int(h.vegg)]; if (vinter) n = n * SLIT_VINTER / 100; if (!bebodd) n = n * SLIT_TOMT / 100; // et hus ingen steller, blir fortere slitt
	h.slitt = std::min(HELT, h.slitt + n + (uvaer ? SLIT_UVAER : 0)); return Standen(h) != foer;
}

// ------------------------------------------------ lagring
void Skriv(std::ostream& o, const Hus& h)
{
	for (int v : {int(h.vegg), int(h.hoyre), int(h.venstre), int(h.etasje), int(h.gammelt), h.slitt, int(h.tak), int(h.dor), h.pynt, int(h.speilvendt), int(h.bygger), h.igjen, h.fra, h.nytt, int(h.siste)}) o << v << ' ';
}
bool Les(std::istream& i, Hus& ut, bool fra07)
{
	int v[15]; for (int& n : v) if (!(i >> n)) return false;
	const auto mellom = [&](int nr, int fra, int til) { return v[nr] >= fra && v[nr] <= til; }; for (int nr : {1, 2, 3, 4, 9}) if (!mellom(nr, 0, 1)) return false;
	if (!mellom(0, 0, int(Vegg::Antall) - 1) || !mellom(5, 0, HELT) || !mellom(6, 0, int(Tak::Antall) - 1) || !mellom(7, 0, int(Dor::Antall) - 1) || !mellom(8, 0, ALL_PYNT) || !mellom(10, 0, int(Del::Antall) - 1) || !mellom(12, 0, HELT) || v[13] < -NYTT_DAGER || !mellom(14, 0, int(Del::Antall) - 1)) return false;
	Hus h; h.vegg = Vegg(v[0]); h.hoyre = v[1] != 0; h.venstre = v[2] != 0; h.etasje = v[3] != 0; h.gammelt = v[4] != 0; h.slitt = v[5]; h.tak = Tak(v[6]); h.dor = Dor(v[7]); h.pynt = v[8]; h.speilvendt = v[9] != 0; h.nytt = v[13]; h.siste = Del(v[14]);
	if (const Del d = Del(v[10]); d == Del::Ingen) { if (v[11] || v[12]) return false; }
	else
	{
		// det som er i gang, må gå an, og det kan ikke være mer igjen enn da det begynte
		Hus foer = h; if (d == Del::Reparasjon) foer.slitt = v[12]; else if (v[12]) return false;
		if (Hindring(foer, d) != Feil::Ingen || v[12] > h.slitt || v[11] < 1) return false;
		const int naa = Koster(foer, d).arbeid, da = naa + (!fra07 ? 0 : d == Del::RomHoyre || d == Del::RomVenstre ? ARBEID_ROM_07 - ARBEID_ROM : d == Del::Etasje ? ARBEID_ETASJE_07 - ARBEID_ETASJE : 0);
		if (v[11] > da) return false; if (da != naa) v[11] = std::max(1, int((long long)(v[11]) * naa / da));
		h.bygger = d; h.igjen = v[11]; h.fra = v[12];
	}
	ut = h; return true;
}

// ------------------------------------------------ tekst
const char* Tekst(Del d)
{
	switch (d) { case Del::RomHoyre: case Del::RomVenstre: return "Add room"; case Del::Etasje: return "Add floor"; case Del::Puss: return "Plaster walls"; case Del::Stein: return "Stone walls"; case Del::Reparasjon: return "Repair"; default: return ""; }
}
const char* Tekst(Feil f) { return f == Feil::Finnes ? "The house already has this" : f == Feil::Opptatt ? "Finish the work on this house first" : f == Feil::IkkeSlitt ? "Nothing to repair yet" : f == Feil::IngenPlass ? "No room here" : f == Feil::Stenger ? "This would block the way" : ""; }
const char* Tekst(Stand s) { return s == Stand::Lekk ? "Leaking" : s == Stand::Slitt ? "Worn" : "In good repair"; }
}
