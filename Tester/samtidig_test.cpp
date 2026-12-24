// Prøver at flere ting kan skje samtidig: angrep, feber, drap, fanger, allianser, reiser og vinter, i nye bygder og i bygder med rundt 100 folk.
// Midt i hver av dem lagres bygda og åpnes igjen, og den åpnede skal gå helt likt som den som ikke ble lukket
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
using namespace gard;
static int feil = 0, del = 0, av = 1, bare = -1; static long long sjekker = 0; static std::map<std::string, int> sett; static std::map<std::string, int> tall_;
static void Krev(bool b, const std::string& hva, const std::string& hvor) { ++sjekker; if (b) return; ++feil; if (sett[hva]++ < 3) printf("  FEIL: %s (%s)\n", hva.c_str(), hvor.c_str()); }

static void Hel(Bygd& g, const std::string& hvor)
{
	for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(g, Vare(v)) == 0, "regnskapet stemmer ikke", hvor + ", vare " + std::to_string(v));
	for (const auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) { Krev(t.varer[v] >= 0, "mindre enn ingenting", hvor); if (t.slag == Slag::Lager) Krev(t.varer[v] <= g.Rommer(t), "for mye på lageret", hvor); }
	std::map<int, const Folk*> alle; std::set<std::string> navn;
	for (const Folk& f : g.folk) { Krev(alle.emplace(f.id, &f).second, "samme person to ganger", hvor); Krev(navn.insert(f.navn).second, "to med samme navn", hvor + ", " + f.navn); }
	for (const auto& r : g.ferder)
	{
		bool ute = false; for (const nabo::Flokk& f : g.utland.flokker) ute |= f.id == r.flokk; Krev(ute, "reisende uten flokk, så de kommer aldri hjem", hvor);
		for (const Folk& f : r.folk) { Krev(alle.emplace(f.id, &f).second, "samme person hjemme og på reise", hvor); Krev(navn.insert(f.navn).second, "to med samme navn", hvor + ", " + f.navn); }
	}
	for (const auto& [id, f] : alle)
	{
		if (f->partner >= 0) { const auto p = alle.find(f->partner); Krev(p != alle.end(), "partneren finnes ikke", hvor + ", " + f->navn); if (p != alle.end()) Krev(p->second->partner == id, "bare den ene er partner", hvor + ", " + f->navn); }
		Krev(!f->barn || f->jobb == Jobb::Ingen || (f->skoledag.gjor == skole::Gjor::Hjelper && skole::Lett(person::Fag(int(f->jobb)))), "et barn har arbeid som bare er for voksne", hvor);
	}
	Krev(g.fanger.size() == g.krigsfolk.fanger.size(), "de to listene over fanger er ulike", hvor);
	int baal = 0; for (const auto& [id, t] : g.ting) baal += t.slag == Slag::Baal; Krev(baal == 1, "bålet er borte", hvor);
	const std::string s = g.Lagre(); Bygd k; Krev(k.Last(s), "kan ikke åpnes", hvor); Krev(k.Lagre() == s, "blir annerledes når den åpnes", hvor);
}

static std::string Ulikt(const std::string& a, const std::string& b)
{
	size_t i = 0; while (i < a.size() && i < b.size() && a[i] == b[i]) ++i; const size_t f = i > 70 ? i - 70 : 0; std::string s = "tegn " + std::to_string(i) + ": «" + a.substr(f, 110) + "» og «" + b.substr(f, 110) + "»"; for (char& c : s) if (c == '\n') c = '|'; return s;
}

static Bygd Ny(int fro, bool stor)
{
	Bygd g; Juks::Lag(g, stor ? Juks::Oppsett::Stor : Juks::Oppsett::Liten, uint32_t(fro + 1));
	if (stor) { while (g.folk.size() < 100) if (Juks::NyVoksen(g, g.folk.size() % 2 == 0, g.folk.size() % 9 == 0, g.folk[0].x, g.folk[0].y) < 0) break; for (int i = 0; i < 12; ++i) Juks::FinnPartner(g, g.folk[size_t(i * 5) % g.folk.size()].id); for (int i = 0; i < 10; ++i) Juks::NyttBarn(g, -1, g.folk[0].x, g.folk[0].y); Juks::Mat(g, 8); Juks::Ved(g, 5); }
	else while (g.folk.size() < 8) if (Juks::NyVoksen(g, g.folk.size() % 2 == 0, false, g.folk[0].x, g.folk[0].y) < 0) break;
	return g;
}

