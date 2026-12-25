#include "Saker.h"
#include <algorithm>

namespace gard::saker
{
using namespace nabo;
static const char* const IKON[GODS] = {"i_3", "i_0", "i_1"}; // som i Byskjerm.cpp
static std::string Frist(int n) { return n <= 0 ? "Today" : n == 1 ? "1 day" : std::to_string(n) + " days"; }
static std::string Vare(int n, int g) { return std::to_string(n) + " " + Tekst(Gods(g)); }
static bool Finnes(const Verden& v, int by) { return by >= 0 && by < int(v.byer.size()); }

void Ordne(std::vector<Sak>& s)
{
	std::stable_sort(s.begin(), s.end(), [](const Sak& a, const Sak& b) { return a.fare != b.fare ? a.fare : a.dager < b.dager; });
	if (s.size() > size_t(HOYST)) s.resize(size_t(HOYST));
}

std::vector<Sak> Venter(const Verden& v, const Bygda& vi, int allianse, int frist, const byhandel::Byhandel* handel, const std::vector<reisende::Side>& reisende, const Bonn& hjelp, const Bonn& krig, const Bonn& slutt)
{
	std::vector<Sak> ut;
	if (const Krav& k = v.krav; Finnes(v, k.by) && !k.svart && vi.dag <= k.frist)
	{
		Sak s; s.ark = byskjerm::Ark::Krav; s.by = k.by; s.fare = true; s.dager = k.frist - vi.dag; s.tittel = v.byer[size_t(k.by)].navn + " wants an answer";
		for (int g = 0; g < GODS; ++g) if (k.gods[g]) s.linje += (s.linje.empty() ? "" : ", ") + Vare(k.gods[g], g); ut.push_back(std::move(s));
	}
	if (const Tilbud& t = v.tilbud; Finnes(v, t.by) && vi.dag <= t.frist)
	{
		Sak s; s.ark = byskjerm::Ark::Besok; s.by = t.by; s.dager = t.frist - vi.dag; s.tittel = "Traders from " + v.byer[size_t(t.by)].navn;
		s.linje = Vare(t.faarAntall, t.faar) + " for " + Vare(t.girAntall, t.gir); s.ikon = IKON[t.faar]; ut.push_back(std::move(s));
	}
	if (Finnes(v, allianse) && vi.dag <= frist) { Sak s; s.ark = byskjerm::Ark::Allianse; s.by = allianse; s.dager = frist - vi.dag; s.tittel = v.byer[size_t(allianse)].navn + " asks for an alliance"; s.linje = "See what the adults say"; ut.push_back(std::move(s)); }
	if (Finnes(v, hjelp.by) && vi.dag <= hjelp.frist) { Sak s; s.ark = byskjerm::Ark::Hjelp; s.by = hjelp.by; s.dager = hjelp.frist - vi.dag; s.tittel = v.byer[size_t(hjelp.by)].navn + " asks for help"; s.linje = hjelp.vil ? std::to_string(hjelp.vil) + (hjelp.vil == 1 ? " is ready to go" : " are ready to go") : "No one is ready to go"; ut.push_back(std::move(s)); }
	if (Finnes(v, krig.by) && vi.dag <= krig.frist) { Sak s; s.ark = byskjerm::Ark::Krig; s.by = krig.by; s.maal = krig.maal; s.dager = krig.frist - vi.dag; s.tittel = "War with " + v.byer[size_t(krig.by)].navn + "?"; s.linje = std::to_string(krig.vil) + (krig.vil == 1 ? " of us wants to go" : " of us want to go"); ut.push_back(std::move(s)); }
	if (Finnes(v, slutt.by) && vi.dag <= slutt.frist) { Sak s; s.ark = byskjerm::Ark::Allianse; s.by = slutt.by; s.dager = slutt.frist - vi.dag; s.tittel = "Leave " + v.byer[size_t(slutt.by)].navn + "?"; s.linje = "Our alliance may end"; s.slutt = true; ut.push_back(std::move(s)); } // en alliert de har fått nok av
	if (handel) for (const auto& [by, a] : handel->avtaler) if (const bool her = a.venter >= 0; (her || a.neste - vi.dag == 1) && !byhandel::KanGi(vi, a.v)) // de er her, eller kommer i morgen, og vi har ikke det vi lovet
	{
		Sak s; s.ark = byskjerm::Ark::Fast; s.by = by; s.dager = 1; s.tittel = v.byer[size_t(by)].navn + (her ? " is waiting" : " comes tomorrow"); s.linje = "We promised " + Vare(a.v.girAntall, a.v.gir); s.ikon = IKON[a.v.gir]; ut.push_back(std::move(s));
	}
	for (const reisende::Side& r : reisende) { Sak s; s.ark = byskjerm::Ark::Reisende; s.by = r.nr; s.dager = r.dager; s.tittel = r.tittel; s.linje = r.kort; ut.push_back(std::move(s)); }
	for (Sak& s : ut) s.frist = Frist(s.dager);
	Ordne(ut); return ut;
}
}
