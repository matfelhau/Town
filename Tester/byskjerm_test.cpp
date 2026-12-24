// Prøver panelene for andre byer: at all tekst får plass, at ingenting vises som spilleren ikke vet, og at vilkårlig klikking aldri lager eller mister varer. Kjør fra roten av repoet, for den leser breddene på bokstavene i Content/Bilder/ark.txt
#include "../Source/Gardsspill/Kjerne/Byskjerm.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::byskjerm;
static long long sjekker = 0; static int feil = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 15) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
static int Slump(uint32_t& r, int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return int(r % uint32_t(n)); }
static int BOKSTAV[256] = {};
static double Bredde(const std::string& t) { double b = 0; for (unsigned char c : t) b += (c == ' ' ? 3 : BOKSTAV[c]) + 1; return std::max(0.0, b - 1); }
static std::string Navn(const Innbygger& q) { static const char* N[] = {"Bartholomew", "Ada", "Wilhelmina", "Theodora", "Bo"}; return N[(q.nr + q.fro) % 5]; }

// En side om en allianse med alt fra tomt til fullt, også når byen ikke er enig med seg selv
static Paktside Paktprove(uint32_t r, int dag)
{
	Paktside p; p.kjenner = Slump(r, 4) > 0; p.alliert = Slump(r, 3) == 0; p.tilbud = !p.alliert && Slump(r, 3) == 0; p.siden = std::max(0, dag - Slump(r, 40)); p.frist = Slump(r, 3); p.krever = VENN + 15 * Slump(r, 5); p.bytter = Slump(r, 4); p.byttegrense = 3; if (Slump(r, 2)) { p.vaar = "Bartholomew"; p.deres = "Wilhelmina"; } for (int i = Slump(r, 4); i > 0; --i) p.uvenner.push_back("Coldharrows");
	static const char* HVORFOR[] = {"Remembers their kindness", "Remembers what they did", "Has a friend there"}; p.nei = Slump(r, 14); p.ja = Slump(r, 60); if (!(p.ja + p.nei)) p.ja = 1; for (int i = 0; i < p.ja + p.nei; ++i) p.stemmer.push_back({i % 2 ? "Bartholomew" : "Wilhelmina", i >= p.nei, 10, HVORFOR[i % 3]}); if (!p.alliert && Slump(r, 2)) p.hvorfor = "No one here has a friend there yet"; return p;
}

// En fast handel med og uten avtale, med alle grunner til at det ikke går
static Handelsside Fastprove(uint32_t r, int dag, const byhandel::Vilkaar& v)
{
	Handelsside p; const Paktside q = Paktprove(r, dag); p.stemmer = q.stemmer; p.ja = q.ja; p.nei = q.nei; p.v = v; p.v.faarAntall = 1 + Slump(r, 32); p.avtale = Slump(r, 2); p.kan = Slump(r, 2); p.siden = std::max(1, dag - 20); p.neste = dag + Slump(r, 4); if (p.avtale) { p.slutt = Slump(r, 2); p.venter = !p.kan && Slump(r, 2); p.handler = Slump(r, 30); p.uteblitt = Slump(r, 2); if (p.v.gir == p.v.faar) p.v.faar = Gods((p.v.gir + 1) % GODS); }
	if (Slump(r, 4)) { p.vet.dag = std::max(0, dag - Slump(r, 6)); p.vet.mangler = Slump(r, GODS + 1) - 1; p.vet.mye = Slump(r, GODS + 1) - 1; if (p.vet.mye == p.vet.mangler) p.vet.mye = -1; } if (!p.avtale) p.hvorfor = byhandel::Tekst(byhandel::Hinder(Slump(r, int(byhandel::Hinder::Antall)))); return p;
}

