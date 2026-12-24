// Landene langt ute i bygda: den som går i ørkenen, blir tørst, snur før vannet tar slutt, og tar med seg dadler og kaktusfrukt hjem. I regnskogen er det bananer og legeplanter, og slanger og mygg. I kildelandet er det svovel og geysirer, og på saltsletta salt og tørst. Tallene og reglene står i Villvarer.h og Villfare.h.
// - Det som plukkes, bæres av den som plukket det, og ligger ikke i bygda før hen er hjemme. Alt er i regnskapet til Bod fra det plukkes.
// - Ingenting her bruker Slump(), så bygder som aldri kommer så langt, går nøyaktig som før.
#include "Bygd.h"

#include <algorithm>
#include <cstdlib>

namespace gard
{
namespace vf = villfare; using Vilt = villvarer::Slag;
constexpr int LETER = 90;               // ruter unna noen ser etter vann
constexpr int OMVEI = 6;                // tikk for hver rute i rett linje til vannet. Et skritt tar fire, og veien er sjelden rett
constexpr int INNOM = 120, INNOM_MINST = 3; // så langt går noen ut av veien for å plukke, og så mye må det være der
constexpr int HJEMME = 4;               // ruter fra et lager, et hus eller et bål
constexpr int SPAR_DAGER = 3;           // dadlene holder seg, så de spares til vinteren hvis det er annen mat til så mange dager

static bool Torr(Biom b) { return b == Biom::Orken || b == Biom::Salt; }
static bool Koblet(Biom b) { return Torr(b) || b == Biom::Regnskog || b == Biom::Kilder; }
// Et tall fra 0 til 999 som bare følger av verdenen, tiden og hvem det gjelder
static uint32_t Kastet(uint32_t fro, uint32_t naar, int id) { uint32_t z = fro ^ naar * 0x9E3779B9u ^ uint32_t(id) * 0x85EBCA6Bu; z = (z ^ (z >> 16)) * 0xC2B2AE35u; z = (z ^ (z >> 13)) * 0x27D4EB2Fu; return (z ^ (z >> 16)) % 1000; }
static int Avst(int x, int y, int a, int b) { return std::max(std::abs(x - a), std::abs(y - b)); }

villmark::Felt Bygd::Villfelt(int x, int y) const { return {x / FELTB - ramme / 2, y / FELTH - rammeH / 2}; }
bool Bygd::Stormer(int x, int y, int dag) const { if (!Vokser() || BiomPaa(x, y) != Biom::Orken || Tid(dag) == Aarstid::Vinter) return false; /* om vinteren ligger sanden under snø */ const auto f = Villfelt(x, y); return vf::Storm(landfro, f.first, f.second, dag); }

// Om noen har sett ørken i feltet. Bare der kan det storme
bool Bygd::KjentOrken(villmark::Felt f) const
{
	const int x0 = (f.first + ramme / 2) * FELTB, y0 = (f.second + rammeH / 2) * FELTH;
	for (int y = y0; y < y0 + FELTH; ++y) for (int x = x0; x < x0 + FELTB; ++x) if (Kjent(x, y) && BiomPaa(x, y) == Biom::Orken) return true;
	return false;
}

// Om det ikke er noe å drikke der noen står
bool Bygd::Toert(int x, int y) const
{
	if (!Vokser() || !Torr(BiomPaa(x, y))) return false;
	for (int b = std::max(0, y - 1); b <= std::min(H - 1, y + 1); ++b) for (int a = std::max(0, x - 1); a <= std::min(B - 1, x + 1); ++a) if (const size_t r = size_t(b) * B + a; (vann[r] || vad[r]) && vf::Drikkelig(BiomPaa(a, b))) return false; // saltsjøen kan ingen drikke av
	return true;
}

// Den nærmeste ruten med noe å drikke, eller -1. Går i ringer utover
int Bygd::Vannet(const Folk& f)
{
	Vandre(f); for (int d = 1; d <= LETER; ++d) for (int b = -d; b <= d; ++b) for (int a = -d; a <= d; a += std::abs(b) == d ? 1 : 2 * d)
		if (const int x = f.x + a, y = f.y + b; Kjent(x, y) && Fri(x, y) && !Toert(x, y) && KanNaa(y * B + x)) return y * B + x;
	return -1;
}

// Geysiren som er nær nok til å brenne den som står der. Rolig når det ikke er noen, eller når den nærmeste hviler
vf::Geysir Bygd::VedGeysir(int x, int y) const
{
	if (!Vokser() || BiomPaa(x, y) != Biom::Kilder) return vf::Geysir::Rolig; const Kart::Punkt h = Starthjorne(); vf::Geysir verst = vf::Geysir::Rolig;
	for (int b = -vf::GEYSIR_VIDDE; b <= vf::GEYSIR_VIDDE; ++b) for (int a = -vf::GEYSIR_VIDDE; a <= vf::GEYSIR_VIDDE; ++a) if (const Ting* t = Paa(x + a, y + b); t && t->slag == Slag::Berg && BiomPaa(t->x, t->y) == Biom::Kilder && vf::Steinen(landfro, t->x - h.x, t->y - h.y) == vf::Kildestein::Geysir) verst = std::max(verst, vf::Geysiren(landfro, t->x - h.x, t->y - h.y, tikk));
	return verst;
}

// En av fem ser seg ikke for den dagen, og går rett forbi en geysir som rumler
bool Bygd::Uvoren(const Folk& f) const { return Kastet(landfro + 7, uint32_t(Dag()), f.id) < 200; }

static vf::Ute Slik(const Bygd& g, const Folk& f, bool storm)
{
	vf::Ute u; u.biom = g.BiomPaa(f.x, f.y); u.vinter = g.Tid() == Aarstid::Vinter; u.natt = g.Natt(); u.storm = storm; u.arbeider = f.plan.gjor == Gjor::Arbeid && f.plan.begynt; u.gammel = f.gammel; return u;
}

// Går før alt annet: ut av ørkenen når det stormer, eller når vannet bare rekker til veien. true når hen er på vei
bool Bygd::VelgVann(Folk& f)
{
	if (VedGeysir(f.x, f.y) != vf::Geysir::Rolig) for (int d = 1; d <= 2 * vf::GEYSIR_VIDDE + 1; ++d) for (int b = -d; b <= d; ++b) for (int a = -d; a <= d; a += std::abs(b) == d ? 1 : 2 * d) // den rumler: unna til den nærmeste trygge ruten
		if (const int x = f.x + a, y = f.y + b; Kjent(x, y) && Fri(x, y) && KanNaa(y * B + x) && VedGeysir(x, y) == vf::Geysir::Rolig) { Plan p; p.gjor = Gjor::Gaa; p.jobb = Jobb::Utforsk; p.rute = y * B + x; if (Sett(f, p)) return true; }
	const bool her = Toert(f.x, f.y); if (!her) { if (villmark.kropper.count(f.id)) { vf::Kropp k = villmark.Kroppen(f.id); vf::Drikk(k); villmark.Sett(f.id, k); } return false; }
	const bool storm = Stormer(f.x, f.y, Dag()); const int r = Vannet(f); const int tid = r < 0 ? LETER * OMVEI : Avst(f.x, f.y, r % B, r / B) * OMVEI;
	if (!storm && !vf::Snu(villmark.Kroppen(f.id), Slik(*this, f, storm), tid)) return false;
	Plan p; p.gjor = Gjor::Gaa; p.jobb = Jobb::Utforsk; p.rute = r; if (r >= 0 && Avstand(r) < (1 << 29) && Sett(f, p)) return true;
	const int hjem = Hjem(f) >= 0 ? Hjem(f) : Alle(Slag::Baal).empty() ? -1 : Alle(Slag::Baal)[0]; if (hjem < 0) return false;
	p.rute = Naa(ting.at(hjem)); return p.rute >= 0 && Sett(f, p);
}

// Nær et lager, et hus eller et bål
bool Bygd::Hjemme(const Folk& f) const
{
	for (const Slag s : {Slag::Lager, Slag::Hus, Slag::Baal}) for (const int id : Alle(s)) if (const Ting& t = ting.at(id); f.x >= t.x - HJEMME && f.x < t.x + t.b + HJEMME && f.y >= t.y - HJEMME && f.y < t.y + t.h + HJEMME) return true;
	return false;
}

int Bygd::Villfart(const Folk& f) const
{
	const bool storm = Stormer(f.x, f.y, Dag()); return !storm && !villmark.kropper.count(f.id) ? 100 : vf::Fart(villmark.Kroppen(f.id), storm);
}

bool Bygd::Bitt(const Folk& f) const { const auto i = villmark.kropper.find(f.id); return i != villmark.kropper.end() && i->second.gift > 0; }
// Den som er bitt, sier hva som hjelper
static std::string Bittekst(const std::string& navn, const vf::Kropp& k) { const auto t = vf::Giften(k); return vf::Tekst(navn, k) + (t >= vf::Trinn::Daarlig ? std::string(". ") + vf::Raad(vf::Av::Gift) : ""); }

// Tolv ganger i døgnet: tørsten, slangene, og om noen må snu. Oftere: det som bæres hjem
void Bygd::Villmarken()
{
	if (!Vokser()) return;
	if (tikk % 32 == 0) for (Folk& f : folk)
	{
		if (Koblet(BiomPaa(f.x, f.y))) if (const auto v = Villfelt(f.x, f.y); !villmark.felt.count(v)) // den første som kommer dit
		{
			std::array<int, ALLE_BIOMER> n{}; const int x0 = f.x / FELTB * FELTB, y0 = f.y / FELTH * FELTH; for (int y = y0; y < y0 + FELTH; ++y) for (int x = x0; x < x0 + FELTB; ++x) if (Koblet(BiomPaa(x, y))) ++n[size_t(biom[size_t(y) * B + x])];
			villmark.Vokser(landfro, v, n);
		}
		if (!villmark.bod.Baerer(f.id)) continue;
		if (Hjemme(f)) Si(Hendelse::Nytt, f.navn + " came home with " + villmark.bod.Lever(f.id), &f);
	}
	if (tikk % 8 == 0) for (Folk& f : folk) if (const auto g = VedGeysir(f.x, f.y); g == vf::Geysir::Spruter)
	{
		vf::Kropp k = villmark.Kroppen(f.id); if (k.brent < vf::BRENT_DAGER) { vf::Brenn(k); villmark.Sett(f.id, k); Si(Hendelse::Varsel, f.navn + " was burned by a geyser and needs a few days to heal", &f, 1); Avbryt(f, false); }
	}
	else if (g == vf::Geysir::Rumler && f.plan.gjor != Gjor::Gaa) Avbryt(f, false); // VelgVann finner et trygt sted
	if (tikk % vf::DEL) return;
	for (Folk& f : folk)
	{
		// slangene er framme om dagen. BITT er for en tur, og de fleste turer varer omtrent én DEL der ute
		if (!f.barn && !Natt() && !Bitt(f) && int(Kastet(landfro, uint32_t(tikk / vf::DEL), f.id)) < vf::Bittfare(BiomPaa(f.x, f.y), Tid() == Aarstid::Vinter, steder.Trygg(Biom::Regnskog)) * 10)
		{
			vf::Kropp b = villmark.Kroppen(f.id); vf::Bit(b); villmark.Sett(f.id, b); Si(Hendelse::Varsel, Bittekst(f.navn, b), &f, 1); Avbryt(f, false); // og så hjem for å hvile, se Velg
		}
		vf::Kropp k = villmark.Kroppen(f.id); const vf::Trinn foer = vf::Torsten(k); if (!Toert(f.x, f.y)) { if (k.vann < vf::FULLT) { vf::Drikk(k); villmark.Sett(f.id, k); } continue; }
		const bool storm = Stormer(f.x, f.y, Dag()); vf::Gaa(k, Slik(*this, f, storm)); villmark.Sett(f.id, k);
		if (const vf::Trinn n = vf::Torsten(k); n > foer && n >= vf::Trinn::Daarlig) Si(Hendelse::Varsel, vf::Tekst(f.navn, k) + (n == vf::Trinn::Kritisk ? std::string(". ") + vf::Raad(vf::Av::Torst) : ""), &f, n == vf::Trinn::Kritisk ? 2 : 1);
		if (f.plan.gjor == Gjor::Gaa && f.plan.rute >= 0 && !Toert(f.plan.rute % B, f.plan.rute / B)) continue; // er alt på vei ut
		const int r = Vannet(f); if (storm || vf::Snu(k, Slik(*this, f, storm), (r < 0 ? LETER : Avst(f.x, f.y, r % B, r / B)) * OMVEI)) Avbryt(f, false); // VelgVann bestemmer hvor
	}
}

// Hver morgen etter LivOgDod: det vokser og råtner, stormen varsles, og høyst én dør. dod er sann når noen alt døde i natt
bool Bygd::Villmorgen(bool dod)
{
	// myggen stikker den som har sovet ute i regnskogen
	bool roek = false; if (Vokser() && Tid() != Aarstid::Vinter && villmark.bod.Inne(Vilt::Svovel) && std::any_of(folk.begin(), folk.end(), [&](const Folk& f) { return BiomPaa(f.x, f.y) == Biom::Regnskog; })) roek = villvarer::Ta(villmark.bod, Vilt::Svovel, 1, villvarer::Til::Brukt) > 0; // de hadde svovel med til bålet
	if (Vokser()) for (Folk& f : folk) if (int(Kastet(~landfro, uint32_t(Dag()), f.id)) < 10 * vf::Myggfare(BiomPaa(f.x, f.y), Tid() == Aarstid::Vinter, true, roek) && sykdom::Stikk(f.syk, Dag())) Si(Hendelse::Nytt, sykdom::Tekst(f.navn, {f.id, sykdom::Trinn::Feber, false, -1}, ""), &f, 1);
	if (villmark.Tom()) return false;
	int saltet = 0; for (const Vilt v : {Vilt::Banan, Vilt::Kaktusfrukt}) if (villmark.bod.Inne(Vilt::Salt)) saltet += villvarer::Salt(villmark.bod, v, villmark.bod.Inne(v)); // salt holder frukten frisk
	if (saltet) Si(Hendelse::Nytt, std::to_string(saltet) + (saltet == 1 ? " piece" : " pieces") + " of fruit preserved with salt", nullptr);
	if (const int n = villmark.NyMorgen(Tid() == Aarstid::Vinter)) Si(Hendelse::Nytt, std::to_string(n) + (n == 1 ? " piece" : " pieces") + " of fruit from far away went bad", nullptr);
	if (Tid(Dag() + 1) != Aarstid::Vinter) for (const auto& [f, l] : villmark.felt) if (vf::Varsel(landfro, f.first, f.second, Dag()) && KjentOrken(f)) { Si(Hendelse::Nytt, vf::Stormvarsel(), nullptr, 1); break; }
	std::vector<vf::Kropp> k; k.reserve(folk.size()); std::vector<vf::En> l; if (villmark.kropper.empty()) return false;
	std::vector<vf::Trinn> foer; for (const Folk& f : folk)
	{
		k.push_back(villmark.Kroppen(f.id)); foer.push_back(vf::Giften(k.back())); const bool plante = foer.back() >= vf::Trinn::Daarlig && villvarer::Ta(villmark.bod, Vilt::Legeplante, 1, villvarer::Til::Brukt);
		l.push_back({f.id, &k.back(), f.barn, f.gammel, sykvalg == sykdom::Valg::Hjemme && Hjemme(f), plante});
	}
	const vf::Morgen m = vf::NyMorgen(l, dod);
	for (const auto& n : m.gift) for (size_t i = 0; i < l.size(); ++i) if (l[i].id == n.id)
	{
		const Folk* f = Finn(n.id); const bool verre = n.trinn > foer[i];
		Si(verre ? Hendelse::Varsel : Hendelse::Nytt, verre ? Bittekst(f->navn, k[i]) : f->navn + (n.trinn == vf::Trinn::Frisk ? " is well again after the snakebite" : " is recovering from a snakebite") + (l[i].plante ? ", thanks to a healing plant" : ""), f, !verre ? 0 : n.trinn == vf::Trinn::Kritisk ? 2 : 1);
	}
	for (size_t i = 0; i < l.size(); ++i) if (l[i].id != m.dod && foer[i] == vf::Trinn::Kritisk && vf::Giften(k[i]) == vf::Trinn::Kritisk) Si(Hendelse::Varsel, Bittekst(Finn(l[i].id)->navn, k[i]), Finn(l[i].id), 2); // hver morgen til det er over
	for (const vf::En& e : l) villmark.Sett(e.id, *e.kropp);
	if (m.dod < 0) return false;
	Gravlegg(Bort(m.dod, m.av == vf::Av::Torst ? person::Dodsfall::Torst : person::Dodsfall::Bitt)); Verger(); return true;
}

// Den som dør eller drar, legger fra seg det hen bar der ute, og det blir ødelagt
void Bygd::Villbort(int id) { villmark.bod.Mist(id); villmark.kropper.erase(id); }

// ------------------------------------------------ dadler, kaktusfrukt, bananer, legeplanter, svovel og salt
// Ruten et sted ligger på, eller -1. Følger bare av landet, så den er den samme hver gang
int Bygd::Villrute(villmark::Felt v, const villvarer::Sted& s) const
{
	const int x0 = (v.first + ramme / 2) * FELTB, y0 = (v.second + rammeH / 2) * FELTH, alle = FELTB * FELTH;
	for (int n = 0; n < alle; ++n) { const int k = int((s.kast % uint32_t(alle) + uint32_t(n)) % uint32_t(alle)), x = x0 + k % FELTB, y = y0 + k / FELTB; if (BiomPaa(x, y) == villvarer::Om(s.slag).biom && !vann[size_t(y) * B + x] && !vad[size_t(y) * B + x]) return y * B + x; }
	return -1;
}

// En som er ute og utforsker, plukker det som ligger ved veien, så lenge hen har plass
bool Bygd::VelgVilt(Folk& f, int tid, int mat)
{
	if (villmark.felt.empty() || f.antall + villmark.bod.Baerer(f.id) >= f.plass) return false;
	const auto her = Villfelt(f.x, f.y); int best = -1, arbeid = 0, bd = std::min({tid, mat, INNOM}) + 1;
	for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (const auto i = villmark.felt.find({her.first + a, her.second + b}); i != villmark.felt.end()) for (const auto& s : i->second)
	{
		if (s.igjen < INNOM_MINST) continue; const int r = Villrute(i->first, s); if (r < 0 || !Kjent(r % B, r / B) || !Fri(r % B, r / B) || Stormer(r % B, r / B, Dag()) || 4 * Avst(f.x, f.y, r % B, r / B) > bd) continue;
		if (std::any_of(folk.begin(), folk.end(), [&](const Folk& q) { return q.id != f.id && q.plan.jobb == Jobb::Utforsk && q.plan.sted == r; })) continue;
		if (const int d = Avstand(r); d < bd) { bd = d; best = r; arbeid = villvarer::Om(s.slag).arbeid; }
	}
	if (best < 0) return false;
	Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Utforsk; p.rute = p.sted = best; p.igjen = arbeid; return Sett(f, p);
}
void Bygd::PlukkVilt(Folk& f, int r)
{
	const auto i = villmark.felt.find(Villfelt(r % B, r / B)); if (i == villmark.felt.end()) return;
	for (auto& s : i->second) if (Villrute(i->first, s) == r) villvarer::Plukk(s, villmark.bod, f.plass - f.antall - villmark.bod.Baerer(f.id), f.id);
}

// Det som råtner først, spises først. Dadlene spares til vinteren hvis det er nok annet
int Bygd::Villmat() const
{
	const auto& b = villmark.bod; if (b.kasser.empty()) return -1;
	for (const Vilt v : {Vilt::Kaktusfrukt, Vilt::Banan}) if (b.Inne(v)) return int(v);
	return b.Inne(Vilt::Daddel) && (Tid() == Aarstid::Vinter || Mat() < SPAR_DAGER * MatPerDag()) ? int(Vilt::Daddel) : -1;
}
// Maten langt fra ligger ved lageret, og ved bålet når det ikke er noe lager
bool Bygd::VelgVillmat(Folk& f, int langt)
{
	if (Villmat() < 0) return false; int rute = -1, bd = langt;
	for (const int id : Alle(Alle(Slag::Lager).empty() ? Slag::Baal : Slag::Lager)) if (const int r = Naa(ting.at(id)); r >= 0 && Til(r) < bd) { bd = Til(r); rute = r; }
	if (rute < 0) return false;
	Plan p; p.gjor = Gjor::Spis; p.rute = rute; p.igjen = 2500; return Sett(f, p);
}
// Et måltid uten vare i planen er av dette. antall er metthetten det gir. false når noen andre tok det siste
bool Bygd::SpisVilt(Folk& f)
{
	const int s = Villmat(); if (s < 0 || !villvarer::Ta(villmark.bod, Vilt(s), 1, villvarer::Til::Spist)) return false;
	const auto& d = villvarer::Om(Vilt(s)); f.plan.antall = d.metthet; if (d.vann && villmark.kropper.count(f.id)) { vf::Kropp k = villmark.Kroppen(f.id); vf::Drikk(k, d.vann); villmark.Sett(f.id, k); } return true;
}
}
