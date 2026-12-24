#include "Folkelag.h"
#include "Familie.h"
#include <algorithm>

namespace gard::folkelag
{
using namespace katalog; using person::Person;
static_assert(VOKSEN == familie::VOKSEN_ALDER && GAMMEL == familie::ALDER_GAMMEL);

// Det som er felles for et sted. Alt kommer fra frøet, så det trenger ikke lagres
struct Preg { const Opphav *vanlig, *ogsaa; const Navn* navn; person::Akse akse; int side; Fag fag; int del, utgave, farge, stil; };
static Preg Preget(const Katalog& k, const Hjem& h)
{
	static const Fag KJENT[ALLE_BIOMER][3] = {{Fag::Hogg, Fag::Jakt, Fag::Skogvokt}, {Fag::Dyrk, Fag::Gjet, Fag::Sank}, {Fag::Gruve, Fag::Smi, Fag::Gjet}, {Fag::Fiske, Fag::Sank, Fag::Bygg}, {Fag::Skogvokt, Fag::Sank, Fag::Bygg}, {Fag::Fiske, Fag::Utforsk, Fag::Baer}, {Fag::Jakt, Fag::Gjet, Fag::Fiske}, {Fag::Sank, Fag::Kokk, Fag::Dyrk}, {Fag::Gruve, Fag::Smi, Fag::Vakt}, {Fag::Smi, Fag::Gruve, Fag::Utforsk}, {Fag::Hogg, Fag::Bygg, Fag::Utforsk}, {Fag::Gjet, Fag::Baer, Fag::Vakt}, {Fag::Sank, Fag::Hogg, Fag::Jakt}, {Fag::Kokk, Fag::Gruve, Fag::Utforsk}, {Fag::Gruve, Fag::Baer, Fag::Kokk}};
	Terning t{Bland(h.fro, 0x53544544u)}; Preg p; const int a = t.Kast(int(k.opphav.size())); p.vanlig = &k.opphav[size_t(a)]; p.ogsaa = &k.opphav[size_t(a + 1) % k.opphav.size()]; p.navn = &t.Av(k.navn);
	p.akse = person::Akse(t.Kast(person::AKSER)); p.side = t.Prosent(50) ? 1 : -1; p.fag = KJENT[int(h.biom)][t.Kast(3)]; p.del = t.Kast(utseende::ANSIKT); p.utgave = t.Kast(int(k.ansikt[p.del].size())); p.farge = t.Av(k.farger).farge;
	std::vector<int> l; for (size_t i = 0; i < k.stiler.size(); ++i) if (!k.stiler[i].bare) l.push_back(int(i)); p.stil = t.Av(l); return p;
}

static bool Tatt(const Navneliste& l, const std::string& n) { return std::find(l.begin(), l.end(), n) != l.end(); }

// Navnet er nummer nr i en fast, blandet rekke for stedet, så de første der alle heter ulikt
static std::string Navnet(const Katalog& k, const Navn& skikk, bool kvinne, uint32_t rekke, uint32_t nr, const Navneliste& tatt)
{
	std::vector<std::pair<uint32_t, const std::string*>> l; const auto Med = [&](const Navn& n, int bak) { for (const std::string& s : kvinne ? n.kvinner : n.menn) l.push_back({(Lodd(rekke, s, 1) >> 2) + uint32_t(bak) * 0x18000000u, &s}); };
	for (const Navn& n : k.navn) Med(n, &n == &skikk ? 0 : 1); // stedets egne navn kommer oftest først
	std::sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first < b.first : *a.second < *b.second; });
	for (int runde = 1;; ++runde) for (size_t i = 0; i < l.size(); ++i) { std::string s = *l[(nr + i) % l.size()].second; if (runde > 1) s += std::to_string(runde); if (!Tatt(tatt, s)) return s; }
}
std::string LedigNavn(const Katalog& k, bool kvinne, const Hjem& hjem, uint32_t fro, const Navneliste& tatt) { return Navnet(k, *Preget(k, hjem).navn, kvinne, Bland(hjem.fro, kvinne), Terning{fro}.Neste() % 40, tatt); }

std::string Stilen(const Katalog& k, const Person& p, Biom biom, uint32_t fro, int bystil)
{
	std::vector<int> v; int sum = 0;
	for (const Stil& s : k.stiler) { if (s.bare) { v.push_back(std::find(s.biom.begin(), s.biom.end(), biom) != s.biom.end() ? 16 : 0); sum += v.back(); continue; } int n = int(v.size()) == bystil ? 12 : 4; for (Biom b : s.biom) n += b == biom ? 5 : 0; for (const Trekk& t : s.trekk) n += p.trekk[int(t.akse)] * t.side * 4; v.push_back(std::max(1, n)); sum += v.back(); }
	int n = Terning{fro}.Kast(sum); size_t i = 0; while (n >= v[i]) n -= v[i++]; return k.stiler[i].navn;
}

