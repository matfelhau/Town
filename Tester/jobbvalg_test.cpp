// Hvem som passer til hva: merkene i jobbpanelet
#include "../Source/Gardsspill/Kjerne/Jobbvalg.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
using namespace gard;
static int feil = 0, sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok) { ++feil; printf("  FEIL: %s\n", s.c_str()); } }
static bool Har(const std::vector<Jobb>& l, Jobb j) { for (Jobb q : l) if (q == j) return true; return false; }

int main()
{
	{
		Folk f; f.person = person::Person(); f.person.liker[0] = int(person::Fag::Fiske); f.person.liker[1] = int(person::Fag::Skogvokt); f.person.misliker = int(person::Fag::Gruve); f.person.ferdighet[int(person::Fag::Hogg)] = 9500; f.person.ferdighet[int(person::Fag::Gruve)] = 9900; f.person.ferdighet[int(person::Fag::Bygg)] = 4000; f.person.ferdighet[int(person::Fag::Dyrk)] = 1500; f.person.talent = int(person::Fag::Bygg);
		const auto se = [&](Jobb j) { return jobbvalg::Se(f, j); };
		Krev(se(Jobb::Fiske).smak == 1 && se(Jobb::Skog).smak == 1 && se(Jobb::Gruve).smak == -1 && se(Jobb::Hogg).smak == 0, "smaken");
		Krev(se(Jobb::Hogg).stjerner == 3 && se(Jobb::Bygg).stjerner == 2 && se(Jobb::Dyrk).stjerner == 1 && se(Jobb::Fiske).stjerner == 0, "stjernene");
		Krev(se(Jobb::Fiske).grunn.rfind("Likes this. Beginner", 0) == 0 && se(Jobb::Gruve).grunn.rfind("Dislikes this. Master, +", 0) == 0 && se(Jobb::Hogg).grunn.rfind("Master, +", 0) == 0, "grunnene: " + se(Jobb::Fiske).grunn + " / " + se(Jobb::Gruve).grunn);
		const auto uten = se(Jobb::Bygg); Krev(uten.grunn.find("ifted") == std::string::npos, "et talent ingen kjenner, røpes ikke"); f.person.talentKjent = true; Krev(se(Jobb::Bygg).grunn.rfind("Gifted skilled", 0) == 0 && se(Jobb::Bygg).poeng > uten.poeng, "et kjent talent vises: " + se(Jobb::Bygg).grunn);
		Krev(se(Jobb::Vakt).grunn == "Beginner" && se(Jobb::Baer).grunn == "Beginner" && se(Jobb::Lege).poeng == 100 && !se(Jobb::Lege).grunn.empty() && !se(Jobb::Laerer).grunn.empty() && se(Jobb::Ingen).grunn.empty(), "jobbene uten fart eller fag");
	}
	int tomme = 0, alle = 0;
	for (uint32_t fro = 1; fro <= 8; ++fro)
	{
		Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, fro); const std::string foer = g.Lagre();
		for (const Folk& f : g.folk)
		{
			const auto l = jobbvalg::Beste(g, f, 3); if (f.barn) { Krev(l.empty(), "barn får ingen forslag"); continue; } ++alle; tomme += l.empty(); Krev(l.size() <= 3, "for mange forslag"); int sist = 10000;
			for (Jobb j : l) { const auto s = jobbvalg::Se(f, j); Krev(s.poeng <= sist && s.smak >= 0 && s.poeng > 100 && jobbvalg::Finnes(g, j) && s.grunn.size() <= 48, "forslaget: " + s.grunn); sist = s.poeng; }
			for (int j = 1; l.size() == 3 && j < int(Jobb::Antall); ++j) if (!Har(l, Jobb(j)) && jobbvalg::Finnes(g, Jobb(j))) { const auto s = jobbvalg::Se(f, Jobb(j)); Krev(s.smak < 0 || s.poeng <= sist, "noe bedre ble utelatt"); }
			for (int j = 1; j < int(Jobb::Antall); ++j) Krev(jobbvalg::Se(f, Jobb(j)).grunn.size() <= 48, "grunnen er for lang: " + jobbvalg::Se(f, Jobb(j)).grunn);
		}
		Krev(g.Lagre() == foer, "å se etter endrer ikke bygda");
	}
	printf("%d av %d voksne har ingen forslag\n%d sjekker, %d feil\n", tomme, alle, sjekker, feil); return feil ? 1 : 0;
}
