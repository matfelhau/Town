// Prøver arv av utseende, klesvalget og at alle lagene klærne trenger, finnes. Kjør fra roten av repoet, for den leser Content/Bilder/deler.bin
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include "../Source/Gardsspill/Kjerne/Person.h"
#include "../Source/Gardsspill/Kjerne/Utseende.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
using namespace gard::utseende; using namespace gard::drakt; namespace familie = gard::familie; namespace person = gard::person;

static int feil = 0;
#define KREV(ok, hva) do { if (!(ok) && ++feil <= 20) std::cout << "FEIL: " << (hva) << "\n"; } while (0)
static Utseende U(const char* navn) { const familie::Voksen* v = familie::FinnVoksen(navn); return FraFigur(v->figur, v->navn); }

static void Arv()
{
	for (const familie::Voksen& a : familie::Voksne()) for (const familie::Voksen& b : familie::Voksne()) if (a.kvinne && !b.kvinne)
	{
		const Utseende m = U(a.navn), f = U(b.navn); const std::string h = std::string(a.navn) + " og " + b.navn; const int lys = std::min(Hud(m.g), Hud(f.g)), mork = std::max(Hud(m.g), Hud(f.g)); const Haarfarge hm = Haar(m.g), hf = Haar(f.g);
		const auto Lyst = [](Haarfarge x) { return x == Haarfarge::Blond || x == Haarfarge::Lys || x == Haarfarge::Rod; };
		for (uint32_t i = 0; i < 300; ++i)
		{
			const Utseende k = NyttBarn(m, f, i * 7919u + 3u); KREV(k == NyttBarn(m, f, i * 7919u + 3u), h + ": samme tall skal gi samme barn"); KREV(k.fast == -1, h + ": barnet er ikke en av de 24");
			KREV(Hud(k.g) >= lys - 3 && Hud(k.g) <= mork + 3, h + ": huden er utenfor foreldrenes"); if (mork - lys > 40) KREV(Hud(k.g) > lys + 10 && Hud(k.g) < mork - 10, h + ": barnet skal være imellom");
			if (Lyst(hm) && Lyst(hf)) KREV(Lyst(Haar(k.g)), h + ": to med lyst hår fikk et barn med mørkt"); if (hm == Haarfarge::Rod && hf == Haarfarge::Rod) KREV(Haar(k.g) == Haarfarge::Rod, h + ": to rødhårede får rødhårede barn");
			if (hm == Haarfarge::Svart && hf == Haarfarge::Svart) KREV(!Lyst(Haar(k.g)), h + ": to med svart hår fikk et lyst barn");
			KREV(Oye(k.g) <= std::max({Oye(m.g), Oye(f.g), Hud(k.g) > 55 ? 3 : 0}), h + ": øynene er mørkere enn hos begge foreldrene"); if (Oye(m.g) < 2 && Oye(f.g) < 2 && lys < 40 && mork < 40) KREV(Oye(k.g) < 2, h + ": to med blå øyne fikk et barn med brune");
			KREV(Krus(k.g) >= std::min(Krus(m.g), Krus(f.g)) - 1 && Krus(k.g) <= std::max(Krus(m.g), Krus(f.g)) + 1, h + ": håret krøller seg feil");
		}
	}
	// søsken kan være ulike, og et trekk kan hoppe over et ledd
	std::set<int> haar, oye; const Utseende a = NyttBarn(U("Liv"), U("Omar"), 5), b = NyttBarn(U("Freya"), U("Kai"), 9); for (uint32_t i = 0; i < 500; ++i) { const Utseende k = NyttBarn(a, b, i); haar.insert(int(Haar(k.g))); oye.insert(Oye(k.g)); }
	KREV(haar.size() >= 3 && oye.size() >= 2, "arv: barnebarna skal kunne være ulike"); KREV(Haar(a.g) != Haarfarge::Rod && haar.count(int(Haarfarge::Blond)), "arv: lyst hår skal kunne hoppe over et ledd");
	// i mange ledd holder huden seg innenfor det slekten startet med
	std::vector<Utseende> l = {U("Freya"), U("Finn"), U("Liv"), U("Erik")}; uint32_t s = 1; for (int ledd = 0; ledd < 60; ++ledd) { std::vector<Utseende> n; for (int i = 0; i < 4; ++i) n.push_back(NyttBarn(l[size_t(i)], l[size_t((i + 1) % 4)], s += 101)); l = n; for (const Utseende& u : l) { KREV(Hud(u.g) < 34, "slekt: lyse foreldre skal ikke få mørke etterkommere"); KREV(int(Haar(u.g)) >= int(Haarfarge::Rod), "slekt: lyst hår ble mørkt"); KREV(Oye(u.g) <= 2, "slekt: lyse øyne ble brune"); } }
}

