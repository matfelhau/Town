// Prøver utviklerverktøyets endringer: regnskapet for varer stemmer, og bygda kan lagres, lastes og spilles videre etter hver av dem
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <cstdio>
#include <random>
#include <set>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
// juks.sh deler kartene på flere prosesser. Tråder hjelper ikke, for lagringen står og venter på språkoppsettet i C++
static int del = 0, av = 1;
static bool Min(int fro) { return fro % av == del; }
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 15) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static void Hel(Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) { n[v] += t.varer[v]; KREV(t.varer[v] >= 0, hvor + ": mindre enn ingenting"); if (t.slag == Slag::Lager) KREV(t.varer[v] <= g.Rommer(t), hvor + ": for mye på lageret"); if (t.slag == Slag::Hus && !g.Bygges(t)) KREV(!t.varer[v], hvor + ": varer inne i et hus"); }
	for (const Folk& f : g.folk) if (f.antall) n[f.vare] += f.antall; for (int v = 0; v < VARER; ++v) n[v] += g.ISlaget(v);
	for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, hvor + ": Avvik er ikke 0"); for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet for vare " + std::to_string(v) + " stemmer ikke");
	std::set<std::string> navn; for (const Folk& f : g.folk) { KREV(navn.insert(f.navn).second, hvor + ": to heter " + f.navn); KREV((f.figur.rfind("barn", 0) == 0) == f.barn && !f.figur.empty(), hvor + ": " + f.navn + " har feil figur"); if (f.barn) KREV(f.jobb == Jobb::Ingen || ((Bygd::Skolebarn(f) || Bygd::Ung(f)) && Bygd::Kan(f, f.jobb)), hvor + ": et barn har tungt arbeid, eller er for lite"); }
	int baal = 0; for (auto& [id, t] : g.ting) baal += t.slag == Slag::Baal; KREV(baal == 1, hvor + ": bålet er borte");
	const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.Lagre() == s, hvor + ": kan ikke lagres og lastes");
}

