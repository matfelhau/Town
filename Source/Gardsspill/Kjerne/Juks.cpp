#include "Juks.h"
#include <set>
#include <algorithm>
#include <cstdlib>

namespace gard
{
static const Ting* Baalet(const Bygd& g) { const auto& b = g.Alle(Slag::Baal); return b.empty() ? nullptr : &g.ting.at(b[0]); }

constexpr int NAER = 12; // så langt fra det spilleren pekte på noen kan bli satt
// Nærmeste tomme rute til x, y som henger sammen med bålet, så ingen settes ut der de ikke kommer hjem fra
int Juks::Sted(const Bygd& g, int x, int y)
{
	const Ting* b = Baalet(g); if (!b) return g.NaermesteFri(x, y, true);
	// verden kan være enorm, så det letes bare i en firkant rundt bålet som også har med stedet det ble pekt på
	const int n = std::max({60, std::abs(x - b->x) + 20, std::abs(y - b->y) + 20}), x0 = std::max(0, b->x - n), y0 = std::max(0, b->y - n), x1 = std::min(g.B - 1, b->x + n), y1 = std::min(g.H - 1, b->y + n), w = x1 - x0 + 1;
	std::vector<uint8_t> sett(size_t(w) * (y1 - y0 + 1), 0); std::vector<int> ko; int best = -1; long long bd = 1LL << 60;
	const auto til = [&](int a, int c) { if (a < x0 || c < y0 || a > x1 || c > y1 || !g.Fri(a, c)) return; uint8_t& s = sett[size_t(c - y0) * w + a - x0]; if (!s) { s = 1; ko.push_back(c * g.B + a); } };
	til(b->x + 1, b->y); til(b->x - 1, b->y); til(b->x, b->y + 1); til(b->x, b->y - 1);
	for (size_t i = 0; i < ko.size(); ++i)
	{
		const int a = ko[i] % g.B, c = ko[i] / g.B; const long long dx = a - x, dy = c - y; long long d = dx * dx + dy * dy;
		for (const Folk& f : g.folk) if (f.tx == a && f.ty == c) d += 3; // helst ikke oppå noen
		if (!g.Paa(a, c) && d < bd) { bd = d; best = ko[i]; }
		til(a + 1, c); til(a - 1, c); til(a, c + 1); til(a, c - 1);
	}
	// er det langt fra det stedet noen kan gå til, som i en annen by, settes de ved siden av det det ble pekt på likevel
	if (best < 0 || bd > NAER * NAER) for (int r = 0; r <= NAER; ++r) for (int b1 = -r; b1 <= r; ++b1) for (int a1 = -r; a1 <= r; ++a1) if (std::max(std::abs(a1), std::abs(b1)) == r && g.Fri(x + a1, y + b1) && !g.Vad(x + a1, y + b1) && !g.Paa(x + a1, y + b1) && std::none_of(g.folk.begin(), g.folk.end(), [&](const Folk& f) { return f.tx == x + a1 && f.ty == y + b1; })) return (y + b1) * g.B + x + a1;
	return best >= 0 ? best : g.NaermesteFri(x, y, true);
}

// Det samme, og stedet blir kjent om ingen har sett det. 0, 0 er hvor som helst
int Juks::Settes(Bygd& g, int x, int y) { if ((x || y) && x >= 0 && y >= 0 && x < g.B && y < g.H && !g.Kjent(x, y)) Avdekk(g, x, y, 2 * NAER); return Sted(g, x, y); }

// ------------------------------------------------ folk
int Juks::NyVoksen(Bygd& g, bool kvinne, bool gammel, int x, int y)
{
	const int r = int(g.folk.size()) < FLEST ? Settes(g, x, y) : -1; if (r < 0) return -1;
	if (Bygd::Deler) for (;;) { const folkelag::Menneske m = folkelag::Lag(*Bygd::Deler, g.Kast(), {g.Kast(), Biom(g.Slump(ALLE_BIOMER))}, gammel ? familie::ALDER_GAMMEL : familie::ALDER_VOKSEN, g.Opptattenavn()); if (m.kvinne == kvinne) return g.NyttMenneske(m, r % g.B, r / g.B); }
	// først de som har sitt eget navn, og så Rosa2 når alle er her. Finnes det ingen gammel mann, får han figuren til en voksen
	std::vector<const familie::Voksen*> v; for (int runde = 0; runde < 2 && v.empty(); ++runde) for (const auto& a : familie::Voksne()) if (a.kvinne == kvinne && (runde || a.gammel == gammel)) v.push_back(&a);
	const auto tatt = [&](const std::string& n) { for (const Folk& f : g.folk) if (f.navn == n) return true; return false; };
	std::string navn; const familie::Voksen* hvem = nullptr; const size_t start = size_t(g.Slump(int(v.size())));
	for (int runde = 1; !hvem; ++runde) for (size_t i = 0; i < v.size() && !hvem; ++i) { const familie::Voksen* a = v[(start + i) % v.size()]; navn = a->navn; if (runde > 1) navn += std::to_string(runde); if (!tatt(navn)) hvem = a; }
	const int id = g.NyFolk(navn, r % g.B, r / g.B); Folk& f = *g.Finn(id);
	f.figur = hvem->figur; f.kvinne = kvinne; f.gammel = gammel; f.alder = gammel ? familie::ALDER_GAMMEL : familie::ALDER_VOKSEN; return id;
}

int Juks::NyttBarn(Bygd& g, int forelder, int x, int y)
{
	const Folk* a = g.Finn(forelder); if (int(g.folk.size()) >= FLEST || (forelder >= 0 && (!a || a->barn))) return -1;
	const int far = a ? a->partner : -1; if (a) { x = a->tx; y = a->ty; }
	const int r = Settes(g, x, y); if (r < 0) return -1;
	const familie::Person p = familie::NyttBarn(g.Liste(), forelder, far, g.Kast());
	Folk k = Folk(); k.id = g.nesteId++; k.navn = p.navn; k.figur = p.figur; k.kvinne = p.kvinne; k.barn = true; k.mor = p.mor; k.far = p.far; k.grunn = Grunn::Leker; k.x = k.tx = k.ox = r % g.B; k.y = k.ty = k.oy = r / g.B;
	if (Bygd::Deler) g.Arv(k, g.Kast(), true);
	else { const auto av = [&](int id) { const Folk* f = g.Finn(id); return f ? f->person : person::FraFigur("", std::to_string(k.id)); }; k.person = person::NyttBarn(av(k.mor), av(k.far), k.navn, katalog::Bland(uint32_t(k.id), 7)); }
	k.behov = behov::Start(uint32_t(k.id)); person::Husk(k.person, person::Minne::Fodt, g.Dag());
	g.folk.push_back(k); return k.id;
}

// Barn uten andre voksne reiser sammen med den som drar, se Bygd::Dra. Noen må bli igjen
bool Juks::KanDra(const Bygd& g, int id)
{
	const auto her = [&](int i) { return std::any_of(g.folk.begin(), g.folk.end(), [&](const Folk& f) { return f.id == i; }); };
	const auto med = [&](const Folk& f) { const int annen = f.mor == id ? f.far : f.mor; return f.id == id || (f.barn && (f.mor == id || f.far == id) && !her(annen) && !g.Borte(annen)); };
	return her(id) && !std::all_of(g.folk.begin(), g.folk.end(), med);
}

bool Juks::Fjern(Bygd& g, int id)
{
	Avslutt(g); if (!KanDra(g, id)) return false;
	const auto h = g.hendelser; g.Dra(id); g.hendelser = h; // ingen beskjed om at noen ga opp
	return true;
}

int Juks::FinnPartner(Bygd& g, int id)
{
	Folk* a = g.Finn(id); if (!a) return -1;
	const auto alle = g.Liste(), foer = g.Foer(); Folk* best = nullptr; int bd = 1 << 29;
	for (Folk& f : g.folk) { const int d = std::abs(f.x - a->x) + std::abs(f.y - a->y); if (d < bd && familie::KanBliPar(alle, id, f.id, foer)) { bd = d; best = &f; } }
	if (!best) return -1;
	g.Kjenner(*a, *best, familie::PAR_KJENT, false); return a->partner; // samme vei som når det skjer av seg selv
}

bool Juks::Skill(Bygd& g, int id)
{
	Folk* a = g.Finn(id); Folk* b = a && a->partner >= 0 ? g.Finn(a->partner) : nullptr; if (!b) return false;
	a->partner = b->partner = -1; return true;
}

void Juks::Eldre(Bygd& g, int id, int dager)
{
	Folk* f = g.Finn(id); if (!f) return;
	f->alder += dager; familie::Person p; p.barn = f->barn; p.alder = f->alder; if (!familie::BlirVoksen(p)) return;
	f->figur = familie::VoksenFigur(g.Liste(), f->kvinne, g.Kast()); f->barn = false; g.Oppvokst(*f); g.Meld(Hendelse::Voksen, f);
}

void Juks::Evner(Bygd& g, int id, int prosent) { if (Folk* f = g.Finn(id)) { for (int& e : f->evne) e = std::clamp(prosent, familie::EVNE_MIN, familie::EVNE_MAKS); for (int j = 1; j < int(Jobb::Antall); ++j) if (const int fag = int(Bygd::Faget(Jobb(j)))) f->person.ferdighet[fag] = f->person.topp[fag] = person::FraEvne(f->evne[j]); } }

void Juks::Sett(Bygd& g, int id, Behov b)
{
	Folk* f = g.Finn(id); if (!f) return;
	switch (b)
	{
	case Behov::Mett: f->sult = tall::METT; f->sultet = 0; Fare(g, id, person::Dodsfall::Sult, 0); break;
	case Behov::Sulten: f->sult = tall::SULT_SPISER - 1; f->sultet = 0; break;
	case Behov::Utsultet: f->sult = 0; f->sultet = tall::SULT_DRAR; Fare(g, id, person::Dodsfall::Sult, livslop::KRITISK); break;
	case Behov::Varm: f->kulde = f->frost = 0; Fare(g, id, person::Dodsfall::Kulde, 0); break;
	case Behov::Kald: f->kulde = 1; break;
	case Behov::Forfrossen: f->kulde = tall::KULDE_DRAR; f->frost = tall::KALD_NATT; Fare(g, id, person::Dodsfall::Kulde, livslop::KRITISK); break; // teller med også etter neste morgen
	}
}

void Juks::Behovet(Bygd& g, int id, behov::Slag s, int prosent)
{
	Folk* f = g.Finn(id); if (!f || s < behov::Slag::Mat || s >= behov::Slag::Antall) return;
	prosent = std::clamp(prosent, 0, 100); f->behovVent = 0; // ser etter et sted med en gang
	if (s == behov::Slag::Mat) { f->sult = tall::METT / 100 * prosent; f->sultet = 0; } else f->behov.tall[int(s)] = behov::Prosent(prosent);
}

int Juks::Humor(Bygd& g, int id, int maal)
{
	Folk* f = g.Finn(id); if (!f) return -1;
	person::Person& p = f->person; f->sult = tall::METT; f->sultet = f->kulde = f->frost = 0; for (int& n : f->behov.tall) n = behov::FULLT;
	p.helse = 100; p.overset = false; p.takk = g.Dag(); p.motlosFra = 0; p.tap = 0; p.tapDod = false; p.tapNavn.clear();
	int naa = 50; for (const person::Grunn& x : g.Grunner(*f)) naa += x.poeng;
	if (const int ned = naa - std::clamp(maal, 0, 100); ned > 0) { p.tap = p.trekk[int(person::Akse::Flid)] < 0 ? (ned * 4 + 2) / 3 : ned; /* den bedagelige tar det med ro */ p.tapDag = g.Dag(); p.tapNavn = "an old friend"; }
	return g.Humor(*f);
}

int Juks::Foler(Bygd& g, int id, int med, Kjensle k)
{
	static constexpr int TALL[] = {0, 90, 55, -55, -90, -100}; // godt inne på hvert trinn, så det ikke skifter av den første praten
	Folk* a = g.Finn(id); int n = 0; if (!a || k < Kjensle::Fremmed || k > Kjensle::Dodsfiende) return 0;
	for (Folk& b : g.folk) if (b.id != id && (med < 0 || b.id == med) && !g.Familie(*a, b))
	{
		const auto ny = [&](Folk& x, const Folk& y)
		{
			x.person.kjente.erase(y.id); if (k == Kjensle::Fremmed) return;
			person::Endre(x.person, y.id, y.navn, TALL[int(k)], TALL[int(k)] < 0 ? person::Aarsak::Krangel : person::Aarsak::Arbeid, g.Dag()); if (k == Kjensle::Dodsfiende) x.person.kjente[y.id].hat = person::FARE_DAGER * 2 + person::FARE_GAMMEL;
		};
		ny(*a, b); ny(b, *a); if (k == Kjensle::Fremmed) (a->id < b.id ? *a : b).kjent.erase(std::max(a->id, b.id)); ++n;
	}
	return n;
}

void Juks::Saar(Bygd& g, int id, int skade) { Folk* f = g.Finn(id); if (!f) return; if (skade <= 0) { f->saar = {}; return; } f->person.helse = std::max(1, f->person.helse - skade); g.Saare(*f, skade); }
void Juks::Helse(Bygd& g, int id, int prosent) { if (Folk* f = g.Finn(id)) f->person.helse = std::clamp(prosent, 0, 100); }

int Juks::Nesten(Bygd& g, int id)
{
	Folk* f = g.Finn(id); if (!f) return -1;
	for (const int grense : {familie::VOKSEN_ALDER, familie::ALDER_GAMMEL, person::Skropelig(f->person)}) if (f->alder < grense && (f->barn || grense > familie::VOKSEN_ALDER)) return f->alder = grense - 1;
	return -1;
}

bool Juks::Do(Bygd& g, int id, person::Dodsfall av)
{
	Avslutt(g); if (!g.Finn(id) || g.folk.size() < 2) return false;
	g.Gravlegg(g.Bort(id, av)); g.Verger(); return true;
}

bool Juks::Fare(Bygd& g, int id, person::Dodsfall av, int trinn)
{
	using person::Dodsfall; Folk* f = g.Finn(id); if (!f || av > Dodsfall::Kulde) return false;
	trinn = std::clamp(trinn, 0, livslop::KRITISK); const int var = livslop::Trinn(f->liv, av);
	if (av == Dodsfall::Alder)
	{
		if (f->barn) return false;
		if (trinn) f->alder = std::max(f->alder, person::Skropelig(f->person)); // resten av kroppen følger med neste morgen
		f->liv.skropelig = trinn > livslop::VARSLET ? livslop::ALDER_FRED + 2 * livslop::ALDER_SNITT : trinn;
	}
	else if (av == Dodsfall::Sult) { f->liv.sult = trinn; if (trinn) { f->sult = 0; f->doegn.maaltider = 0; f->doegn.sulten = livslop::TOM_DAG; } }
	else { f->liv.kulde = trinn; if (trinn) { f->kulde = std::max(f->kulde, 1); f->doegn.kald = std::max(f->doegn.kald, tall::KALD_NATT); } }
	if (const int s = std::max(livslop::Trinn(f->liv, Dodsfall::Sult), livslop::Trinn(f->liv, Dodsfall::Kulde))) f->person.helse = std::min(f->person.helse, s == livslop::KRITISK ? livslop::HELSE_KRITISK : livslop::HELSE_VARSLET);
	if (const int naa = livslop::Trinn(f->liv, av); naa > var) g.Si(Hendelse::Varsel, livslop::Tekst(f->navn, {id, av, naa}), f);
	return true;
}

bool Juks::Porsjon(Bygd& g, rasjon::Porsjon p) { if (g.porsjon.valg == p) return false; g.porsjon = {p, g.Dag()}; return true; }

int Juks::Mat(Bygd& g, int dager)
{
	int n = std::max(0, dager) * g.MatPerDag(); for (const Vare v : {KAAL, FISK, BAER}) Ta(g, v, 1 << 20);
	for (const Vare v : {KAAL, FISK, BAER}) n -= Gi(g, v, n); return g.Mat();
}

int Juks::Ved(Bygd& g, int netter) { Ta(g, VED, 1 << 20); Gi(g, VED, std::max(0, netter) * g.VedPerNatt()); return g.Antall(VED); }

void Juks::Kjenn(Bygd& g, int id, int grad)
{
	const Folk* a = g.Finn(id); if (!a || a->barn || a->partner >= 0) return;
	grad = std::clamp(grad, 0, familie::PAR_KJENT - 1);
	for (Folk& f : g.folk) if (f.id != id && !f.barn && f.partner < 0) { auto& k = g.Finn(std::min(id, f.id))->kjent; const int til = std::max(id, f.id); if (grad) k[til].first = grad; else k.erase(til); }
}

int Juks::Fodsel(Bygd& g, int id)
{
	const Folk* a = g.Finn(id); if (id < 0) for (const Folk& f : g.folk) if (f.partner >= 0) { a = &f; break; }
	if (!a || a->partner < 0) return -1;
	const int barn = NyttBarn(g, a->id, 0, 0); if (barn >= 0) g.Meld(Hendelse::Fodt, g.Finn(barn)); return barn;
}
int Juks::Innflytter(Bygd& g)
{
	const Ting* b = Baalet(g); if (!b) return -1;
	const int id = NyVoksen(g, g.Slump(2) == 0, g.Slump(5) == 0, b->x, b->y + 1); if (id >= 0) g.Meld(Hendelse::Kom, g.Finn(id)); return id;
}
bool Juks::Reis(Bygd& g, int id) { Avslutt(g); if (!KanDra(g, id)) return false; g.Dra(id); return true; }

bool Juks::Byvenn(Bygd& g, int by, int tillit)
{
	if (by < 0 || by >= int(g.utland.byer.size())) return false;
	nabo::By& b = g.utland.byer[size_t(by)]; const auto q = std::find_if(b.folk.begin(), b.folk.end(), [](const nabo::Innbygger& p) { return p.alder >= nabo::VOKSEN && p.alder < nabo::GAMMEL; }); const auto f = std::find_if(g.folk.begin(), g.folk.end(), [](const Folk& p) { return !p.barn && !p.gammel; });
	if (!b.lever || q == b.folk.end() || f == g.folk.end()) return false;
	nabo::Se(g.utland, by, g.Dag()); b.tillit = g.utland.vet[size_t(by)].tillit = std::clamp(tillit, -100, 100); g.utland.vet[size_t(by)].kjenner = true; g.krigsfolk.venner.push_back({f->id, {q->fro, q->nr}, by, g.Navnet(*q), 40}); return true;
}
bool Juks::Fange(Bygd& g, int by, int helse, int trives, bool hjulpet)
{
	if (by < 0 || by >= int(g.utland.byer.size())) return false;
	auto& b = g.utland.byer[size_t(by)].folk; const auto q = std::find_if(b.begin(), b.end(), [](const nabo::Innbygger& p) { return p.alder >= nabo::VOKSEN && p.alder < nabo::GAMMEL; }); if (q == b.end()) return false;
	const nabo::Innbygger hvem = *q; b.erase(q); ++g.utland.dro; nabo::Se(g.utland, by, g.Dag()); g.fanger.push_back(hvem); krigsfolk::NyFange(g.krigsfolk, {hvem.fro, hvem.nr}, g.Navnet(hvem), by, false, g.Dag());
	krigsfolk::Fange& f = g.krigsfolk.fanger.back(); f.helse = std::clamp(helse, 1, 100); f.trives = std::clamp(trives, 0, 100); f.hjulpet = hjulpet; if (hjulpet && !g.folk.empty()) f.lege = g.folk[0].id; return true;
}
// En flokk fra den nærmeste byen som er sterk nok, og som er framme i morgen tidlig. sett: noen har sett dem på veien
int Juks::Angrep(Bygd& g, int antall, bool sett)
{
	nabo::Verden& v = g.utland; int by = -1; const nabo::Bygda vi = g.Vi(); const auto langt = [&](int i) { return std::max(std::abs(v.byer[size_t(i)].x - vi.x), std::abs(v.byer[size_t(i)].y - vi.y)); };
	for (int i = 0; i < int(v.byer.size()); ++i) if (v.byer[size_t(i)].lever && v.byer[size_t(i)].Voksne() > antall && (by < 0 || langt(i) < langt(by))) by = i;
	if (by < 0 || antall < 1) return -1;
	nabo::KallHjem(v, vi, by); nabo::By& b = v.byer[size_t(by)]; nabo::Flokk f; f.id = v.nesteFlokk++; f.aerend = nabo::Aerend::Angrep; f.fra = by; f.sett = sett; f.gikk = g.Dag(); f.framme = g.Dag() + 1; f.vakter = antall / 2;
	for (size_t i = 0; i < b.folk.size() && f.folk < antall;) if (b.folk[i].alder >= nabo::VOKSEN && b.folk[i].alder < nabo::GAMMEL) { f.hvem.push_back(b.folk[i]); b.folk.erase(b.folk.begin() + long(i)); ++f.folk; } else ++i;
	b.ute += f.folk; b.kjenner = true; b.tillit = std::min(b.tillit, -60); /* bare fiender angriper */ v.flokker.push_back(f); return by;
}

int Juks::Krigsferd(Bygd& g, int antall, int helst)
{
	nabo::Verden& v = g.utland; const nabo::Bygda vi = g.Vi(); int by = -1; const auto langt = [&](int i) { return std::max(std::abs(v.byer[size_t(i)].x - vi.x), std::abs(v.byer[size_t(i)].y - vi.y)); };
	for (int i = 0; i < int(v.byer.size()); ++i) if (v.byer[size_t(i)].lever && (by < 0 || langt(i) < langt(by))) by = i;
	if (by < 0 || antall < 1 || antall >= vi.voksne || g.strid.flokk) return -1;
	nabo::Flokk f; f.id = v.nesteFlokk++; f.aerend = nabo::Aerend::Vern; f.til = by; f.folk = f.vakter = antall; f.gikk = g.Dag(); f.framme = g.Dag() + 3; f.sett = true; v.flokker.push_back(f);
	g.SendUt(f.id, antall, {helst}); if (avskjed::Venter(g.avskjeder)) g.Avskjedsmorgen({}, {}); return f.id;
}
int Juks::Slagute(Bygd& g, int by, int antall)
{
	nabo::Verden& v = g.utland; if (by < 0 || by >= int(v.byer.size()) || !v.byer[size_t(by)].lever || antall < 1 || antall >= g.Vi().voksne || g.strid.flokk || g.uteslag.flokk) return -1;
	nabo::Flokk f; f.id = v.nesteFlokk++; f.aerend = nabo::Aerend::Angrep; f.til = by; f.folk = antall; f.vakter = antall / 2; f.gikk = g.Dag() - 1; f.framme = g.Dag(); f.sett = f.slaass = true; v.flokker.push_back(f);
	g.SendUt(f.id, antall); if (avskjed::Venter(g.avskjeder)) g.Avskjedsmorgen({}, {}); g.Uteslagstart(); return g.uteslag.flokk ? f.id : -1;
}
bool Juks::Vend(Bygd& g, int flokk) { for (nabo::Flokk& f : g.utland.flokker) if (f.id == flokk && f.fra == nabo::VI && !f.hjem) { f.hjem = true; f.gikk = g.Dag(); f.framme = g.Dag() + 1; return true; } return false; }

// ------------------------------------------------ varer
long long Juks::Avvik(const Bygd& g, Vare v)
{
	long long n = 0; for (const auto& [id, t] : g.ting) n += t.varer[v]; for (const Folk& f : g.folk) if (f.antall && f.vare == v) n += f.antall;
	n += g.ISlaget(v); return n - (g.laget[v] - g.brukt[v]);
}
int Juks::Gi(Bygd& g, Vare v, int n)
{
	const int alt = n; for (const int id : g.Alle(Slag::Lager)) if (n > 0) { const Ting& t = g.ting.at(id); const int k = std::clamp(g.Rommer(t) - t.varer[v], 0, n); g.GiVarer(id, v, k); n -= k; }
	return alt - n;
}

int Juks::Ta(Bygd& g, Vare v, int n)
{
	const int alt = n; for (const int id : g.Alle(Slag::Lager)) if (n > 0) { Ting& t = g.ting.at(id); const int k = std::min(t.varer[v], n); t.varer[v] -= k; g.brukt[v] += k; n -= k; }
	return alt - n;
}

// ------------------------------------------------ tid
void Juks::Til(Bygd& g, Klokke k)
{
	Foerhopp(g);
	const int til = k == Klokke::Morgen ? 0 : k == Klokke::Middag ? NATT / 2 : k == Klokke::Kveld ? NATT * 7 / 8 : NATT, naa = g.tikk % DOGN;
	if (naa >= til) { g.tikk += DOGN - naa - 1; g.Tikk(); } // en vanlig ny morgen
	g.tikk += til - g.tikk % DOGN;
}

void Juks::Fram(Bygd& g, int dager) { if (dager < 1) return; Foerhopp(g); g.tikk = (g.Dag() - 1 + dager) * DOGN - 1; g.Tikk(); }

bool Juks::Til(Bygd& g, Aarstid a)
{
	if (g.Tid() == a) return false; Foerhopp(g);
	int d = g.tikk / DOGN; do g.tikk = ++d * DOGN; while (g.Tid() != a);
	--g.tikk; g.Tikk(); return true;
}

// ------------------------------------------------ bygninger og land
bool Juks::KanSette(const Bygd& g, Slag s, int x, int y)
{
	if (Bygd::Vegger(s) || s == Slag::Lager || s == Slag::Aaker || s == Slag::Fakkel) return g.KanBygge(s, x, y);
	return (s == Slag::Tre || s == Slag::Berg || s == Slag::Plante) && g.Fri(x, y) && !g.vad[size_t(y) * g.B + x] && (!g.Paa(x, y) || g.Paa(x, y)->slag == Slag::Spire);
}

bool Juks::Ulver(Bygd& g)
{
	if (!g.Natt()) Til(g, Klokke::Natt); Bygd::Ulvesyn s; if (g.ulver.ute || !g.Ulvenatt(s)) return false;
	const Ting& b = g.ting.at(g.Alle(Slag::Baal)[0]); std::vector<ulv::Hendelse> h; const bool ok = ulv::Start(g.ulver, {g.Dag(), g.Tid() == Aarstid::Vinter, int(g.folk.size()), std::max(g.fare, 100)}, s.naa, b.x, b.y, g.Kast(), h); g.Ulvene(h); return ok;
}

int Juks::Sett(Bygd& g, Slag s, int x, int y)
{
	if (!KanSette(g, s, x, y)) return -1;
	if (s == Slag::Tre || s == Slag::Berg || s == Slag::Plante)
	{
		if (const Ting* t = g.Paa(x, y)) g.TaBort(t->id);
		Ting t; t.slag = s; t.x = x; t.y = y; t.mengde = s == Slag::Berg ? 40 : 0; return g.SettInn(t);
	}
	const int id = g.Bygg(s, x, y); if (id < 0 || s == Slag::Aaker) return id;
	Ting& t = g.ting.at(id); t.slag = t.blir; t.arbeid = 0; g.Byttet(t, Slag::Tomt); return id;
}

bool Juks::Baat(Bygd& g) { for (int i = 0; i < 200 && !g.baat.dager; ++i) g.Baatmorgen(); return g.baat.dager > 0; }

bool Juks::Rydd(Bygd& g, int x, int y)
{
	const Ting* p = g.Paa(x, y); if (!p || p->slag == Slag::Baal) return false;
	const Ting t = *p; if ((t.slag == Slag::Hus || t.slag == Slag::Lager) && Avslutt(g)) return Rydd(g, x, y); // huset kan ha brent ned
	g.TaBort(t.id);
	if (t.slag == Slag::Haug) { for (int v = 0; v < VARER; ++v) g.brukt[v] += t.varer[v]; return true; } // en haug er bare varer, så den blir helt borte
	for (int v = 0; v < VARER; ++v) g.Dropp(t.x, t.y, v, t.varer[v]);
	return true;
}

void Juks::Avdekk(Bygd& g, int x, int y, int langt) { if (g.Vokser()) g.Avdekk(x, y, langt, nullptr); }

kartlapp::Lapp Juks::Lapp(const Bygd& g, int x, int y, const std::string& versjon) { kartlapp::Lapp l; l.fro = g.landfro; l.felt = g.ramme; l.x = x; l.y = y; l.dag = g.Dag(); l.versjon = versjon; return l; }
bool Juks::FraLapp(Bygd& g, const kartlapp::Lapp& l)
{
	const int felt = l.felt ? l.felt : Bygd::STOR; constexpr int RUNDT = 40, STORST = 85; if (!l.fro || felt <= 3 || felt % 2 == 0 || (felt != Bygd::STOR && felt > STORST)) return false; // de samme størrelsene som NyttLand lager
	Bygd n; n.NyVerden(l.fro, felt); if (l.x >= n.B || l.y >= n.H) return false;
	if (l.x >= 0 && l.y >= 0) Avdekk(n, l.x, l.y, RUNDT);
	g = std::move(n); return true;
}

int Juks::Finn(Bygd& g, Biom b, int x, int y, int saaLangt)
{
	if (!g.Vokser()) return -1;
	const int ox = (g.ramme / 2 - 1) * FELTB, oy = (g.rammeH / 2 - 1) * FELTH; constexpr int LUFT = 60; Kart::Punkt p; // fra hjørnet av startområdet til hjørnet av verden
	if (!FinnBiom(*g.startkart, b, x - ox, y - oy, saaLangt, {LUFT - ox, LUFT - oy}, {g.ramme * FELTB - LUFT - ox, g.rammeH * FELTH - LUFT - oy}, p)) return -1;
	Avdekk(g, p.x + ox, p.y + oy, 40); return (p.y + oy) * g.B + p.x + ox;
}

int Juks::Finn(Bygd& g, steder::Slag s, int x, int y)
{
	if (!g.Vokser() || s < steder::Slag::Bier || s >= steder::Slag::Drivgods) return -1; // drivgods kommer med uvær, ikke med landet
	const int ox = (g.ramme / 2 - 1) * FELTB, oy = (g.rammeH / 2 - 1) * FELTH; x -= ox; y -= oy; auto& alle = g.steder; // herfra i startkartets egne tall
	const auto ned = [](int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }; const int cx = ned(ned(x, FELTB) - 1, steder::CELLE), cy = ned(ned(y, FELTH) - 1, steder::CELLE);
	const auto ko = std::move(alle.ko); const int forsok = alle.forsok; alle.ko.clear(); alle.forsok = 0; int ut = -1;
	// én ring med celler om gangen. Det som er funnet, er sikkert nærmest når alle celler så nær er sett etter
	const int ringer = std::max(g.ramme, g.rammeH) / steder::CELLE + 1;
	for (int ring = 0; ring <= ringer && ut < 0; ++ring)
	{
		for (int b = -ring; b <= ring; ++b) for (int a = -ring; a <= ring; a += std::abs(b) == ring || !ring ? 1 : 2 * ring) if (const steder::Celle c{cx + a, cy + b}; steder::Mulig(c.first, c.second) && !alle.celler.count(c)) alle.ko.push_back(c);
		while (!alle.ko.empty()) alle.Steg(*g.startkart, g.Dag());
		for (;;)
		{
			long long best = 1LL << 60; int nr = 0; for (const auto& [n, p] : alle.poster) if (p.sett < 0 && p.sted.slag == s) { const long long dx = p.sted.x - x, dy = p.sted.y - y; if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; nr = n; } }
			const long long sikkert = 1LL * ring * steder::CELLE * std::min(FELTB, FELTH); if (!nr || (ring < ringer && best > sikkert * sikkert)) break;
			if (!g.SettSted(nr)) { alle.Finnes(nr, false); continue; } // ikke plass her likevel, prøv det neste
			alle.poster.at(nr).sett = g.Dag(); alle.nyheter.push_back({steder::Nyhet::Sett, nr, alle.poster.at(nr).sted.biom}); const Ting t = g.ting.at(g.nesteId - 1);
			Avdekk(g, t.x + t.b / 2, t.y + t.h / 2, 20); ut = std::min(g.H - 1, t.y + t.h) * g.B + t.x; break;
		}
	}
	alle.forsok = forsok; for (const auto& c : ko) if (!alle.celler.count(c)) alle.ko.push_back(c); else if (c == ko[0]) alle.forsok = 0; // det som ventet fra før
	return ut;
}