// Personligheten. Finnes det flere mulige, er det litt vanligere med en som passer til stedet
static Person Personlighet(const std::string& navn, uint32_t fro, const Preg& s)
{
	Person beste; int hoyest = -9;
	for (uint32_t i = 0; i < 2; ++i) { Person p = person::FraFigur("", navn + "#" + std::to_string(Bland(fro, i))); const int n = p.trekk[int(s.akse)] * s.side; if (n > hoyest) { hoyest = n; beste = std::move(p); } }
	return beste;
}

// Det man kan, vokser med alderen. Yrket er oftest det man liker best, eller det stedet lever av
static void Laer(Menneske& m, const Preg& s, uint32_t fro)
{
	Terning t{fro}; Person& p = m.person; const int v = t.Kast(100); const Fag yrke = v < 55 ? Fag(p.liker[0]) : v < 75 || int(s.fag) == p.misliker ? Fag(p.liker[1]) : s.fag; const int evne = 70 + t.Kast(61), ande = 1 + t.Kast(person::FAG - 1), aar = std::clamp(m.alder - VOKSEN, 0, GAMMEL - VOKSEN);
	for (int f = 0; f < person::FAG; ++f) p.ferdighet[f] = p.topp[f] = 0; m.yrke = m.Barn() ? Fag::Ingen : yrke; if (m.Barn()) return;
	const auto Kan = [&](int f, int n) { p.ferdighet[f] = p.topp[f] = std::max(p.ferdighet[f], n); }; const int n = std::min(FAGLART, NYBEGYNNER * evne / 100 + (FAGLART - NYBEGYNNER) * aar * evne / (100 * (GAMMEL - VOKSEN))); Kan(int(yrke), n);
	for (int f : {p.liker[0], p.liker[1], ande}) if (f != p.misliker) Kan(f, n / 3);
}

std::string Bakgrunn(const Katalog& k, const Person& p, Fag yrke, int biom, bool barn, uint32_t fro, const std::string& by, const std::string& grunn)
{
	std::string ut; const auto Med = [&](const char* slag, auto&& ok) { std::vector<const Tekst*> l; for (const Tekst& t : k.tekster) if (t.slag == slag && ok(t)) l.insert(l.end(), t.trekk.empty() ? 1 : 3, &t); if (!l.empty()) ut += (ut.empty() ? "" : " ") + l[Terning{Bland(fro, Tall(slag))}.Neste() % l.size()]->tekst; };
	const auto Har = [](const auto& l, auto v) { return std::find(l.begin(), l.end(), v) != l.end(); }; const auto Alle = [](const Tekst&) { return true; };
	const auto Passer = [&](const Tekst& t) { for (const Trekk& x : t.trekk) if (p.trekk[int(x.akse)] != x.side) return false; return true; };
	if (barn) { Med("barn", Alle); Med("saer", Passer); return ut; }
	if (biom == HER) Med("fodt", Alle); else if (!by.empty()) { Med("by", Alle); if (const size_t n = ut.find('*'); n != std::string::npos) ut.replace(n, 1, by); } else Med("hjem", [&](const Tekst& t) { return Har(t.biom, Biom(biom)); });
	if (yrke != Fag::Ingen && biom != HER) Med("laert", [&](const Tekst& t) { return Har(t.fag, yrke); });
	if (biom == HER) Med("saer", Passer); else if (!grunn.empty()) ut += (ut.empty() ? "" : " ") + grunn; else Med("kom", Passer); return ut;
}

static Menneske Fullfor(const Katalog& k, Menneske m, const Preg& s, uint32_t fro) { m.utseende.stil = Stilen(k, m.person, m.hjem.biom, Bland(fro, 5), s.stil); Laer(m, s, Bland(fro, 6)); m.bakgrunn = Bakgrunn(k, m.person, m.yrke, int(m.hjem.biom), m.Barn(), m.utseende.fro); return m; }

