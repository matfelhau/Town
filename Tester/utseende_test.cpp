// Prøver arv av utseende, klesvalget og at alle lagene klærne trenger, finnes. Kjør fra roten av repoet, for den leser Content/Bilder/deler.bin og folk.txt
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include "../Source/Gardsspill/Kjerne/Person.h"
#include "../Source/Gardsspill/Kjerne/Utseende.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
using namespace gard::utseende; using namespace gard::drakt; namespace katalog = gard::katalog; namespace familie = gard::familie; namespace person = gard::person;

static int feil = 0; static Katalog K;
#define KREV(ok, hva) do { if (!(ok) && ++feil <= 20) std::cout << "FEIL: " << (hva) << "\n"; } while (0)
static Utseende U(const char* navn) { const familie::Voksen* v = familie::FinnVoksen(navn); return FraFigur(K, v->figur, v->navn); }

static void Arv()
{
	for (const familie::Voksen& a : familie::Voksne()) for (const familie::Voksen& b : familie::Voksne()) if (a.kvinne && !b.kvinne)
	{
		const Utseende m = U(a.navn), f = U(b.navn); const std::string h = std::string(a.navn) + " og " + b.navn; const int lys = std::min(Hud(m.g), Hud(f.g)), mork = std::max(Hud(m.g), Hud(f.g)); const Haarfarge hm = Haar(m.g), hf = Haar(f.g);
		const auto Lyst = [](Haarfarge x) { return x == Haarfarge::Blond || x == Haarfarge::Lys || x == Haarfarge::Rod; };
		for (uint32_t i = 0; i < 300; ++i)
		{
			const Utseende k = NyttBarn(K, m, f, i * 7919u + 3u); KREV(k == NyttBarn(K, m, f, i * 7919u + 3u), h + ": samme tall skal gi samme barn"); KREV(k.fast.empty(), h + ": barnet er ikke en av de 24");
			KREV(Hud(k.g) >= lys - 3 && Hud(k.g) <= mork + 3, h + ": huden er utenfor foreldrenes"); if (mork - lys > 40) KREV(Hud(k.g) > lys + 10 && Hud(k.g) < mork - 10, h + ": barnet skal være imellom");
			if (Lyst(hm) && Lyst(hf)) KREV(Lyst(Haar(k.g)), h + ": to med lyst hår fikk et barn med mørkt"); if (hm == Haarfarge::Rod && hf == Haarfarge::Rod) KREV(Haar(k.g) == Haarfarge::Rod, h + ": to rødhårede får rødhårede barn");
			if (hm == Haarfarge::Svart && hf == Haarfarge::Svart) KREV(!Lyst(Haar(k.g)), h + ": to med svart hår fikk et lyst barn");
			KREV(Oye(k.g) <= std::max({Oye(m.g), Oye(f.g), Hud(k.g) > 55 ? 3 : 0}), h + ": øynene er mørkere enn hos begge foreldrene"); if (Oye(m.g) < 2 && Oye(f.g) < 2 && lys < 40 && mork < 40) KREV(Oye(k.g) < 2, h + ": to med blå øyne fikk et barn med brune");
			KREV(Krus(k.g) >= std::min(Krus(m.g), Krus(f.g)) - 1 && Krus(k.g) <= std::max(Krus(m.g), Krus(f.g)) + 1, h + ": håret krøller seg feil");
		}
	}
	// søsken kan være ulike, og et trekk kan hoppe over et ledd
	std::set<int> haar, oye; const Utseende a = NyttBarn(K, U("Liv"), U("Omar"), 5), b = NyttBarn(K, U("Freya"), U("Kai"), 9); for (uint32_t i = 0; i < 500; ++i) { const Utseende k = NyttBarn(K, a, b, i); haar.insert(int(Haar(k.g))); oye.insert(Oye(k.g)); }
	KREV(haar.size() >= 3 && oye.size() >= 2, "arv: barnebarna skal kunne være ulike"); KREV(Haar(a.g) != Haarfarge::Rod && haar.count(int(Haarfarge::Blond)), "arv: lyst hår skal kunne hoppe over et ledd");
	// i mange ledd holder huden seg innenfor det slekten startet med
	std::vector<Utseende> l = {U("Freya"), U("Finn"), U("Liv"), U("Erik")}; uint32_t s = 1; for (int ledd = 0; ledd < 60; ++ledd) { std::vector<Utseende> n; for (int i = 0; i < 4; ++i) n.push_back(NyttBarn(K, l[size_t(i)], l[size_t((i + 1) % 4)], s += 101)); l = n; for (const Utseende& u : l) { KREV(Hud(u.g) < 34, "slekt: lyse foreldre skal ikke få mørke etterkommere"); KREV(int(Haar(u.g)) >= int(Haarfarge::Rod), "slekt: lyst hår ble mørkt"); KREV(Oye(u.g) <= 2, "slekt: lyse øyne ble brune"); } }
}

