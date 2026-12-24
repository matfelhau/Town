// Prøver at bygda bruker folkene som lages av løse deler: de første, de som flytter hit, barna, lagringen og gamle bygder. Kjør fra roten av repoet, for den leser Content/Bilder/folk.txt
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace gard;

static int feil = 0; static std::shared_ptr<const katalog::Katalog> K;
#define KREV(ok, hva) do { if (!(ok) && ++feil <= 20) std::cout << "FEIL: " << (hva) << "\n"; } while (0)

static void Alle(const Bygd& g, const std::string& hvor)
{
	std::set<std::string> navn; for (const Folk& f : g.folk)
	{
		const std::string h = hvor + ", " + f.navn + ": "; KREV(navn.insert(f.navn).second, h + "to heter det samme"); KREV(f.hjem != Folk::UKJENT && K->FinnStil(f.utseende.stil), h + "mangler utseende"); KREV(!f.figur.empty(), h + "mangler figur"); KREV(g.Bakgrunn(f).size() > 10, h + "mangler bakgrunn");
		int trekk = 0; for (int t : f.person.trekk) trekk += t != 0; KREV(trekk >= 2, h + "mangler personlighet"); const auto d = g.Klaer(f); const bool nesten = f.barn && f.alder >= familie::NESTEN_VOKSEN; KREV((d.kropp == 'c') == (f.barn && !nesten) && (!nesten || (d.vekst == 0 && d.skjegg.empty())) && d.gammel == (f.gammel || f.alder >= familie::ALDER_GAMMEL), h + "kledd feil for alderen"); if (g.Tid() == Aarstid::Vinter) KREV(d.erme == 't', h + "fryser");
	}
	const std::string s = g.Lagre(); Bygd n; KREV(n.Last(s) && n.Lagre() == s, hvor + ": lagringen ble ikke lik"); for (size_t i = 0; i < g.folk.size() && i < n.folk.size(); ++i) KREV(n.folk[i].utseende == g.folk[i].utseende && n.folk[i].person == g.folk[i].person, hvor + ": noen ble en annen");
}

// Et par år i en bygd med nok av alt, så det både kommer folk og fødes barn
static Bygd Lev(uint32_t fro, int dager, int& fodt, int& kom, int& voksne)
{
	Bygd g; if (fro % 2) g.NyVerden(fro); else g.NyDal(fro);
	const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); int hus = 0; for (int r = 4; r < 14 && hus < 5; ++r) for (int k = -r; k <= r && hus < 5; k += 6) if (Juks::Sett(g, Slag::Hus, b.x + k, b.y + r) >= 0) ++hus;
	for (int id : g.Alle(Slag::Hus)) KREV(g.ByggUt(id, husbygg::Del::Etasje), "huset skal kunne få en etasje"); Juks::Ferdigstill(g); // plass til tjue
	for (int d = 0; d < dager; ++d)
	{
		for (int id : g.Alle(Slag::Lager)) for (Vare v : {VED, KAAL}) if (const int m = Bygd::Rom() - g.ting.at(id).varer[v]; m > 0) g.GiVarer(id, v, m);
		for (int t = 0; t < DOGN; ++t) g.Tikk(); for (const Hendelse& h : g.hendelser) { fodt += h.slag == Hendelse::Fodt; kom += h.slag == Hendelse::Kom; voksne += h.slag == Hendelse::Voksen; if (h.slag == Hendelse::Fodt || h.slag == Hendelse::Kom) KREV(g.Finn(h.folk) && g.Finn(h.folk)->navn == h.navn, "beskjed: feil navn"); } g.hendelser.clear();
	}
	return g;
}

