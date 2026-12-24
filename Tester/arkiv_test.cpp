// Prøver lagringsfilene: at de leses likt tilbake, at hver ødelagte byte oppdages, og at et krasj hvor som helst i en lagring aldri tar med seg bygda.
// g++ -std=c++20 -O2 -pthread Tester/arkiv_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/arkiv && /tmp/arkiv
#include "../Source/Gardsspill/Kjerne/Arkiv.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <cstdio>
using namespace gard; using namespace gard::arkiv;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }

// En disk i minnet. igjen er hvor mange endringer den tåler før strømmen går. Da er en fil som ble skrevet, bare halv, og ingenting mer skjer
struct Prove : Disk
{
	std::map<std::string, std::string> f; int igjen = 1 << 30, gjort = 0; double halv = 0.5; bool full = false;
	bool Dod() const { return gjort >= igjen; }
	bool Les(const std::string& n, std::string& ut) override { auto i = f.find(n); if (i == f.end() || Dod()) return false; ut = i->second; return true; }
	bool Skriv(const std::string& n, const std::string& s) override { if (Dod()) return false; if (full) { f[n] = s.substr(0, 10); return false; } ++gjort; const bool dor = Dod(); f[n] = dor ? s.substr(0, size_t(s.size() * halv)) : s; return !dor; }
	bool Flytt(const std::string& a, const std::string& b) override { if (Dod() || !f.count(a) || f.count(b)) return false; ++gjort; if (Dod()) return false; f[b] = f[a]; f.erase(a); return true; }
	bool Slett(const std::string& n) override { if (Dod()) return false; if (!f.count(n)) return true; ++gjort; if (Dod()) return false; f.erase(n); return true; }
	bool Finnes(const std::string& n) override { return !Dod() && f.count(n) > 0; }
	std::vector<std::string> Alle() override { std::vector<std::string> u; for (auto& [n, s] : f) u.push_back(n); return u; }
};
static Fil Lag(const std::string& by, int dag, const std::string& innhold) { Fil f; f.hode.navn = "Before winter"; f.hode.by = by; f.hode.linje = "l1"; f.hode.dag = dag; f.hode.folk = 4; f.hode.naar = 1000 + dag; f.deler["bygd"] = innhold; return f; }