static void Klaer(const Lager& L)
{
	std::set<std::string> navn, uvanlig; std::map<int, std::set<std::string>> jobb; long long flate = 0, bilder = 0;
	const auto Prov = [&](const Utseende& u, const Kledning& k, bool tegn) { const Drakt d = Kle(K, u, k); KREV(d == Kle(K, u, k), "klær: samme person skal være kledd likt"); for (int s = 0; s < STILLINGER; ++s) { for (const std::string& n : L.Lag(d, Stilling(s))) { if (!L.Har(n) && uvanlig.insert(n).second) KREV(false, "klær: mangler laget " + n); navn.insert(n); } if (tegn) { const Bilde b = L.Tegn(d, Stilling(s)); KREV(b.b > 20 && b.b <= 76 && b.h > 30 && b.h <= 76 && b.rgba.size() == size_t(b.b * b.h * 4) && b.fotx > 0 && b.fotx < b.b, "bilde: feil størrelse"); flate += (b.b + 2) * (b.h + 2); ++bilder; } } return d; };
	for (const familie::Voksen& v : familie::Voksne()) for (int f = 0; f < person::FAG; ++f) for (bool vinter : {false, true}) Prov(U(v.navn), {v.kvinne, false, v.gammel, f, vinter}, f < 2);
	for (uint32_t i = 0; i < 4000; ++i) { const Utseende u = Fremmed(K, i * 31u); for (bool kv : {false, true}) for (bool vinter : {false, true}) { Prov(u, {kv, true, false, 0, vinter}, i % 40 == 0); Prov(u, {kv, false, i % 5 == 0, int(i % uint32_t(person::FAG)), vinter}, i % 40 == 0); } }
	KREV(navn.size() > 480, "klær: for få lag er i bruk, " + std::to_string(navn.size()));
	const auto Finnes = [](const std::vector<Plagg>& l, const char* n) { for (const Plagg& p : l) if (p.navn == n) return true; return false; };
	for (uint32_t i = 0; i < 300; ++i)
	{
		const Utseende u = Fremmed(K, i); const Drakt fri = Kle(K, u, {i % 2 == 0}), v = Kle(K, u, {i % 2 == 0, false, false, 0, true}), barn = Kle(K, u, {i % 2 == 0, true}), g = Kle(K, u, {i % 2 == 0, false, true});
		KREV(Finnes(v.liv, "kaape") && v.hansker >= 0 && !v.hatt.empty() && !v.hals.empty(), "vinter: noen mangler varme klær"); KREV(!Finnes(fri.liv, "kaape"), "sommer: noen går i kåpe");
		KREV(barn.hud == fri.hud && barn.haar == fri.haar && barn.iris == fri.iris, "oppvekst: barnet blir en annen når det vokser opp"); KREV(barn.ansikt == fri.ansikt && barn.nese == fri.nese && barn.oye == fri.oye && barn.munn == fri.munn && g.nese == fri.nese, "oppvekst: ansiktet blir et annet"); KREV(barn.skjegg.empty() && barn.kropp == 'c' && barn.rygg.empty(), "barn: feil klær"); KREV(g.haar == Haarfarge::Hvit && g.gammel, "gammel: håret blir hvitt"); if (i % 2 == 0) KREV(fri.skjegg.empty(), "skjegg på en kvinne");
		for (int f = 1; f < person::FAG; ++f) { const Drakt a = Kle(K, u, {i % 2 == 0, false, false, f, false}); KREV(!(a == fri), "jobb: ser lik ut som uten jobb"); KREV(a.haar == fri.haar && a.farge[int(Plass::Topp)] == fri.farge[int(Plass::Topp)], "jobb: de egne klærne skal være de samme"); KREV(Kle(K, u, {i % 2 == 0, true, false, f, false}) == barn, "barn: skal ikke ha arbeidstøy"); if (!i) { std::string n = a.hatt + "|"; for (const Plagg& p : a.liv) if (p.ekstra || p.navn == "verktoy" || p.navn == "baerer") n += p.navn; KREV(jobb[0].insert(n + std::to_string(a.kappe) + std::to_string(a.farge[int(Plass::Ekstra)])).second, std::string("jobb: ser lik ut som en annen, ") + person::Fagnavn(person::Fag(f))); } }
	}
	std::set<std::string> like; for (uint32_t i = 0; i < 1000; ++i) like.insert(Kle(K, Fremmed(K, i), {i % 2 == 0}).Nokkel()); KREV(like.size() > 990, "klær: for mange ser like ut"); like.clear(); for (const familie::Voksen& v : familie::Voksne()) like.insert(Kle(K, U(v.navn), {v.kvinne, false, v.gammel}).Nokkel()); KREV(like.size() == 24, "de 24 skal være ulike");
	const auto t1 = std::chrono::steady_clock::now(); int n = 0; for (uint32_t i = 0; i < 100; ++i) for (int s = 0; s < STILLINGER; ++s) n += L.Tegn(Kle(K, Fremmed(K, i), {i % 2 == 0}), Stilling(s)).b > 0;
	const double per = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t1).count() / n; const double snitt = double(flate) / double(bilder);
	std::cout << navn.size() << " lag i bruk. Et bilde tar " << int(per) << " mikrosekunder og " << int(snitt) << " piksler. 100 folk i alle stillinger: " << int(snitt * 100 * STILLINGER / 2048 * 1.08) << " rader på arket\n";
}

