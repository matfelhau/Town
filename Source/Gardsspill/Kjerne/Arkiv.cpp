#include "Arkiv.h"
#include <cstdint>
#include <cstdlib>
#include <set>

namespace gard::arkiv
{
static const std::string MERKE = "TOWNSAVE", HEL = ".town", NY = ".town.new", GAMMEL = ".town.old";
static uint64_t Sum(const std::string& s) { uint64_t h = 1469598103934665603ull; for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; } return h; }
static bool Tall(const std::string& s, long long& ut) { if (s.empty() || s.size() > 20) return false; char* slutt = nullptr; ut = std::strtoll(s.c_str(), &slutt, 10); return *slutt == 0; }
static std::string Enlinje(std::string s) { for (char& c : s) if ((unsigned char)(c) < 32) c = ' '; return s; }

std::string Pakk(const Fil& f)
{
	const Hode& h = f.hode; std::string o; const auto linje = [&](const char* n, const std::string& v) { o += n; o += '='; o += Enlinje(v); o += '\n'; };
	linje("name", h.navn); linje("town", h.by); linje("line", h.linje); linje("auto", h.selv ? "1" : "0"); linje("day", std::to_string(h.dag)); linje("year", std::to_string(h.aar)); linje("season", std::to_string(h.tid)); linje("people", std::to_string(h.folk)); linje("time", std::to_string(h.naar));
	for (auto& [n, d] : f.deler) linje("part", n + ' ' + std::to_string(d.size()) + ' ' + std::to_string(Sum(d)));
	std::string ut = MERKE + ' ' + std::to_string(FORMAT) + ' ' + std::to_string(o.size()) + ' ' + std::to_string(Sum(o)) + '\n' + o; for (auto& [n, d] : f.deler) ut += d;
	return ut;
}

Svar Pakkut(const std::string& s, Fil& ut)
{
	ut = Fil(); const size_t forste = s.find('\n'); if (forste == std::string::npos || forste > 80 || s.compare(0, MERKE.size() + 1, MERKE + ' ') != 0) return Svar::Odelagt;
	std::vector<std::string> ord; { std::string o; for (size_t i = MERKE.size() + 1; i <= forste; ++i) if (s[i] == ' ' || s[i] == '\n') { ord.push_back(o); o.clear(); } else o += s[i]; }
	long long format = 0, lengde = 0; if (ord.size() < 3 || !Tall(ord[0], format) || !Tall(ord[1], lengde) || format < 1 || lengde < 0 || (unsigned long long)(lengde) > s.size() - forste - 1) return Svar::Odelagt;
	const std::string hode = s.substr(forste + 1, size_t(lengde)); if (std::to_string(Sum(hode)) != ord[2]) return Svar::Odelagt;

	struct Del { std::string navn, sum; size_t lengde; }; std::vector<Del> deler; Hode& h = ut.hode; bool hel = true;
	for (size_t i = 0; i < hode.size();)
	{
		const size_t slutt = hode.find('\n', i), er = hode.find('=', i); if (slutt == std::string::npos || er == std::string::npos || er > slutt) { hel = false; break; }
		const std::string n = hode.substr(i, er - i), v = hode.substr(er + 1, slutt - er - 1); long long t = 0; i = slutt + 1;
		if (n == "name") h.navn = v; else if (n == "town") h.by = v; else if (n == "line") h.linje = v;
		else if (n == "part") { const size_t b = v.rfind(' '), a = b == std::string::npos || b == 0 ? b : v.rfind(' ', b - 1); if (a == std::string::npos || !Tall(v.substr(a + 1, b - a - 1), t) || t < 0) { hel = false; break; } deler.push_back({v.substr(0, a), v.substr(b + 1), size_t(t)}); }
		else if (Tall(v, t)) { if (n == "auto") h.selv = t != 0; else if (n == "day") h.dag = int(t); else if (n == "year") h.aar = int(t); else if (n == "season") h.tid = int(t); else if (n == "people") h.folk = int(t); else if (n == "time") h.naar = t; } // linjer vi ikke kjenner, hoppes over
	}
	if (format > FORMAT) return Svar::Nyere; // hodet er lest så langt vi forstår det
	size_t p = forste + 1 + size_t(lengde); if (!hel || deler.empty()) return Svar::Odelagt;
	for (const Del& d : deler) { if (d.lengde > s.size() - p) return Svar::Odelagt; std::string q = s.substr(p, d.lengde); p += d.lengde; if (std::to_string(Sum(q)) != d.sum) return Svar::Odelagt; ut.deler[d.navn] = std::move(q); }
	return p == s.size() ? Svar::Hel : Svar::Odelagt;
}