static bool Reis(Bygd& g, int by, int folk) // som når spilleren sender en handelsflokk
{
	if (by < 0) return false;
	const nabo::Bygda vi = g.Vi(); int gods[nabo::GODS] = {}; gods[nabo::Ved] = std::min(vi.lager[nabo::Ved], 6); byskjerm::Svar w; w.hva = byskjerm::Svar::Sendt; w.by = by; w.flokk = g.utland.nesteFlokk; w.folk = folk; std::copy_n(gods, int(nabo::GODS), w.tar);
	if (!nabo::Handle(g.utland, vi, by, gods, folk, nabo::Mat)) return false; g.Gjennomfor(w); return true;
}
static void SiJa(Bygd& g) // tar imot tilbudet som ligger der
{
	const nabo::Tilbud a = g.utland.tilbud; if (a.by < 0 || !nabo::TaImot(g.utland, g.Vi())) return; byskjerm::Svar u; u.hva = byskjerm::Svar::Byttet; u.by = a.by; u.tar[a.gir] = a.girAntall; u.faar[a.faar] = a.faarAntall; g.Gjennomfor(u); ++tall_["handler"];
}

enum Hva { ANGREP_FEBER, DRAP_FANGER, ALLIANSE_HANDEL, SISTE_VOKSNE, FARE_ANGREP, DRAP_REISE, FANGE_ANGREP, ALT, ANTALL };
static const char* Navn[] = {"angrep under feber", "drap med fanger", "alliansen slutter midt i en handel", "siste voksne såret om vinteren", "drap og angrep samme natt", "drap mens partneren er på reise", "byen til fangene angriper", "alt på en gang"};