bool Juks::Flytt(Bygd& g, int id, int x, int y)
{
	Folk* f = g.Finn(id); const int r = f ? g.NaermesteFri(x, y, true) : -1; if (r < 0) return false;
	g.Avbryt(*f, false); g.LeggNed(*f); f->bane.clear(); f->x = f->tx = r % g.B; f->y = f->ty = r / g.B; f->steg = f->stegAlt = 0; f->saaFra = -1; f->behovVent = 0; return true;
}

int Juks::Ferdigstill(Bygd& g)
{
	int n = 0; const std::vector<int> tomter = g.Alle(Slag::Tomt); // en kopi, for listen endres underveis
	for (const int id : tomter)
	{
		Ting& t = g.ting.at(id);
		g.Brukt(t);
		t.slag = t.blir; t.arbeid = 0; g.Byttet(t, Slag::Tomt); ++n;
		// de som var på vei med materialer, bærer dem til lageret i stedet
		for (Folk& f : g.folk) { const bool hit = f.plan.maal == id || f.tilTomt == id; if (f.tilTomt == id) f.tilTomt = -1; if (hit) g.Avbryt(f, false); }
	}
	for (auto& [id, h] : g.hus) if (g.ting.at(id).slag == Slag::Hus && h.bygger != husbygg::Del::Ingen) { g.Brukt(g.ting.at(id)); husbygg::Bygg(h, h.igjen, g.Dag()); g.Slepp(id); ++n; }
	for (const int id : g.Byggeplasser()) if (g.Trinnet(id).bygger) /* og ikke mur eller brygge som skal rives */ { g.ByggOpp(id, g.Trinnet(id).igjen); ++n; } // det som mangler, er gratis, så regnskapet endres ikke
	return n;
}

