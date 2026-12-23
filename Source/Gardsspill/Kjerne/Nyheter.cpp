#include "Nyheter.h"
#include <cstdlib>

namespace gard::nyheter
{
static std::vector<int> Tallene(const std::string& s) { std::vector<int> ut; size_t i = 0; while (i <= s.size()) { const size_t j = s.find('.', i) == std::string::npos ? s.size() : s.find('.', i); if (j == i || j - i > 6 || s.find_first_not_of("0123456789", i) < j) return {}; ut.push_back(std::atoi(s.substr(i, j - i).c_str())); i = j + 1; } return ut; }
bool Nyere(const std::string& a, const std::string& b) { return Tallene(a) > Tallene(b); }

std::vector<Utgave> Les(const std::string& tekst, std::string& feil)
{
	std::vector<Utgave> ut; feil.clear(); int nr = 0; const auto Galt = [&](const std::string& hva) { if (feil.empty()) feil = "linje " + std::to_string(nr) + ": " + hva; };
	for (size_t i = 0; i < tekst.size();)
	{
		size_t slutt = tekst.find('\n', i); if (slutt == std::string::npos) slutt = tekst.size(); std::string l = tekst.substr(i, slutt - i); i = slutt + 1; ++nr;
		if (nr == 1 && l.compare(0, 3, "\xEF\xBB\xBF") == 0) l.erase(0, 3); while (!l.empty() && (l.back() == '\r' || l.back() == ' ' || l.back() == '\t')) l.pop_back(); l.erase(0, l.find_first_not_of(" \t") == std::string::npos ? 0 : l.find_first_not_of(" \t"));
		if (l.empty() || l[0] == '#') continue;
		const std::string merke = l.substr(0, 4);
		if (merke == "new:" || merke == "fix:")
		{
			const size_t t = l.find_first_not_of(' ', 4); if (ut.empty()) { Galt("teksten står over den første utgaven"); continue; } if (t == std::string::npos) { Galt("linjen mangler tekst"); continue; }
			ut.back().linjer.push_back({merke == "fix:", l.substr(t)}); continue;
		}
		Utgave u; const size_t m = l.find(' '); if (m != std::string::npos) { u.nummer = l.substr(0, m); u.dato = l.substr(l.find_first_not_of(' ', m)); }
		const std::string& d = u.dato; const bool dato = d.size() == 10 && d[4] == '-' && d[7] == '-' && (d.substr(0, 4) + d.substr(5, 2) + d.substr(8)).find_first_not_of("0123456789") == std::string::npos;
		if (dato) { u.aar = std::atoi(d.substr(0, 4).c_str()); u.maaned = std::atoi(d.substr(5, 2).c_str()); u.dag = std::atoi(d.substr(8).c_str()); }
		if (Tallene(u.nummer).size() < 2 || !dato || u.maaned < 1 || u.maaned > 12 || u.dag < 1 || u.dag > 31) { Galt("skal være new:, fix: eller et tall og en dato, som 0.4 2026-12-24"); continue; }
		if (!ut.empty() && !Nyere(ut.back().nummer, u.nummer)) Galt("den nyeste utgaven skal stå øverst"); if (!ut.empty() && ut.back().linjer.empty()) Galt("utgaven over har ingen linjer");
		ut.push_back(u);
	}
	if (ut.empty()) Galt("filen har ingen utgaver"); else if (ut.back().linjer.empty()) Galt("den siste utgaven har ingen linjer");
	return ut;
}
}
