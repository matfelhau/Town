#include "Bygd.h"
#include "Hjelpere.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <istream>
#include <ostream>
#include <queue>

// Angrep på bygda, utkjempet der folk bor. Selve slaget står i Herjing, og det krigen gjør med folk etterpå, i Hevn og Krigsfolk.
// Her klippes området rundt bålet ut, folk og lager føres inn og ut, og hver vare fienden får med seg, føres i brukt.
// De som er langt borte når det skjer, arbeider videre. De som kommer hjem midt i det, venter til det er over.
namespace gard
{
using nabo::Nyhet; using nabo::GODS; using herjing::Kar; using herjing::Stand; using herjing::Flate; using hevn::Fremmed; using krigsfolk::Fange;
constexpr int GODSET[] = {FISK, KAAL, BAER, VED, STEIN}, TAR = int(std::size(GODSET)); // de tar maten først. Jern, kull og krystaller lar de ligge, for byene har ikke bruk for dem
static_assert(TAR <= herjing::SLAG);
constexpr int LUFT_RUNDT = 16, REKKER = 44;      // så mye land er med rundt husene, og så langt fra bålet et hus kan stå og fortsatt være med
constexpr int GROR = 2 * 4 * AARSDAGER;         // dager en branntomt synes
constexpr int MOT = 45, STYRKE = 80;             // en vanlig voksen her. De som kommer, er valgt ut og har våpen

template <class S> static int Med(const S& s, int vare) { int n = 0; for (int g = 0; g < TAR; ++g) if (GODSET[g] == vare) { for (const Kar& k : s.folk) n += k.gods[g]; for (const auto& h : s.hauger) n += h.gods[g]; } return n; }
int Bygd::ISlaget(int vare) const { return strid.flokk ? Med(strid.slag, vare) : 0; }
int Bygd::StridX() const { return strid.x + HjorneX(); }
int Bygd::StridY() const { return strid.y + HjorneY(); }
bool Bygd::IStriden(int x, int y) const { return strid.flokk && strid.slag.Inne(x - StridX(), y - StridY()); }
bool Bygd::GiOrdre(herjing::Ordre o) { if (!strid.flokk || strid.slag.ferdig || o > herjing::Ordre::GiOpp) return false; strid.slag.ordre = o; return true; }

std::vector<hevn::En> Bygd::Krigerne()
{
	std::vector<hevn::En> alle; const auto l = AlleFolk();
	for (Folk* f : l)
	{
		hevn::En e; e.id = f->id; e.navn = f->navn; e.hvem = &f->person; e.voksen = !f->barn; e.partner = f->partner; for (const int p : {f->mor, f->far}) if (p >= 0) e.foreldre.push_back(p);
		for (const Folk* q : l) if (q != f) { if (q->mor == f->id || q->far == f->id) e.barn.push_back(q->id); else if (familie::Sosken(f->mor, f->far, q->mor, q->far)) e.familie.push_back(q->id); }
		alle.push_back(std::move(e));
	}
	return alle;
}
std::string Bygd::Navnet(const nabo::Innbygger& q) const { return Deler ? folkelag::Innbygger(*Deler, {q.fro, q.biom}, q.nr, nabo::Levd(q.alder)).navn : "Someone"; }
static const Folk* En(const std::vector<Folk*>& l, int id) { for (const Folk* f : l) if (f->id == id) return f; return nullptr; }

void Bygd::Fortell(const std::vector<hevn::Hendelse>& l)
{
	const auto alle = AlleFolk(); for (const auto& h : l) { const Folk* a = En(alle, h.a); if (h.a >= 0 && !a) continue; if (std::string t = hevn::Tekst(h, a ? a->navn : "", h.by >= 0 && h.by < int(utland.byer.size()) ? utland.byer[size_t(h.by)].navn : ""); !t.empty()) Si(Hendelse::Nytt, t, a); }
}

// Det krigsfolk sier har hendt. Fred kan føre med seg mer, så listen vokser mens den leses
void Bygd::Fortell(std::vector<krigsfolk::Hendelse> l)
{
	using K = krigsfolk::Hendelse;
	for (size_t i = 0; i < l.size(); ++i)
	{
		const K h = l[i]; const auto alle = AlleFolk(); const Folk *a = En(alle, h.a), *b = En(alle, h.b); const bool by = h.by >= 0 && h.by < int(utland.byer.size());
		if (std::string t = krigsfolk::Tekst(h, a ? a->navn : "", b ? b->navn : "", by ? utland.byer[size_t(h.by)].navn : ""); !t.empty()) Si(Hendelse::Nytt, t, a);
		Husk(h);
		if (h.slag == K::Unnskyld && by && nabo::Unnskyld(utland, Vi(), h.by)) Forsont(h.by, l);
		if (h.slag != K::Dode && h.slag != K::Rommer && h.slag != K::Hjem && h.slag != K::Blir) continue;
		const auto q = std::find_if(fanger.begin(), fanger.end(), [&](const nabo::Innbygger& p) { return p.nr == h.tall && by && Navnet(p) == h.fremmed; }); if (q == fanger.end()) continue;
		const nabo::Innbygger hvem = *q; fanger.erase(q);
		if (h.slag == K::Blir) Flyktninger({hvem}, true); else if (h.slag != K::Dode && utland.byer[size_t(h.by)].lever) { utland.byer[size_t(h.by)].folk.push_back(hvem); ++utland.kom; }
	}
}
void Bygd::Forsont(int by, std::vector<krigsfolk::Hendelse>& l) { auto alle = Krigerne(); Fortell(hevn::Fred(hevner, alle, by)); for (auto& h : krigsfolk::Fred(krigsfolk, alle, by, Dag())) l.push_back(std::move(h)); }

// ------------------------------------------------ hver morgen, etter at byene har sagt sitt
void Bygd::Krigsmorgen()
{
	std::erase_if(branntomter, [&](const Branntomt& t) { if (Dag() - t.dag >= GROR) return true; for (int y = 0; y < t.h; ++y) for (int x = 0; x < t.b; ++x) if (const Ting* q = Paa(t.x + HjorneX() + x, t.y + HjorneY() + y); q && Vegger(q->slag)) return true; return false; });
	if (hevner.folk.empty() && krigsfolk.krig.empty() && krigsfolk.minner.empty() && krigsfolk.fanger.empty()) return;
	for (auto& q : fanger) ++q.alder;
	auto alle = Krigerne(); Fortell(hevn::NyMorgen(hevner, alle, Dag())); auto l = krigsfolk::NyMorgen(krigsfolk, alle, hevner, Dag());
	// fangene spiser av det samme som alle andre, og den som er minst sint på dem, steller sårene
	for (const Fange& f : std::vector<Fange>(krigsfolk.fanger))
	{
		int best = -1, sint = 1 << 30; for (const Folk& q : folk) if (!q.barn) if (const int n = std::max(hevn::MotBy(hevner, q.id, f.by), hevn::MotFiende(hevner, q.id, f.hvem)); n < sint) { sint = n; best = q.id; }
		for (const Folk& q : folk) if (q.jobb == Jobb::Lege && !Sengeliggende(q)) { best = q.id; break; } // er det en lege i bygda, får hen spørsmålet
		if (best >= 0) for (auto& h : krigsfolk::Lege(krigsfolk, alle, hevner, f.hvem, best, Dag())) l.push_back(std::move(h));
		const bool mat = Mat() > 0; if (mat) for (const Vare v : {KAAL, FISK, BAER}) if (Antall(v)) { TaVare(v, 1, false); break; }
		krigsfolk::Behandle(krigsfolk, f.hvem, mat, Tid() != Aarstid::Vinter || Antall(VED) > 0);
	}
	Fortell(std::move(l));
}

// ------------------------------------------------ slaget begynner
void Bygd::Slagstart(const std::set<int>& varslet)
{
	if (strid.flokk || folk.empty()) return;
	const auto f = std::find_if(utland.flokker.begin(), utland.flokker.end(), [](const nabo::Flokk& q) { return q.slaass && q.til == nabo::VI; }); if (f == utland.flokker.end()) return;
	const nabo::By& by = utland.byer[size_t(f->fra)]; const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal)[0]); const int mx = baal ? baal->x : folk[0].x, my = baal ? baal->y : folk[0].y;
	// utsnittet: bålet, og husene og lagrene rundt det
	int x0 = mx - 20, y0 = my - 14, x1 = mx + 20, y1 = my + 14; for (const Slag s : {Slag::Hus, Slag::Lager}) for (const int id : Alle(s)) if (const Ting& t = ting.at(id); std::abs(t.x - mx) <= REKKER && std::abs(t.y - my) <= REKKER) { x0 = std::min(x0, t.x); y0 = std::min(y0, t.y); x1 = std::max(x1, t.x + t.b); y1 = std::max(y1, t.y + t.h); }
	x0 = std::max(0, x0 - LUFT_RUNDT); y0 = std::max(0, y0 - LUFT_RUNDT); x1 = std::min(B, x1 + LUFT_RUNDT); y1 = std::min(H, y1 + LUFT_RUNDT); const int b = x1 - x0, h = y1 - y0;
	strid = {}; strid.flokk = f->id; strid.x = x0 - HjorneX(); strid.y = y0 - HjorneY(); herjing::Slag& s = strid.slag; s = herjing::NyttSlag(b, h, Kast());
	const auto rute = [&](int x, int y) -> Flate& { return s.flate[size_t(y) * b + x]; };
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) if (!Fri(x0 + x, y0 + y)) rute(x, y) = Flate::Stengt;
	s.varslet = varslet.count(f->id) > 0; MurIStrid(x0, y0); // mur og port er ikke stengt i seg selv: de som kommer, kan hogge seg gjennom
	const auto inne = [&](const Ting& t) { return t.x >= x0 && t.y >= y0 && t.x + t.b <= x1 && t.y + t.h <= y1; };
	for (const int id : Alle(Slag::Hus)) if (const Ting& t = ting.at(id); inne(t)) { herjing::Hus q; q.id = id; q.x = t.x - x0; q.y = t.y - y0; q.b = t.b; q.h = t.h; s.hus.push_back(q); }
	for (const int id : Alle(Slag::Lager)) if (const Ting& t = ting.at(id); inne(t)) { herjing::Lager q; q.id = id; q.x = t.x - x0; q.y = t.y - y0; q.b = t.b; q.h = t.h; s.lager.push_back(q); for (int y = 0; y < t.h; ++y) for (int x = 0; x < t.b; ++x) rute(q.x + x, q.y + y) = Flate::Stengt; }

	// hvor man kan gå. Der vann eller tett skog stenger hele veien, finner de en vei gjennom
	std::vector<int> kost(size_t(b) * h, 1 << 29), fra(size_t(b) * h, -1); std::vector<uint8_t> bygg(size_t(b) * h, 0), tatt(size_t(b) * h, 0);
	const auto merk = [&](const auto& q) { for (int y = q.y; y < q.y + q.h; ++y) for (int x = q.x; x < q.x + q.b; ++x) bygg[size_t(y) * b + x] = 1; }; for (const auto& q : s.hus) merk(q); for (const auto& q : s.lager) merk(q);
	using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> neste; int start = -1, d0 = 1 << 30;
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) if (const int d = std::abs(x0 + x - mx) + std::abs(y0 + y - my - 1); d < d0 && rute(x, y) == Flate::Fri) { d0 = d; start = y * b + x; }
	if (start < 0) { strid = {}; return; } // ikke en eneste ledig rute
	kost[size_t(start)] = 0; neste.push({0, start});
	while (!neste.empty())
	{
		const auto [d, r] = neste.top(); neste.pop(); if (d > kost[size_t(r)]) continue;
		for (const auto& [i, j] : {P{1, 0}, P{-1, 0}, P{0, 1}, P{0, -1}}) { const int x = r % b + i, y = r / b + j; if (!s.Inne(x, y) || bygg[size_t(y) * b + x]) continue; const int q = y * b + x, c = d + (rute(x, y) != Flate::Stengt ? 0 : 1); if (c < kost[size_t(q)]) { kost[size_t(q)] = c; fra[size_t(q)] = r; neste.push({c, q}); } }
	}
	// nærmeste ledige rute man kan gå fra
	const auto plass = [&](int x, int y) { int best = -1, bd = 1 << 30; for (int r = 0; r < b * h; ++r) if (!kost[size_t(r)] && !tatt[size_t(r)] && s.flate[size_t(r)] == Flate::Fri) if (const int d = (r % b - x) * (r % b - x) + (r / b - y) * (r / b - y); d < bd) { bd = d; best = r; } if (best >= 0) tatt[size_t(best)] = 1; return best; };

	// våre
	auto alle = Krigerne(); std::vector<int> her, nekter; for (const Folk& q : folk) if (IStriden(q.x, q.y)) her.push_back(q.id);
	{ std::vector<int> voksne; for (const int id : her) if (const Folk& q = *Finn(id); !q.barn && !q.gammel) voksne.push_back(id); krigsfolk::Slaass(krigsfolk, f->fra, Dag()); Fortell(krigsfolk::Kalt(krigsfolk, alle, hevner, voksne, f->fra, true, Dag(), nekter, [&](int id) { return Tegnraad(avgjorelse::Slag::Krig, f->fra, id); })); }
	std::vector<Fremmed> dem; for (const auto& q : f->hvem) dem.push_back({q.fro, q.nr});
	for (const int id : her)
	{
		Folk& q = *Finn(id); const int r = plass(q.x - x0, q.y - y0); if (r < 0) continue;
		Avbryt(q, false); LeggNed(q); q.steg = 0; q.bane.clear(); q.ordre = behov::Ordre::Ingen; Kar k; k.id = id; k.x = r % b; k.y = r / b; k.rolle = q.barn ? herjing::Rolle::Barn : q.gammel ? herjing::Rolle::Gammel : herjing::Rolle::Voksen;
		k.mot = std::clamp(MOT + 14 * q.person.trekk[int(person::Akse::Mot)] + int((uint32_t(id) * 2654435761u) >> 27) - 16 + hevn::Mot(hevner, id, f->fra, dem), 0, 100);
		k.styrke = (STYRKE + 8 * q.person.trekk[int(person::Akse::Kropp)]) * person::Kraft(q.person, q.alder) / 100 - (q.sult < tall::SULT_SPISER / 2 ? 15 : 0); k.styrke = k.styrke * smie::Styrke(verksted, id) / 100 * (100 + Bonus(q, kunnen::Slag::Vern)) / 100; // spyd og skjold fra smia
		k.nekter = std::find(nekter.begin(), nekter.end(), id) != nekter.end(); k.hjem = Hjem(q); if (std::none_of(s.hus.begin(), s.hus.end(), [&](const auto& g) { return g.id == k.hjem; })) k.hjem = -1;
		s.folk.push_back(k);
	}
	HjelpereInn(plass, mx - x0, my - y0);
	// fienden kommer fra den kanten byen ligger
	const double vx = by.x + HjorneX() - mx, vy = by.y + HjorneY() - my, l = std::max(1.0, std::max(std::abs(vx) / b, std::abs(vy) / h)), kx = b / 2.0 + vx / l / 2, ky = h / 2.0 + vy / l / 2; int port = -1; double pd = 1e18;
	for (int r = 0; r < b * h; ++r) if ((r % b == 0 || r / b == 0 || r % b == b - 1 || r / b == h - 1) && kost[size_t(r)] < 1 << 29) if (const double d = kost[size_t(r)] * 1e6 + (r % b - kx) * (r % b - kx) + (r / b - ky) * (r / b - ky); d < pd) { pd = d; port = r; }
	for (int r = port; r >= 0 && r != start; r = fra[size_t(r)]) { if (s.flate[size_t(r)] == Flate::Stengt) s.flate[size_t(r)] = Flate::Fri; kost[size_t(r)] = 0; }
	for (int i = 0; i < int(f->hvem.size()) && port >= 0; ++i)
	{
		const int r = plass(port % b, port / b); if (r < 0) break; Kar k; k.id = i; k.angriper = true; k.x = r % b; k.y = r / b; const bool rival = nabo::ErRival(utland, f->hvem[size_t(i)]) != nullptr;
		k.styrke = (i < f->vakter ? 110 : 95) * (100 + f->utstyr) / 100; k.mot = 60 + Slump(30) + (rival ? 10 : 0); k.grusom = rival ? 60 + Slump(41) : Slump(41 + by.stridslyst / 2); s.folk.push_back(k);
	}
	s.minst = tall::MINST_FOLK; s.ovd = krigsfolk.ovelse; for (int y = -10; y <= 10; ++y) for (int x = -10; x <= 10; ++x) if (Vann(mx + x, my + y)) s.slukk = 140; // kort vei etter vann
	++teller.angrep; herjing::Start(s, varslet.count(f->id) > 0); TilStrid();
}

