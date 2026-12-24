// Prøver at hele mennesker, familier, startfolk og innbyggere i andre byer blir like hver gang, henger sammen og er ulike nok. Kjør fra roten av repoet, for den leser Content/Bilder/folk.txt
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include "../Source/Gardsspill/Kjerne/Folkelag.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
using namespace gard::folkelag; using gard::Biom; using gard::ALLE_BIOMER; namespace person = gard::person; namespace utseende = gard::utseende; namespace familie = gard::familie;

static int feil = 0; static Katalog K;
#define KREV(ok, hva) do { if (!(ok) && ++feil <= 20) std::cout << "FEIL: " << (hva) << "\n"; } while (0)

// Det som alltid skal gjelde
static void Hel(const Menneske& m, const std::string& hvor)
{
	const person::Person& p = m.person; int trekk = 0; for (int t : p.trekk) trekk += t != 0; const std::string h = hvor + ", " + m.navn + ": ";
	KREV(!m.navn.empty() && m.navn.find(' ') == std::string::npos, h + "navnet kan ikke lagres"); KREV(trekk >= person::TREKK_MIN && trekk <= person::TREKK_MAKS + 1, h + "feil antall trekk"); KREV(p.liker[0] && p.misliker && p.liker[0] != p.misliker, h + "mangler smak");
	KREV(m.Barn() == (m.yrke == Fag::Ingen), h + "yrke og alder henger ikke sammen"); for (int f = 1; f < person::FAG; ++f) { KREV(p.ferdighet[f] >= 0 && p.ferdighet[f] <= FAGLART && p.topp[f] == p.ferdighet[f], h + "ferdighet utenfor grensene"); if (!m.Barn()) KREV(p.ferdighet[f] <= p.ferdighet[int(m.yrke)], h + "kan noe annet bedre enn yrket"); } if (!m.Barn()) KREV(int(m.yrke) != p.misliker, h + "misliker yrket sitt");
	KREV(K.FinnStil(m.utseende.stil), h + "ukjent stil"); KREV(m.bakgrunn.size() > 15 && m.bakgrunn.size() < 200 && m.bakgrunn.back() == '.', h + "bakgrunnen er feil"); KREV(p.kjente.empty() && p.helse == 100, h + "er ikke ny");
	std::stringstream s; person::Skriv(s, p); utseende::Skriv(s, m.utseende); person::Person q; utseende::Utseende u; KREV(person::Les(s, q) && utseende::Les(s, u) && q == p && u == m.utseende, h + "lagres ikke riktig");
	const auto d = utseende::Kle(K, m.utseende, Klaer(m, m.yrke, false)); KREV((d.kropp == 'c') == (m.alder < gard::familie::NESTEN_VOKSEN) && d.gammel == m.Gammel(), h + "kledd feil for alderen");
}