int Juks::Veiene(Bygd& g) { std::vector<int> ruter; for (const auto& [r, p] : g.veier.bestilt) if (const int k = g.Veirute(r); k >= 0 && (p.slag == veinett::Slag::Bru || g.Veigrunn(k % g.B, k / g.B))) ruter.push_back(k); for (const int k : ruter) g.Lagt(k); return int(ruter.size()); }
int Juks::Modne(Bygd& g) { int n = 0; for (const int id : g.Alle(Slag::Aaker)) { Ting& t = g.ting.at(id); t.saadd = 1; t.mengde = Bygd::Moden(t); ++n; } return n; }

// ------------------------------------------------ ferdige bygder
// Setter b x h av noe så nær bålet som mulig, med en åpen stripe rundt. Trærne der blir ryddet
bool Juks::Nabolag(Bygd& g, Slag s, int b, int h)
{
	const Ting* baal = Baalet(g); if (!baal) return false;
	int bx = -1, by = -1, bd = 1 << 29;
	constexpr int LANGT = 48; for (int y = std::max(2, baal->y - LANGT); y + h + 2 <= std::min(g.H, baal->y + LANGT); ++y) for (int x = std::max(2, baal->x - LANGT); x + b + 2 <= std::min(g.B, baal->x + LANGT); ++x)
	{
		const int dx = 2 * x + b - 2 * baal->x - 1, dy = 2 * y + h - 2 * baal->y - 1, d = dx * dx + 2 * dy * dy; if (d >= bd || (std::abs(dx) < b + 7 && std::abs(dy) < h + 5)) continue;
		bool ok = true; for (int j = y - 1; j <= y + h && ok; ++j) for (int i = x - 1; i <= x + b && ok; ++i) { const size_t r = size_t(j) * g.B + i; const Ting* t = g.Paa(i, j); ok = g.Kjent(i, j) && !g.vann[r] && !g.vad[r] && (!t || t->slag == Slag::Tre || t->slag == Slag::Spire); }
		if (ok) { bd = d; bx = x; by = y; }
	}
	if (bx < 0) return false;
	for (int j = by - 1; j <= by + h; ++j) for (int i = bx - 1; i <= bx + b; ++i) Rydd(g, i, j);
	if (s != Slag::Aaker) { const int id = Sett(g, s, bx, by); if (id >= 0 && s == Slag::Hus) g.hus[id] = husbygg::Gammelt(); return id >= 0; } // fire senger, så de ferdige bygdene har plass til alle
	for (int j = by; j < by + h; ++j) for (int i = bx; i < bx + b; ++i) Sett(g, s, i, j);
	return true;
}