// Reglene for hva som passer sammen
static void Passer(const std::string& tekst)
{
	std::map<std::string, std::set<std::string>> stil; int fargerike = 0; const int N = 6000;
	const auto Leke = [](const std::string& p) { return p == "dukke" || p == "bamse" || p == "tresverd" || p == "vindmolle"; };
	const auto Slitsom = [](Monster m) { return m != Monster::Ingen && m != Monster::Strikk; };
	for (int i = 0; i < N; ++i)
	{
		const Utseende u = Fremmed(K, uint32_t(i) * 97u + 5u); const bool barn = i % 3 == 0, kv = i % 2 == 0; const Drakt d = Kle(K, u, {kv, barn, !barn && i % 7 == 0}); const auto F = [&](Plass p) { return d.farge[int(p)]; };
		const bool skjort = d.bein == "kort" || d.bein == "lang", over = !d.liv.empty() && [&] { for (const Plagg& p : d.liv) for (const katalog::Over& o : K.over) if (p.navn == o.lag) return true; return false; }();
		const int blikk = (Slitsom(d.monster) ? 1 : 0) + int(d.hals.size()) + (d.hatt.empty() ? 0 : 1) + (F(Plass::Sko) == Rod) + int(std::count_if(d.pynt.begin(), d.pynt.end(), Leke)) + int(std::count(d.pynt.begin(), d.pynt.end(), "blomst") + std::count(d.pynt.begin(), d.pynt.end(), "sloyfe")); KREV(blikk <= katalog::BLIKK, "passer: for mye på én gang"); fargerike += blikk > 0;
		if (!skjort && !over) KREV(F(Plass::Topp) != F(Plass::Bunn), "passer: genser og bukse i samme farge"); if (d.monsterBunn != Monster::Ingen) KREV(d.monsterBunn == d.monster, "passer: to ulike mønstre"); KREV(d.hals.size() <= 1, "passer: to skjerf"); if (d.monster != Monster::Ingen) KREV(F(Plass::Pynt) != F(Plass::Topp), "passer: mønsteret synes ikke");
		if (!barn) KREV(std::none_of(d.pynt.begin(), d.pynt.end(), Leke), "passer: en voksen med leke"); if (LangtSkjegg(d.skjegg)) KREV(d.hals.empty(), "passer: skjerf over langt skjegg"); if (!d.hatt.empty()) KREV(!std::count(d.pynt.begin(), d.pynt.end(), "blomst"), "passer: blomst og hatt"); KREV(std::count(d.pynt.begin(), d.pynt.end(), "brille") + std::count(d.pynt.begin(), d.pynt.end(), "brille_gull") <= 1, "passer: to briller");
		if (d.liv.size()) for (const Plagg& p : d.liv) if (p.navn == "overall") KREV(d.bein == "bukse" && F(Plass::Lag) == F(Plass::Bunn), "passer: overall uten bukser");
	}
	// farger som skjærer, brunt på brun hud, og hår som stikker ut av hetta eller opp gjennom bremmen
	{ int skjaerer = 0; for (uint32_t i = 0; i < 6000; ++i) { Utseende u = Fremmed(K, i * 7u); u.stil = K.stiler[i % K.stiler.size()].navn; const Drakt d = Kle(K, u, {i % 2 == 0, i % 3 == 0}); const auto F = [&](Plass p) { return d.farge[int(p)]; }; const bool plagg = std::any_of(d.liv.begin(), d.liv.end(), [](const Plagg& p) { return std::any_of(K.over.begin(), K.over.end(), [&](const katalog::Over& o) { return o.lag == p.navn; }); }); skjaerer += K.Skjaerer(F(Plass::Topp), F(Plass::Bunn)) || (plagg && K.Skjaerer(F(Plass::Topp), F(Plass::Lag))); if (d.hud >= 60 && u.farge != Laer && u.farge != Bark) KREV(F(Plass::Topp) != Laer && F(Plass::Topp) != Bark, "passer: brunt tøy på brun hud"); if (d.hatt == "hette") KREV(d.bak.empty(), "hatt: hår gjennom hetta"); if (d.hatt == "straa" || d.hatt == "filt" || d.hatt == "sivhatt") KREV(d.bak != "hale" && d.bak != "hoyhale", "hatt: hestehale gjennom bremmen"); } KREV(skjaerer < 60, "passer: farger som skjærer, " + std::to_string(skjaerer)); KREV(K.Skjaerer(Rod, Rosa) && K.Skjaerer(Rosa, Rod) && !K.Skjaerer(Rod, Marine), "farger: skjærer begge veier"); }
	KREV(fargerike > N / 3 && fargerike < N, "passer: for lite eller for mye å se på"); 
	for (const katalog::Stil& s : K.stiler) for (uint32_t i = 0; i < 400; ++i) { Utseende u = Fremmed(K, i); u.stil = s.navn; const Drakt d = Kle(K, u, {true}); stil[s.navn].insert(std::to_string(int(d.monster)) + d.bein + (d.liv.empty() ? "" : d.liv.back().navn)); } for (const auto& [n, l] : stil) KREV(l.size() >= 10, "stil: for lite utvalg i " + n); KREV(!stil["pen"].count("5bukse"), "stil: islender hører ikke til i den pene");
	// noe nytt i filen skal ikke bytte klær på dem som alt finnes
	{ Katalog n; KREV(n.Les(tekst + "\nfrisyre ny_test hvem=k,m haar=/kort//kort krus=0-3\ntopp ny_test\n"), "katalog: " + n.feil); int byttet = 0; for (uint32_t i = 0; i < 1000; ++i) { const Utseende u = Fremmed(K, i); const Drakt a = Kle(K, u, {i % 2 == 0}), b = Kle(n, u, {i % 2 == 0}); byttet += a.foran != b.foran || a.monster != b.monster; } KREV(byttet > 20 && byttet < 300, "katalog: et nytt valg bytter klær på for mange, " + std::to_string(byttet)); }
	for (const char* t : {"tull x", "topp", "topp y rar=1", "topp y monster=tull", "topp y stil=finnesikke", "farge bla til=bla", "sko y farge=bl", "topp y vekt=0", "tekst hjem", "ting y plass=foten", "frisyre y haar=a/b", "rolle y farge=tull", "rolle y stil=finnesikke", "stil y bare=2"}) { Katalog n; KREV(!n.Les(tekst + "\n" + t + "\n") && !n.feil.empty() && n.topper.empty(), std::string("katalog: godtok «") + t + "»"); }
	{ Katalog n; std::string r; for (char c : tekst) if (c != '\r') { if (c == '\n') r += '\r'; r += c; } KREV(n.Les(r), "katalog: tåler ikke linjeskift fra Windows"); KREV(!n.Les(""), "katalog: godtok en tom fil"); }
	// ansiktet arves helt: hver del kommer fra noen i slekten, og besteforeldrenes kan komme tilbake
	int tilbake = 0; for (uint32_t i = 0; i < 3000; ++i) { const Utseende a = Fremmed(K, i), b = Fremmed(K, i + 9000), c = NyttBarn(K, a, b, i * 3), d = NyttBarn(K, c, Fremmed(K, i + 20000), i * 5); for (int j = 0; j < ANSIKT; ++j) { const auto Fra = [&](const Utseende& u, int n) { return u.g.ansikt[j][0] == n || u.g.ansikt[j][1] == n; }; KREV((Fra(a, c.g.ansikt[j][0]) && Fra(b, c.g.ansikt[j][1])) || (Fra(b, c.g.ansikt[j][0]) && Fra(a, c.g.ansikt[j][1])), "ansikt: noe kom utenfra"); tilbake += d.g.ansikt[j][0] != c.g.ansikt[j][0] && d.g.ansikt[j][0] == c.g.ansikt[j][1]; } }
	KREV(tilbake > 100, "ansikt: ingenting hopper over et ledd"); std::set<std::string> fjes; for (uint32_t i = 0; i < 1000; ++i) { const Drakt d = Kle(K, Fremmed(K, i), {true}); std::string s; for (int n : {d.ansikt, d.oye, d.bryn, d.nese, d.munn}) s += char('0' + n); fjes.insert(s); } KREV(fjes.size() > 500, "ansikt: for få ulike, " + std::to_string(fjes.size()));
}