static void Byer()
{
	std::map<std::string, int> opphav; double inne = 0, ute = 0; int par = 0;
	for (uint32_t b = 0; b < 40; ++b)
	{
		const Hjem by{b * 7919u + 1u, Biom(b % uint32_t(ALLE_BIOMER))}, annen{b * 104729u + 77u, by.biom}; std::set<std::string> navn; std::vector<Menneske> l; int natt = 0;
		for (int nr = 0; nr < 60; ++nr)
		{
			const Menneske m = Innbygger(K, by, nr, 30); Hel(m, "by"); KREV(m == Innbygger(K, by, nr, 30), "by: samme nummer skal gi samme person"); KREV(navn.insert(m.navn + (m.kvinne ? "k" : "m")).second, "by: to heter " + m.navn); l.push_back(m); natt += m.person.trekk[0];
			// hele livet
			int forr = 0; for (int alder : {0, 12, VOKSEN - 1, VOKSEN, 32, 52, GAMMEL - 1, GAMMEL, 122}) { const Menneske n = Innbygger(K, by, nr, alder); KREV(n.navn == m.navn && n.kvinne == m.kvinne && n.utseende == m.utseende && std::equal(n.person.trekk, n.person.trekk + person::AKSER, m.person.trekk), "liv: blir en annen med årene"); if (alder >= VOKSEN) { KREV(n.yrke == m.yrke, "liv: bytter yrke"); const int kan = n.person.ferdighet[int(n.yrke)]; KREV(kan >= forr && kan > 500, "liv: blir dårligere med årene"); forr = kan; } if (nr < 5) Hel(n, "liv"); }
		}
		// folk fra samme by ligner mer på hverandre enn på andre
		for (int i = 0; i < 59; ++i) { const Menneske x = Innbygger(K, annen, i, 30); inne += std::abs(utseende::Hud(l[size_t(i)].utseende.g) - utseende::Hud(l[size_t(i + 1)].utseende.g)); ute += std::abs(utseende::Hud(l[size_t(i)].utseende.g) - utseende::Hud(x.utseende.g)); ++par; }
		std::set<std::string> likt; for (const Menneske& m : l) likt.insert(utseende::Kle(K, m.utseende, Klaer(m, Fag::Ingen, false)).Nokkel()); KREV(likt.size() >= 59, "by: noen er helt like");
	}
	KREV(inne * 1.25 < ute, "by: folk fra samme sted ligner ikke mer på hverandre"); std::cout << "Forskjell i hudtone: " << inne / par << " i samme by, " << ute / par << " mellom byer\n";
	// bakgrunnen: sted, fag og grunn. Grunnen strider aldri mot personligheten, og teksten er den samme hele livet
	{
		std::set<std::string> alle; size_t lengst = 0; for (int i = 0; i < 2000; ++i)
		{
			const Hjem h{uint32_t(i / 50), Biom(i % ALLE_BIOMER)}; const Menneske a = Innbygger(K, h, i % 50, 30), b = Innbygger(K, h, i % 50, 70); KREV(a.bakgrunn == b.bakgrunn, "bakgrunn: endrer seg med alderen"); KREV(std::count(a.bakgrunn.begin(), a.bakgrunn.end(), '.') == 3, "bakgrunn: skal ha tre setninger: " + a.bakgrunn); alle.insert(a.bakgrunn); lengst = std::max(lengst, a.bakgrunn.size());
			for (const auto& t : K.tekster) if (t.slag == "kom" && a.bakgrunn.find(t.tekst) != std::string::npos) for (const auto& x : t.trekk) KREV(a.person.trekk[int(x.akse)] == x.side, "bakgrunn: grunnen passer ikke");
			const std::string s = Bakgrunn(K, a.person, a.yrke, int(h.biom), false, a.utseende.fro, "Northwick"); KREV(s.find("Northwick") != std::string::npos && s.find('*') == std::string::npos, "bakgrunn: mangler byen");
		}
		std::cout << alle.size() << " ulike bakgrunner av 2000, den lengste er " << lengst << " tegn\n"; KREV(alle.size() > 1500 && lengst < 165, "bakgrunn: for like eller for lange");
	}
	std::set<std::string> sted; for (int b = 0; b < ALLE_BIOMER; ++b) for (int nr = 0; nr < 30; ++nr) { const Menneske m = Innbygger(K, {9, Biom(b)}, nr, 30); sted.insert(m.bakgrunn.substr(0, m.bakgrunn.find('.'))); } KREV(sted.size() >= 25, "bakgrunn: for like fra ulike landskap");
}