std::vector<uint8_t> Juks::Rekker(const Bygd& g, int id, int x0, int y0, int x1, int y1)
{
	const int b = std::max(0, x1 - x0 + 1), h = std::max(0, y1 - y0 + 1); std::vector<uint8_t> ut(size_t(b) * h, 0); const Ting* t = Baalet(g); if (!t) return ut;
	int x = t->x, y = t->y; for (const Folk& f : g.folk) if (f.id == id) { x = f.x; y = f.y; }
	int her = -1; for (int k = 0; k <= 4 && her < 0; ++k) for (int j = y - k; j <= y + k && her < 0; ++j) for (int i = x - k; i <= x + k && her < 0; ++i) if (g.Fri(i, j)) her = g.Omraade(j * g.B + i); // den som er inne, står på en opptatt rute
	for (int j = 0; j < h; ++j) for (int i = 0; i < b; ++i) if (const int X = x0 + i, Y = y0 + j; g.Kjent(X, Y) && g.Fri(X, Y)) ut[size_t(j) * b + i] = g.Omraade(Y * g.B + X) == her ? 1 : 2;
	return ut;
}

void Juks::Lag(Bygd& g, Oppsett o, uint32_t fro, int felt)
{
	if (felt) g.NyVerden(fro, felt); else g.NyDal(fro);
	const bool stor = o == Oppsett::Stor; const Ting b = *Baalet(g); Avdekk(g, b.x, b.y, stor ? 44 : 32);
	for (int i = 0; i < (stor ? 2 : 1); ++i) Nabolag(g, Slag::Lager, 3, 2);
	for (int i = 0; i < (stor ? 9 : 3); ++i) Nabolag(g, Slag::Hus, 4, 3);
	for (int i = 0; i < (stor ? 4 : 2); ++i) Nabolag(g, Slag::Aaker, 4, 3);
	while (int(g.folk.size()) < (stor ? 24 : 8)) NyVoksen(g, g.folk.size() % 2 == 0, false, b.x, b.y + 2);
	std::vector<int> voksne; for (const Folk& f : g.folk) voksne.push_back(f.id);
	static const Jobb J[] = {Jobb::Dyrk, Jobb::Hogg, Jobb::Fiske, Jobb::Bygg, Jobb::Dyrk, Jobb::Gruve, Jobb::Baer, Jobb::Hogg};
	for (size_t i = 0; i < voksne.size(); ++i) { g.GiJobb(voksne[i], J[i % 8]); const Folk* f = g.Finn(voksne[i]); if (i % 4 == 1 && f->partner < 0 && FinnPartner(g, voksne[i]) >= 0) NyttBarn(g, voksne[i], b.x, b.y); }
	const bool hard = o == Oppsett::HardVinter; for (int v = 0; v < VARER; ++v) { Ta(g, Vare(v), 1 << 20); Gi(g, Vare(v), hard ? 12 : stor ? 250 : 100); }
	if (hard) Til(g, Aarstid::Vinter); else Modne(g);
	g.maalnr = 10; g.hendelser.clear(); // målene er for en ny skog
}

void Juks::Traerne(Bygd& g)
{
	std::vector<std::pair<int, int>> alle; for (const auto& [id, t] : g.ting) if (t.slag == Slag::Tre || t.slag == Slag::Plante) alle.push_back({t.y * g.B + t.x, id}); std::sort(alle.begin(), alle.end());
	std::set<int> staar; for (const auto& [r, id] : alle)
	{
		const int x = r % g.B, y = r / g.B; bool bort = g.TreVedVann(x, y);
		for (int b = -ORKENLUFT; b <= 0 && !bort; ++b) for (int a = -ORKENLUFT; a <= ORKENLUFT && !bort; ++a) if (staar.count((y + b) * g.B + x + a)) bort = std::max(std::abs(a), -b) <= std::max(Treluft(g.BiomPaa(x, y)), Treluft(g.BiomPaa(x + a, y + b)));
		if (bort) g.TaBort(id); else staar.insert(r);
	}
}
}