// Roller: krigere, doktor, fest og sorg. Og draktene fra hvert landskap
static void Roller(const Lager& L)
{
	std::set<std::string> roller, savnet; for (const katalog::Yrke& y : K.roller) roller.insert(y.navn); for (const char* n : {"doktor", "laerer", "skredder", "garver", "barber", "bud", "handler", "kriger", "bueskytter", "roever", "hovding", "sorg", "bryllup", "fest"}) KREV(roller.count(n), std::string("rolle: mangler ") + n);
	const auto Lagene = [&](const Drakt& d, const std::string& hva) { for (int s = 0; s < STILLINGER; ++s) for (const std::string& n : L.Lag(d, Stilling(s))) if (!L.Har(n) && savnet.insert(n).second) KREV(false, hva + ": mangler laget " + n); };
	for (const std::string& r : roller)
	{
		std::set<std::string> ulike;
		for (uint32_t i = 0; i < 400; ++i) for (bool vinter : {false, true})
		{
			const Utseende u = Fremmed(K, i * 13u); const bool kv = i % 2 == 0; const Drakt fri = Kle(K, u, {kv, false, false, 0, vinter}), d = Kle(K, u, {kv, false, false, 1, vinter, r, int(Lilla)}); Lagene(d, r); Lagene(Kle(K, u, {kv, true, false, 0, vinter, r, int(Lilla)}), r + ", barn"); ulike.insert(d.hatt + d.rygg + (d.liv.empty() ? "" : d.liv.back().navn));
			KREV(!(d == fri) || vinter, r + ": ser ut som ellers"); KREV(d.hud == fri.hud && d.haar == fri.haar && d.nese == fri.nese, r + ": blir en annen"); KREV(d == Kle(K, u, {kv, false, false, 9, vinter, r, int(Lilla)}), r + ": rollen går foran faget"); KREV(Kle(K, u, {kv, false, false, 0, vinter, "finnesikke"}) == fri, "rolle: en ukjent rolle skal ikke bety noe");
		}
		if (r == "kriger") KREV(ulike.size() >= 4, "kriger: alle er like");
	}
	int merket = 0; for (uint32_t i = 0; i < 300; ++i) { const Drakt d = Kle(K, Fremmed(K, i), {i % 2 == 0, false, false, 0, false, "kriger", int(Lilla)}); merket += d.farge[int(Plass::Ekstra)] == Lilla || d.farge[int(Plass::Hatt)] == Lilla; } KREV(merket > 200, "kriger: bærer ikke fargen til byen");
	for (const katalog::Stil& s : K.stiler) if (s.bare)
	{
		KREV(!s.biom.empty(), s.navn + ": hører ikke til noe sted"); std::set<std::string> ulike; int egne = 0; std::set<std::string> hatter; for (const katalog::Ting& t : K.ting) if (std::count(t.stil.begin(), t.stil.end(), s.navn)) hatter.insert(t.lag);
		for (uint32_t i = 0; i < 600; ++i) { Utseende u = Fremmed(K, i); KREV(!K.FinnStil(u.stil), "stil: skal ikke være valgt her"); u.stil = s.navn; const bool kv = i % 2 == 0, barn = i % 3 == 0; const Drakt d = Kle(K, u, {kv, barn, !barn && i % 7 == 0}); Lagene(d, s.navn); ulike.insert(d.Nokkel()); bool egen = hatter.count(d.hatt) != 0; for (const std::string& h : d.hals) egen |= hatter.count(h) != 0; for (const Plagg& p : d.liv) for (const katalog::Over& o : K.over) egen |= p.navn == o.lag && std::count(o.stil.begin(), o.stil.end(), s.navn); egne += egen; }
		KREV(ulike.size() > 590 && egne > 240, s.navn + ": synes for lite, " + std::to_string(egne));
	}
	// skallet kommer med alderen, og aldri før
	int skallet = 0; for (uint32_t i = 0; i < 1000; ++i) { const Utseende u = Fremmed(K, i); const auto Tynt = [&](bool gammel) { const std::string f = Kle(K, u, {false, false, gammel}).foran; return f == "tynt" || f == "krans"; }; KREV(!Tynt(false), "frisyre: skallet for tidlig"); skallet += Tynt(true); } KREV(skallet > 150 && skallet < 800, "frisyre: feil antall skallede gamle, " + std::to_string(skallet));
}

