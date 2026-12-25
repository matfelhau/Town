// Hvor lenge bildet står, og når det bytter. Se Klipper.h
#include "Klipper.h"
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>

namespace gard::klipper
{
constexpr size_t LENGSTE_KO = 40, FLEST = 200;
constexpr double ALDRI = 1e9;

std::vector<int> Nokkel(const Scene& s)
{
	if (s.folk.empty()) return s.varer ? std::vector<int>{-1 - s.slag} : std::vector<int>{-1 - s.slag, s.x, s.y}; // et slag flytter seg, og er fortsatt det samme
	std::vector<int> n(s.folk.begin(), s.folk.begin() + std::min<size_t>(2, s.folk.size())); std::sort(n.begin(), n.end()); return n;
}
static bool Med(const std::vector<int>& a, const std::vector<int>& b) { return std::any_of(a.begin(), a.end(), [&](int i) { return std::find(b.begin(), b.end(), i) != b.end(); }); }

double Film::Siden(int folk) const { const auto i = sett.find(folk); return i == sett.end() ? ALDRI : tid - i->second; }
double Film::SidenSlag(int slag) const { const auto i = slagene.find(slag); return i == slagene.end() ? ALDRI : tid - i->second; }
bool Film::Traad(const std::vector<int>& folk, int dag) const { for (const auto& [n, d] : traader) if (dag - d <= TRAADDAGER && Med(n, folk)) return true; return false; }

int Film::Verdi(const Scene& s, int dag, const std::vector<int>& familie) const
{
	const auto i = traader.find(Nokkel(s)); return s.vekt + (i != traader.end() && dag - i->second <= TRAADDAGER ? TRAAD : 0) + (Med(s.folk, familie) ? 2 * TRAAD : 0);
}

void Film::Hendt(Scene s)
{
	if (s.vekt <= 0) return;
	// det gjelder dem bildet alt er hos: da blir det stående, og linjen under sier det nye
	if (har && !s.folk.empty() && Nokkel(s) == Nokkel(naa) && (naa.stille || s.vekt + TRAAD >= naa.vekt)) { naa = std::move(s); vist = std::min(vist, VANLIG - MINST); return; }
	for (Ventende& v : ko) if (Nokkel(v.s) == Nokkel(s)) { if (s.vekt >= v.s.vekt) v = {std::move(s), tid}; return; }
	ko.push_back({std::move(s), tid}); if (ko.size() > LENGSTE_KO) ko.erase(std::min_element(ko.begin(), ko.end(), [](const Ventende& a, const Ventende& b) { return a.s.vekt < b.s.vekt; }));
}

void Film::Vis(Scene s, int dag)
{
	if (har) sist[Nokkel(naa)] = tid;
	naa = std::move(s); har = true; vist = helt = 0.0; ++nr; if (!naa.stille) traader[Nokkel(naa)] = dag;
	for (auto i = traader.begin(); i != traader.end();) i = dag - i->second > TRAADDAGER ? traader.erase(i) : std::next(i);
	for (auto i = sist.begin(); i != sist.end();) i = tid - i->second > RO ? sist.erase(i) : std::next(i);
}

bool Film::Steg(double dt, int dag, const std::vector<int>& familie, const std::function<bool(const Scene&)>& lever, const std::function<Scene()>& stille)
{
	tid += dt; ko.erase(std::remove_if(ko.begin(), ko.end(), [&](const Ventende& v) { return tid - v.fra > FERSK || !lever(v.s); }), ko.end());
	bool borte = false;
	if (har)
	{
		vist += dt; helt += dt; for (const int id : naa.folk) sett[id] = tid; slagene[naa.slag] = tid; borte = !lever(naa);
		if (!naa.stille) traader[Nokkel(naa)] = dag;
	}
	// det beste av det som venter. De samme folkene får ikke bildet tilbake med en gang, hvis det ikke er noe stort
	auto best = ko.end(); int verdi = 0;
	for (auto i = ko.begin(); i != ko.end(); ++i)
	{
		const int v = Verdi(i->s, dag, familie); if (!familie.empty() && !Med(i->s.folk, familie) && i->s.vekt < STORT) continue;
		if (const auto s = sist.find(Nokkel(i->s)); s != sist.end() && tid - s->second < RO && i->s.vekt < HASTER) continue;
		if (v > verdi) { verdi = v; best = i; }
	}
	const double staar = naa.varer ? LENGST : VANLIG;
	const bool kan = !har || (borte ? vist >= HASTER_ETTER : naa.stille ? vist >= MINST : vist >= staar || helt >= LENGST);
	const bool haster = har && best != ko.end() && best->s.vekt >= HASTER && best->s.vekt >= naa.vekt + MYE && helt >= HASTER_ETTER;
	if (best != ko.end() && (kan || haster)) { Scene s = std::move(best->s); ko.erase(best); Vis(std::move(s), dag); return true; }
	if (har && !(kan && (borte || !naa.stille || helt >= ROLIG))) return false;
	Scene s = stille(); if (!s.vekt) { if (borte) har = false; return false; }
	// er det fortsatt det samme som er best å se på, blir bildet stående
	if (har && Nokkel(s) == Nokkel(naa)) { naa = std::move(s); vist = std::min(vist, MINST); helt = 0.0; return false; }
	Vis(std::move(s), dag); return true;
}

void Glid(double& sted, double& fart, double maal, double dt, double tid)
{
	// kritisk dempet fjær, regnet ut nøyaktig, så den er like rolig med få og mange bilder i sekundet
	if (dt <= 0.0) return; const double w = 2.0 / std::max(0.01, tid), e = std::exp(-w * dt), d = sted - maal, k = (fart + w * d) * dt; fart = (fart - w * k) * e; sted = maal + (d + k) * e;
}

void Skriv(std::ostream& o, const Familie& f) { o << f.til << ' ' << f.folk.size(); for (const int id : f.folk) o << ' ' << id; o << ' '; }
bool Les(std::istream& i, Familie& f)
{
	Familie l; size_t n = 0; if (!(i >> l.til >> n) || l.til < 0 || n > FLEST) return false;
	while (n--) { int id = 0; if (!(i >> id) || id <= 0) return false; l.folk.push_back(id); }
	f = std::move(l); return true;
}
}