// Lageret i bygda er det som gjelder. Slaget får det hver gang noe skal skje, for en handel kan være avtalt imens
void Bygd::TilStrid() { for (auto& l : strid.slag.lager) { const auto i = ting.find(l.id); for (int g = 0; g < TAR; ++g) l.gods[g] = i == ting.end() ? 0 : i->second.varer[GODSET[g]]; } }
void Bygd::FraStrid()
{
	for (const auto& l : strid.slag.lager) if (const auto i = ting.find(l.id); i != ting.end()) for (int g = 0; g < TAR; ++g) i->second.varer[GODSET[g]] = l.gods[g];
	const int x0 = StridX(), y0 = StridY(); for (const Kar& k : strid.slag.folk) if (!k.angriper) if (Folk* f = Finn(k.id); f && Fri(x0 + k.x, y0 + k.y)) { f->x = f->tx = x0 + k.x; f->y = f->ty = y0 + k.y; }
}
void Bygd::Strid()
{
	const bool morgen = tikk % DOGN == DOGN - 1; // det er alltid over før neste dag
	do { TilStrid(); herjing::Tikk(strid.slag); FraStrid(); } while (morgen && !strid.slag.ferdig);
	if (strid.slag.ferdig) Slagslutt();
}

// ------------------------------------------------ og etterpå
// Huset er borte, og det som lå der til en utbygging, ligger igjen på tomten
void Bygd::Nedbrent(int id)
{
	const Ting t = ting.at(id); branntomter.push_back({t.x - HjorneX(), t.y - HjorneY(), t.b, t.h, Dag()}); Slepp(id); TaBort(id);
	for (int v = 0; v < VARER; ++v) Dropp(t.x, t.y, v, t.varer[v]);
	++teller.husbrent;
}