static void Lagring(const std::vector<uint8_t>& fil)
{
	for (uint32_t i = 0; i < 300; ++i) { const Utseende u = i < 24 ? U(familie::Voksne()[i].navn) : NyttBarn(K, Fremmed(K, i), Fremmed(K, i + 9), i); std::stringstream s; Skriv(s, u); Utseende v; KREV(Les(s, v) && u == v, "lagring: ble ikke likt"); }
	std::stringstream ok; Skriv(ok, Fremmed(K, 3)); const std::string hel = ok.str(); std::vector<std::string> galt = {"", "1 2 3", "101" + hel.substr(hel.find(' ')), "-1" + hel.substr(hel.find(' ')), hel.substr(0, hel.size() / 2), "x" + hel};
	for (const std::string& t : galt) { std::stringstream i(t); Utseende v = Fremmed(K, 3); const Utseende w = v; KREV(!Les(i, v) && v == w, "lagring: godtok noe ugyldig"); }
	// en stil som er tatt ut av filen, gir en annen stil og ikke et krasj
	{ Utseende u = Fremmed(K, 8); u.stil = "borte"; u.g.ansikt[0][0] = 900; KREV(!Kle(K, u, {true}).foran.empty(), "katalog: tåler ikke at en stil er borte"); }
	Lager L; for (size_t n : {size_t(0), size_t(5), size_t(500), fil.size() / 2, fil.size() - 1}) KREV(!L.Les(fil.data(), n), "deler: en avkuttet fil skal avvises");
	// gamle bygder: barna beholder farge fra figuren, og de 24 er seg selv
	KREV(Haar(FraFigur(K, "barn1", "Pip").g) == Haarfarge::Blond && Hud(FraFigur(K, "barn3", "Odd").g) == 100, "gammelt barn: skal ligne på figuren"); KREV(U("Bo").fast == "bo" && FraFigur(K, "bo", "Pip").fast.empty() && Haar(FraFigur(K, "bo", "Pip").g) == Haarfarge::Rod, "gammel voksen: skal ligne på figuren");
	KREV(FraEndelse("") == Stilling::Vanlig && FraEndelse("_t") == Stilling::Doser && FraEndelse("_x") == Stilling::Skvett, "stilling: endelsene er feil");
}

