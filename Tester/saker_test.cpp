// Prøver sakene som venter på svar: at de står der til de er besvart eller fristen er ute, at farene kommer først, og at skjermen kan åpne dem. Kjør fra roten av repoet
#include "../Source/Gardsspill/Kjerne/Saker.h"
#include <algorithm>
#include <cstdio>
#include <sstream>
using namespace gard; using namespace gard::nabo; using byskjerm::Ark;
static long long sjekker = 0; static int feil = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 15) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
static std::string Alt(const Verden& v) { std::ostringstream o; Skriv(o, v); return o.str(); }

int main()
{
	{
		Verden v; Bygda vi; vi.dag = 20; KREV(saker::Venter(v, vi).empty(), "ingen saker i en tom verden");
		v.byer.resize(2); v.vet.resize(2); v.byer[0].navn = "Oakrest"; v.byer[1].navn = "Bloomstead";
		v.tilbud = {1, Stein, 18, Mat, 22, 21}; v.krav.by = 0; v.krav.frist = 22; v.krav.gods[Mat] = 40; v.krav.gods[Stein] = 9;
		auto s = saker::Venter(v, vi); KREV(s.size() == 2, "to saker venter");
		if (s.size() == 2)
		{
			KREV(s[0].fare && s[0].ark == Ark::Krav && s[0].by == 0 && s[0].dager == 2, "kravet står først, selv om handelsfolkene drar før");
			KREV(s[0].tittel == "Oakrest wants an answer" && s[0].linje == "40 food, 9 stone" && s[0].frist == "2 days", "teksten på kravet: " + s[0].tittel + " / " + s[0].linje + " / " + s[0].frist);
			KREV(!s[1].fare && s[1].ark == Ark::Besok && s[1].by == 1 && s[1].ikon == "i_1", "handelsfolkene åpner besøket");
			KREV(s[1].tittel == "Traders from Bloomstead" && s[1].linje == "18 stone for 22 food" && s[1].frist == "1 day", "teksten på tilbudet: " + s[1].linje + " / " + s[1].frist);
		}
		vi.dag = 22; s = saker::Venter(v, vi); KREV(s.size() == 1 && s[0].fare && s[0].frist == "Today", "tilbudet er borte når fristen er ute, og kravet sier i dag");
		vi.dag = 23; KREV(saker::Venter(v, vi).empty(), "kravet er borte når fristen er ute"); vi.dag = 20; v.krav.svart = true; s = saker::Venter(v, vi); KREV(s.size() == 1 && !s[0].fare, "kravet er borte når det er besvart");
		v.krav.svart = false; v.krav.by = 7; v.tilbud.by = -1; KREV(saker::Venter(v, vi).empty(), "en by som ikke finnes, gir ingen sak");
	}
	{
		std::vector<saker::Sak> s(5); for (int i = 0; i < 5; ++i) { s[size_t(i)].by = i; s[size_t(i)].dager = 5 - i; } s[1].fare = true; saker::Ordne(s);
		KREV(s.size() == 3 && s[0].by == 1 && s[1].by == 4 && s[2].by == 3, "høyst tre, farene først og så kortest frist");
	}
	// ekte verdener: en sak er der akkurat når panelet kan svare på den, og er borte etter svaret
	int krav = 0, tilbud = 0, nektet = 0, betalt = 0, byttet = 0;
	for (uint32_t fro = 1; fro <= 40; ++fro)
	{
		const Kart k = LagKart(fro); Bygda vi; vi.dag = 1; vi.x = k.B / 2; vi.y = k.H / 2; vi.folk = 30; vi.voksne = 20; vi.vakter = 2; for (int& g : vi.lager) g = 400; Verden v = NyeByer(k, fro, vi);
		for (size_t i = 0; i < v.byer.size(); ++i) { Se(v, int(i), 1); if (fro % 2) v.byer[i].tillit = -60; }
		for (int dag = 1; dag < 160; ++dag)
		{
			vi.dag = dag; vi.tid = dag / tall::AARSDAGER % 4; NyMorgen(v, vi); const std::string foer = Alt(v); const auto s = saker::Venter(v, vi); KREV(Alt(v) == foer, "å se etter saker endrer ingenting");
			const auto har = [&](Ark a) { const auto n = saker::Venter(v, vi); return std::any_of(n.begin(), n.end(), [a](const saker::Sak& q) { return q.ark == a; }); };
			KREV(har(Ark::Krav) == (v.krav.by >= 0 && !v.krav.svart), "kravet vises så lenge det kan besvares"); KREV(har(Ark::Besok) == (v.tilbud.by >= 0), "tilbudet vises så lenge handelsfolkene er her");
			for (const saker::Sak& q : s)
			{
				(q.fare ? krav : tilbud)++; KREV(!q.tittel.empty() && !q.linje.empty() && !q.frist.empty() && q.dager >= 0, "en lapp mangler tekst"); byskjerm::Valg valg; byskjerm::Apne(v, vi, valg, q.ark, q.by); KREV(valg.side == q.ark, "et klikk åpner saken");
			}
			if (har(Ark::Krav) && dag % 2) { const bool nekt = dag % 3 == 0; if (nekt ? Nekt(v) : Betal(v, vi)) { ++(nekt ? nektet : betalt); KREV(!har(Ark::Krav), "lappen er borte etter svaret"); } }
			if (har(Ark::Besok) && dag % 2 && TaImot(v, vi)) { ++byttet; KREV(!har(Ark::Besok), "lappen er borte etter handelen"); }
		}
	}
	KREV(krav && tilbud && nektet && betalt && byttet, "alt ble prøvd"); printf("krav %d, tilbud %d, nektet %d, betalt %d, byttet %d\n", krav, tilbud, nektet, betalt, byttet);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
