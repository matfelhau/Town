#include "Juks.h"
#include <algorithm>
#include <cstdlib>

namespace gard
{
static const Ting* Baalet(const Bygd& g) { const auto& b = g.Alle(Slag::Baal); return b.empty() ? nullptr : &g.ting.at(b[0]); }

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
	return best >= 0 ? best : g.NaermesteFri(x, y, true);
}

// ------------------------------------------------ folk
int Juks::NyVoksen(Bygd& g, bool kvinne, bool gammel, int x, int y)
{
	const int r = int(g.folk.size()) < FLEST ? Sted(g, x, y) : -1; if (r < 0) return -1;
	if (Bygd::Deler) for (;;) { const folkelag::Menneske m = folkelag::Lag(*Bygd::Deler, g.Kast(), {g.Kast(), Biom(g.Slump(ALLE_BIOMER))}, gammel ? familie::ALDER_GAMMEL : familie::ALDER_VOKSEN, g.Navnene()); if (m.kvinne == kvinne) return g.NyttMenneske(m, r % g.B, r / g.B); }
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
	const int r = Sted(g, x, y); if (r < 0) return -1;
	const familie::Person p = familie::NyttBarn(g.Liste(), forelder, far, g.Kast());
	Folk k = Folk(); k.id = g.nesteId++; k.navn = p.navn; k.figur = p.figur; k.kvinne = p.kvinne; k.barn = true; k.mor = p.mor; k.far = p.far; k.grunn = Grunn::Leker; k.x = k.tx = k.ox = r % g.B; k.y = k.ty = k.oy = r / g.B;
	if (Bygd::Deler) g.Arv(k, g.Kast(), true);
	else { const auto av = [&](int id) { const Folk* f = g.Finn(id); return f ? f->person : person::FraFigur("", std::to_string(k.id)); }; k.person = person::NyttBarn(av(k.mor), av(k.far), k.navn, katalog::Bland(uint32_t(k.id), 7)); }
	k.behov = behov::Start(uint32_t(k.id)); person::Husk(k.person, person::Minne::Fodt, g.Dag());
	g.folk.push_back(k); return k.id;
}

bool Juks::Fjern(Bygd& g, int id)
{
	if (!g.Finn(id) || g.folk.size() < 2) return false;
	const auto h = g.hendelser; g.Dra(id); g.hendelser = h; // ingen beskjed om at noen ga opp
	return true;
}

int Juks::FinnPartner(Bygd& g, int id)
{
	Folk* a = g.Finn(id); if (!a) return -1;
	const auto alle = g.Liste(), foer = g.Foer(); Folk* best = nullptr; int bd = 1 << 29;
	for (Folk& f : g.folk) { const int d = std::abs(f.x - a->x) + std::abs(f.y - a->y); if (d < bd && familie::KanBliPar(alle, id, f.id, foer)) { bd = d; best = &f; } }
	if (!best) return -1;
	g.Kjenner(*a, *best, familie::PAR_KJENT, false); return best->id; // samme vei som når det skjer av seg selv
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
	f->figur = familie::VoksenFigur(g.Liste(), f->kvinne, g.Kast()); f->barn = false; f->grunn = Grunn::TrengerOppgave; g.Meld(Hendelse::Voksen, f);
}

void Juks::Evner(Bygd& g, int id, int prosent) { if (Folk* f = g.Finn(id)) for (int& e : f->evne) e = std::clamp(prosent, familie::EVNE_MIN, familie::EVNE_MAKS); }

void Juks::Sett(Bygd& g, int id, Behov b)
{
	Folk* f = g.Finn(id); if (!f) return;
	switch (b)
	{
	case Behov::Mett: f->sult = tall::METT; f->sultet = 0; break;
	case Behov::Sulten: f->sult = tall::SULT_SPISER - 1; f->sultet = 0; break;
	case Behov::Utsultet: f->sult = 0; f->sultet = tall::SULT_DRAR; break; // så lenge at noen kan dra neste morgen
	case Behov::Varm: f->kulde = f->frost = 0; break;
	case Behov::Kald: f->kulde = 1; break;
	case Behov::Forfrossen: f->kulde = tall::KULDE_DRAR; f->frost = tall::KALD_NATT; break; // teller med også etter neste morgen
	}
}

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
bool Juks::Reis(Bygd& g, int id) { if (!g.Finn(id) || g.folk.size() < 2) return false; g.Dra(id); return true; }

