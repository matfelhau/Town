// Steinveiene og bruene i bygda: hvor de kan ligge, hvem som legger dem, og hvor folk trenger dem mest. Prisene står i Veinett.h.
// De som har jobben Bygg, henter stein eller ved på lageret og legger én rute om gangen når det ikke er noe annet å bygge. Varene føres som brukt når ruten er ferdig.
// Ei bru er et vadested i reglene. Da kan alle gå der, ingen bygger på den, og en lagring åpnes som før.
#include "Bygd.h"

#include <algorithm>
#include <cstdlib>

namespace gard
{
using veinett::Rute;
static const int UENDELIG = 1 << 29, SER = 8; // SER: så mange av de nærmeste bestilte rutene prøves det å gå til
static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};

int Bygd::Veirute(Rute r) const { const int x = r.first + HjorneX(), y = r.second + HjorneY(); return x < 0 || y < 0 || x >= B || y >= H ? -1 : y * B + x; }
Rute Bygd::Veisted(int r) const { return {r % B - HjorneX(), r / B - HjorneY()}; }
const veinett::Slag* Bygd::Veien(int x, int y) const { const auto i = veier.lagt.find({x - HjorneX(), y - HjorneY()}); return i == veier.lagt.end() ? nullptr : &i->second; }

// Rutene som er lagt, i samme form som sperret, så letingen etter vei slipper å slå opp
void Bygd::Veikart()
{
	harVei = !veier.lagt.empty(); dekke.assign(harVei ? size_t(B) * H : 0, 0);
	for (const auto& [r, s] : veier.lagt) if (const int k = Veirute(r); k >= 0) dekke[size_t(k)] = s == veinett::Slag::Grus ? 2 : 1;
}

// ------------------------------------------------ det spilleren gjør
bool Bygd::Veigrunn(int x, int y) const { const Ting* t = Paa(x, y); return Fri(x, y) && !vad[size_t(y) * B + x] && (!t || t->slag == Slag::Haug || t->slag == Slag::Spire); }

// Kan noen gå hit fra bålet? Uten bål spørres det ikke
bool Bygd::FraBaalet(int r) const
{
	const auto& baal = Alle(Slag::Baal); if (baal.empty()) return true;
	const Ting& t = ting.at(baal[0]); const int her = Omraade(r); if (her < 0) return false;
	for (int y = t.y - 1; y <= t.y + t.h; ++y) for (int x = t.x - 1; x <= t.x + t.b; ++x) if ((x < t.x || x >= t.x + t.b) != (y < t.y || y >= t.y + t.h) && Fri(x, y) && Omraade(y * B + x) == her) return true;
	return false;
}

Byggfeil Bygd::HindringVei(int x, int y, veinett::Slag slag) const
{
	if (strid.flokk) return Byggfeil::Angrep;
	if (Grav(x, y)) return Byggfeil::Grav;
	const Rute r(x - HjorneX(), y - HjorneY()); if (!Kjent(x, y) || !Veigrunn(x, y) || !veier.Kan(r, slag)) return Byggfeil::Opptatt;
	for (int by = Byen(x, y, 1, 1); by >= 0; by = Byen(x, y, 1, 1, by + 1)) if (utland.byer[size_t(by)].lever) return Byggfeil::Opptatt; // der bor det noen andre
	if (FraBaalet(y * B + x)) return Byggfeil::Ingen;
	const int her = Omraade(y * B + x); // ei bestilt bru åpner landet den fører til, så veien kan fortsette der
	for (const auto& [q, p] : veier.bestilt) if (p.slag == veinett::Slag::Bru) if (const int b = Veirute(q); b >= 0) for (int i = 0; i < 4; ++i) if (const int u = b % B + DX[i], v = b / B + DY[i]; Fri(u, v) && Omraade(v * B + u) == her) return Byggfeil::Ingen;
	return Byggfeil::IngenVei;
}

int Bygd::LeggVei(const std::vector<std::pair<int, int>>& ruter, veinett::Slag slag)
{
	int n = 0; for (const auto& [x, y] : ruter) if (HindringVei(x, y, slag) == Byggfeil::Ingen) n += veier.Bestill({x - HjorneX(), y - HjorneY()}, slag);
	return n;
}