static void Familier()
{
	int like = 0, par = 0; std::set<std::string> alle;
	for (uint32_t i = 0; i < 1500; ++i)
	{
		const int voksne = 1 + int(i % 3 != 0), barn = int(i % 5); const Hjem h{i / 4, Biom(i % uint32_t(ALLE_BIOMER))}; const Navneliste tatt = {"Maya", "Leo", "Saga"}; const auto l = Husstand(K, i * 31u, h, voksne, barn, tatt); KREV(l == Husstand(K, i * 31u, h, voksne, barn, tatt), "familie: ulik med samme tall"); KREV(int(l.size()) == voksne + barn, "familie: feil antall");
		std::set<std::string> navn(tatt.begin(), tatt.end()); familie::Folkeliste f; for (size_t j = 0; j < l.size(); ++j) { Hel(l[j], "familie"); KREV(navn.insert(l[j].navn).second, "familie: navnet er i bruk"); alle.insert(l[j].navn); familie::Person p; p.id = int(j); p.partner = l[j].partner; p.mor = l[j].mor; p.far = l[j].far; p.alder = l[j].alder; f.push_back(p); }
		if (voksne == 2) KREV(familie::Passer(l[0].kvinne, familie::Legningen(l[0].utseende.fro), l[1].kvinne, familie::Legningen(l[1].utseende.fro)), "familie: de to er ikke glade i hverandre");
		if (voksne == 2) { KREV(l[0].partner == 1 && l[1].partner == 0 && !familie::Slekt(f, 0, 1), "familie: paret henger ikke sammen"); ++par; like += l[0].kvinne == l[1].kvinne; }
		for (size_t j = size_t(voksne); j < l.size(); ++j)
		{
			const Menneske& b = l[j]; const int forelder = std::max(b.mor, b.far); KREV(forelder >= 0 && forelder < voksne && (voksne == 1 || (b.mor >= 0 && b.far >= 0 && b.mor != b.far)), "familie: feil foreldre"); if (forelder < 0) continue; KREV(l[size_t(forelder)].alder - b.alder >= VOKSEN, "familie: forelderen var barn selv"); KREV(b.Barn(), "familie: barnet er voksent"); if (j > size_t(voksne)) KREV(l[j - 1].alder - b.alder >= 2, "familie: søsken er for tett");
			if (voksne == 2) { const auto &x = l[0].utseende.g, &y = l[1].utseende.g; KREV(utseende::Hud(b.utseende.g) >= std::min(utseende::Hud(x), utseende::Hud(y)) - 6 && utseende::Hud(b.utseende.g) <= std::max(utseende::Hud(x), utseende::Hud(y)) + 6, "familie: huden stemmer ikke med foreldrene"); for (int a = 0; a < utseende::ANSIKT; ++a) { const int n = b.utseende.g.ansikt[a][0]; KREV(n == x.ansikt[a][0] || n == x.ansikt[a][1] || n == y.ansikt[a][0] || n == y.ansikt[a][1], "familie: ansiktet kommer fra ingen av dem"); } }
		}
	}
	KREV(like > par / 40 && like < par / 12, "familie: feil andel par av samme kjønn"); KREV(alle.size() > 200, "navn: for få i bruk, " + std::to_string(alle.size()));
}

static void Start()
{
	std::set<std::string> bygder; int flinke = 0;
	for (uint32_t i = 0; i < 400; ++i)
	{
		const auto l = Startfolk(K, i, 4); KREV(l == Startfolk(K, i, 4), "start: ulik med samme tall"); std::set<std::string> navn; std::set<Fag> yrker; int kvinner = 0; std::string alle; for (const Menneske& m : l) { Hel(m, "start"); KREV(navn.insert(m.navn).second, "start: to heter det samme"); yrker.insert(m.yrke); kvinner += m.kvinne; KREV(m.alder >= 20 && m.alder < 32, "start: feil alder"); KREV(int(m.yrke) < person::FAG_START, "start: kan noe som ikke finnes i spillet fra starten"); alle += m.navn; }
		KREV(kvinner == 2, "start: skal være to av hvert kjønn"); flinke += yrker.size() == 4; bygder.insert(alle);
	}
	KREV(flinke > 360, "start: kan for mye av det samme"); KREV(bygder.size() > 395, "start: for like bygder");
	// mange på rad i samme bygd, så navnene tar slutt
	Navneliste tatt; for (uint32_t i = 0; i < 420; ++i) { const Menneske m = Lag(K, i, {3, Biom::Eng}, 24, tatt); KREV(std::find(tatt.begin(), tatt.end(), m.navn) == tatt.end(), "navn: brukt to ganger"); tatt.push_back(m.navn); }
	const auto f = Husstand(K, 5, {1, Biom::Eng}, 2, 0); const Menneske b = Nyfodt(K, f[0], f[1], 9, tatt); KREV(b.alder == 0 && b == Nyfodt(K, f[0], f[1], 9, tatt) && std::find(tatt.begin(), tatt.end(), b.navn) == tatt.end(), "nyfødt: feil"); Hel(b, "nyfødt");
}