// En flokk fra den nærmeste byen som er sterk nok, og som er framme i morgen tidlig. sett: noen har sett dem på veien
int Juks::Angrep(Bygd& g, int antall, bool sett)
{
	nabo::Verden& v = g.utland; int by = -1; const nabo::Bygda vi = g.Vi(); const auto langt = [&](int i) { return std::max(std::abs(v.byer[size_t(i)].x - vi.x), std::abs(v.byer[size_t(i)].y - vi.y)); };
	for (int i = 0; i < int(v.byer.size()); ++i) if (v.byer[size_t(i)].lever && v.byer[size_t(i)].Voksne() > antall && (by < 0 || langt(i) < langt(by))) by = i;
	if (by < 0 || antall < 1) return -1;
	nabo::By& b = v.byer[size_t(by)]; nabo::Flokk f; f.id = v.nesteFlokk++; f.aerend = nabo::Aerend::Angrep; f.fra = by; f.sett = sett; f.gikk = g.Dag(); f.framme = g.Dag() + 1; f.vakter = antall / 2;
	for (size_t i = 0; i < b.folk.size() && f.folk < antall;) if (b.folk[i].alder >= nabo::VOKSEN && b.folk[i].alder < nabo::GAMMEL) { f.hvem.push_back(b.folk[i]); b.folk.erase(b.folk.begin() + long(i)); ++f.folk; } else ++i;
	b.ute += f.folk; b.kjenner = true; v.flokker.push_back(f); return by;
}

// ------------------------------------------------ varer
long long Juks::Avvik(const Bygd& g, Vare v)
{
	long long n = 0; for (const auto& [id, t] : g.ting) n += t.varer[v]; for (const Folk& f : g.folk) if (f.antall && f.vare == v) n += f.antall;
	n += g.ISlaget(v); return n - (g.laget[v] - g.brukt[v]);
}
int Juks::Gi(Bygd& g, Vare v, int n)
{
	const int alt = n; for (const int id : g.Alle(Slag::Lager)) if (n > 0) { const Ting& t = g.ting.at(id); const int k = std::clamp(Bygd::Rom() - t.varer[v], 0, n); g.GiVarer(id, v, k); n -= k; }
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
	const int til = k == Klokke::Morgen ? 0 : k == Klokke::Middag ? NATT / 2 : k == Klokke::Kveld ? NATT * 7 / 8 : NATT, naa = g.tikk % DOGN;
	if (naa >= til) { g.tikk += DOGN - naa - 1; g.Tikk(); } // en vanlig ny morgen
	g.tikk += til - g.tikk % DOGN;
}

void Juks::Fram(Bygd& g, int dager) { if (dager < 1) return; g.tikk = (g.Dag() - 1 + dager) * DOGN - 1; g.Tikk(); }

bool Juks::Til(Bygd& g, Aarstid a)
{
	if (g.Tid() == a) return false;
	int d = g.tikk / DOGN; do g.tikk = ++d * DOGN; while (g.Tid() != a);
	--g.tikk; g.Tikk(); return true;
}

// ------------------------------------------------ bygninger og land
bool Juks::KanSette(const Bygd& g, Slag s, int x, int y)
{
	if (Bygd::Vegger(s) || s == Slag::Lager || s == Slag::Aaker) return g.KanBygge(s, x, y);
	return (s == Slag::Tre || s == Slag::Berg || s == Slag::Plante) && g.Fri(x, y) && !g.vad[size_t(y) * g.B + x] && (!g.Paa(x, y) || g.Paa(x, y)->slag == Slag::Spire);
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

bool Juks::Rydd(Bygd& g, int x, int y)
{
	const Ting* p = g.Paa(x, y); if (!p || p->slag == Slag::Baal) return false;
	const Ting t = *p; g.TaBort(t.id);
	if (t.slag == Slag::Haug) { for (int v = 0; v < VARER; ++v) g.brukt[v] += t.varer[v]; return true; } // en haug er bare varer, så den blir helt borte
	for (int v = 0; v < VARER; ++v) g.Dropp(t.x, t.y, v, t.varer[v]);
	return true;
}

void Juks::Avdekk(Bygd& g, int x, int y, int langt) { if (g.Vokser()) g.Avdekk(x, y, langt, nullptr); }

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
	return n;
}

int Juks::Modne(Bygd& g) { int n = 0; for (const int id : g.Alle(Slag::Aaker)) { Ting& t = g.ting.at(id); t.saadd = 1; t.mengde = Bygd::Moden(); ++n; } return n; }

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
}