static int bilder = 0;
static void Plass(const Skjerm& s, const Omgivelser& o, const std::string& hvor)
{
	if (s.deler.empty()) return; KREV(s.x >= 0 && s.y >= 0 && s.x + s.b <= o.bredde && s.y + s.h <= 540, hvor + ": panelet er utenfor flaten");
	struct Boks { double x, y, b, h; const std::string* t; }; std::vector<Boks> ord;
	for (size_t i = 0; i < s.deler.size(); ++i)
	{
		const Del& d = s.deler[i]; double x = d.x, y = d.y, b = d.b, h = d.h; if (d.slag == Del::Tekst) { b = Bredde(d.ord) * d.str; h = 9 * d.str; x -= b * d.just; for (unsigned char c : d.ord) KREV(c == ' ' || BOKSTAV[c], hvor + ": bokstaven finnes ikke: " + d.ord); } if (d.slag == Del::Ikon) continue;
		KREV(x >= s.x - 2 && x + b <= s.x + s.b + 2 && y >= s.y - 2 && y + h <= s.y + s.h + 2, hvor + ": utenfor panelet: " + d.ord); if (d.slag == Del::Tekst) ord.push_back({x, y, b, h, &d.ord});
	}
	for (size_t i = 0; i < ord.size(); ++i) for (size_t j = 0; j < i; ++j) { const Boks &a = ord[i], &c = ord[j]; KREV(a.x + a.b <= c.x || c.x + c.b <= a.x || a.y + a.h <= c.y || c.y + c.h <= a.y, hvor + ": to tekster oppå hverandre: «" + *a.t + "» og «" + *c.t + "»"); }
	for (const Knapp& k : s.knapper) { KREV(k.x >= s.x && k.x + k.b <= s.x + s.b && k.y >= s.y && k.y + k.h <= s.y + s.h, hvor + ": en knapp er utenfor panelet"); for (const Knapp& m : s.knapper) if (&m < &k) KREV(k.x + k.b <= m.x || m.x + m.b <= k.x || k.y + k.h <= m.y || m.y + m.h <= k.y, hvor + ": to knapper oppå hverandre"); }
	if (const auto& q = s.bilde; q.by >= 0) // bildet av byen dekker verken tekst eller knapper
	{
		++bilder; KREV(q.b >= 200 && q.h >= 40 && q.x >= s.x && q.x + q.b <= s.x + s.b && q.y >= s.y && q.y + q.h <= s.y + s.h, hvor + ": bildet er utenfor panelet");
		for (const Boks& a : ord) KREV(a.x + a.b <= q.x || q.x + q.b <= a.x || a.y + a.h <= q.y || q.y + q.h <= a.y, hvor + ": bildet dekker «" + *a.t + "»"); for (const Knapp& k : s.knapper) KREV(k.x + k.b <= q.x || q.x + q.b <= k.x || k.y + k.h <= q.y || q.y + q.h <= k.y, hvor + ": bildet dekker en knapp");
		for (const Del& d : s.deler) if (d.slag == Del::Ansikt) KREV(d.x + d.b <= q.x || q.x + q.b <= d.x || d.y + d.h <= q.y || q.y + q.h <= d.y, hvor + ": bildet dekker et ansikt");
	}
}