Byggfeil Bygd::HindringBru(int x0, int y0, int x1, int y1) const
{
	if (strid.flokk) return Byggfeil::Angrep;
	const int langt = std::abs(x1 - x0) + std::abs(y1 - y0), dx = (x1 > x0) - (x1 < x0), dy = (y1 > y0) - (y1 < y0);
	if ((dx && dy) || langt < 2 || langt - 1 > veinett::MAKS_BRU || !Kjent(x0, y0) || !Kjent(x1, y1) || !Fri(x0, y0) || !Fri(x1, y1) || Vad(x0, y0) || Vad(x1, y1)) return Byggfeil::Opptatt;
	int nye = 0; for (int i = 1; i < langt; ++i) // det som alt er lagt av ei bru, brukes om igjen uten å koste noe
	{
		const int x = x0 + i * dx, y = y0 + i * dy; const Rute r(x - HjorneX(), y - HjorneY()); if (!Kjent(x, y) || veier.bestilt.count(r) || Paa(x, y)) return Byggfeil::Opptatt;
		if (const veinett::Slag* s = Veien(x, y)) { if (*s != veinett::Slag::Bru) return Byggfeil::Opptatt; } else if (Vann(x, y) || Vad(x, y)) ++nye; else return Byggfeil::Opptatt;
	}
	if (!nye) return Byggfeil::Opptatt;
	for (int by = Byen(std::min(x0, x1), std::min(y0, y1), std::abs(x1 - x0) + 1, std::abs(y1 - y0) + 1); by >= 0; by = Byen(std::min(x0, x1), std::min(y0, y1), std::abs(x1 - x0) + 1, std::abs(y1 - y0) + 1, by + 1)) if (utland.byer[size_t(by)].lever) return Byggfeil::Opptatt;
	return FraBaalet(y0 * B + x0) || FraBaalet(y1 * B + x1) ? Byggfeil::Ingen : Byggfeil::IngenVei; // brua kan være det som åpner den andre siden
}

bool Bygd::LeggBru(int x0, int y0, int x1, int y1)
{
	const int langt = std::abs(x1 - x0) + std::abs(y1 - y0), dx = (x1 > x0) - (x1 < x0), dy = (y1 > y0) - (y1 < y0);
	if (HindringBru(x0, y0, x1, y1) != Byggfeil::Ingen || int(veier.bestilt.size()) + langt - 1 > veinett::MAKS_BESTILT || int(veier.lagt.size() + veier.bestilt.size()) + langt - 1 > veinett::MAKS_RUTER) return false;
	for (int i = 1; i < langt; ++i) veier.Bestill(Rute(x0 + i * dx - HjorneX(), y0 + i * dy - HjorneY()), veinett::Slag::Bru, dy != 0);
	return true;
}

int Bygd::AngreVei(int x, int y)
{
	const int n = veier.Angre({x - HjorneX(), y - HjorneY()}); if (n) veivekst.neste = Dag() + veivekst::NEI; if (n) for (Folk& f : folk) if (Legger(f) && !veier.bestilt.count(Veisted(f.plan.sted))) Avbryt(f, false);
	return n;
}

// ------------------------------------------------ arbeidet
bool Bygd::Legger(const Folk& f) { return f.plan.gjor == Gjor::Arbeid && f.plan.jobb == Jobb::Bygg && f.plan.sted >= 0; }

