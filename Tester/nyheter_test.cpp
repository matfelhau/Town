// Prøver versjonshistorikken: at filen spilleren ser er riktig skrevet, og at feil i den blir oppdaget. Kjør fra roten av repoet, for den leser Content/Bilder/whatsnew.txt
#include "../Source/Gardsspill/Kjerne/Nyheter.h"
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace gard::nyheter;
static int sjekker = 0, feil = 0;
static void Krev(bool b, const std::string& hva) { ++sjekker; if (!b) { ++feil; printf("FEIL: %s\n", hva.c_str()); } }

int main()
{
	std::ifstream f("Content/Bilder/whatsnew.txt", std::ios::binary); const std::string tekst((std::istreambuf_iterator<char>(f)), {}); std::string galt; const std::vector<Utgave> ekte = Les(tekst, galt);
	Krev(galt.empty(), "whatsnew.txt, " + galt); Krev(!ekte.empty(), "whatsnew.txt har utgaver");
	for (const Utgave& u : ekte) for (const Linje& l : u.linjer)
	{
		Krev(l.tekst.size() <= 160, u.nummer + ": for lang linje: " + l.tekst); Krev(l.tekst.back() == '.', u.nummer + ": mangler punktum: " + l.tekst);
		for (unsigned char c : l.tekst) Krev(c >= 32 && c < 127, u.nummer + ": et tegn som ikke er engelsk: " + l.tekst);
	}
	// det samme med linjeskift fra Windows, og med merket noen programmer legger først i filen
	{ std::string r = "\xEF\xBB\xBF"; for (char c : tekst) { if (c == '\r') continue; if (c == '\n') r += '\r'; r += c; } const auto b = Les(r, galt); Krev(galt.empty() && b.size() == ekte.size() && !b.empty() && b[0].linjer.size() == ekte[0].linjer.size(), "linjeskift fra Windows"); }
	{ const auto u = Les("# tekst\n\n0.10 2027-01-02\nfix: En.\n new:  To.\n0.9 2026-12-31\nnew: Tre.", galt); Krev(galt.empty() && u.size() == 2 && u[0].nummer == "0.10" && u[0].aar == 2027 && u[0].maaned == 1 && u[0].dag == 2 && u[0].linjer.size() == 2 && u[0].linjer[0].rettet && !u[0].linjer[1].rettet && u[0].linjer[1].tekst == "To." && u[1].linjer.size() == 1, "en riktig fil"); }
	Krev(Nyere("0.10", "0.9") && Nyere("1.0", "0.99") && Nyere("0.4.1", "0.4") && !Nyere("0.4", "0.4") && Nyere("0.1", "") && !Nyere("tull", "0.1"), "hvilken utgave som er nyest");
	for (const char* t : {"", "# bare det", "new: For tidlig.\n0.1 2026-12-23\nnew: En.", "0.1 2026-12-23", "0.1 2026-12-23\nnew:", "0.1 23.12.2026\nnew: En.", "0.1 2026-13-01\nnew: En.", "v1 2026-12-23\nnew: En.", "0.1 2026-12-23\ntull", "0.1 2026-12-23\nnew: En.\n0.2 2026-12-24\nnew: To.", "0.2 2026-12-23\n0.1 2026-12-23\nnew: En.", "0.1 2026-12-23\nnew: En.\n0.1 2026-12-23\nnew: To."}) { Les(t, galt); Krev(!galt.empty(), std::string("godtok en fil med feil: ") + t); }
	printf("nyheter: %d sjekker, %d feil. Nyeste utgave er %s\n", sjekker, feil, ekte.empty() ? "ingen" : ekte[0].nummer.c_str()); return feil ? 1 : 0;
}