int main()
{
	std::ifstream f("Content/Bilder/folk.txt", std::ios::binary); auto k = std::make_shared<katalog::Katalog>(); if (!k->Les(std::string((std::istreambuf_iterator<char>(f)), {}))) { std::cout << "FEIL: " << k->feil << "\n"; return 1; } K = k;
	Bygd gammel; gammel.NyDal(4); KREV(gammel.Finn(gammel.folk[0].id)->navn == "Ida" && gammel.Bakgrunn(gammel.folk[0]).empty(), "uten deler: de fire skal være som før");
	const int barn = Juks::NyttBarn(gammel, gammel.folk[0].id, 0, 0); { Folk &a = gammel.folk[0], &b = gammel.folk[1]; Folk& c = *gammel.Finn(barn); a.partner = b.id; b.partner = a.id; c.far = b.id; } const std::string for_ = gammel.Lagre();

	Bygd::Deler = K; std::set<std::string> navn;
	for (uint32_t i = 0; i < 40; ++i)
	{
		Bygd g, h; g.NyDal(i); h.NyDal(i); KREV(g.Lagre() == h.Lagre(), "start: samme tall skal gi samme bygd"); Alle(g, "start"); KREV(g.folk.size() == 4, "start: skal være fire"); int kvinner = 0, baerer = 0; for (const Folk& p : g.folk) { navn.insert(p.navn); kvinner += p.kvinne; baerer += p.plass == 10; KREV(p.evne[int(p.yrke)] >= 150 && !p.barn && !p.gammel, "start: skal være flinke voksne"); } KREV(kvinner == 2 && baerer == 1, "start: feil blanding");
	}
	KREV(navn.size() > 80, "start: for få ulike folk");

	// en gammel bygd: de fire er seg selv, og barnet ligner på foreldrene
	{
		Bygd g; KREV(g.Last(for_), "gammel: kan ikke lastes"); Alle(g, "gammel"); KREV(g.folk[0].utseende.fast == "ida" && g.folk[1].utseende.fast == "bo" && g.folk[0].evne[int(Jobb::Bygg)] == 130 && g.folk[0].navn == "Ida", "gammel: Ida er ikke seg selv");
		const Folk &b = *g.Finn(barn), &m = g.folk[0], &q = g.folk[1]; const int l = utseende::Hud(q.utseende.g), n = utseende::Hud(m.utseende.g), v = utseende::Hud(b.utseende.g); KREV(v > l + 10 && v < n - 10, "gammel: barnet ligner ikke på foreldrene"); KREV(b.navn == gammel.Finn(barn)->navn && b.utseende.fast.empty(), "gammel: barnet ble en annen"); Bygd o; KREV(o.Last(for_) && o.Lagre() == g.Lagre(), "gammel: blir ikke lik hver gang");
	}
	// Ida og Ned, som begge er mørkhårede, og et rødhåret barn fra det gamle spillet: barna de har, og de som fødes etterpå, ser ut som barna deres. Figuren sier ingenting om det
	{
		Bygd::Deler.reset(); Bygd g; g.NyDal(4); Folk *a = nullptr, *b = nullptr; for (Folk& f : g.folk) { if (f.navn == "Ida") a = &f; if (f.navn == "Ned") b = &f; } const int ida = a->id, ned = b->id; a->partner = ned; b->partner = ida; std::vector<int> l; for (int i = 0; i < 24; ++i) l.push_back(Juks::NyttBarn(g, ida, 21, 17));
		Bygd to = g; for (int i = 0; i < 24; ++i) { g.Finn(l[size_t(i)])->figur = "barn" + std::to_string(i % 6); to.Finn(l[size_t(i)])->figur = "barn" + std::to_string((i + 1) % 6); } const std::string s = g.Lagre(), s2 = to.Lagre();
		Bygd::Deler = K; Bygd n, m; KREV(n.Last(s) && m.Last(s2), "arv: kan ikke lastes"); for (int i = 0; i < 24; ++i) { const int ny = Juks::NyttBarn(n, ida, 21, 17); KREV(ny >= 0, "arv: ingen ble født"); l.push_back(ny); }
		const auto& mor = n.Finn(ida)->utseende.g; const auto& far = n.Finn(ned)->utseende.g; const int lys = std::min(utseende::Hud(mor), utseende::Hud(far)), mork = std::max(utseende::Hud(mor), utseende::Hud(far)); KREV(n.Finn(ida)->utseende.fast == "ida" && n.Finn(ned)->utseende.fast == "ned", "arv: de voksne skal være seg selv");
		for (size_t i = 0; i < l.size(); ++i) if (const Folk* k = n.Finn(l[i])) { const auto& q = k->utseende.g; const auto h = utseende::Haar(q); KREV(h == drakt::Haarfarge::Svart || h == drakt::Haarfarge::Morkebrun || h == drakt::Haarfarge::Brun, "arv: håret kommer ikke fra Ida eller Ned"); KREV(utseende::Hud(q) > lys + 10 && utseende::Hud(q) < mork - 10, "arv: huden er ikke mellom foreldrenes"); KREV(utseende::Oye(q) >= std::min(utseende::Oye(mor), utseende::Oye(far)), "arv: øynene er lysere enn hos begge"); if (i < 24) KREV(q == m.Finn(l[i])->utseende.g, "arv: den gamle figuren bestemte noe"); }
	}
	// folk med en gammel figur og et annet navn: den første får figuren sin, de neste ligner, og barn ligner på figuren så langt foreldrene tillater
	{
		Bygd::Deler.reset(); Bygd g; g.NyDal(4); const int m = g.folk[0].id, q = g.folk[1].id; std::vector<int> l; for (int i = 0; i < 24; ++i) { const int id = i < 12 ? Juks::NyVoksen(g, false, false, 21, 17) : Juks::NyttBarn(g, m, 21, 17); Folk& p = *g.Finn(id); p.navn = "Ukjent" + std::to_string(i); p.kvinne = false; p.figur = i < 12 ? i % 2 ? "nils" : "omar" : i % 2 ? "barn0" : "barn1"; if (i >= 12) p.far = q; if (i >= 18) { p.barn = false; p.figur = i % 2 ? "finn" : "sam"; } l.push_back(id); }
		const std::string s = g.Lagre(); Bygd::Deler = K; Bygd n, o; KREV(n.Last(s) && o.Last(s) && n.Lagre() == o.Lagre(), "gjenkjenne: ikke likt hver gang"); int farge = 0, faste = 0, lyse = 0, morke = 0;
		for (int i = 0; i < 24; ++i) { const Folk& p = *n.Finn(l[size_t(i)]); const katalog::Fast* f = i < 12 || i >= 18 ? K->FinnFast(p.figur) : K->FinnBarn(p.figur); farge += p.utseende.farge == f->farge; faste += !p.utseende.fast.empty(); if (i < 12) KREV(utseende::Haar(p.utseende.g) == (i % 2 ? drakt::Haarfarge::Rod : drakt::Haarfarge::Svart), "gjenkjenne: feil hårfarge"); else (i % 2 == (i < 18) ? morke : lyse) += utseende::Hud(p.utseende.g); }
		KREV(farge == 24 && faste == 2, "gjenkjenne: feil farger, eller flere med samme figur"); KREV(morke >= lyse, "gjenkjenne: barna ligner ikke på figuren");
	}
	// en ødelagt lagring skal avvises, ikke krasje
	{ Bygd g; g.NyDal(3); const std::string s = g.Lagre(); const std::string stil = " " + g.folk[0].utseende.stil + " "; std::string t = s; t.replace(t.rfind(stil), stil.size(), " "); const std::string var = g.Lagre(); KREV(!g.Last(t) && g.Lagre() == var, "lagring: godtok en ødelagt"); }

	int fodt = 0, kom = 0, voksne = 0;
	for (uint32_t i = 0; i < 6; ++i)
	{
		const Bygd g = Lev(i, 50, fodt, kom, voksne); Alle(g, "etter fire år");
		for (const Folk& b : g.folk) if (b.mor >= 0) { KREV(b.hjem == folkelag::HER, "barn: født her"); Bygd c = g; const Folk *m = c.Finn(b.mor), *q = c.Finn(b.far); if (m && q) { const int x = utseende::Hud(m->utseende.g), y = utseende::Hud(q->utseende.g), z = utseende::Hud(b.utseende.g); KREV(z >= std::min(x, y) - 4 && z <= std::max(x, y) + 4, "barn: huden stemmer ikke med foreldrene"); } }
		Bygd a = g, b; KREV(b.Last(a.Lagre()), "videre: kan ikke lastes"); for (int t = 0; t < 2 * DOGN; ++t) { a.Tikk(); b.Tikk(); } KREV(a.Lagre() == b.Lagre(), "videre: går annerledes etter lasting");
	}
	std::cout << fodt << " født, " << kom << " flyttet hit, " << voksne << " ble voksne\n"; KREV(fodt > 5 && kom > 10 && voksne > 0, "liv: det skjer for lite");
	{ Bygd g; g.NyDal(1); for (int i = 0; i < 60; ++i) Juks::NyVoksen(g, i % 2 == 0, i % 5 == 0, 21, 17); for (int i = 0; i < 8; ++i) Juks::NyttBarn(g, i % 2 ? g.folk[size_t(i)].id : -1, 21, 17); KREV(g.folk.size() == 72, "juks: kom ikke alle"); Alle(g, "juks"); }
	// den som er død, skal være alene om navnet sitt så lenge det finnes andre navn, både blant dem som flytter hit og dem som fødes
	{
		int like = 0, nye = 0, tall = 0; for (uint32_t fro = 1; fro <= 20; ++fro)
		{
			Bygd g; g.NyVerden(fro); std::set<std::string> doede; for (int i = 0; i < 30; ++i) { const int id = i % 3 ? Juks::Innflytter(g) : Juks::NyttBarn(g, -1, 21, 17); if (id < 0) continue; livslop::Grav q; q.hvem.id = id; q.hvem.navn = g.Finn(id)->navn; doede.insert(q.hvem.navn); (i % 5 ? g.graver : g.savnede).push_back(q); g.folk.pop_back(); }
			for (int i = 0; i < 30; ++i) { const int id = i % 3 ? Juks::Innflytter(g) : Juks::NyttBarn(g, -1, 21, 17); if (id < 0) continue; const std::string& n = g.Finn(id)->navn; ++nye; like += doede.count(n) > 0; tall += n.back() >= '0' && n.back() <= '9'; }
		}
		std::cout << like << " av " << nye << " nye fikk navnet til en som er død\n"; KREV(nye > 400 && like == 0 && tall == 0, "navn: en ny fikk navnet til en som er død");
	}
	// legning: ikke noe nytt felt i lagringen, gamle par består, og den som er alene, får oftere noen å bli glad i
	{
		Bygd g; g.NyVerden(3); Folk &a = g.folk[0], *b = nullptr; for (Folk& f : g.folk) if (f.id != a.id && f.kvinne == a.kvinne) b = &f; KREV(b, "legning: fant ikke to av samme kjønn"); uint32_t fro = 1; while (familie::Legningen(fro) != familie::Legning::Andre) ++fro;
		a.utseende.fro = b->utseende.fro = fro; KREV(!g.KanBliPar(a.id, b->id), "legning: skulle ikke kunne bli par"); a.partner = b->id; b->partner = a.id; const int ai = a.id, bi = b->id; Bygd n; const std::string s = g.Lagre(); KREV(n.Last(s) && n.Lagre() == s && n.Finn(ai)->partner == bi && Bygd::Legningen(*n.Finn(ai)) == familie::Legning::Andre, "legning: et gammelt par ble borte");
		for (int i = 0; i < 3 * DOGN; ++i) n.Tikk(); KREV(n.Finn(ai) && n.Finn(bi) && n.Finn(ai)->partner == bi, "legning: et gammelt par gikk fra hverandre");
		int passer = 0, flyttet = 0; for (uint32_t i = 1; i <= 60; ++i) { Bygd h; h.NyVerden(i); while (h.folk.size() > 1) h.folk.pop_back(); const int den = h.folk[0].id; auto t = h.tikk; const auto naar = [&](auto q) { h.tikk = q; return h.Tid(); }; do t += DOGN; while (!(naar(t / DOGN * DOGN - 1) == Aarstid::Vinter && naar(t / DOGN * DOGN) == Aarstid::Vaar)); h.tikk = t / DOGN * DOGN - 1; h.Tikk(); // om våren kommer det folk til en nesten tom bygd
			for (const Folk& f : h.folk) if (f.id > den && h.Finn(den)) { ++flyttet; passer += Bygd::Passer(*h.Finn(den), f); break; } }
		std::cout << passer << " av " << flyttet << " innflyttere passer til den som er alene\n"; KREV(flyttet >= 50 && passer * 10 >= flyttet * 9, "legning: innflytterne jevner ikke ut");
	}
	std::cout << (feil ? "FEIL: " + std::to_string(feil) : std::string("INNBYGGERE OK")) << "\n"; return feil != 0;
}