static Menneske Ny(const Katalog& k, uint32_t fro, const Hjem& hjem, int alder, bool kvinne, const std::string& navn)
{
	const Preg s = Preget(k, hjem); Menneske m; m.hjem = hjem; m.alder = std::max(0, alder); m.kvinne = kvinne; m.navn = navn; Terning t{Bland(fro, 3)};
	const int v = t.Kast(100); m.utseende = utseende::Fremmed(k, Bland(fro, 4), v < 65 ? s.vanlig : v < 85 ? s.ogsaa : &t.Av(k.opphav)); if (t.Prosent(45)) m.utseende.g.ansikt[s.del][0] = s.utgave; // mange i samme by har samme nese eller øyne
	if (t.Prosent(30)) { m.utseende.farge = s.farge; m.utseende.farge2 = t.Av(k.Farge(s.farge).til); } // stedets egen farge
	m.person = Personlighet(navn, fro, s); return Fullfor(k, m, s, fro);
}
static bool Kjonn(uint32_t fro) { return Terning{Bland(fro, 1)}.Prosent(50); }

Menneske Lag(const Katalog& k, uint32_t fro, const Hjem& hjem, int alder, const Navneliste& tatt) { const bool kv = Kjonn(fro); return Ny(k, fro, hjem, alder, kv, LedigNavn(k, kv, hjem, Bland(fro, 2), tatt)); }

Menneske Innbygger(const Katalog& k, const Hjem& by, int nr, int alder)
{
	const uint32_t fro = Bland(by.fro, uint32_t(nr) + 0x4E52u); const bool kv = Kjonn(fro); return Ny(k, fro, by, alder, kv, Navnet(k, *Preget(k, by).navn, kv, Bland(by.fro, kv), uint32_t(nr), {}));
}

static Menneske Barnet(const Katalog& k, const Menneske& mor, const Menneske& far, int alder, uint32_t fro, const Navneliste& tatt)
{
	const Preg s = Preget(k, mor.hjem); Menneske m; m.hjem = mor.hjem; m.alder = alder; m.kvinne = Kjonn(fro); m.navn = LedigNavn(k, m.kvinne, m.hjem, Bland(fro, 2), tatt);
	m.utseende = utseende::NyttBarn(k, mor.utseende, far.utseende, Bland(fro, 4)); m.person = person::NyttBarn(mor.person, far.person, m.navn, Bland(fro, 8)); const Person arv = m.person; m = Fullfor(k, m, s, fro);
	if (Terning t{Bland(fro, 9)}; alder >= 4 && t.Prosent(50)) Likne(k, m, t.Prosent(50) ? mor : far, Bland(fro, 10));
	if (m.Barn()) for (int f = 0; f < person::FAG; ++f) { m.person.ferdighet[f] = arv.ferdighet[f]; m.person.topp[f] = arv.topp[f]; } // litt av det foreldrene kan, som for alle barn i bygda
	return m;
}
Menneske Nyfodt(const Katalog& k, const Menneske& mor, const Menneske& far, uint32_t slump, const Navneliste& tatt) { return Barnet(k, mor, far, 0, slump, tatt); }

std::vector<Menneske> Husstand(const Katalog& k, uint32_t fro, const Hjem& hjem, int voksne, int barn, const Navneliste& tatt)
{
	std::vector<Menneske> ut; Navneliste l = tatt; Terning t{Bland(fro, 11)}; voksne = std::clamp(voksne, 1, 2); barn = std::clamp(barn, 0, 4);
	std::vector<int> aar(size_t(barn), t.Kast(4)); for (int i = barn - 2; i >= 0; --i) aar[size_t(i)] = std::min(VOKSEN - 1, aar[size_t(i + 1)] + 2 + t.Kast(2)); const int eldst = barn ? aar[0] : 0; // eldste først, og alle er fortsatt barn
	const int alder = VOKSEN + 6 + eldst + t.Kast(12); const bool forst = Kjonn(fro); familie::Legning foerste = familie::Legning::Andre;
	for (int i = 0; i < voksne; ++i)
	{
		const int alderen = alder + (i ? t.Kast(7) : 0); const bool kv = !i || foerste == familie::Legning::Samme || (foerste == familie::Legning::Begge && t.Prosent(50)) ? forst : !forst; Menneske m;
		for (uint32_t n = 0; n < 300; ++n) // de to er glade i hverandre
		{
			const uint32_t f = Bland(fro, n ? 100 + n : uint32_t(20 + i)); m = Ny(k, f, hjem, alderen, kv, LedigNavn(k, kv, hjem, Bland(f, 2), l)); if (!i || familie::Tiltrekkes(kv, familie::Legningen(m.utseende.fro), forst)) break;
		}
		if (!i) foerste = familie::Legningen(m.utseende.fro); l.push_back(m.navn); if (voksne == 2) m.partner = 1 - i; ut.push_back(m);
	}
	// en som er alene med barna, var en gang to. Den andre lages også, så barna ikke bare ligner på den ene
	const Menneske annen = voksne == 2 ? ut[1] : Ny(k, Bland(fro, 30), hjem, alder, !forst, "-"); const bool bytt = !ut[0].kvinne && annen.kvinne; const Menneske a = ut[0]; const int A = 0, B = voksne == 2 ? 1 : -1;
	for (int i = 0; i < barn; ++i) { Menneske m = Barnet(k, bytt ? annen : a, bytt ? a : annen, aar[size_t(i)], Bland(fro, uint32_t(40 + i)), l); m.mor = bytt ? B : A; m.far = bytt ? A : B; l.push_back(m.navn); ut.push_back(m); }
	return ut;
}

