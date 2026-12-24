// Prøver kartlappen: linjen kan skrives og leses, tull avvises, og samme linje gir samme land på samme sted, uansett hva som er utforsket først
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
using namespace gard;
static int feil = 0, sjekker = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok) { ++feil; printf("FEIL: %s\n", hva.c_str()); } }

// Landet rundt et sted: biom, vann og det som vokser der
static std::string Landet(const Bygd& g, int x, int y, int r)
{
	std::string u; for (int j = std::max(0, y - r); j <= std::min(g.H - 1, y + r); ++j) for (int i = std::max(0, x - r); i <= std::min(g.B - 1, x + r); ++i) { const Ting* t = g.Paa(i, j); u += char('a' + int(g.BiomPaa(i, j))); u += g.vann[size_t(j) * g.B + i] ? '~' : t ? char('A' + int(t->slag)) : '.'; }
	return u;
}

int main()
{
	using kartlapp::Lapp; Lapp l{4294967295u, 341, 8190, 8203, 14, "0.9 abc1234"}, m;
	Krev(kartlapp::Skriv(l) == "seed 4294967295 map 341 tile 8190,8203 day 14 version 0.9 abc1234", "linjen er som avtalt");
	Krev(kartlapp::Les(kartlapp::Skriv(l), m) && m.fro == l.fro && m.felt == l.felt && m.x == l.x && m.y == l.y && m.dag == l.dag && m.versjon == l.versjon, "linjen kan leses igjen");
	Krev(kartlapp::Les("Her er feilen: seed 77 map 41 tile 5,6 day 2 version 0.8\nhilsen", m) && m.fro == 77 && m.felt == 41 && m.x == 5 && m.y == 6 && m.versjon == "0.8", "linjen finnes midt i annen tekst");
	Krev(kartlapp::Les(" 1234\r\n", m) && m.fro == 1234 && m.felt == 0 && m.x < 0 && kartlapp::Les("seed 9", m) && m.fro == 9 && m.x < 0, "bare frøet er nok");
	m = {}; m.fro = 5; for (const char* t : {"", " ", "seed", "seed ", "seed x", "seed 0", "0", "-4", "12 34", "4294967296", "99999999999999999999999", "seed 1 tile 5", "seed 1 tile 5,", "seed 1 tile -1,4", "seed 1 map", "seed 1 map ", "seed 12abc", "reseed 4", "hei"}) Krev(std::string(t) == "seed 1 map" || !kartlapp::Les(t, m), std::string("avvises: ") + t);
	m = {}; Krev(!kartlapp::Les(std::string(5000, '7'), m) && !kartlapp::Les("seed 1 " + std::string(5000, 'a'), m) && m.fro == 0, "for lang tekst avvises, og ut røres ikke");

	for (const uint32_t fro : {7u, 1234u, 4000000001u}) for (const int felt : {41, Bygd::STOR})
	{
		const std::string hvor = "frø " + std::to_string(fro) + ", " + std::to_string(felt) + " felt"; Bygd a; a.NyVerden(fro, felt); const Ting ild = a.ting.at(a.Alle(Slag::Baal)[0]);
		const int x = ild.x + 170, y = ild.y - 120; Juks::Avdekk(a, ild.x - 150, ild.y + 100, 40); Juks::Avdekk(a, x, y, 40); // andre steder først
		const Lapp n = Juks::Lapp(a, x, y, "prøve"); Lapp igjen; Krev(n.fro == fro && n.felt == felt && n.dag == a.Dag() && kartlapp::Les(kartlapp::Skriv(n), igjen), hvor + ": bygda gir en lapp");
		Bygd b; Krev(Juks::FraLapp(b, igjen) && b.B == a.B && b.H == a.H && b.Kjent(x, y), hvor + ": lappen gir et kart der stedet er kjent"); Krev(Landet(a, x, y, 20) == Landet(b, x, y, 20), hvor + ": landet er det samme");
		Bygd c; Krev(c.Last(a.Lagre()), hvor + ": lagringen åpnes"); const Lapp o = Juks::Lapp(c, x, y, "prøve"); Krev(o.fro == fro && o.felt == felt, hvor + ": lappen er den samme etter lagring");
		for (int i = 0; i < 300; ++i) b.Tikk(); Bygd d; Krev(d.Last(b.Lagre()), hvor + ": den nye bygda går, og kan lagres");
	}
	Bygd a, b; a.NyVerden(7, 41); b.NyVerden(8, 41); const Ting ild = a.ting.at(a.Alle(Slag::Baal)[0]); Krev(Landet(a, ild.x, ild.y, 20) != Landet(b, ild.x, ild.y, 20), "et annet frø gir et annet land");
	Bygd dal; dal.NyVerden(7); Krev(Juks::Lapp(dal, 5, 5, "").fro == 0, "den faste dalen har ikke noe frø"); const std::string for_ = dal.Lagre();
	for (const Lapp& u : {Lapp{}, Lapp{5, 3, -1, -1, 0, ""}, Lapp{5, 40, -1, -1, 0, ""}, Lapp{5, 87, -1, -1, 0, ""}, Lapp{5, 1 << 20, -1, -1, 0, ""}, Lapp{5, 41, 1 << 20, 4, 0, ""}}) Krev(!Juks::FraLapp(dal, u) && dal.Lagre() == for_, "en umulig lapp avvises, og bygda røres ikke");
	printf("kartlapp_test: %d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
