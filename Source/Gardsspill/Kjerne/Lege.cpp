#include "Lege.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::lege
{
constexpr int HVILE = -10, LETT = -6, SLIT = -2, KALD = 4, SULTEN = 4, SVAK = 3, BETENT = 16, STELL = -20; // det som flytter dybden på ett døgn. LETT er et lett sår uten hvile
constexpr int FARE_DYPT = 8, FARE_LIV = 15, FARE_NOED = 7, GIR_SEG = 20; // prosent sjanse hver morgen for betennelse, det som legges til for den kalde eller sultne, og for at den gir seg selv hos en som hviler varmt og mett
constexpr int KOMMER_SEG = 20;                  // så mye helse stell kan gi tilbake på ett døgn
static_assert(HVILE + KALD + SULTEN + SVAK + BETENT + STELL <= 0 && HVILE + KALD + SULTEN + SVAK + STELL < 0, "stell skal alltid hjelpe den som hviler");
static_assert(HVILE + BETENT > 0 && HVILE + SVAK < 0, "bare betennelse gjør et sår verre for den som hviler varmt og mett");
static_assert(TYNGST < FULL, "ingen dør av såret den første morgenen");

struct Lykke
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
};

Trinn Trinnet(const Saar& s) { return s.dybde <= 0 ? Trinn::Hel : s.dybde < DYPT ? Trinn::Lett : s.dybde < LIVSFARLIG ? Trinn::Dypt : Trinn::Livsfarlig; }
void Saaret(Saar& s, int skade) { if (skade <= 0) return; s.dybde = std::max(s.dybde, std::min(TYNGST, s.dybde + skade)); s.dager = 0; }
bool Ligger(const Saar& s, int flid) { return s.betent || s.pleies || s.dybde >= (flid > 0 ? ORKER : DYPT); }

int Endring(const Saar& s, const Dogn& d)
{
	const bool lett = Trinnet(s) <= Trinn::Lett; const int n = (d.hviler ? HVILE : lett ? LETT : SLIT) + (d.kald ? KALD : 0) + (d.sulten ? SULTEN : 0) + (d.svak ? SVAK : 0) + (s.betent ? BETENT : 0) + (d.stelt ? STELL : 0);
	return lett && !s.betent ? std::min(n, -1) : n;
}

Morgen NyMorgen(std::vector<En>& alle, bool dodAlt, uint32_t slump)
{
	Morgen m; Lykke t{slump}; int voksne = 0; for (const En& e : alle) voksne += !e.dogn.barn;
	for (En& e : alle)
	{
		Saar& s = *e.saar; if (s.dybde <= 0) continue;
		const Trinn var = Trinnet(s); const Dogn& d = e.dogn; const bool noed = d.kald || d.sulten; if (d.stelt) { s.betent = false; s.pleies = true; } // legen renser det
		const int n = Endring(s, d); s.dybde = std::clamp(s.dybde + n, 0, FULL); s.full = s.dybde >= FULL && n > 0 ? s.full + 1 : 0;
		if (!s.dybde) { s = {}; m.nytt.push_back({Nytt::Hel, e.id}); }
		else if (s.betent) { if (d.hviler && !noed && t.Kast(100) < GIR_SEG) s.betent = false; }
		else if (!d.stelt && s.dager > 0 && Trinnet(s) >= Trinn::Dypt && t.Kast(100) < (Trinnet(s) == Trinn::Dypt ? FARE_DYPT : FARE_LIV) + (noed ? FARE_NOED : 0)) { s.betent = true; m.nytt.push_back({Nytt::Betent, e.id}); }
		if (s.dybde) { ++s.dager; if (s.full == 1) m.nytt.push_back({Nytt::Doende, e.id}); else if (var == Trinn::Livsfarlig && Trinnet(s) < var && !s.betent) m.nytt.push_back({Nytt::Bedre, e.id}); }
		int& h = e.hvem->helse; if (d.stelt) h = std::min(100, h + KOMMER_SEG); h = std::clamp(h, 1, std::max(1, FULL - s.dybde)); // helsen er aldri bedre enn såret tillater
	}
	const En* v = nullptr; // den som har hatt full dybde lengst. Barn holder ut en dag til
	if (!dodAlt && voksne > tall::MINST_FOLK) for (const En& e : alle) if (const int n = e.saar->full - e.dogn.barn; n > 1 && (!v || n > v->saar->full - v->dogn.barn)) v = &e;
	if (v) { m.dod = v->id; std::erase_if(m.nytt, [&](const Nytt& x) { return x.id == m.dod; }); }
	return m;
}

std::vector<int> Forst(std::vector<Pasient> l, int plasser)
{
	std::erase_if(l, [](const Pasient& p) { return p.behov <= 0; });
	const auto n = [](const Pasient& p) { return p.behov + (p.barn ? 15 : 0) + (p.svak ? 10 : 0); };
	std::sort(l.begin(), l.end(), [&](const Pasient& a, const Pasient& b) { return n(a) != n(b) ? n(a) > n(b) : a.id < b.id; });
	std::vector<int> ut; for (const Pasient& p : l) if (int(ut.size()) < plasser) ut.push_back(p.id);
	return ut;
}

void Skriv(std::ostream& o, const Saar& s) { o << s.dybde << ' ' << s.dager << ' ' << s.full << ' ' << s.betent << ' ' << s.pleies << ' '; }
bool Les(std::istream& i, Saar& ut) { Saar s; i >> s.dybde >> s.dager >> s.full >> s.betent >> s.pleies; if (!i || s.dybde < 0 || s.dybde > FULL || s.dager < 0 || s.full < 0 || (!s.dybde && (s.betent || s.pleies))) return false; ut = s; return true; }

const char* Navn(const Saar& s) { static const char* const N[] = {"Healthy", "Light wound", "Deep wound", "Badly wounded"}; return s.betent ? "Infected wound" : N[int(Trinnet(s))]; }
std::string Tekst(const std::string& navn, const Nytt& n)
{
	switch (n.slag)
	{
	case Nytt::Hel: return navn + " has healed";
	case Nytt::Bedre: return navn + " is out of danger";
	case Nytt::Betent: return navn + "'s wound is infected. A healer can help";
	default: return navn + " is dying of an infected wound. Only a healer can help now";
	}
}
std::string Raad(const Saar& s, const Dogn& d)
{
	if (Trinnet(s) == Trinn::Hel) return "";
	if (d.stelt) return "Healing fast";
	if (s.betent) return "Needs a healer";
	if (Trinnet(s) == Trinn::Lett) return "Healing";
	return !d.hviler ? "Needs rest" : d.kald ? "Needs a warm bed" : d.sulten ? "Needs food" : "Healing slowly in bed";
}
}