std::vector<Menneske> Startfolk(const Katalog& k, uint32_t fro, int antall)
{
	// flere prøves for hver plass, og den som kan noe de andre ikke kan, blir med
	std::vector<Menneske> ut; Navneliste l; Terning t{Bland(fro, 12)}; const bool forst = t.Prosent(50); int kan[person::FAG] = {};
	for (int i = 0; i < antall; ++i)
	{
		Menneske beste; int hoyest = -99; const bool kv = (i % 2 == 0) == forst;
		for (int j = 0; j < 24 || (hoyest < 0 && j < 60); ++j)
		{
			const uint32_t f = t.Neste(); const Hjem hjem{t.Neste(), Biom(t.Kast(ALLE_BIOMER))}; const Menneske m = Ny(k, f, hjem, 20 + t.Kast(12), kv, LedigNavn(k, kv, hjem, Bland(f, 2), l)); const int n = (int(m.yrke) < person::FAG_START ? 20 : -20) - 6 * kan[int(m.yrke)] - kan[m.person.liker[0]] - (m.person.trekk[int(person::Akse::Flid)] < 0 ? 1 : 0);
			if (n > hoyest) { hoyest = n; beste = m; }
		}
		++kan[int(beste.yrke)]; ++kan[beste.person.liker[0]]; l.push_back(beste.navn); ut.push_back(beste);
	}
	return ut;
}

utseende::Kledning Klaer(const Menneske& m, Fag jobb, bool vinter, const std::string& rolle, int merke) { return {m.kvinne, m.Barn(), m.Gammel(), m.Barn() ? 0 : int(jobb), vinter, rolle, merke, m.alder}; }
int Merke(const Katalog& k, const Hjem& hjem) { return Preget(k, hjem).farge; }
int Merke(const Katalog& k, const Hjem& hjem, const std::vector<int>& opptatt)
{
	const int egen = Merke(k, hjem); const auto Brukt = [&](int c) { return std::count(opptatt.begin(), opptatt.end(), c); }; if (!Brukt(egen)) return egen;
	static constexpr int FARGER[] = {drakt::Rod, drakt::Bla, drakt::Gul, drakt::Lilla, drakt::Gront, drakt::Oransje, drakt::Hvit, drakt::Svart, drakt::Vin, drakt::Gronn, drakt::Marine, drakt::Rosa}; // lette å skille fra hverandre
	const int n = int(std::size(FARGER)), fra = int(Bland(hjem.fro, 12) % uint32_t(n)); int best = -1; long minst = 0;
	for (int i = 0; i < n; ++i) { const int c = FARGER[(fra + i) % n]; if (!opptatt.empty() && c == opptatt[0]) continue; const long b = Brukt(c); if (best < 0 || b < minst) { best = c; minst = b; } }
	return best;
}
drakt::Drakt Reisedrakt(const Katalog& k, const Menneske& m, int merke, bool vinter, bool flykter) { return utseende::Kle(k, m.utseende, Klaer(m, Fag::Ingen, vinter, flykter ? "flyktning" : "reisende", merke)); }
drakt::Drakt Slagdrakt(const Katalog& k, const Menneske& m, int merke, bool vinter, int vil, bool forer)
{
	drakt::Drakt d = utseende::Kle(k, m.utseende, Klaer(m, Fag::Ingen, vinter, m.Barn() || m.Gammel() ? "" : forer ? "hovding" : vil ? "roever" : "kriger", merke)); d.rygg.clear(); return d;
}

void Likne(const Katalog& k, Menneske& barn, const Menneske& forbilde, uint32_t fro)
{
	Terning t{fro}; utseende::Utseende& u = barn.utseende; const utseende::Utseende& v = forbilde.utseende; u.stil = v.stil;
	if (t.Prosent(70)) { u.farge = v.farge; u.farge2 = t.Prosent(60) ? v.farge2 : t.Av(k.Farge(v.farge).til); }
}
}