// Den nærmeste ruten som er bestilt og kan nås. Den som ikke har varene, henter dem først. Rører ikke f.grunn når ingenting er bestilt
bool Bygd::VelgVei(Folk& f)
{
	// noe annet er bygget eller plantet der siden
	std::erase_if(veier.bestilt, [&](const auto& p) { const int r = Veirute(p.first); return r < 0 || (p.second.slag != veinett::Slag::Bru ? !Veigrunn(r % B, r / B) : !vann[size_t(r)] && !vad[size_t(r)]); });
	if (veier.bestilt.empty()) return false;
	std::set<int> tatt; int ute[VARER] = {}; for (const Folk& a : folk) if (a.id != f.id && Legger(a)) { tatt.insert(a.plan.sted); if (const auto i = veier.bestilt.find(Veisted(a.plan.sted)); i != veier.bestilt.end()) ute[veinett::Koster(i->second.slag).vare] += veinett::Koster(i->second.slag).antall; }
	std::vector<std::pair<int, int>> naer; int trengs[VARER] = {}; // avstand i luftlinje, og ruten
	for (const auto& [sted, p] : veier.bestilt)
	{
		const auto& k = veinett::Koster(p.slag); trengs[k.vare] += k.antall; const int r = Veirute(sted); if (tatt.count(r) || (f.antall && f.vare != k.vare)) continue;
		naer.push_back({std::max(std::abs(r % B - f.tx), std::abs(r / B - f.ty)), r});
	}
	const size_t n = std::min(naer.size(), size_t(SER)); std::partial_sort(naer.begin(), naer.begin() + std::ptrdiff_t(n), naer.end()); if (naer.empty()) return false;
	Plan p; int bd = UENDELIG; veinett::Slag slag = veinett::Slag::Vei; f.grunn = Grunn::Opptatt;
	const auto se = [&](int r)
	{
		const auto& q = veier.bestilt.at(Veisted(r)); const auto prov = [&](int fra) { if (sperret[fra] || !KanNaa(fra)) return; if (const int d = Avstand(fra); d < bd) { bd = d; p.rute = fra; p.sted = r; p.igjen = q.igjen; slag = q.slag; } };
		if (q.slag != veinett::Slag::Bru) prov(r); else for (int i = 0; i < 4; ++i) { const int x = r % B + DX[i], y = r / B + DY[i]; if (Fri(x, y)) prov(y * B + x); }
	};
	for (size_t i = 0; i < n; ++i) se(naer[i].second);
	if (bd >= UENDELIG && naer.size() > n) { std::sort(naer.begin(), naer.end()); for (size_t i = n; i < naer.size() && bd >= UENDELIG; ++i) se(naer[i].second); } // de nærmeste kan ligge på feil side av vannet, eller midt i ei bru uten at noen kommer dit
	if (bd >= UENDELIG) return false;
	const auto& k = veinett::Koster(slag); p.jobb = Jobb::Bygg;
	if (f.antall >= k.antall && f.vare == k.vare) { p.gjor = Gjor::Arbeid; return Sett(f, p); }
	if (f.antall >= Baerer(f)) return false; // legger det fra seg først
	Plan h; h.gjor = Gjor::Hent; h.jobb = Jobb::Bygg; h.vare = k.vare; bd = UENDELIG;
	const int mangler = k.antall - f.antall; int alt = 0; for (int id : Varesteder()) if (!Unngaas(f, id) && KanNaa(ting.at(id))) alt += std::max(0, Ledig(ting.at(id), k.vare, f));
	if (alt >= mangler) for (const bool litt : {false, true}) if (bd >= UENDELIG) for (int id : Varesteder()) // ligger varene spredt, hentes de litt etter litt
	{
		const Ting& t = ting.at(id); if (Unngaas(f, id)) continue; const int l = std::min({Ledig(t, k.vare, f), Baerer(f) - f.antall, std::max(mangler, trengs[k.vare] - ute[k.vare])}); if (l < (litt ? 1 : mangler)) continue;
		if (const int r = Naa(t); r >= 0 && Til(r) < bd) { bd = Til(r); h.maal = id; h.rute = r; h.antall = l; }
	}
	if (bd < UENDELIG) return Sett(f, h);
	f.grunn = k.vare == VED ? Grunn::ManglerVed : Grunn::ManglerStein; return false;
}

void Bygd::Veiarbeid(Folk& f, int fart)
{
	const int r = f.plan.sted; const Rute sted = Veisted(r); const auto i = veier.bestilt.find(sted); if (i == veier.bestilt.end()) { Avbryt(f, false); return; }
	const auto slag = i->second.slag; const auto& k = veinett::Koster(slag);
	if (f.vare != k.vare || f.antall < k.antall || (slag != veinett::Slag::Bru && !Veigrunn(r % B, r / B))) { Avbryt(f, false); return; }
	i->second.igjen = std::max(0, i->second.igjen - fart); if (i->second.igjen) return;
	brukt[k.vare] += k.antall; if (k.vare == VED) byggved += k.antall;
	f.antall -= k.antall; if (!f.antall) f.vare = -1;
	Lagt(r); Avbryt(f, false);
}