static void Klaer(const Lager& L)
{
	std::set<std::string> navn, uvanlig; std::map<int, std::set<std::string>> jobb; long long flate = 0, bilder = 0;
	const auto Prov = [&](const Utseende& u, const Kledning& k, bool tegn) { const Drakt d = Kle(u, k); KREV(d == Kle(u, k), "klær: samme person skal være kledd likt"); for (int s = 0; s < STILLINGER; ++s) { for (const std::string& n : L.Lag(d, Stilling(s))) { if (!L.Har(n) && uvanlig.insert(n).second) KREV(false, "klær: mangler laget " + n); navn.insert(n); } if (tegn) { const Bilde b = L.Tegn(d, Stilling(s)); KREV(b.b > 20 && b.b <= 76 && b.h > 30 && b.h <= 76 && b.rgba.size() == size_t(b.b * b.h * 4) && b.fotx > 0 && b.fotx < b.b, "bilde: feil størrelse"); flate += (b.b + 2) * (b.h + 2); ++bilder; } } return d; };
	for (const familie::Voksen& v : familie::Voksne()) for (int f = 0; f < person::FAG; ++f) for (bool vinter : {false, true}) Prov(U(v.navn), {v.kvinne, false, v.gammel, f, vinter}, f < 2);
	for (uint32_t i = 0; i < 4000; ++i) { const Utseende u = Fremmed(i * 31u); for (bool kv : {false, true}) for (bool vinter : {false, true}) { Prov(u, {kv, true, false, 0, vinter}, i % 40 == 0); Prov(u, {kv, false, i % 5 == 0, int(i % uint32_t(person::FAG)), vinter}, i % 40 == 0); } }
	KREV(navn.size() > 350, "klær: for få lag er i bruk, " + std::to_string(navn.size()));
	const auto Finnes = [](const std::vector<Plagg>& l, const char* n) { for (const Plagg& p : l) if (p.navn == n) return true; return false; };
	for (uint32_t i = 0; i < 300; ++i)
	{
		const Utseende u = Fremmed(i); const Drakt fri = Kle(u, {i % 2 == 0}), v = Kle(u, {i % 2 == 0, false, false, 0, true}), barn = Kle(u, {i % 2 == 0, true}), g = Kle(u, {i % 2 == 0, false, true});
		KREV(Finnes(v.liv, "kaape") && v.hansker >= 0 && !v.hatt.empty() && !v.hals.empty(), "vinter: noen mangler varme klær"); KREV(!Finnes(fri.liv, "kaape"), "sommer: noen går i kåpe");
		KREV(barn.hud == fri.hud && barn.haar == fri.haar && barn.iris == fri.iris, "oppvekst: barnet blir en annen når det vokser opp"); KREV(barn.skjegg.empty() && barn.kropp == 'c' && barn.hatt.empty(), "barn: feil klær"); KREV(g.haar == Haarfarge::Hvit && g.gammel, "gammel: håret blir hvitt"); if (i % 2 == 0) KREV(fri.skjegg.empty(), "skjegg på en kvinne");
		for (int f = 1; f < person::FAG; ++f) { const Drakt a = Kle(u, {i % 2 == 0, false, false, f, false}); KREV(!(a == fri), "jobb: ser lik ut som uten jobb"); KREV(a.haar == fri.haar && a.farge[int(Plass::Topp)] == fri.farge[int(Plass::Topp)], "jobb: de egne klærne skal være de samme"); KREV(Kle(u, {i % 2 == 0, true, false, f, false}) == barn, "barn: skal ikke ha arbeidstøy"); if (!i) { std::string n = a.hatt + "|"; for (const Plagg& p : a.liv) if (p.ekstra || p.navn == "verktoy" || p.navn == "baerer") n += p.navn; KREV(jobb[0].insert(n + std::to_string(a.kappe) + std::to_string(a.farge[int(Plass::Ekstra)])).second, std::string("jobb: ser lik ut som en annen, ") + person::Fagnavn(person::Fag(f))); } }
	}
	std::set<std::string> like; for (uint32_t i = 0; i < 1000; ++i) like.insert(Kle(Fremmed(i), {i % 2 == 0}).Nokkel()); KREV(like.size() > 990, "klær: for mange ser like ut"); like.clear(); for (const familie::Voksen& v : familie::Voksne()) like.insert(Kle(U(v.navn), {v.kvinne, false, v.gammel}).Nokkel()); KREV(like.size() == 24, "de 24 skal være ulike");
	const auto t1 = std::chrono::steady_clock::now(); int n = 0; for (uint32_t i = 0; i < 100; ++i) for (int s = 0; s < STILLINGER; ++s) n += L.Tegn(Kle(Fremmed(i), {i % 2 == 0}), Stilling(s)).b > 0;
	const double per = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t1).count() / n; const double snitt = double(flate) / double(bilder);
	std::cout << navn.size() << " lag i bruk. Et bilde tar " << int(per) << " mikrosekunder og " << int(snitt) << " piksler. 100 folk i alle stillinger: " << int(snitt * 100 * STILLINGER / 2048 * 1.08) << " rader på arket\n";
}