int main(int n, char** arg)
{
	{ std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf(); auto k = std::make_shared<katalog::Katalog>(); if (!k->Les(s.str())) { printf("fant ikke folk.txt. Kjør fra prosjektroten\n"); return 1; } Bygd::Deler = k; } // folkene lages som i spillet
	if (n > 2) { del = atoi(arg[1]); av = atoi(arg[2]); } const int antall = n > 3 ? atoi(arg[3]) : 1; // hver runde er 16 bygder. Kjør flere med: samtidig_test 0 1 16
	 if (n > 4) bare = atoi(arg[4]);
	for (int nr = 0; nr < antall * int(ANTALL) * 2; ++nr)
	{
		if (nr % av != del || (bare >= 0 && nr != bare)) continue;
		const int hva = nr / 2 % ANTALL, fro = nr / 2 / ANTALL; const bool stor = nr % 2; std::mt19937 r(uint32_t(nr) * 7919u + 1u); const auto T = [&](int m) { return int(r() % uint32_t(m)); };
		Bygd g = Ny(fro, stor); std::string h = "nr " + std::to_string(nr) + ", " + Navn[hva] + (stor ? ", stor" : ", liten"); const int by = Juks::NaermesteBy(g), start = int(g.folk.size()); const auto En = [&] { return g.folk[size_t(T(int(g.folk.size())))].id; };
		const auto Fanger = [&] { for (int i = 0; i < 3; ++i) Juks::Fange(g, by, 20 + T(80), T(100), T(2) != 0); }; const auto Syke = [&](int prosent) { std::vector<int> l; for (const Folk& f : g.folk) if (T(100) < prosent) l.push_back(f.id); for (int i : l) Juks::Feber(g, i, sykdom::Trinn(1 + T(3))); };
		const auto Drapet = [&](int id) { const int o = Juks::Offer(g, id); if (o >= 0 && Juks::Drep(g, id, o, Juks::Drap(T(4)))) ++tall_["drap"]; };
		if (T(3) == 0 && hva != SISTE_VOKSNE) Juks::Til(g, Aarstid::Vinter); if (g.folk.empty()) { ++tall_["tom før start"]; continue; }
		Juks::Til(g, Juks::Klokke(T(4)));
		switch (hva)
		{
		case ANGREP_FEBER: Syke(60); if (Juks::Angrep(g, 2 + T(stor ? 12 : 5), T(2) != 0) >= 0) ++tall_["angrep"]; break;
		case DRAP_FANGER: Fanger(); Drapet(En()); break;
		case ALLIANSE_HANDEL: Juks::Allier(g, by); if (Reis(g, by, 1 + T(2))) ++tall_["reiser"]; Juks::Besok(g, nabo::Aerend::Handel, 2); Juks::Bryt(g, by); if (T(2)) SiJa(g); if (T(2)) Juks::Angrep(g, 3, true); if (T(2)) SiJa(g); break;
		case SISTE_VOKSNE:
		{
			const int a = g.folk[0].id; for (int i = 0; i < 3; ++i) Juks::NyttBarn(g, a, g.folk[0].x, g.folk[0].y); std::vector<int> l; for (const Folk& f : g.folk) if (!f.barn && f.id != a) l.push_back(f.id); for (int i : l) Juks::Fjern(g, i);
			Juks::Til(g, Aarstid::Vinter); if (!g.Finn(a)) { ++tall_["siste voksne døde før prøven"]; break; } Juks::Helse(g, a, 5 + T(30)); if (T(2)) Juks::Feber(g, a, sykdom::Trinn(1 + T(3))); if (T(3) == 0) Juks::Angrep(g, 2, true); if (T(3) == 0) Reis(g, by, 1); break;
		}
		case FARE_ANGREP: { const int a = En(), o = Juks::Offer(g, a); if (o >= 0) Juks::Farlig(g, a, o); Juks::Til(g, Juks::Klokke::Kveld); Juks::Angrep(g, 2 + T(6), T(2) != 0); break; }
		case DRAP_REISE: { Reis(g, by, 1 + T(2)); int a = En(); for (const auto& q : g.ferder) for (const Folk& f : q.folk) if (f.partner >= 0 && g.Finn(f.partner)) { const int m = f.partner; int d = -1; for (const Folk& x : g.folk) if (!x.barn && x.id != m && !g.Familie(x, *g.Finn(m))) d = x.id; if (d >= 0) { if (Juks::Drep(g, d, m, Juks::Drap(T(3)))) ++tall_["partneren til en reisende drept"]; a = -1; } break; } if (a >= 0) Drapet(a); break; }
		case FANGE_ANGREP: Fanger(); Juks::Tillit(g, -100); Juks::Angrep(g, 3 + T(6), T(2) != 0); if (T(2)) Syke(30); break;
		case ALT: Juks::Allier(g, by); Fanger(); Reis(g, by, 1); Syke(30); Drapet(En()); if (T(2)) Juks::Bryt(g, by); Juks::Angrep(g, 3 + T(6), T(2) != 0); break;
		}
		Hel(g, h + ", start");
		int slag = 0, vekk = 0, tomt = -1;
		for (int dag = 0; dag < 10; ++dag)
		{
			const int naar = T(DOGN); // midt i døgnet: lagre, åpne, og gå et halvt døgn med begge
			const int nytt = T(DOGN), hva2 = T(13);
			for (int i = 0; i < DOGN; ++i)
			{
				if (i == nytt && nr % 4 >= 2 && !g.folk.empty() && g.folk.size() < 160)
				{
					const int b2 = Juks::NaermesteBy(g), en = En(); std::string gjort = "ingenting";
					switch (hva2)
					{
					case 0: gjort = "angrep"; if (!g.strid.flokk) Juks::Angrep(g, 2 + T(6), T(2) != 0); break;
					case 1: gjort = "feber"; Syke(30); break;
					case 2: gjort = "drap"; if (!g.strid.flokk) Drapet(en); break;
					case 3: gjort = "fare"; if (const int o = Juks::Offer(g, en); o >= 0) Juks::Farlig(g, en, o); break;
					case 4: gjort = "allianse"; Juks::Allier(g, b2); break;
					case 5: gjort = "slutt på allianse"; Juks::Bryt(g, b2); break;
					case 6: gjort = "reise"; if (Reis(g, b2, 1 + T(3))) ++tall_["reiser"]; break;
					case 7: gjort = "fange"; Juks::Fange(g, b2, 1 + T(100), T(101), T(2) != 0); break;
					case 8: gjort = "handelsfolk"; Juks::Besok(g, nabo::Aerend(T(int(nabo::Aerend::Antall))), 1 + T(4)); break;
					case 10: gjort = "dødsfall"; if (Juks::KanDra(g, en)) Juks::Do(g, en, person::Dodsfall(T(int(person::Dodsfall::Antall)))); break;
					case 11: gjort = "de spør"; Juks::Spor(g, b2); if (T(2)) { byskjerm::Svar w; w.hva = byskjerm::Svar::Enig; w.by = b2; g.Gjennomfor(w); } break;
					case 12: gjort = "tegn"; g.aand.konto.poeng = innflytelse::TAK; g.SendTegn(aand::Tegn(T(int(aand::Tegn::Antall))), innflytelse::Sak(T(int(innflytelse::Sak::Antall)))); break;
					case 9: gjort = "de syke arbeider"; g.sykvalg = sykdom::Valg(T(2)); break;
					}
					h += ", " + std::to_string(dag) + ":" + gjort; Hel(g, h);
				}
				if (i == naar || (g.strid.flokk && slag % 97 == 5))
				{
					const std::string s = g.Lagre(); Bygd k, u; if (k.Last(s) && u.Last(s)) { const Bygd foer = g; Bygd a = foer; int t = 0; for (; t < 700; ++t) { a.Tikk(); k.Tikk(); if (t % 50 == 49 && a.Lagre() != k.Lagre()) break; } if (t < 700) { Bygd p = foer; int q = 0; while (q <= t) { p.Tikk(); u.Tikk(); ++q; if (p.Lagre() != u.Lagre()) break; } Krev(false, "går annerledes etter lagring og åpning", h + ", dag " + std::to_string(dag) + ", tikk " + std::to_string(g.tikk) + (g.strid.flokk ? " under et slag" : "") + ", " + std::to_string(q) + " tikk etter, " + Ulikt(p.Lagre(), u.Lagre())); } else Krev(true, "", ""); }
					else Krev(false, "kan ikke åpnes", h);
				}
				const bool strid = g.strid.flokk != 0; slag = strid ? slag + 1 : 0; if (slag == 2 * DOGN) Krev(false, "slaget tar aldri slutt", h); if (i % 300 == 0) Hel(g, h + ", dag " + std::to_string(dag) + ", tikk " + std::to_string(g.tikk)); if (i == DOGN / 3 && T(3) == 0) SiJa(g);
				g.Tikk();
			}
			if (g.folk.empty() && g.ferder.empty() && tomt < 0) tomt = dag;
		}
		Hel(g, h + ", slutt"); for (const auto& s : g.savnede) { (void)s; ++vekk; } if (tomt >= 0) ++tall_[std::string("bygda ble tom: ") + Navn[hva] + (stor ? ", stor" : ", liten")]; if (g.fanger.size()) ++tall_["har fanger til slutt"];
		tall_[std::string("folk til slutt, ") + Navn[hva] + (stor ? ", stor" : ", liten")] += int(g.folk.size()) + g.Ute(); tall_[std::string("folk fra start, ") + Navn[hva] + (stor ? ", stor" : ", liten")] += start; tall_["savnet til slutt"] += vekk;
	}
	for (const auto& [k, v] : sett) printf("%d ganger: %s\n", v, k.c_str()); for (const auto& [k, v] : tall_) printf("  %s: %d\n", k.c_str(), v);
	printf("samtidig_test %d av %d: %lld sjekker, %d feil\n", del + 1, av, sjekker, feil); return feil != 0;
}