int main(int n, char** arg)
{
	if (n > 2) { del = atoi(arg[1]); av = atoi(arg[2]); }
	using B = Juks::Behov; using K = Juks::Klokke; using O = Juks::Oppsett;
	// det knappene lover
	{
		Bygd g; g.NyDal(7); const int a = Juks::NyVoksen(g, true, false, 21, 17), b = Juks::NyVoksen(g, false, false, 0, 0), c = Juks::NyVoksen(g, false, true, 21, 17);
		KREV(a >= 0 && g.Finn(a)->kvinne && !g.Finn(a)->gammel && b >= 0 && !g.Finn(b)->kvinne && c >= 0 && g.Finn(c)->gammel, "nye folk er ikke som bestilt");
		const int p = Juks::FinnPartner(g, a); KREV(p >= 0 && g.Finn(a)->partner == p && g.Finn(p)->partner == a, "ble ikke par");
		const int barn = Juks::NyttBarn(g, a, 0, 0); KREV(barn >= 0 && (g.Finn(barn)->mor == a || g.Finn(barn)->far == a) && (g.Finn(barn)->mor == p || g.Finn(barn)->far == p), "barnet har feil foreldre");
		KREV(Juks::NyttBarn(g, barn, 0, 0) < 0, "et barn fikk barn"); Hel(g, "familie"); Juks::Eldre(g, barn, familie::VOKSEN_ALDER); KREV(!g.Finn(barn)->barn, "barnet ble ikke voksent"); Hel(g, "oppvekst");
		KREV(Juks::Skill(g, a) && g.Finn(a)->partner == -1 && g.Finn(p)->partner == -1, "gikk ikke fra hverandre");
		KREV(Juks::Gi(g, VED, 1000) == Bygd::Rom() - tall::START_VED && g.Antall(VED) == Bygd::Rom(), "lageret ble ikke fullt"); KREV(Juks::Ta(g, VED, 30) == 30 && g.Antall(VED) == Bygd::Rom() - 30, "varene ble ikke tatt"); Hel(g, "varer");
		for (K k : {K::Natt, K::Morgen, K::Middag, K::Kveld, K::Middag}) { const int t = g.tikk; Juks::Til(g, k); KREV(g.tikk > t && g.tikk - t <= DOGN && g.Natt() == (k == K::Natt), "klokka ble feil"); Hel(g, "klokka"); }
		for (Aarstid s : {Aarstid::Vinter, Aarstid::Vaar, Aarstid::Host, Aarstid::Sommer}) { const int t = g.tikk; KREV(Juks::Til(g, s) && g.Tid() == s && g.tikk > t && g.tikk % DOGN == 0, "årstiden ble feil"); KREV(!Juks::Til(g, s), "hoppet til samme årstid"); Hel(g, "årstid"); }
		{
			Bygd k; k.NyDal(9); const size_t for1 = k.folk.size(); const auto Siste = [&](Hendelse::Slag s) { return !k.hendelser.empty() && k.hendelser.back().slag == s; };
			KREV(Juks::Innflytter(k) >= 0 && k.folk.size() == for1 + 1 && Siste(Hendelse::Kom), "innflytteren kom ikke med beskjed"); Hel(k, "innflytter");
			const int a1 = k.folk[0].id; Juks::Kjenn(k, a1, 99); for (const Folk& f : k.folk) if (f.id != a1) KREV(k.Finn(std::min(a1, f.id))->kjent.at(std::max(a1, f.id)).first == familie::PAR_KJENT - 1, "kjenner ikke alle"); KREV(k.Finn(a1)->partner < 0, "ble par med en gang"); Hel(k, "kjenner alle");
			Juks::Kjenn(k, a1, 0); for (const Folk& f : k.folk) if (f.id != a1) KREV(!k.Finn(std::min(a1, f.id))->kjent.count(std::max(a1, f.id)), "kjenner noen ennå"); Hel(k, "kjenner ingen");
			KREV(Juks::Fodsel(k, -1) < 0, "fødsel uten et par"); Juks::NyVoksen(k, true, false, 0, 0); Juks::NyVoksen(k, false, false, 0, 0); bool par = false; for (size_t i = 0; i < k.folk.size() && !par; ++i) par = Juks::FinnPartner(k, k.folk[i].id) >= 0;
			const int nytt = Juks::Fodsel(k, -1); KREV(par && nytt >= 0 && k.Finn(nytt)->barn && Siste(Hendelse::Fodt), "barnet ble ikke født"); Hel(k, "fødsel");
			const int d = k.Dag(); Juks::Fram(k, 5); KREV(k.Dag() == d + 5 && k.tikk % DOGN == 0, "hoppet feil antall dager"); Hel(k, "fem dager fram"); k.hendelser.clear(); KREV(Juks::Reis(k, k.folk[0].id) && k.hendelser[0].slag == Hendelse::Dro, "reiste uten beskjed"); Hel(k, "reise");
		}
		for (Slag s : {Slag::Tre, Slag::Plante, Slag::Berg, Slag::Aaker, Slag::Lager, Slag::Hus, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Gruvehus, Slag::Smie, Slag::Vakttaarn, Slag::Fakkel}) // hver pensel må få satt det den viser
		{
			Bygd k; k.NyVerden(4, 41); const Ting ild = k.ting.at(k.Alle(Slag::Baal)[0]); int id = -1; for (int y = ild.y - 30; y < ild.y + 30 && id < 0; ++y) for (int x = ild.x - 30; x < ild.x + 30 && id < 0; ++x) if (Juks::KanSette(k, s, x, y)) id = Juks::Sett(k, s, x, y);
			KREV(id >= 0 && k.ting.at(id).slag == s, "penselen satte ikke slag " + std::to_string(int(s))); Hel(k, "penselen");
		}
		{
			Bygd k; k.NyVerden(4, 41); const Ting& t = k.ting.at(k.Alle(Slag::Baal)[0]); const int x = t.x + 90, y = t.y; KREV(!k.Kjent(x, y), "alt er kjent fra før"); Juks::Avdekk(k, t.x, t.y, 100); KREV(k.Kjent(x, y), "landet ble ikke kjent"); Hel(k, "avdekket");
		}
		for (uint32_t f = 1; f < 5; ++f)
		{ // rutene som kan nås, mot en enkel leting fra bålet
			Bygd k; k.NyVerden(f, f % 2 ? 41 : 3); const Ting ild = k.ting.at(k.Alle(Slag::Baal)[0]); const int rad = 40, w = 2 * rad + 1, X = ild.x - rad, Y = ild.y - rad; const auto r = Juks::Rekker(k, -1, X, Y, X + rad * 2, Y + rad * 2);
			std::vector<uint8_t> s(size_t(k.B) * k.H, 0); std::vector<int> ko; for (int j = ild.y - 1; j <= ild.y + 1; ++j) for (int i = ild.x - 1; i <= ild.x + 1; ++i) if (ko.empty() && k.Fri(i, j)) { ko.push_back(j * k.B + i); s[size_t(ko[0])] = 1; }
			for (size_t i = 0; i < ko.size(); ++i) for (const auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) { const int x = ko[i] % k.B + dx, y = ko[i] / k.B + dy; if (k.Fri(x, y) && !s[size_t(y) * k.B + x]) { s[size_t(y) * k.B + x] = 1; ko.push_back(y * k.B + x); } }
			int naar = 0, galt = 0; for (int j = 0; j < w; ++j) for (int i = 0; i < w; ++i) { const int x = X + i, y = Y + j, v = k.Kjent(x, y) && k.Fri(x, y) ? s[size_t(y) * k.B + x] ? 1 : 2 : 0; galt += v != r[size_t(j) * w + i]; naar += v == 1; }
			KREV(!galt && naar > 100, "rutene som kan nås, stemmer ikke i skog " + std::to_string(f) + ": " + std::to_string(galt) + " feil av " + std::to_string(naar));
		}
		for (uint32_t f = 1; f < 4; ++f)
		{ // den tenkte spilleren på det store kartet, der det meste av landet er ukjent
			Bygd k; k.NyVerden(f, 41); Provespiller sp; int dro = 0; while (k.Dag() <= 3 * AARSDAGER) { sp.Tikk(k, 100); k.Tikk(); for (const Hendelse& e : k.hendelser) dro += e.slag == Hendelse::Dro || e.slag == Hendelse::Dod; k.hendelser.clear(); }
			const std::string h = "spiller i skog " + std::to_string(f); KREV(sp.mal >= 6 && !dro && k.Mat() > 100, h + ": nådde bare mål " + std::to_string(sp.mal) + ", mat " + std::to_string(k.Mat()) + ", " + std::to_string(dro) + " dro"); Hel(k, h);
		}
		for (uint32_t f = 1; f < 4; ++f)
		{ // hvert biom kan finnes, også de sjeldne langt ute, og folk kan settes ut der
			Bygd k; k.NyVerden(f, Bygd::STOR); const Ting ild = k.ting.at(k.Alle(Slag::Baal)[0]); int funnet = 0; for (int bi = 0; bi < ALLE_BIOMER; ++bi)
			{
				const std::string h = "biom " + std::to_string(bi) + " i verden " + std::to_string(f); const int r = Juks::Finn(k, Biom(bi), ild.x, ild.y); KREV(r >= 0, h + ": ble ikke funnet"); if (r < 0) continue; ++funnet;
				const int x = r % k.B, y = r / k.B; KREV(k.BiomPaa(x, y) == Biom(bi) && k.Kjent(x, y) && (x - ild.x) * (x - ild.x) + (y - ild.y) * (y - ild.y) >= 3600, h + ": feil sted");
				const int neste = Juks::Finn(k, Biom(bi), x, y); KREV(neste >= 0 && neste != r && k.BiomPaa(neste % k.B, neste / k.B) == Biom(bi), h + ": fant ikke den neste");
				Folk& ute = k.folk[0]; KREV(Juks::Flytt(k, ute.id, x, y) && k.Fri(ute.x, ute.y) && std::abs(ute.x - x) + std::abs(ute.y - y) < 60, h + ": kunne ikke settes ut"); for (int i = 0; i < 50; ++i) k.Tikk();
			}
			for (int s = 0; s < int(steder::Slag::Drivgods); ++s)
			{ // to av hvert slag: på kartet, sett, nærmest først, og med beskjed
				const std::string h = "sted " + std::to_string(s) + " i verden " + std::to_string(f); long long sist = -1;
				for (int nr = 0; nr < 2; ++nr)
				{
					const int r = Juks::Finn(k, steder::Slag(s), ild.x, ild.y); KREV(r >= 0, h + ": ble ikke funnet"); if (r < 0) break; const int x = r % k.B, y = r / k.B; const Ting* t = k.Paa(x, y - 1);
					KREV(t && t->slag == Slag::Sted && k.steder.poster.at(t->mengde).sted.slag == steder::Slag(s) && k.steder.poster.at(t->mengde).sett == k.Dag() && k.Kjent(x, y), h + ": står ikke på kartet"); if (!t) break;
					const long long d = 1LL * (t->x - ild.x) * (t->x - ild.x) + 1LL * (t->y - ild.y) * (t->y - ild.y); KREV(d > sist, h + ": den neste var nærmere"); sist = d; k.hendelser.clear(); k.Tikk(); bool sagt = false; for (const auto& e : k.hendelser) sagt |= e.slag == Hendelse::Sted && e.sted == s; KREV(sagt, h + ": ingen beskjed");
				}
			} Hel(k, "steder i verden " + std::to_string(f));
			KREV(Juks::Flytt(k, k.folk[0].id, ild.x, ild.y + 2), "kom ikke hjem"); Hel(k, "langt ute i verden " + std::to_string(f)); Bygd dal; dal.NyDal(1); KREV(Juks::Finn(dal, Biom::Fjell, 20, 17) < 0, "fant et nytt biom i dalen");
		}
		for (uint32_t f = 1; f < 9; ++f)
		{ // tilstandene man ellers må spille lenge for å nå
			using Kj = Juks::Kjensle; using P = person::Forhold; Bygd k; Juks::Lag(k, f % 2 ? O::Stor : O::HardVinter, f, 0); const std::string h = "tilstander i skog " + std::to_string(f); std::vector<int> id; for (const Folk& x : k.folk) id.push_back(x.id);
			for (const int i : id)
			{
				for (int s = 0; s < behov::SLAG; ++s) for (const int pst : {0, 5, 50, 100}) { Juks::Behovet(k, i, behov::Slag(s), pst); KREV(behov::Verdi(k.Finn(i)->behov, behov::Slag(s), k.Finn(i)->sult) == pst, h + ": behovet ble feil"); }
				const int best = Juks::Humor(k, i, 100); for (const int m : {75, 50, 25, 5, 0}) { const int ble = Juks::Humor(k, i, m); KREV(ble == std::min(best, m), h + ": humøret ble " + std::to_string(ble) + " og ikke " + std::to_string(std::min(best, m))); }
				KREV(Juks::Humor(k, i, 100) == best && best >= 30, h + ": humøret ble " + std::to_string(best) + " på det beste"); Juks::Helse(k, i, 14); KREV(k.Finn(i)->person.helse == 14, h + ": helsen ble feil"); Juks::Helse(k, i, 100);
			}
			Hel(k, h); const Folk& en = k.folk[0]; const Folk* to = nullptr; for (const Folk& x : k.folk) if (!to && x.id != en.id && !x.barn && x.partner != en.id && x.mor != en.id && x.far != en.id) to = &x;
			for (const auto& [kj, niva] : {std::pair{Kj::NaerVenn, P::NaerVenn}, {Kj::Venn, P::Venn}, {Kj::Uvenn, P::Uvenn}, {Kj::Fiende, P::Fiende}, {Kj::Dodsfiende, P::Fiende}, {Kj::Venn, P::Venn}, {Kj::Fremmed, P::Bekjent}})
				{ KREV(Juks::Foler(k, en.id, to->id, kj) == 1 && person::Til(en.person, to->id) == niva && person::Til(to->person, en.id) == niva, h + ": feil forhold"); KREV((person::Trusselen(en.person, to->id, 40) == person::Trussel::Fare) == (kj == Kj::Dodsfiende), h + ": feil fare"); Hel(k, h + ", forhold"); }
			KREV(Juks::Foler(k, en.id, en.id, Kj::Venn) == 0 && Juks::Foler(k, en.id, -1, Kj::Uvenn) > 1, h + ": gjaldt feil folk"); Hel(k, h + ", alle er uvenner");
			for (const int d : {0, 1, 3}) { const int mat = Juks::Mat(k, d), ved = Juks::Ved(k, d); KREV(mat == std::min(d * k.MatPerDag(), 3 * Bygd::Rom() * int(k.Alle(Slag::Lager).size())) && ved == std::min(d * k.VedPerNatt(), Bygd::Rom() * int(k.Alle(Slag::Lager).size())), h + ": feil mengde på lager"); Hel(k, h + ", mat og ved"); }
			const int lita = Juks::NyttBarn(k, -1, 20, 17); KREV(Juks::Nesten(k, lita) == familie::VOKSEN_ALDER - 1 && k.Finn(lita)->barn, h + ": barnet er ikke nesten voksent"); Juks::Fram(k, 1); KREV(!k.Finn(lita) || !k.Finn(lita)->barn, h + ": barnet ble ikke voksent neste morgen");
			const int v = Juks::NyVoksen(k, true, false, 20, 17); KREV(Juks::Nesten(k, v) == familie::ALDER_GAMMEL - 1, h + ": den voksne er ikke nesten gammel"); const int aar = k.Aar(); const Aarstid t = k.Tid(); Juks::Fram(k, 4 * AARSDAGER * 5); KREV(k.Aar() == aar + 5 && k.Tid() == t, h + ": fem år fram ble feil"); Hel(k, h + ", fem år fram"); for (int i = 0; i < DOGN; ++i) k.Tikk(); Hel(k, h + ", et døgn etter");
		}
		for (const auto slik : {person::Dodsfall::Sult, person::Dodsfall::Kulde, person::Dodsfall::Alder})
		{ // hver fare skal føre til døden når ingen hjelper, og alltid med en grav
			const std::string h = "fare " + std::to_string(int(slik)); Bygd k; Juks::Lag(k, O::Stor, 6, 0); const int id = k.folk[4].id; const size_t folk = k.folk.size();
			KREV(Juks::Fare(k, id, slik, livslop::KRITISK) && k.hendelser.back().slag == Hendelse::Varsel && k.hendelser.back().folk == id, h + ": ingen beskjed"); Hel(k, h);
			if (slik == person::Dodsfall::Alder) { for (int i = 0; i < 40 && k.Finn(id); ++i) Juks::Fram(k, 1); KREV(!k.Finn(id), h + ": lever fortsatt"); continue; }
			KREV(livslop::Trinn(k.Finn(id)->liv, slik) == livslop::KRITISK && k.Finn(id)->person.helse <= livslop::HELSE_KRITISK, h + ": ikke i fare"); Bygd trygg = k; KREV(Juks::Fare(trygg, id, slik, 0) && !livslop::Trinn(trygg.Finn(id)->liv, slik), h + ": ikke trygg igjen");
			KREV(Juks::Do(k, id, slik) && !k.Finn(id) && k.folk.size() + 1 == folk && k.graver.size() == 1 && k.graver[0].av == slik && k.dode[int(slik)] == 1 && k.hendelser.back().slag == Hendelse::Dod, h + ": ingen grav"); Hel(k, h + ", død");
		}
		{ Bygd k; Juks::Lag(k, O::Liten, 6, 0); KREV(Juks::Porsjon(k, rasjon::Porsjon::Halv) && !Juks::Porsjon(k, rasjon::Porsjon::Halv) && Juks::Porsjon(k, rasjon::Porsjon::Full), "matrasjonene kan ikke settes to ganger samme dag"); Hel(k, "matrasjoner"); }
		for (uint32_t f = 1; f < 5; ++f)
		{ // folk fra andre byer, brann og graver
			using nabo::Aerend; Bygd k; Juks::Lag(k, O::Stor, f); const std::string h = "hendelser i skog " + std::to_string(f); Hel(k, h); const int by = Juks::NaermesteBy(k); KREV(by >= 0, h + ": ingen by"); if (by < 0) continue;
			KREV(Juks::Besok(k, Aerend::Fred, 3) < 0 && Juks::Besok(k, Aerend::Handel, 1000) < 0 && !Juks::Avslutt(k), h + ": gjorde noe som ikke går"); const size_t linjer = k.dagbok.linjer.size();
			KREV(Juks::Besok(k, Aerend::Handel, 3) >= 0 && k.utland.tilbud.by >= 0 && k.dagbok.linjer.size() > linjer, h + ": ingen tilbød noe"); KREV(Juks::Besok(k, Aerend::Handel, 3) < 0, h + ": to tilbud på en gang"); Hel(k, h + ", handel"); KREV(nabo::TaImot(k.utland, k.Vi()), h + ": tilbudet kan ikke tas imot");
			const int mat = k.Mat(); KREV(Juks::Besok(k, Aerend::Hjelp, 2) >= 0 && k.Mat() >= mat, h + ": hjelpen kom ikke"); Hel(k, h + ", hjelp");
			const size_t folk = k.folk.size(), graver = k.graver.size(); KREV(!Juks::Tenn(k, Juks::NaermesteHus(k, 0, 0)), h + ": brann uten slag"); KREV(Juks::Besok(k, Aerend::Angrep, 8) >= 0 && k.strid.flokk && !k.strid.slag.varslet && Juks::Besok(k, Aerend::Angrep, 3) < 0, h + ": ingen angrep"); Hel(k, h + ", angrep");
			const int hus = Juks::NaermesteHus(k, k.folk[0].x, k.folk[0].y); KREV(Juks::Tenn(k, hus) && !Juks::Tenn(k, hus), h + ": huset brenner ikke"); for (int i = 0; i < 300; ++i) k.Tikk(); Hel(k, h + ", brann");
			if (f % 2) KREV(Juks::Avslutt(k) || !k.strid.flokk, h + ": slaget tok ikke slutt"); else Juks::Fram(k, 1); KREV(!k.strid.flokk && k.folk.size() + k.graver.size() >= folk + graver - 1, h + ": noen forsvant"); Hel(k, h + ", etter slaget");
			const int id = Juks::NaermesteHus(k, 0, 0); const size_t hn = k.Alle(Slag::Hus).size(), t = k.branntomter.size(); if (id >= 0) { KREV(Juks::Slit(k, id, 100) && k.hus.at(id).slitt == husbygg::HELT && Juks::Slit(k, id, 0), h + ": huset ble ikke slitt"); { Bygd w = k; Juks::Slit(w, id, 100); KREV(husbygg::Start(w.hus.at(id), husbygg::Del::Reparasjon) && !Juks::Slit(w, id, 0), h + ": et hus under reparasjon ble endret"); Hel(w, h + ", reparasjon"); } KREV(Juks::Brenn(k, id) && !Juks::Brenn(k, id) && k.Alle(Slag::Hus).size() + 1 == hn && k.branntomter.size() == t + 1, h + ": huset brant ikke ned"); } Hel(k, h + ", brent ned");
			const size_t na = k.folk.size(), gr = k.graver.size(); KREV(Juks::Graver(k, 40, person::Dodsfall::Angrep) == 40 && k.graver.size() == gr + 40 && k.folk.size() == na, h + ": feil antall graver"); Hel(k, h + ", graver");
			const int r = Juks::FinnBy(k); KREV(r >= 0 && k.Kjent(r % k.B, r / k.B) && k.utland.vet[size_t(Juks::NaermesteBy(k))].sett, h + ": byen er ikke sett"); const int b2 = Juks::Tillit(k, -80); KREV(b2 >= 0 && k.utland.byer[size_t(b2)].tillit == -80 && k.utland.vet[size_t(b2)].tillit == -80, h + ": byen er ikke en fiende"); Hel(k, h + ", byen"); for (int i = 0; i < DOGN; ++i) k.Tikk(); Hel(k, h + ", dagen etter");
		}
		for (uint32_t f = 1; f < 5; ++f)
		{ // feber, drap, allianser, fanger og tegn
			using sykdom::Trinn; using D = Juks::Drap; Bygd k; Juks::Lag(k, O::Stor, f); const std::string h = "saker i skog " + std::to_string(f); const int en = k.folk[4].id;
			for (const Trinn t : {Trinn::Feber, Trinn::Verre, Trinn::Kritisk, Trinn::Verre, Trinn::Frisk}) { KREV(Juks::Feber(k, en, t) && sykdom::Trinnet(k.Finn(en)->syk) == t && k.Feber(*k.Finn(en)).empty() == (t == Trinn::Frisk), h + ": feil trinn"); Hel(k, h + ", feber"); }
			KREV(Juks::Feber(k, en, Trinn::Frisk, true) && k.Finn(en)->syk.immun > k.Dag() && !Juks::Feber(k, -5, Trinn::Feber), h + ": ikke immun");
			{ Bygd w = k; Juks::Feber(w, en, Trinn::Kritisk); Juks::Fram(w, 1); KREV(!w.Finn(en) || sykdom::Trinnet(w.Finn(en)->syk) >= Trinn::Verre, h + ": frisk på én natt"); Hel(w, h + ", natten etter feberen"); }
			for (const D d : {D::Kjent, D::Ukjent, D::Skjult, D::Overlever})
			{
				Bygd w = k; const int hen = w.folk[0].id, den = Juks::Offer(w, hen); const size_t folk = w.folk.size(); const std::string hd = h + ", drap " + std::to_string(int(d)); KREV(den >= 0 && Juks::Drep(w, hen, den, d), hd + ": skjedde ikke"); if (den < 0) continue;
				KREV(!w.Finn(den) == (d != D::Overlever) && w.savnede.size() == size_t(d == D::Skjult) && w.graver.size() == size_t(d == D::Kjent || d == D::Ukjent), hd + ": feil utfall");
				if (d != D::Overlever) { KREV(w.uvenner.saker.size() == 1 && w.uvenner.saker[0].skyldig == hen && w.uvenner.saker[0].avslort == (d == D::Kjent) && !Juks::Drep(w, w.folk[0].id, w.folk[1].id, D::Kjent), hd + ": feil sak"); KREV(w.folk.size() < folk, hd + ": ingen er borte"); } else KREV(w.uvenner.saker.empty() && w.Finn(den)->person.helse < 100, hd + ": offeret er ikke skadet");
				Hel(w, hd); Juks::Fram(w, 8); Hel(w, hd + ", åtte dager etter"); if (d == D::Skjult) KREV(w.savnede.empty(), hd + ": ble aldri funnet");
			}
			{ Bygd w = k; const int hen = w.folk[0].id, den = Juks::Offer(w, hen); KREV(Juks::Farlig(w, hen, den) && !Juks::Farlig(w, hen, hen), h + ": ikke farlig"); Hel(w, h + ", farlig"); Juks::Fram(w, 1); Hel(w, h + ", natten etter"); }
			const int by = Juks::NaermesteBy(k); KREV(!Juks::Bryt(k, by) && Juks::Spor(k, by) && k.allianser.tilbud == by && !Juks::Spor(k, by), h + ": de spurte ikke"); Hel(k, h + ", spurt");
			KREV(Juks::Allier(k, by) && !Juks::Allier(k, by) && allianse::Gjelder(k.allianser, by) && k.allianser.tilbud < 0, h + ": ingen allianse"); Hel(k, h + ", alliert"); { Bygd w = k; Juks::Fram(w, 1); KREV(allianse::Gjelder(w.allianser, by), h + ": alliansen varte ikke natten over"); }
			KREV(Juks::Fange(k, by, 30, 30, false) && k.fanger.size() == 1, h + ": ingen fange"); Hel(k, h + ", fange"); KREV(Juks::Bryt(k, by) && !allianse::Tror(k.allianser, by), h + ": alliansen tok ikke slutt"); Hel(k, h + ", alliansen er slutt");
			k.aand.konto.poeng = innflytelse::TAK; const auto svar = k.SendTegn(aand::Tegn::Fugl, innflytelse::Sak::Allianse); KREV(svar.nei == aand::Nei::Ingen && !svar.saa.empty(), h + ": ingen så fuglen"); Hel(k, h + ", tegn");
		}
		{ Bygd k; Juks::Lag(k, O::Liten, 6, 0); KREV(Juks::NaermesteBy(k) < 0 && Juks::Besok(k, nabo::Aerend::Handel, 1) < 0 && Juks::FinnBy(k) < 0 && Juks::Tillit(k, 0) < 0, "fant en by i den lille dalen"); }
		// folk settes der det pekes, også der ingen herfra kan gå, og også når ingen har sett stedet. Før havnet de ved bålet eller i skogen på veien dit
		for (const uint32_t fro : {7u, 3131835183u}) for (const bool sett : {true, false})
		{
			Bygd k; k.NyVerden(fro, Bygd::STOR); const nabo::By& b = k.utland.byer[size_t(Juks::NaermesteBy(k))]; const int x = b.x + k.HjorneX(), y = b.y + k.HjorneY(); if (sett) Juks::Avdekk(k, x, y, 30);
			for (int i = 0; i < 4; ++i) { const int id = i < 3 ? Juks::NyVoksen(k, i % 2 == 0, false, x, y) : Juks::NyttBarn(k, -1, x, y); const Folk* f = k.Finn(id); KREV(f && std::max(std::abs(f->x - x), std::abs(f->y - y)) <= 12 && k.Fri(f->x, f->y), "noen ble ikke satt der det ble pekt"); }
			for (int i = 0; i < 41; ++i) k.Tikk(); KREV(k.utland.vet[size_t(Juks::NaermesteBy(k))].sett, "de som ble satt ut i en by, ser den ikke");
			const int id = Juks::NyVoksen(k, true, false, 0, 0); const Ting& baal = k.ting.at(k.Alle(Slag::Baal)[0]); KREV(std::abs(k.Finn(id)->x - baal.x) < 60 && std::abs(k.Finn(id)->y - baal.y) < 60, "0, 0 er hjemme");
		}
		while (g.folk.size() > 1) KREV(Juks::Fjern(g, g.folk[0].id), "kunne ikke fjerne"); KREV(!Juks::Fjern(g, g.folk[0].id), "den siste ble fjernet"); Hel(g, "nesten tom");
		Bygd m; m.NyDal(3); while (Juks::NyVoksen(m, m.folk.size() % 2 == 0, m.folk.size() % 5 == 0, 21, 17) >= 0) {} KREV(int(m.folk.size()) == Juks::FLEST, "feil antall folk"); Hel(m, "mange folk");
	}
	// de ferdige bygdene, på mange kart, og et døgn eller to etterpå
	const bool alleFro = std::getenv("GARD_ALLE_FRO") != nullptr;
	for (int fro = 1; fro <= (alleFro ? 25 : 10); ++fro) if (Min(fro)) for (O o : {O::Liten, O::Stor, O::HardVinter})
	{
		const std::string h = "bygd " + std::to_string(int(o)) + ", kart " + std::to_string(fro); Bygd g; const int felt = fro % 5 ? 0 : 41; Juks::Lag(g, o, uint32_t(fro), felt); Hel(g, h); KREV(g.Vokser() == (felt > 0), h + ": feil slags verden");
		int hus = 0; for (auto& [id, t] : g.ting) hus += t.slag == Slag::Hus; KREV(hus == (o == O::Stor ? 9 : 3), h + ": bare " + std::to_string(hus) + " hus"); KREV((g.Tid() == Aarstid::Vinter) == (o == O::HardVinter), h + ": feil årstid");
		if (fro <= 4) { for (int i = 0; i < 2 * DOGN; ++i) g.Tikk(); Hel(g, h + " etter to dager"); }
	}
	// alt om hverandre mens bygda går
	for (int fro = 1; fro <= (alleFro ? 40 : 16); ++fro) if (Min(fro))
	{
		std::mt19937 r{uint32_t(fro)}; const auto T = [&](int n) { return int(r() % uint32_t(n)); }; Bygd g; if (fro % 8 == 0) g.NyVerden(uint32_t(fro)); else Juks::Lag(g, O(fro % 3), uint32_t(fro), 0);
		for (int i = 0; i < (fro % 8 ? 300 : 40); ++i) // det store kartet tar mye lengre tid å lagre
		{
			if (g.folk.empty()) KREV(Juks::Innflytter(g) >= 0, "ingen kunne komme til en tom bygd"); // alle kan sulte eller dra mens bygda går
			const int id = g.folk[size_t(T(int(g.folk.size())))].id, x = T(g.B), y = T(g.H), hva = T(43);
			switch (hva)
			{
			case 0: Juks::NyVoksen(g, T(2) == 0, T(4) == 0, x, y); break;
			case 1: Juks::NyttBarn(g, T(2) ? id : -1, x, y); break;
			case 2: Juks::Fjern(g, id); break;
			case 3: Juks::FinnPartner(g, id); break;
			case 4: Juks::Skill(g, id); break;
			case 5: Juks::Eldre(g, id, 12); break;
			case 6: Juks::Evner(g, id, 50 + T(300)); break;
			case 7: case 8: Juks::Sett(g, id, B(T(6))); break;
			case 9: Juks::Gi(g, Vare(T(VARER)), T(200)); break;
			case 10: Juks::Ta(g, Vare(T(VARER)), T(200)); break;
			case 11: if (T(4) == 0) Juks::Til(g, K(T(4))); break;
			case 12: if (T(8) == 0) Juks::Til(g, Aarstid(T(4))); break;
			case 13: for (int k = 0; k < 20; ++k) Juks::Sett(g, Slag(T(int(Slag::Fakkel) + 1)), T(g.B), T(g.H)); break;
			case 14: for (int k = 0; k < 10; ++k) Juks::Rydd(g, T(g.B), T(g.H)); break;
			case 15: g.Bygg(T(2) ? Slag::Hus : Slag::Lager, x, y); g.GiJobb(id, Jobb::Bygg); break;
			case 16: Juks::Ferdigstill(g); break;
			case 17: Juks::Modne(g); break;
			case 18: Juks::Kjenn(g, id, T(14)); break;
			case 19: Juks::Fodsel(g, T(2) ? id : -1); break;
			case 20: Juks::Innflytter(g); break;
			case 21: Juks::Reis(g, id); break;
			case 22: if (T(6) == 0) Juks::Fram(g, 1 + T(3)); break;
			case 23: Juks::Behovet(g, id, behov::Slag(T(behov::SLAG)), T(101)); break;
			case 24: Juks::Humor(g, id, T(101)); break;
			case 25: Juks::Foler(g, id, T(2) ? g.folk[size_t(T(int(g.folk.size())))].id : -1, Juks::Kjensle(T(6))); break;
			case 26: Juks::Helse(g, id, T(101)); break;
			case 27: Juks::Nesten(g, id); break;
			case 28: Juks::Mat(g, T(6)); break;
			case 29: Juks::Ved(g, T(6)); break;
			case 30: Juks::Flytt(g, id, x, y); break;
			case 31: if (T(3) == 0) Juks::Do(g, id, person::Dodsfall(T(int(person::Dodsfall::Antall)))); break;
			case 32: Juks::Fare(g, id, person::Dodsfall(T(3)), T(3)); break;
			case 33: Juks::Porsjon(g, rasjon::Porsjon(T(int(rasjon::Porsjon::Antall)))); break;
			case 34: Juks::Besok(g, nabo::Aerend(T(int(nabo::Aerend::Antall))), 1 + T(10)); break;
			case 35: if (const int hus = Juks::NaermesteHus(g, x, y); hus >= 0 && !Juks::Tenn(g, hus)) { if (T(3)) Juks::Slit(g, hus, T(101)); else Juks::Brenn(g, hus); } break;
			case 36: Juks::Graver(g, 1 + T(5), person::Dodsfall(T(int(person::Dodsfall::Antall)))); break;
			case 37: if (T(2)) Juks::Avslutt(g); else Juks::Tillit(g, T(201) - 100); break;
			case 38: Juks::Feber(g, id, sykdom::Trinn(T(4)), T(2) != 0); break;
			case 39: if (T(2)) Juks::Drep(g, id, Juks::Offer(g, id), Juks::Drap(T(int(Juks::Drap::Antall)))); else Juks::Farlig(g, id, Juks::Offer(g, id)); break;
			case 40: { const int by = Juks::NaermesteBy(g); if (T(3) == 0) Juks::Spor(g, by); else if (!Juks::Allier(g, by)) Juks::Bryt(g, by); break; }
			case 41: if (T(2)) Juks::Fange(g, Juks::NaermesteBy(g), 1 + T(100), T(101), T(2) != 0); else { g.aand.konto.poeng = innflytelse::TAK; g.SendTegn(aand::Tegn(T(int(aand::Tegn::Antall))), innflytelse::Sak(T(int(innflytelse::Sak::Antall)))); } break;
			case 42: if (T(3) == 0 && Juks::Ulver(g)) KREV(g.Natt() && g.ulver.ute, "ulvene kom ikke"); break;
			}
			KREV(!g.folk.empty(), "kart " + std::to_string(fro) + ", valg " + std::to_string(hva) + ": knappen tømte bygda"); Hel(g, "kart " + std::to_string(fro) + ", valg " + std::to_string(hva)); for (int k = T(60); k > 0; --k) g.Tikk(); Hel(g, "kart " + std::to_string(fro) + ", tikk etter valg " + std::to_string(hva));
		}
	}
	printf("juks_test %d av %d: %lld sjekker, %d feil\n", del + 1, av, sjekker, feil); return feil ? 1 : 0;
}