// Det som var bestilt på ruten, er lagt: kartet og avstandene endres
void Bygd::Lagt(int r)
{
	const Rute sted = Veisted(r); const auto i = veier.bestilt.find(sted); if (i == veier.bestilt.end()) return; const auto slag = i->second.slag;
	veier.Ferdig(sted); if (const int gikk = stier.Slitt(sted.first, sted.second)) veivekst.trafikk.Sett(sted.first, sted.second, gikk); stier.Glem(sted.first, sted.second); // de som gikk på stien, går på veien
	if (harVei) dekke[size_t(r)] = slag == veinett::Slag::Grus ? 2 : 1; else Veikart();
	if (slag != veinett::Slag::Bru) { if (oppslag[size_t(r)] && ting.at(oppslag[size_t(r)]).slag == Slag::Spire) TaBort(oppslag[size_t(r)]); }
	else { vad[size_t(r)] = 1; if (vann[size_t(r)]) { vann[size_t(r)] = 0; if (sperret[size_t(r)]) { sperret[size_t(r)] = 0; Aapnet(r); } } }
	if (rotVed >= 0) nyAapne.push_back(r); // det er blitt kortere herfra
	vandretFra = -1;
}

// ------------------------------------------------ hvor det trengs mest. Endrer ingenting, så skjermen kan spørre når den vil
std::vector<std::pair<int, int>> Bygd::Veiforslag() const
{
	std::map<Rute, int> slitt; const int verdt[] = {0, 1, 2, 3}; // etter sti::Nivaa
	stier.Hver([&](int x, int y, sti::Nivaa n) { if (verdt[int(n)] && HindringVei(x + HjorneX(), y + HjorneY()) == Byggfeil::Ingen && !Gravmark(x + HjorneX(), y + HjorneY())) slitt[{x, y}] = verdt[int(n)]; }); // plassen de døde får, holdes fri
	std::set<Rute> vei; for (const auto& [r, s] : veier.lagt) vei.insert(r); for (const auto& [r, p] : veier.bestilt) vei.insert(r);
	auto u = veinett::Forslag(slitt, vei); for (auto& [x, y] : u) { x += HjorneX(); y += HjorneY(); } return u;
}

Bygd::Brusted Bygd::Bruforslag() const
{
	Brusted best; if (!Rotfeste()) return best;
	const Ting& t = ting.at(Alle(Slag::Baal)[0]); int mest = 0;
	const auto brukes = [&](int x, int y) { int n = 0; for (int b = -4; b <= 4; ++b) for (int a = -4; a <= 4; ++a) n += stier.Trinn(x + a - HjorneX(), y + b - HjorneY()) >= sti::Nivaa::Trakk || Veien(x + a, y + b); return n; };
	for (int y = std::max(0, t.y - veinett::LETER); y <= std::min(H - 1, t.y + veinett::LETER); ++y) for (int x = std::max(0, t.x - veinett::LETER); x <= std::min(B - 1, t.x + veinett::LETER); ++x) for (int i = 0; i < 3; i += 2)
	{
		if (!Fri(x, y) || !Vann(x + DX[i], y + DY[i])) continue;
		int n = 1; while (n <= veinett::MAKS_BRU && Vann(x + n * DX[i], y + n * DY[i])) ++n;
		const int u = x + n * DX[i], v = y + n * DY[i]; if (n > veinett::MAKS_BRU + 1 || !Fri(u, v)) continue;
		const int a = fraRot[size_t(y) * B + x], b = fraRot[size_t(v) * B + u]; if (a >= UENDELIG && b >= UENDELIG) continue;
		const int spart = std::max(a, b) >= UENDELIG ? veinett::INGEN_VEI : std::abs(a - b) - veinett::RETT * n; if (spart < veinett::MIN_OMVEI) continue;
		const int verdi = std::min(spart, veinett::INGEN_VEI) * (4 + (a > b ? brukes(x, y) : brukes(u, v))) / n; // en kort bru dit folk alt går, er best
		if (verdi > mest && HindringBru(x, y, u, v) == Byggfeil::Ingen) { mest = verdi; best = {x, y, u, v, spart}; }
	}
	return best;
}

// ------------------------------------------------ lagringen
void Bygd::SkrivVeier(std::ostream& o) const { veinett::Skriv(o, veier); }
bool Bygd::LesVeier(std::istream& i)
{
	if (!veinett::Les(i, veier)) return false;
	for (const auto& [r, s] : veier.lagt) if (const int k = Veirute(r); k < 0 || vann[size_t(k)] || (s == veinett::Slag::Bru) != (vad[size_t(k)] != 0)) return false;
	for (const auto& [r, p] : veier.bestilt) if (const int k = Veirute(r); k < 0 || (p.slag == veinett::Slag::Bru && !vann[size_t(k)] && !vad[size_t(k)])) return false;
	return true;
}
}
