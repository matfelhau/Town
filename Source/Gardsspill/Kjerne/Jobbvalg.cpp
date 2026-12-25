#include "Jobbvalg.h"
#include <algorithm>

namespace gard::jobbvalg
{
constexpr int SMAK = 25, TALENT = 10;                  // poeng for å like arbeidet, og for et talent bygda kjenner til
constexpr int LAERLING = 1500, KAN = 4000, EKSPERT = 6500; // de samme grensene som i person::Nivaa

Syn Se(const Folk& f, Jobb j)
{
	Syn s; if (!Gyldig(j) || j == Jobb::Ingen) return s;
	if (j == Jobb::Laerer)
	{
		s.poeng = skole::Laererevne(f.person, f.skolegang, f.gammel || f.alder >= familie::ALDER_GAMMEL); s.stjerner = s.poeng >= 130 ? 3 : s.poeng >= 115 ? 2 : s.poeng > 100; s.grunn = s.poeng >= 115 ? "Great teacher" : s.poeng > 100 ? "Good teacher" : s.poeng >= 85 ? "Fair teacher" : "Poor teacher"; return s;
	}
	const person::Fag fag = Bygd::Faget(j); const person::Person& p = f.person; if (fag == person::Fag::Ingen) { s.grunn = "Everyone does this equally well"; return s; }
	const int n = p.ferdighet[int(fag)]; std::string nivaa = person::Nivaa(n); const bool gave = p.talentKjent && p.talent == int(fag); if (gave) nivaa = "Gifted " + std::string(1, char(nivaa[0] + ('a' - 'A'))) + nivaa.substr(1);
	s.smak = p.liker[0] == int(fag) || p.liker[1] == int(fag) ? 1 : p.misliker == int(fag) ? -1 : 0; s.stjerner = (n >= LAERLING) + (n >= KAN) + (n >= EKSPERT); s.poeng = 100 + n / 100 + SMAK * s.smak + TALENT * gave;
	s.grunn = std::string(s.smak > 0 ? "Likes this. " : s.smak < 0 ? "Dislikes this. " : "") + nivaa;
	if (j != Jobb::Baer && j != Jobb::Utforsk && j != Jobb::Vakt) if (const int fart = person::Egnet(p, fag) - 100) s.grunn += std::string(", ") + (fart > 0 ? "+" : "") + std::to_string(fart) + "% speed"; // de tre andre måles ikke i arbeidsfart
	return s;
}

bool Finnes(const Bygd& b, Jobb j)
{
	if (j == Jobb::Utforsk) return b.Vokser();
	if (j == Jobb::Laerer) return !b.Alle(Slag::Skole).empty();
	const Arbeidsplass* a = Bygd::Plassen(j); return !a || j == Jobb::Fiske /* går også fra land */ || !b.Alle(a->slag).empty();
}

std::vector<Jobb> Beste(const Bygd& b, const Folk& f, int antall)
{
	std::vector<std::pair<int, Jobb>> l; if (f.barn && !Bygd::Ung(f)) return {};
	const auto prov = [&](Jobb j) { if (const Syn s = Se(f, j); (!f.barn || Bygd::Kan(f, j)) && s.poeng > 100 && s.smak >= 0 && Finnes(b, j)) l.push_back({s.poeng, j}); };
	for (int j = 1; j < int(Jobb::Antall); ++j) prov(Jobb(j)); prov(Jobb::Laerer);
	std::stable_sort(l.begin(), l.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
	std::vector<Jobb> ut; for (const auto& [p, j] : l) if (int(ut.size()) < antall) ut.push_back(j); return ut;
}
}