static Svar Se(Disk& d, const std::string& fil, Fil& ut, const std::function<bool(const Fil&)>& godta = {}) { std::string s; if (!d.Finnes(fil)) return Svar::Mangler; const Svar v = d.Les(fil, s) ? Pakkut(s, ut) : Svar::Odelagt; return v == Svar::Hel && godta && !godta(ut) ? Svar::Odelagt : v; }

// Rekkefølgen er valgt slik at det alltid ligger en hel fil på disken: den nye skrives ferdig ved siden av, den forrige flyttes unna, og så får den nye navnet
bool Lagre(Disk& d, const std::string& navn, const Fil& f)
{
	const std::string hel = navn + HEL, ny = navn + NY, gammel = navn + GAMMEL, s = Pakk(f); Fil q; Svar naa = Se(d, hel, q);
	if (naa == Svar::Nyere) return false; // aldri over noe en nyere utgave av spillet har laget
	// ble forrige lagring avbrutt etter at den gamle var flyttet unna, er den nye den eneste som er fersk. Den må på plass før den skrives over
	if (naa != Svar::Hel) { const Svar n = Se(d, ny, q); if (n == Svar::Nyere) return false; if (n == Svar::Hel) { if (naa != Svar::Mangler && !d.Slett(hel)) return false; if (!d.Flytt(ny, hel)) return false; naa = Svar::Hel; } }
	std::string igjen; if (!d.Skriv(ny, s) || !d.Les(ny, igjen) || igjen != s) { d.Slett(ny); return false; }
	if (naa == Svar::Hel) { if (!d.Slett(gammel) || !d.Flytt(hel, gammel)) { d.Slett(ny); return false; } }
	else if (naa != Svar::Mangler && !d.Slett(hel)) { d.Slett(ny); return false; } // den er ødelagt, så den skal ikke ta plassen til en hel reserve
	if (d.Flytt(ny, hel)) return true;
	if (naa == Svar::Hel && d.Flytt(gammel, hel)) d.Slett(ny);
	return false;
}

Svar Hent(Disk& d, const std::string& navn, Fil& ut, const std::function<bool(const Fil&)>& godta)
{
	const Svar a = Se(d, navn + HEL, ut, godta); if (a == Svar::Hel || a == Svar::Nyere) return a;
	const Fil lest = ut; Svar b = Se(d, navn + NY, ut, godta); if (b == Svar::Hel) return a == Svar::Mangler ? Svar::Hel : Svar::Reserve; if (b == Svar::Nyere) return b;
	const Svar c = Se(d, navn + GAMMEL, ut, godta); if (c == Svar::Hel) return Svar::Reserve; if (c == Svar::Nyere) return c;
	if (a != Svar::Mangler) ut = lest;
	return a == Svar::Mangler && b == Svar::Mangler && c == Svar::Mangler ? Svar::Mangler : Svar::Odelagt;
}

bool Slett(Disk& d, const std::string& navn) { const bool n = d.Slett(navn + NY), g = d.Slett(navn + GAMMEL); return n && g && d.Slett(navn + HEL); }

std::string Kopinavn(const std::string& linje, int dag) { return "back-" + linje + '-' + std::to_string(dag / KOPIDAGER % KOPIER + 1); }
bool Kopier(Disk& d, const Fil& f)
{
	if (f.hode.dag < KOPIDAGER) return true;
	const std::string n = Kopinavn(f.hode.linje, f.hode.dag); Fil q; const Svar v = Hent(d, n, q); if ((v == Svar::Hel || v == Svar::Reserve) && q.hode.dag / KOPIDAGER == f.hode.dag / KOPIDAGER) return true;
	q = f; q.hode.selv = false; if (!Lagre(d, n, q)) return false;
	d.Slett(n + GAMMEL); return true; // de andre kopiene er reserven
}

std::vector<std::string> Navnene(Disk& d)
{
	std::set<std::string> ut; for (const std::string& f : d.Alle()) for (const std::string& e : {NY, GAMMEL, HEL}) if (f.size() > e.size() && f.compare(f.size() - e.size(), e.size(), e) == 0) { ut.insert(f.substr(0, f.size() - e.size())); break; }
	return {ut.begin(), ut.end()};
}
}