int main()
{
	// samme innhold tilbake, også med flere deler, rare tegn og en bygd på det store kartet
	Bygd stor; stor.NyVerden(5); for (int i = 0; i < 300; ++i) stor.Tikk();
	Fil a = Lag("Sm\xC3\xB8rstad = nr 2\nto", 12, stor.Lagre()), b; a.deler["land"] = std::string("\0\n=\xff", 4); a.deler["nabo"] = ""; a.hode.selv = true; a.hode.aar = 3; a.hode.tid = 2;
	const std::string s = Pakk(a); Krev(Pakkut(s, b) == Svar::Hel && b.deler == a.deler, "delene leses likt tilbake");
	Krev(b.hode.by == "Sm\xC3\xB8rstad = nr 2 to" && b.hode.navn == a.hode.navn && b.hode.linje == "l1" && b.hode.selv && b.hode.dag == 12 && b.hode.aar == 3 && b.hode.tid == 2 && b.hode.folk == 4 && b.hode.naar == a.hode.naar, "hodet leses likt tilbake");
	Bygd igjen; Krev(igjen.Last(b.deler["bygd"]) && igjen.Lagre() == stor.Lagre(), "bygda kan åpnes fra filen");

	// hver avkorting og hver endret byte skal oppdages, og aldri gi noe annet enn et nei
	const std::string liten = Pakk(Lag("Mossford", 3, "GARD6 0123456789 SLUTT"));
	for (size_t i = 0; i < liten.size(); ++i) { Krev(Pakkut(liten.substr(0, i), b) == Svar::Odelagt, "avkortet ved " + std::to_string(i)); for (int k : {1, 32, 128}) { std::string q = liten; q[i] = char(q[i] ^ k); Krev(Pakkut(q, b) != Svar::Hel, "endret byte " + std::to_string(i)); } }
	Krev(Pakkut(liten + "x", b) == Svar::Odelagt, "noe er lagt til på slutten"); for (const char* t : {"", "tull", "\n", "TOWNSAVE 1 999999999999 1\n", "TOWNSAVE 1 -5 1\n", "TOWNSAVE\n"}) Krev(Pakkut(t, b) == Svar::Odelagt, "tull er ødelagt");
	// en nyere utgave: hodet kan leses, resten røres ikke
	std::string nyere = liten; nyere[9] = '2'; Krev(Pakkut(nyere, b) == Svar::Nyere && b.hode.by == "Mossford" && b.deler.empty(), "en nyere fil kjennes igjen");
	{ Prove d; d.f["a.town"] = nyere; Krev(!Lagre(d, "a", Lag("Ny", 1, "x")) && d.f["a.town"] == nyere && d.f.size() == 1 && Hent(d, "a", b) == Svar::Nyere, "en nyere fil skrives aldri over"); }

	// strømmen går etter hvert eneste skritt i tre lagringer på rad. Den siste som ble ferdig, eller den som var i gang, skal alltid kunne åpnes
	const auto Inn = [](int n) { return "bygd " + std::to_string(n) + std::string(200, 'x'); };
	for (double halv : {0.0, 0.5, 0.99, 1.0}) for (int k = 1; k < 20; ++k) for (int m = 1; m < 12; ++m)
	{
		Prove d; d.halv = halv; d.igjen = k; int ferdig = 0; for (int n = 1; n <= 3; ++n) if (Lagre(d, "a", Lag("A", n, Inn(n)))) ferdig = n; else break;
		const auto Prov = [&](const std::string& hvor, int minst, int mest) { d.igjen = 1 << 30; const Svar v = Hent(d, "a", b); if (!minst && v != Svar::Hel && v != Svar::Reserve) return; Krev((v == Svar::Hel || v == Svar::Reserve) && b.hode.dag >= minst && b.hode.dag <= mest && b.deler["bygd"] == Inn(b.hode.dag), hvor + std::to_string(k) + "," + std::to_string(m)); };
		Prov("krasj i lagring ", ferdig, ferdig + 1); const int sist = ferdig || Hent(d, "a", b) == Svar::Hel ? b.hode.dag : 0;
		// spillet startes igjen og krasjer én gang til, midt i neste lagring
		d.gjort = 0; d.igjen = m; const bool ok = Lagre(d, "a", Lag("A", 9, Inn(9))); const Svar v = (d.igjen = 1 << 30, Hent(d, "a", b)); if (sist) Krev((v == Svar::Hel || v == Svar::Reserve) && (b.hode.dag == 9 || (!ok && b.hode.dag == sist)), "krasj etter krasj " + std::to_string(k) + "," + std::to_string(m));
		if (ok) Krev(b.hode.dag == 9 && v == Svar::Hel, "det som er meldt lagret, er lagret");
		Krev(Lagre(d, "a", Lag("A", 10, Inn(10))) && Hent(d, "a", b) == Svar::Hel && b.hode.dag == 10, "neste lagring virker som før");
	}
	// full disk endrer ingenting
	{ Prove d; Lagre(d, "a", Lag("A", 1, "en")); Lagre(d, "a", Lag("A", 2, "to")); const auto For = d.f; d.full = true; Krev(!Lagre(d, "a", Lag("A", 3, "tre")) && d.f == For, "full disk endrer ingenting"); }
	// er den nyeste ødelagt, finnes reserven, og den overlever neste lagring helt til en ny hel er på plass
	{ Prove d; Lagre(d, "a", Lag("A", 1, "en")); Lagre(d, "a", Lag("A", 2, "to")); d.f["a.town"][30] ^= 1; Krev(Hent(d, "a", b) == Svar::Reserve && b.hode.dag == 1, "reserven brukes"); Krev(Lagre(d, "a", Lag("A", 3, "tre")) && Hent(d, "a", b) == Svar::Hel && b.hode.dag == 3, "lagring over en ødelagt"); d.f["a.town"] = "tull"; Krev(Hent(d, "a", b) == Svar::Reserve && b.hode.dag == 1, "en ødelagt tar aldri plassen til reserven"); d.f.erase("a.town.old"); Krev(Hent(d, "a", b) == Svar::Odelagt, "uten reserve er den ødelagt"); }
	// en hel fil med noe reglene ikke godtar, regnes som ødelagt, og reserven brukes
	{ Prove d; Lagre(d, "a", Lag("A", 1, "god")); Lagre(d, "a", Lag("A", 2, "feil")); const auto god = [](const Fil& f) { return f.deler.at("bygd") == "god"; }; Krev(Hent(d, "a", b, god) == Svar::Reserve && b.hode.dag == 1 && Hent(d, "a", b) == Svar::Hel, "reserven brukes når innholdet ikke godtas"); d.f.erase("a.town.old"); Krev(Hent(d, "a", b, god) == Svar::Odelagt && b.hode.dag == 2, "uten reserve er den ødelagt, men hodet kan leses"); }
	// de eldre kopiene: én for hver bolk med dager, de siste beholdes, og en full disk tar aldri den som ligger der
	{
		Prove d; for (int dag = 1; dag <= 42; ++dag) { const auto For = d.f; Krev(Kopier(d, Lag("A", dag, Inn(dag))), "kopien ble tatt"); Krev((d.f != For) == (dag >= KOPIDAGER && dag % KOPIDAGER == 0), "én kopi i hver bolk, dag " + std::to_string(dag)); }
		Krev(d.f.size() == size_t(KOPIER), "bare de siste beholdes"); for (int dag : {30, 35, 40}) Krev(Hent(d, Kopinavn("l1", dag), b) == Svar::Hel && b.hode.dag == dag && !b.hode.selv && b.deler["bygd"] == Inn(dag), "kopien er bygda den dagen");
		const auto For = d.f; d.full = true; Krev(!Kopier(d, Lag("A", 45, "x")) && d.f == For, "full disk lar kopiene ligge"); d.full = false; d.f[Kopinavn("l1", 40) + ".town"] = "tull"; Krev(Kopier(d, Lag("A", 41, "ny")) && Hent(d, Kopinavn("l1", 40), b) == Svar::Hel && b.hode.dag == 41, "en ødelagt kopi byttes ut");
		for (int k = 0; k < 8; ++k) { Prove e; e.f = For; e.igjen = k; Kopier(e, Lag("A", 45, Inn(45))); e.igjen = 1 << 30; for (int dag : {35, 40}) Krev(Hent(e, Kopinavn("l1", dag), b) == Svar::Hel && b.hode.dag == dag, "et krasj rører ikke de andre kopiene"); const Svar v = Hent(e, Kopinavn("l1", 45), b); Krev((v == Svar::Hel || v == Svar::Reserve) && (b.hode.dag == 30 || b.hode.dag == 45), "et krasj i en kopi"); }
	}
	// lista og sletting
	{ Prove d; Lagre(d, "a", Lag("A", 1, "en")); Lagre(d, "a", Lag("A", 2, "to")); Lagre(d, "b", Lag("B", 1, "en")); d.f["c.town.new"] = Pakk(Lag("C", 1, "en")); d.f["bilde.png"] = "x"; Krev(Navnene(d) == std::vector<std::string>{"a", "b", "c"} && Hent(d, "c", b) == Svar::Hel, "lista har hver lagring én gang"); Krev(Slett(d, "a") && d.f.size() == 3 && Hent(d, "a", b) == Svar::Mangler && Hent(d, "b", b) == Svar::Hel, "bare den valgte slettes"); }
	printf("arkiv: %lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