void Bygd::Slagslutt()
{
	const herjing::Slag s = std::move(strid.slag); const int id = strid.flokk, x0 = StridX(), y0 = StridY(); strid = {}; const herjing::Utfall u = herjing::Resultat(s);
	const auto f = std::find_if(utland.flokker.begin(), utland.flokker.end(), [&](const nabo::Flokk& q) { return q.id == id; }); const nabo::Folkeflokk hvem = f == utland.flokker.end() ? nabo::Folkeflokk{} : f->hvem; const int by = f == utland.flokker.end() ? -1 : f->fra;
	// varene: det de fikk med seg, er borte. Det som ligger igjen, havner i en haug der det ligger
	nabo::Utfall ut; Nyhet n; n.slag = Nyhet::Angrepet; n.by = by; n.dag = Dag(); n.flokk = id; n.tall = int(hvem.size()); n.vant = !u.vant; n.hvem = hvem;
	const auto ned = [&](int x, int y, const int* gods) { for (int g = 0; g < TAR; ++g) Dropp(x0 + x, y0 + y, GODSET[g], gods[g]); };
	// alt som ble mistet, bæres inn i det første lageret, også når det ikke er plass. Resten går til de andre lagrene, og ellers i en haug ved siden av
	for (const int l : Alle(Slag::Lager)) for (int v = 0; v < VARER; ++v)
	{
		Ting& t = ting.at(l); int over = t.varer[v] - Rommer(t); if (over <= 0) continue; t.varer[v] = Rommer(t); const int x = t.x, y = t.y;
		for (const int a : Alle(Slag::Lager)) { Ting& q = ting.at(a); const int k = std::clamp(Rommer(q) - q.varer[v], 0, over); q.varer[v] += k; over -= k; }
		Dropp(x, y, v, over);
	}
	for (const auto& h : s.hauger) ned(h.x, h.y, h.gods);
	for (const Kar& k : s.folk) if (!k.angriper || k.stand != Stand::Ute) ned(k.x, k.y, k.gods);
	for (int g = 0; g < TAR; ++g) { const int v = GODSET[g]; brukt[v] += u.stjaalet[g]; teller.tapt[v] += u.stjaalet[g]; ut.gods[v == VED ? nabo::Ved : v == STEIN ? nabo::Stein : nabo::Mat] += u.stjaalet[g]; }
	// husene
	for (const auto& h : s.hus)
	{
		const auto t = ting.find(h.id); if (t == ting.end() || !h.verst) continue;
		if (h.nede) { Nedbrent(h.id); ++ut.brent; }
		else hus.at(h.id).slitt = std::min(husbygg::HELT, hus.at(h.id).slitt + husbygg::HELT * h.verst / herjing::NEDBRENT);
	}
	MurEtterStrid(s, x0, y0);
	// folk
	const auto fremmed = [&](int i) { return i >= 0 && i < int(hvem.size()) ? Fremmed{hvem[size_t(i)].fro, hvem[size_t(i)].nr} : Fremmed{}; }; const auto navnet = [&](int i) { return i >= 0 && i < int(hvem.size()) ? Navnet(hvem[size_t(i)]) : std::string(); };
	std::vector<hevn::Tap> tap; std::vector<krigsfolk::Opplevd> opplevd; std::vector<int> falt; std::map<int, nabo::Gjerning> gjort; auto alle = Krigerne();
	for (const Kar& k : s.folk) if (!k.angriper && k.stand != Stand::Dod) if (Folk* q = Finn(k.id))
	{
		int r = NaermesteUte(x0 + k.x, y0 + k.y); if (r < 0) r = q->y * B + q->x; q->x = q->tx = r % B; q->y = q->ty = r / B; q->steg = 0; q->bane.clear(); q->neste = tikk; { const int var = q->person.helse; q->person.helse = std::min(var, std::max(person::KRITISK, k.liv)); Saare(*q, var - q->person.helse); }
		krigsfolk::Opplevd o; o.hvem = k.id; o.saaret = k.liv < 50; o.gjemte = k.inne >= 0; for (const auto& d : u.drap) o.drepte += d.angriper && d.av == k.id; if (!q->barn) opplevd.push_back(o); if (!o.gjemte && !k.nekter) smie::Kjempet(verksted, k.id);
	}
	for (const auto& d : u.drap)
	{
		if (d.angriper) { if (d.offer >= 0 && d.offer < int(hvem.size())) { ut.doede.push_back(hvem[size_t(d.offer)]); Fortell(hevn::FiendeDod(hevner, alle, fremmed(d.offer), d.av, Dag())); } continue; }
		const Folk* q = Finn(d.offer); if (!q) continue;
		tap.push_back({d.offer, q->navn, q->barn, q->gammel, fremmed(d.av), navnet(d.av)}); falt.push_back(d.offer); n.uskyldige += d.uskyldig; krigsfolk::Falt(krigsfolk, -1, d.offer, q->navn, by, Dag());
		if (fremmed(d.av).nr) { auto& g = gjort[d.av]; g.hvem = hvem[size_t(d.av)]; ++g.drap; g.uskyldige += d.uskyldig; }
	}
	for (const auto& g : gjort) ut.gjort.push_back(g.second);
	ut.vant = u.vant; ut.vaare = int(falt.size()); ut.saarede = int(std::count_if(u.saaredeB.begin(), u.saaredeB.end(), [](int i) { return i < herjing::GJEST; })); n.doede = ut.vaare; n.skadde = ut.saarede; n.brent = ut.brent; for (int g = 0; g < GODS; ++g) n.gods[g] = -ut.gods[g];
	for (const int i : u.fanger) if (i >= 0 && i < int(hvem.size())) { ut.fanger.push_back(hvem[size_t(i)]); fanger.push_back(hvem[size_t(i)]); krigsfolk::NyFange(krigsfolk, fremmed(i), navnet(i), by, true, Dag()); }
	teller.vunnet += !u.vant; teller.fiender += (long long)(ut.doede.size());
	if (by >= 0) { Fortell(n); nabo::Avgjort(utland, Vi(), id, ut); }
	Fortell(hevn::EtterSlag(hevner, alle, tap, by, Dag())); Fortell(krigsfolk::EtterSlag(krigsfolk, alle, opplevd, falt, by, Dag()));
	HuskSlag(s, by, tap); HjelpereUt(u);
	for (const int q : falt) Gravlegg(Bort(q, person::Dodsfall::Angrep)); Verger();
}