// Landskapet og byen synes på klærne, og barna kler seg som noen de ser opp til
static void Klesskikk()
{
	for (int b = 0; b < ALLE_BIOMER; ++b) { int egen = 0, farge = 0, merker[gard::drakt::TOYER] = {}; for (uint32_t i = 0; i < 600; ++i) { const Hjem h{i / 60 + 500, Biom(b)}; const Menneske m = Innbygger(K, h, int(i % 60), 30); const auto* s = K.FinnStil(m.utseende.stil); if (s->bare) { ++egen; KREV(std::find(s->biom.begin(), s->biom.end(), h.biom) != s->biom.end(), "drakt: fra feil landskap"); } const int merke = Merke(K, h); farge += m.utseende.farge == merke; ++merker[merke]; } KREV(egen > 90 && egen < 420, "drakt: feil antall i landskapet, " + std::to_string(egen)); KREV(farge > 150 && farge < 330, "by: feil antall i fargen til byen, " + std::to_string(farge)); KREV(std::count_if(merker, merker + gard::drakt::TOYER, [](int n) { return n > 0; }) >= 3, "by: alle byer har samme farge"); }
	int stil = 0, farge = 0; for (uint32_t i = 0; i < 500; ++i) { Menneske barn = Lag(K, i, {i, Biom::Skog}, 6); const Menneske for_ = barn, voksen = Lag(K, i + 9000, {i + 1, Biom::Kyst}, 30); Likne(K, barn, voksen, i); stil += barn.utseende.stil == voksen.utseende.stil; farge += barn.utseende.farge == voksen.utseende.farge; KREV(barn.utseende.g == for_.utseende.g && barn.utseende.fro == for_.utseende.fro && barn.person == for_.person && barn.navn == for_.navn, "forbilde: bare klærne skal endres"); } KREV(stil == 500 && farge > 320 && farge < 440, "forbilde: ligner for lite eller for mye");
}

// fremmede kjennes på fargen til byen sin, og ingen by har fargen til bygda
static void Fremmede()
{
	for (uint32_t i = 0; i < 200; ++i)
	{
		std::vector<int> tatt; for (int b = 0; b < 12; ++b) { const Hjem h{i * 40 + uint32_t(b), Biom(b % ALLE_BIOMER)}; const int m = Merke(K, h, tatt); KREV(m == Merke(K, h, tatt) && m >= 0 && m < gard::drakt::TOYER, "merke: ikke fast"); KREV(tatt.empty() || m != tatt[0], "merke: samme farge som bygda"); if (b < 8) KREV(std::find(tatt.begin(), tatt.end(), m) == tatt.end(), "merke: to byer har samme farge"); tatt.push_back(m); }
		const Hjem h{i * 40 + 1, Biom(i % ALLE_BIOMER)}; const int m = tatt[1]; const auto Baerer = [&](const gard::drakt::Drakt& d) { for (int f : d.farge) if (f == m) return true; return false; };
		for (int alder : {7, 30, GAMMEL + 8}) for (bool vinter : {false, true})
		{
			const Menneske p = Innbygger(K, h, int(i), alder); const gard::drakt::Drakt r = Reisedrakt(K, p, m, vinter); KREV(!r.hals.empty() && r.farge[int(gard::drakt::Plass::Skjerf)] == m, "reise: mangler skjerfet"); KREV(r == Reisedrakt(K, p, m, vinter), "reise: ikke likt"); KREV(!Reisedrakt(K, p, m, vinter, true).hals.empty(), "flukt: mangler sjal");
			for (int vil = 0; vil < 3; ++vil) for (bool forer : {false, true}) { const gard::drakt::Drakt d = Slagdrakt(K, p, m, vinter, vil, forer); KREV(d.rygg.empty(), "slag: skjold på ryggen"); const bool brynje = std::any_of(d.liv.begin(), d.liv.end(), [](const gard::drakt::Plagg& q) { return q.navn == "laerbrynje" || q.navn == "ringbrynje" || q.navn == "vaapenkjole"; }); KREV(brynje == (alder == 30), "slag: feil klær for alderen"); if (alder == 30) KREV(Baerer(d), "slag: mangler fargen til byen"); }
		}
	}
}

int main()
{
	std::ifstream f("Content/Bilder/folk.txt", std::ios::binary); if (!K.Les(std::string((std::istreambuf_iterator<char>(f)), {}))) { std::cout << "FEIL: " << K.feil << "\n"; return 1; }
	Byer(); Familier(); Start(); Klesskikk(); Fremmede(); std::cout << (feil ? "FEIL: " + std::to_string(feil) : std::string("FOLKELAG OK")) << "\n"; return feil != 0;
}