static void Alder(const Lager& L)
{
	// alder: samme trekk hele livet, og bare lengden, håret og rynkene endrer seg
	for (uint32_t i = 0; i < 300; ++i)
	{
		const Utseende u = Fremmed(K, i * 13u); const bool kv = i % 2; int hoyde = 0, graa = 0; Drakt for_;
		for (int alder : {0, 4, 8}) { Kledning q{kv, true}; q.alder = alder; const Drakt d = Kle(K, u, q); const Bilde b = L.Tegn(d, Stilling::Vanlig); KREV(b.h > hoyde, "alder: barnet vokser ikke"); hoyde = b.h; KREV(b.foty <= 73 && int(b.rgba.size()) == b.b * b.h * 4, "alder: feil størrelse"); if (alder) KREV(d.ansikt == for_.ansikt && d.oye == for_.oye && d.haar == for_.haar && d.foran == for_.foran && d.hud == for_.hud, "alder: barnet fikk andre trekk"); for_ = d; }
		{ Kledning q{kv, true}; q.alder = gard::familie::NESTEN_VOKSEN - 1; const Bilde stor = L.Tegn(Kle(K, u, q), Stilling::Vanlig); q.alder = gard::familie::NESTEN_VOKSEN; const Drakt d = Kle(K, u, q); const Bilde ung = L.Tegn(d, Stilling::Vanlig); Kledning v{kv}; v.alder = gard::familie::VOKSEN_ALDER; const Drakt e = Kle(K, u, v); const Bilde stort = L.Tegn(e, Stilling::Vanlig);
			KREV(ung.foty > stor.foty - 3 && ung.h < stort.h && ung.foty < stort.foty && int(ung.rgba.size()) == ung.b * ung.h * 4, "ung: feil høyde"); KREV(d.skjegg.empty() && d.kropp != 'c' && !d.gammel && !d.graa && d.oye == e.oye && d.nese == e.nese && d.haar == e.haar && d.bak == e.bak && d.farge[int(Plass::Topp)] == e.farge[int(Plass::Topp)] && !(d == e), "ung: skal ligne seg selv som voksen"); }
		for (int alder = gard::familie::VOKSEN_ALDER; alder < 100; alder += 4) { Kledning q{kv}; q.alder = alder; const Drakt d = Kle(K, u, q); const int g = d.gammel ? 100 : d.graa; KREV(g >= graa && (alder >= 44 || !g) && (alder < gard::familie::ALDER_GAMMEL) == !d.gammel, "alder: feil hårfarge"); graa = g; if (alder > gard::familie::VOKSEN_ALDER) KREV(d.nese == for_.nese && d.munn == for_.munn && d.iris == for_.iris && d.farge[int(Plass::Topp)] == for_.farge[int(Plass::Topp)], "alder: den voksne ble en annen"); for_ = d; }
	}
}

int main()
{
	std::ifstream f("Content/Bilder/deler.bin", std::ios::binary); const std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {}); Lager L; if (!L.Les(d.data(), d.size())) { std::cout << "FEIL: kan ikke lese Content/Bilder/deler.bin\n"; return 1; }
	{ std::ifstream t("Content/Bilder/folk.txt", std::ios::binary); const std::string tekst((std::istreambuf_iterator<char>(t)), {}); if (!K.Les(tekst)) { std::cout << "FEIL: " << K.feil << "\n"; return 1; } Passer(tekst); }
	Arv(); Alder(L); Klaer(L); Roller(L); Lagring(d); std::cout << (feil ? "FEIL: " + std::to_string(feil) : std::string("UTSEENDE OK")) << "\n"; return feil != 0;
}