int main()
{
	{ std::ifstream f("Content/Bilder/ark.txt"); std::string l; while (std::getline(f, l)) if (l[0] == '#' && l.size() > 2 && l[1] >= '0' && l[1] <= '9') { int c, x, y, b; char k; std::istringstream i(l); i >> k >> c >> x >> y >> b; if (c > 0 && c < 256) BOKSTAV[c] = b; } if (!BOKSTAV['a']) { printf("FEIL: fant ikke bokstavene\n"); return 1; } }
	std::map<int, int> gjort; std::set<int> sider; long long klikk = 0; int flest = 0, rullet = 0, mange = 0, besokt = 0;
	for (uint32_t fro = 1; fro <= 24; ++fro)
	{
		uint32_t rng = fro * 7919; const Kart k = LagKart(fro); Bygda vi; vi.dag = 1; vi.x = k.B / 2; vi.y = k.H / 2; vi.folk = 12 + Slump(rng, 30); vi.voksne = vi.folk * 2 / 3; vi.vakter = Slump(rng, 6); for (int& g : vi.lager) g = 60 + Slump(rng, 400);
		Verden v = NyeByer(k, fro, vi); Dagbok dagbok; Valg q; Omgivelser o; o.maal = Bredde; o.navn = Navn; int naa = 1; o.pakt = [&](int by) { return Paktprove(uint32_t(by + 1) * 2654435761u + uint32_t(naa) * 40503u, naa); }; o.handel = [&](int by, const byhandel::Vilkaar& f, bool stemmer) { KREV(f.gir != f.faar && f.girAntall >= byhandel::MINST && f.girAntall <= byhandel::MEST, "et forslag som ikke går an"); Handelsside p = Fastprove(uint32_t(by + 1) * 2654435761u + uint32_t(naa) * 7919u, naa, f); if (!stemmer) p.stemmer.clear(); return p; }; o.venner = [&](int by) { std::vector<Byvenn> l; for (const Innbygger& p : v.byer[size_t(by)].folk) if (int(l.size()) < (naa + by) % 4) l.push_back({p, "Bartholomew"}); return l; }; long long laget[GODS] = {}, brukt[GODS] = {}; int foer[GODS]; std::copy_n(vi.lager, int(GODS), foer);
		Plass(Lag(v, vi, dagbok, Valg{Ark::Byer}, o), o, "ingen kjente"); Plass(Lag(v, vi, dagbok, Valg{Ark::Nytt}, o), o, "ingen nyheter");
		if (fro % 3) for (size_t i = 0; i < v.byer.size(); ++i) if (Slump(rng, 3)) Se(v, int(i), 1);
		if (fro % 4 == 1) for (By& b : v.byer) { b.tillit = Slump(rng, 160) - 110; b.hat = b.tillit < -50 ? 40 : 0; } if (fro % 4 == 2) for (const By& b : v.byer) if (b.folk.size() > 3) for (int j = 0; j < 2; ++j) v.rivaler.push_back({Rival::Grunn(j), b.folk[size_t(j)], int(&b - v.byer.data()), 1, 2 - j, 1, j + 2});
		for (int dag = 1; dag < 100; ++dag)
		{
			if (fro % 5 == 0) for (size_t i = 0; i < v.byer.size(); i += 2) v.byer[i].alliert = v.vet[i].alliert = true; vi.dag = naa = dag; vi.tid = dag / tall::AARSDAGER % 4;
			for (const Flokk& f : v.flokker) { int x, y; double a, b; Hvor(v, f, vi, 500, x, y); Hvor(v, f, vi, 0.5, a, b); KREV(std::abs(a - x) <= 1.0 && std::abs(b - y) <= 1.0, "skjermen og reglene er enige om hvor flokken er"); }
			for (const Nyhet& n : NyMorgen(v, vi))
			{
				dagbok.Legg(v, n, dag); if (n.slag != Nyhet::Handler && n.slag != Nyhet::Krever) for (int g = 0; g < GODS; ++g) { vi.lager[g] += n.gods[g]; (n.gods[g] > 0 ? laget : brukt)[g] += std::abs(n.gods[g]); } if (n.slag == Nyhet::Hjem) vi.voksne += n.tall;
				if (n.slag == Nyhet::Handler) Apne(v, vi, q, Ark::Besok); else if (n.slag == Nyhet::Krever) Apne(v, vi, q, Ark::Krav); else if (q.side == Ark::Lukket) Apne(v, vi, q, Slump(rng, 3) ? Ark::Byer : Ark::Nytt);
			}
			if (q.side == Ark::Lukket) Apne(v, vi, q, Ark::Byer); if (Slump(rng, 4) == 0 && !Kjente(v, vi).empty()) Apne(v, vi, q, Slump(rng, 5) ? Ark(3 + Slump(rng, 4)) : Slump(rng, 2) ? Ark::Allianse : Ark::Fast);
			{
				// hver by står ett sted i listen, i riktig gruppe, og alle kan nås ved å rulle
				Valg l{Ark::Byer}; l.tomme = dag % 2; const std::vector<Listerad> k = Byliste(v, vi, l); std::set<int> sett; int tomme = 0, titler = 0, venter = -1; std::string gruppe; std::set<std::string> grupper; for (int by : Kjente(v, vi)) tomme += !v.vet[size_t(by)].lever; for (size_t i = 0; i < k.size(); ++i) { titler += k[i].slag == Listerad::Tittel; if (k[i].slag == Listerad::By) KREV(sett.insert(k[i].by).second, "en by står to ganger i listen"); if (k[i].slag == Listerad::Tittel) grupper.insert(gruppe = k[i].navn); if (k[i].slag == Listerad::By && v.vet[size_t(k[i].by)].lever && v.vet[size_t(k[i].by)].kjenner && v.vet[size_t(k[i].by)].alliert && (v.krav.by != k[i].by || v.krav.svart)) { KREV(gruppe == "Allies", "en alliert står under " + gruppe); besokt += v.tilbud.by == k[i].by; } if (k[i].slag == Listerad::By && v.krav.by == k[i].by && !v.krav.svart) venter = int(i); }
				KREV(int(sett.size()) == int(Kjente(v, vi).size()) - (l.tomme ? 0 : tomme), "listen mangler en by, eller viser tomme steder som er lukket"); KREV(titler <= 6, "for mange grupper"); KREV(int(grupper.size()) == titler, "samme gruppe står to ganger"); if (venter >= 0) KREV(venter <= 2 && std::string(k[0].navn) == "Waiting for an answer", "en by som venter på svar, står ikke øverst");
				std::set<int> naadd; for (int i = 0, foer1 = -1; l.rull != foer1; ++i) { foer1 = l.rull; for (const Knapp& kn : Lag(v, vi, dagbok, l, o).knapper) if (kn.nr >= 100) naadd.insert(kn.nr - 100); Rull(v, vi, dagbok, l, 1); } KREV(naadd == sett, "en by kan ikke nås ved å rulle"); flest = std::max(flest, int(sett.size())); rullet += l.rull > 0;
			}
			if (dag % 9 == 0 && !Kjente(v, vi).empty()) // alle de voksne kan ses, både med knappen og med musehjulet
			{
				Valg a; Apne(v, vi, a, Ark::Allianse); const size_t alle = o.pakt(a.by).stemmer.size(); Omgivelser m = o; m.bredde = 960; const auto navn = [&] { size_t n = 0; for (const Del& d : Lag(v, vi, dagbok, a, m).deler) n += d.slag == Del::Tekst && (d.ord == "Bartholomew" || d.ord == "Wilhelmina"); return n; };
				size_t sett = navn(); int trykk = 0; for (int sist = 0; trykk < 20; ++trykk) { const Skjerm s = Lag(v, vi, dagbok, a, m); const Knapp* f = nullptr; for (const Knapp& kn : s.knapper) if (kn.nr == 90) f = &kn; if (!f) break; m.musx = f->x + 5; m.musy = f->y + 5; Klikk(v, vi, dagbok, a, m); if (a.stemme <= sist) break; sett += size_t(a.stemme - sist); sist = a.stemme; }
				KREV(sett == alle && a.stemme == 0, "ikke alle de voksne kan ses på siden om alliansen"); Rull(v, vi, dagbok, a, 1000, m); KREV(navn() + size_t(a.stemme) == alle, "rullet forbi den siste"); Rull(v, vi, dagbok, a, -1000, m); KREV(a.stemme == 0, "rullet ikke tilbake"); mange += trykk > 1;
			}
			o.bredde = Slump(rng, 3) ? 960 : 720 + Slump(rng, 500); o.utstyr = Slump(rng, 60); for (int& r : o.rom) r = Slump(rng, 2) ? 0 : Slump(rng, 40);
			for (const Linje& l : dagbok.linjer) KREV(l.slag == Nyhet::Handler ? Gjelder(v, l) == (v.tilbud.by == l.by) : l.slag == Nyhet::Krever ? Gjelder(v, l) == (v.krav.by == l.by && !v.krav.svart) : true, "en beskjed blir stående etter at saken er over"); for (const Linje& l : dagbok.linjer) if (l.slag == Nyhet::Angriper) KREV(Gjelder(v, l) == std::any_of(v.flokker.begin(), v.flokker.end(), [&](const Flokk& f) { return f.slaass && (f.fra == l.by || f.til == l.by); }), "angriperne er her bare så lenge slaget varer"); if (v.flokker.empty()) for (const Linje& l : dagbok.linjer) KREV(!Gjelder(v, l) || (l.slag != Nyhet::Paavei && l.slag != Nyhet::Truer && l.slag != Nyhet::Besok), "noen er på vei, men det finnes ingen flokk");
			for (int i = 0; i < 12; ++i)
			{
				const Skjerm s = Lag(v, vi, dagbok, q, o); if (s.deler.empty()) break; sider.insert(int(q.side)); Plass(s, o, "side " + std::to_string(int(q.side)));
				for (const Del& d : s.deler) if (d.slag == Del::Tekst) for (size_t b = 0; b < v.byer.size(); ++b) if (v.vet[b].dag < 0) KREV(d.ord.find(v.byer[b].navn) == std::string::npos, "viser en by ingen har hørt om: " + d.ord);
				const Knapp& kn = s.knapper[size_t(Slump(rng, int(s.knapper.size())))]; o.musx = kn.x + kn.b / 2; o.musy = kn.y + kn.h / 2; if (Slump(rng, 9) == 0) o.musx = Slump(rng, 960); Plass(Lag(v, vi, dagbok, q, o), o, "med musa over, side " + std::to_string(int(q.side)));
				const bool kan = kn.kan; const std::string hvorfor = kn.hvorfor; Bygda da = vi; const Svar u = Klikk(v, vi, dagbok, q, o); ++klikk; ++gjort[u.hva]; if (u.hva == Svar::Ingen && o.musx == kn.x + kn.b / 2) KREV(!kan, "en knapp som kan brukes, gjorde ingenting"); 
				for (int g = 0; g < GODS; ++g) { KREV(u.tar[g] >= 0 && u.faar[g] >= 0 && u.tar[g] <= da.lager[g], "tar mer enn det finnes"); vi.lager[g] += u.faar[g] - u.tar[g]; laget[g] += u.faar[g]; brukt[g] += u.tar[g]; }
				if (u.hva == Svar::Sendt) { bool finnes = false; for (const Flokk& f : v.flokker) finnes |= f.id == u.flokk && f.folk == u.folk && f.fra == VI; KREV(finnes, "flokken finnes ikke"); vi.voksne -= u.folk; KREV(vi.voksne > 0, "alle dro"); vi.vakter = std::min(vi.vakter, vi.voksne); }
				if (Slump(rng, 5) == 0) Rull(v, vi, dagbok, q, Slump(rng, 7) - 3, o); KREV(q.rull >= 0 && q.stemme >= 0, "rullet for langt opp"); if (q.side == Ark::Lukket) break;
			}
			for (int g = 0; g < GODS; ++g) { KREV(vi.lager[g] == foer[g] + laget[g] - brukt[g] && vi.lager[g] >= 0, "varer ble borte eller doblet i bygda"); KREV(v.inn[g] == brukt[g] && v.ut[g] == laget[g], "Verden og bygda er ikke enige om varene"); }
		}
		std::stringstream f; dagbok.Skriv(f); Dagbok inn; KREV(inn.Les(f) && inn.linjer == dagbok.linjer, "nyhetene ble ikke like etter lasting"); std::istringstream galt("3\n1 1 0 2 x\n"); KREV(!inn.Les(galt) && inn.linjer == dagbok.linjer, "tok imot en ødelagt liste");
	}
	{
		// et angrep som ble slått tilbake, er gode nyheter. Et som ikke ble det, haster
		Verden v; v.byer.resize(1); v.byer[0].navn = "Larkfield"; Nyhet n; n.slag = Nyhet::Angrepet; n.by = 0; for (const bool vant : {false, true}) for (const int doede : {0, 1, 3}) for (const int skadde : {0, 1, 4}) { n.vant = vant; n.doede = doede; n.skadde = skadde; const Linje l{1, 1, 0, n.slag, Tekst(v, n)}; const bool bra = vant && !doede; KREV(Vant(l) == vant && Haster(l) == !bra && (Tone(l) == Tone(n.slag)) == !bra, "feil farge på et angrep"); }
	}
	KREV(mange > 20, "aldri flere voksne enn det er plass til"); KREV(besokt > 0, "ingen allierte kom på besøk"); KREV(flest > 8 && rullet > 0, "listen ble aldri lang nok til å rulle"); KREV(sider.size() == 10, "ikke alle sidene ble prøvd"); KREV(bilder > 0, "det ble aldri plass til et bilde av byen"); for (int h : {Svar::Sendt, Svar::Byttet, Svar::Betalt, Svar::Nektet, Svar::Vis, Svar::Enig, Svar::Avslutt}) KREV(gjort[h] > 0, "aldri prøvd: svar " + std::to_string(h));
	printf("byskjerm: %lld sjekker, %d feil. %lld klikk, %d flokker sendt, %d bytter, %d krav betalt og %d avslått, %d bilder av byer\n", sjekker, feil, klikk, gjort[Svar::Sendt], gjort[Svar::Byttet], gjort[Svar::Betalt], gjort[Svar::Nektet], bilder); return feil ? 1 : 0;
}