// ------------------------------------------------ lagring
void Bygd::SkrivKrig(std::ostream& o) const
{
	o << strid.flokk << ' '; if (strid.flokk) { o << strid.x << ' ' << strid.y << ' '; herjing::Skriv(o, strid.slag); }
	hevn::Skriv(o, hevner); o << ' '; krigsfolk::Skriv(o, krigsfolk); o << ' ' << fanger.size() << ' '; for (const auto& q : fanger) o << q.fro << ' ' << q.nr << ' ' << q.alder << ' ' << int(q.biom) << ' ';
	o << branntomter.size() << ' '; for (const auto& t : branntomter) o << t.x << ' ' << t.y << ' ' << t.b << ' ' << t.h << ' ' << t.dag << ' ';
}
bool Bygd::LesKrig(std::istream& i)
{
	if (!(i >> strid.flokk) || strid.flokk < 0) return false;
	if (strid.flokk)
	{
		if (!(i >> strid.x >> strid.y) || !herjing::Les(i, strid.slag)) return false;
		const auto f = std::find_if(utland.flokker.begin(), utland.flokker.end(), [&](const nabo::Flokk& q) { return q.id == strid.flokk && q.slaass && q.til == nabo::VI; }); if (f == utland.flokker.end()) return false;
		if (StridX() < 0 || StridY() < 0 || StridX() + strid.slag.B > B || StridY() + strid.slag.H > H) return false;
		for (const Kar& k : strid.slag.folk) { if (k.angriper ? k.id < 0 || k.id >= int(f->hvem.size()) : !Finn(k.id) && !hjelpere::Hvem(utland, k.id)) return false; for (int g = 0; g < herjing::SLAG; ++g) if (k.gods[g] < 0 || (g >= TAR && k.gods[g])) return false; }
		for (const auto& h : strid.slag.hauger) for (int g = 0; g < herjing::SLAG; ++g) if (h.gods[g] < 0 || (g >= TAR && h.gods[g])) return false;
		for (const auto& l : strid.slag.lager) if (const auto t = ting.find(l.id); t == ting.end() || t->second.slag != Slag::Lager) return false;
		if (!MurStemmer()) return false;
		for (const auto& h : strid.slag.hus) if (const auto t = ting.find(h.id); t == ting.end() || t->second.slag != Slag::Hus) return false;
	}
	size_t n = 0; if (!hevn::Les(i, hevner) || !krigsfolk::Les(i, krigsfolk) || !(i >> n) || n > 10000) return false;
	while (n--) { nabo::Innbygger q; int biom_ = 0; i >> q.fro >> q.nr >> q.alder >> biom_; if (!i || q.alder < 0 || biom_ < 0 || biom_ >= ALLE_BIOMER) return false; q.biom = Biom(biom_); fanger.push_back(q); }
	if (!(i >> n) || n > 10000) return false;
	while (n--) { Branntomt t; i >> t.x >> t.y >> t.b >> t.h >> t.dag; if (!i || t.b < 1 || t.h < 1 || t.b > 64 || t.h > 64) return false; branntomter.push_back(t); }
	minner::FraHevn(minnebok, hevner, Dag()); // en lagring fra før minnene. Finnes delen MINNER, leses den etterpå og gjelder i stedet
	return true;
}
}