static void Lagring(const std::vector<uint8_t>& fil)
{
	for (uint32_t i = 0; i < 300; ++i) { const Utseende u = i < 24 ? U(familie::Voksne()[i].navn) : NyttBarn(Fremmed(i), Fremmed(i + 9), i); std::stringstream s; Skriv(s, u); Utseende v; KREV(Les(s, v) && u == v, "lagring: ble ikke likt"); }
	for (const char* t : {"", "1 2 3", "101 0 0 0 0 0 0 0 0 0 0 0 -1 0 0 1 5 ", "0 0 0 0 0 0 0 0 0 0 0 0 24 0 0 1 5 ", "0 0 0 0 0 0 0 0 0 0 0 0 -1 0 0 99 5 "}) { std::stringstream s(t); Utseende v = Fremmed(3); const Utseende w = v; KREV(!Les(s, v) && v == w, "lagring: godtok noe ugyldig"); }
	Lager L; for (size_t n : {size_t(0), size_t(5), size_t(500), fil.size() / 2, fil.size() - 1}) KREV(!L.Les(fil.data(), n), "deler: en avkuttet fil skal avvises");
	// gamle bygder: barna beholder farge fra figuren, og de 24 er seg selv
	KREV(Haar(FraFigur("barn1", "Pip").g) == Haarfarge::Blond && Hud(FraFigur("barn3", "Odd").g) == 100, "gammelt barn: skal ligne på figuren"); KREV(U("Bo").fast == 12 && FraFigur("bo", "Pip").fast == -1 && Haar(FraFigur("bo", "Pip").g) == Haarfarge::Rod, "gammel voksen: skal ligne på figuren");
	KREV(FraEndelse("") == Stilling::Vanlig && FraEndelse("_t") == Stilling::Doser && FraEndelse("_x") == Stilling::Skvett, "stilling: endelsene er feil");
}

int main()
{
	std::ifstream f("Content/Bilder/deler.bin", std::ios::binary); const std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {}); Lager L; if (!L.Les(d.data(), d.size())) { std::cout << "FEIL: kan ikke lese Content/Bilder/deler.bin\n"; return 1; }
	Arv(); Klaer(L); Lagring(d); std::cout << (feil ? "FEIL: " + std::to_string(feil) : std::string("UTSEENDE OK")) << "\n"; return feil != 0;
}
