// Gruven og smien i en hel bygd: frakten, regnskapet, verktøyet og lagringen. Fjellet, verktøyet og smeden for seg prøves i smie_test.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Deler.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <fstream>
#include <functional>
#include <iterator>
#include <random>
#include <sstream>

using namespace gard;
static long long sjekker = 0; static int feil = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok && ++feil <= 30) printf("  FEIL: %s\n", hva.c_str()); }
static const Vare VARENE[smie::STOFFER] = {STEIN, JERN, KULL, KRYSTALL};
static int Smijern(const Bygd& g) { int n = g.verksted.skrap + g.verksted.tapt; for (const auto& r : g.verksted.ting) n += r.jern; return n; }

// Alt som er laget, minus det som er brukt, finnes et sted. Jernet som er brukt, ligger i smien, i verktøy, som skrap eller er tapt
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) { n[v] += t.varer[v]; Krev(t.varer[v] >= 0, hvor + ": negativt antall"); }
	for (auto& f : g.folk) if (f.antall) { n[f.vare] += f.antall; Krev(f.antall > 0 && f.antall <= f.plass, hvor + ": feil i hendene"); }
	for (int v = 0; v < VARER; ++v) Krev(n[v] == g.laget[v] - g.brukt[v], hvor + ": vare " + std::to_string(v) + " stemmer ikke, finnes " + std::to_string(n[v]) + ", skal være " + std::to_string(g.laget[v] - g.brukt[v]));
	Krev(g.verksted.inn == g.brukt[JERN] && Smijern(g) == g.verksted.inn, hvor + ": jernet i smien stemmer ikke");
	for (int id : g.Alle(Slag::Gruvehus)) { const Ting& t = g.ting.at(id); Krev(g.Fylt(t) <= tall::HYTTE_ROM && t.varer[STEIN] <= tall::GRUVE_STEIN, hvor + ": gruven er overfull"); int n2 = 0; for (auto& f : g.folk) n2 += f.hytte == id; Krev(n2 <= tall::GRUVE_FOLK, hvor + ": for mange i gruven"); }
	for (auto& r : g.verksted.ting) Krev(r.eier < 0 || std::any_of(g.folk.begin(), g.folk.end(), [&](const Folk& f) { return f.id == r.eier && !f.barn; }), hvor + ": noen som ikke er her, har et verktøy");
}
static long long Fjell(const smie::Gruve& g) { long long n = 0; for (auto& v : g.fjell) n += v.Sum(); return n; }

constexpr int GX = 26, GY = 8, SX = 14, SY = 7;
static Bygd Land(int ved = 100) { Bygd g; g.Start(40, 24); g.NyTing(Slag::Baal, 10, 12); const int l = g.NyTing(Slag::Lager, 6, 8, 3, 2); g.GiVarer(l, VED, ved); g.GiVarer(l, KAAL, 120); return g; }
static int Lager(const Bygd& g) { return g.Alle(Slag::Lager)[0]; }
static int Gruve(Bygd& g) { return g.NyTing(Slag::Gruvehus, GX, GY, 3, 2); }
static int Smia(Bygd& g) { return g.NyTing(Slag::Smie, SX, SY, 4, 3); }
static void Kjor(Bygd& g, int tikk, const std::string& hvor, const std::function<bool()>& ferdig = nullptr) { for (int i = 0; i < tikk && !(ferdig && ferdig()); ++i) { g.Tikk(); g.hendelser.clear(); if (i % 13 == 0) Regnskap(g, hvor); } Regnskap(g, hvor); }
static bool Sier(const Bygd& g, int id, Grunn hva) { for (auto& f : g.folk) if (f.id == id) return f.grunn == hva && std::string(Bygd::Tekst(hva)).size() > 3; return false; }

static void Uovd(Bygd& g) { for (Folk& f : g.folk) { f.person.ferdighet[int(person::Fag::Bygg)] = 0; Bygd::Vis(f); } } // ingen kan bygge, så de rekker ikke å lære å spare materialer. Da kan prisen regnes ut. Sparingen prøves i bonus_test

static void Plassering()
{
	{ Bygd g = Land(); Krev(g.Hindring(Slag::Gruvehus, GX, GY) == Byggfeil::IngenBerg && g.Bygg(Slag::Gruvehus, GX, GY) < 0, "plass: en gruve må ha et berg"); g.NyTing(Slag::Berg, GX + 5, GY); Krev(g.KanBygge(Slag::Gruvehus, GX, GY) && !g.KanBygge(Slag::Gruvehus, GX - 12, GY), "plass: nær et berg, ikke langt fra"); Krev(g.KanBygge(Slag::Smie, SX, SY), "plass: smien kan stå hvor som helst"); }
	for (Slag s : {Slag::Gruvehus, Slag::Smie})
	{
		Bygd g = Land(); g.NyTing(Slag::Berg, GX + 5, GY); g.GiVarer(Lager(g), STEIN, 30); const int t = s == Slag::Smie ? g.Bygg(s, SX, SY) : g.Bygg(s, GX, GY), id = g.NyFolk("Ida", 10, 14); Uovd(g); g.GiOppgave(id, g.ting[t].x, g.ting[t].y);
		Kjor(g, 2 * DOGN, "bygge", [&] { return g.ting[t].slag == s; }); int ved, stein; Bygd::Pris(s, ved, stein); Krev(g.ting[t].slag == s && g.brukt[STEIN] == stein && g.brukt[VED] == ved && !g.Fri(g.ting[t].x, g.ting[t].y), "bygge: ble ikke ferdig, eller feil pris");
		Krev(g.GiOppgave(id, g.ting[t].x + 1, g.ting[t].y + 1) && g.Finn(id)->jobb == (s == Slag::Smie ? Jobb::Smi : Jobb::Gruve) && g.Finn(id)->hytte == t, "bygge: å klikke på den gir jobben der");
	}
}

static void Gruven()
{
	{ // uten ved kommer ingen i gang, og med ved går det ned til malmen
		Bygd g = Land(0); const int h = Gruve(g), a = g.NyFolk("Bo", GX, GY + 3); g.GiJobb(a, Jobb::Gruve); Krev(g.Finn(a)->hytte == h, "gruven: gruvearbeideren velger gruven"); Kjor(g, 400, "gruven uten ved"); Krev(Sier(g, a, Grunn::ManglerVed) && !g.gruver.at(h).dybde, "gruven: skal be om ved");
		g.GiVarer(Lager(g), VED, 40); Kjor(g, DOGN, "gruven åpnes", [&] { return g.gruver.at(h).dybde == 1; }); Krev(g.gruver.at(h).dybde == 1 && g.brukt[VED] == smie::VED_BJELKER, "gruven: bjelkene skal bruke ved");
		const long long foer = Fjell(g.gruver.at(h)); Kjor(g, 2 * DOGN, "gruven"); long long opp = 0; for (Vare v : VARENE) opp += g.laget[v]; Krev(opp > 10 && Fjell(g.gruver.at(h)) == foer - opp, "gruven: det som kom opp, er ikke borte fra fjellet, " + std::to_string(opp)); Krev(g.brukt[VED] > smie::VED_BJELKER, "gruven: faklene bruker ved");
		Krev(!g.Antall(STEIN) && !g.Antall(JERN), "gruven: bare et bud bærer varene hjem");
		const int bud = g.NyFolk("Leo", 10, 14); g.GiJobb(bud, Jobb::Baer); Kjor(g, 2 * DOGN, "bud"); Krev(g.Antall(STEIN) > 0, "gruven: budet henter ikke"); Krev(g.ting.at(h).varer[VED] > 0, "gruven: veden der skal ikke bæres hjem");
	}
	{ // steinen fyller aldri gruven så malmen ikke får plass
		Bygd g = Land(); const int h = Gruve(g); int id[3]; for (int i = 0; i < 3; ++i) { id[i] = g.NyFolk("F" + std::to_string(i), GX + i, GY + 3); g.GiOppgave(id[i], GX, GY); } const int fire = g.NyFolk("Jo", GX, GY + 4); Krev(!g.GiOppgave(fire, GX, GY), "gruven: plass til tre");
		g.NyTing(Slag::Berg, GX - 4, GY); g.GiJobb(fire, Jobb::Gruve); Krev(g.Finn(fire)->hytte < 0, "gruven: er den full, hakker man ute"); Kjor(g, 300, "ute", [&] { return g.laget[STEIN] > 0; }); Krev(g.laget[STEIN] > 0, "gruven: hakker i berget ute"); g.GiJobb(fire, Jobb::Ingen);
		for (int d = 0; d < 8; ++d) { if (g.Mat() < 40) g.GiVarer(Lager(g), KAAL, 40); Kjor(g, DOGN, "full gruve"); } const Ting& t = g.ting.at(h);
		Krev(t.varer[STEIN] == tall::GRUVE_STEIN && g.brukt[STEIN] > 0 && t.varer[JERN] > 0, "gruven: berghalden, stein " + std::to_string(t.varer[STEIN]) + ", jern " + std::to_string(t.varer[JERN]));
	}
	{ // tom gruve
		Bygd g = Land(); const int h = Gruve(g), a = g.NyFolk("Bo", GX, GY + 3); g.gruver[h] = smie::NyGruve(1); g.gruver[h].dybde = smie::DYPEST; for (auto& n : g.gruver[h].fjell) n = {}; g.gruver[h].fjell.back().igjen[1] = 2; g.GiOppgave(a, GX, GY); Kjor(g, DOGN / 2, "siste malm"); Krev(g.laget[JERN] == 2 && Sier(g, a, Grunn::GruveTom), "gruven: skal bli tom"); Krev(!g.OnskeGruve(h, smie::STOFFER) && !g.OnskeGruve(Lager(g), 1) && g.OnskeGruve(h, 1) && g.gruver[h].onske == 1, "gruven: ønske");
		g.GiJobb(a, Jobb::Hogg); g.GiJobb(a, Jobb::Gruve); Krev(g.Finn(a)->hytte < 0, "gruven: ingen går til en tom gruve av seg selv");
	}
	{ // et avbrutt hakk er ikke bortkastet, og et nytt yrke tar det ikke med seg
		Bygd g = Land(); const int h = Gruve(g), a = g.NyFolk("Bo", GX, GY + 3); g.gruver[h] = smie::NyGruve(1); g.gruver[h].dybde = 1; g.GiOppgave(a, GX, GY); Kjor(g, 600, "hakk", [&] { const Plan& p = g.Finn(a)->plan; return p.begynt && p.igjen < 9000; }); g.GiOppgave(a, GX, GY); const int k = g.Finn(a)->kurv; Krev(k > 0 && k <= 9000, "hakk: resten skal huskes"); g.Tikk(); Krev(g.Finn(a)->plan.igjen <= k, "hakk: begynner på nytt"); g.GiJobb(a, Jobb::Hogg); Krev(!g.Finn(a)->kurv, "hakk: glemmes ved nytt yrke");
	}
}

static void Smien()
{
	{ // smeden henter selv, lager en øks til tømmerhoggeren, og hun hogger fortere
		Bygd g = Land(); const int s = Smia(g), a = g.NyFolk("Ned", 14, 12), b = g.NyFolk("Rosa", 9, 14); g.GiJobb(a, Jobb::Smi); Kjor(g, 300, "smien"); Krev(g.Finn(a)->hytte == s && Sier(g, a, Grunn::ManglerJern), "smien: skal si at det mangler jern til hammeren"); { Bygd k = g; k.verksted.ting.push_back({}); auto& r = k.verksted.ting[0]; r.id = k.verksted.neste++; r.slag = smie::Slag::Hammer; r.eier = a; r.liv = r.helt = 9000; Kjor(k, 300, "smien"); Krev(Sier(k, a, Grunn::IngenBestilling), "smien: ingen trenger noe"); } g.NyTing(Slag::Tre, 2, 20); g.GiJobb(b, Jobb::Hogg); Kjor(g, 300, "smien"); Krev(Sier(g, a, Grunn::ManglerJern), "smien: skal si at det mangler jern");
		g.GiVarer(Lager(g), JERN, 30); g.GiVarer(Lager(g), KULL, 10); Kjor(g, 2 * DOGN, "øks", [&] { return smie::Med(g.verksted, b, person::Fag::Hogg) != nullptr; }); const smie::Redskap* r = smie::Med(g.verksted, b, person::Fag::Hogg);
		Krev(r && r->slag == smie::Slag::Oks && r->smed == "Ned" && r->passer == b && r->eiere == std::vector<std::string>{"Rosa"}, "smien: øksen til Rosa"); Krev(g.brukt[KULL] > 0 && g.brukt[JERN] >= 4, "smien: varene er ikke brukt");
	}
	{ // fart: samme arbeid med og uten øks
		int tid[2]; for (int m = 0; m < 2; ++m) { Bygd g = Land(); const int a = g.NyFolk("Rosa", 20, 14); g.NyTing(Slag::Tre, 22, 14); if (m) { smie::Smie& v = g.verksted; g.GiVarer(Lager(g), JERN, 4); g.ting.at(Lager(g)).varer[JERN] -= 4; g.brukt[JERN] += 4; smie::Bestill(v, {smie::Bestilling::Smi, smie::Slag::Oks, a, -1}); while (v.ting.empty()) smie::Smi(v, {99, "Ned", 10000}, 0, {4, 1, 9, 1}, 1, 7); Krev(g.GiRedskap(v.ting[0].id, a), "fart: gi"); } g.GiJobb(a, Jobb::Hogg); int n = 0; while (!g.laget[VED] - 0 || g.laget[VED] == 100) { g.Tikk(); ++n; if (n > 2000) break; } tid[m] = n; if (m) Krev(g.verksted.ting[0].liv < g.verksted.ting[0].helt, "fart: slitasje"); }
		Krev(tid[1] < tid[0] - 15, "fart: med øks " + std::to_string(tid[1]) + " tikk, uten " + std::to_string(tid[0]));
	}
	{ // spilleren bestemmer: rekkefølge, hvem som får, og feil valg
		Bygd g = Land(); Smia(g); const int a = g.NyFolk("Ned", 14, 12), b = g.NyFolk("Rosa", 9, 14), c = g.NyFolk("Jo", 9, 15); g.GiVarer(Lager(g), JERN, 40); g.GiVarer(Lager(g), KULL, 20); g.Finn(a)->evne[int(Jobb::Smi)] = 200;
		using B = smie::Bestilling; Krev(!g.Bestill({B::Smi, smie::Slag::Spyd, 9999, -1}) && !g.Bestill({B::Smelt, smie::Slag::Oks, -1, 5}) && g.Bestill({B::Smi, smie::Slag::Spyd, c, -1}) && g.Bestill({B::Smi, smie::Slag::Skjold, -1, -1}) && g.Bestill({B::Smi, smie::Slag::Oks, -1, -1}) && g.Avbestill(2) && !g.Avbestill(2), "bestilling: svar"); g.GiOppgave(a, SX, SY); Kjor(g, 3 * DOGN, "bestilling", [&] { return g.verksted.ko.empty(); }); Krev(g.verksted.ting.size() == 2 && g.verksted.ting[0].slag == smie::Slag::Spyd && g.verksted.ting[0].eier == c && g.verksted.ting[1].slag == smie::Slag::Skjold && g.verksted.ting[1].eier < 0, "bestilling: spydet til Jo først, og skjoldet blir liggende");
		if (g.verksted.ting.size() == 2) { Krev(g.GiRedskap(2, b) && g.verksted.ting[1].eier == b && !g.GiRedskap(77, b) && !g.GiRedskap(1, 9999) && g.GiRedskap(1, -1) && g.verksted.ting[0].eier < 0, "gi: svar"); Krev(smie::Styrke(g.verksted, b) > 100, "gi: styrke"); }
	}
	{ // to smeder, avbrudd på ambolten, og ingen regner med det samme jernet
		Bygd g = Land(); const int s = Smia(g); int id[2]; for (int i = 0; i < 2; ++i) { id[i] = g.NyFolk(i ? "Ned" : "Bo", 14 + i, 12); g.GiOppgave(id[i], SX, SY); Juks::Evner(g, id[i], 200); } Krev(!g.GiOppgave(g.NyFolk("Jo", 9, 9), SX, SY), "smien: plass til to");
		g.GiVarer(s, JERN, 4); g.GiVarer(s, VED, 8); using B = smie::Bestilling; g.Bestill({B::Smi, smie::Slag::Oks, -1, -1}); g.Bestill({B::Smi, smie::Slag::Hakke, -1, -1}); const auto smir = [&] { int n = 0; for (int i : id) n += g.Finn(i)->plan.jobb == Jobb::Smi && g.Finn(i)->plan.gjor == Gjor::Arbeid; return n; };
		Kjor(g, 100, "to smeder"); Krev(smir() == 1, "to smeder: jernet rekker bare til den ene"); g.GiVarer(s, JERN, 6); Kjor(g, 100, "to smeder"); Krev(smir() == 2, "to smeder: begge arbeider");
		const int hvem = g.Finn(id[0])->plan.begynt ? 0 : 1; const int rest = g.Finn(id[hvem])->plan.igjen, alt = g.Finn(id[hvem])->plan.antall; g.GiOppgave(id[hvem], SX, SY); Krev(g.ting.at(s).arbeid == rest && g.ting.at(s).mengde == alt, "ambolten: resten skal huskes"); g.Tikk(); g.Tikk(); Krev(g.Finn(id[hvem])->plan.igjen < rest && !g.ting.at(s).arbeid, "ambolten: tas opp igjen"); Kjor(g, DOGN, "to smeder", [&] { return g.verksted.ko.empty(); }); Krev(g.verksted.ting.size() == 2 && g.brukt[JERN] == 8, "to smeder: to verktøy");
	}
	{ // sprekker emnet, sier smeden det, og hva som mangler. Én gang per bestilling og døgn
		int uten = 0, med = 0; for (int fro = 0; fro < 60 && (uten < 3 || med < 3); ++fro) for (const int jern : {4, 40})
		{
			Bygd g = Land(); const int s = Smia(g), a = g.NyFolk("Ned", 14, 12); for (int i = 0; i < fro * 7; ++i) g.Tikk(); g.GiVarer(s, JERN, jern); g.GiVarer(s, KULL, 9); g.GiVarer(s, VED, 9); g.GiOppgave(a, SX, SY); g.Bestill({}); g.hendelser.clear();
			for (int i = 0; i < DOGN - 100 && g.verksted.ting.empty(); ++i) g.Tikk(); if (!g.verksted.tapt) continue; std::vector<std::string> sagt; for (const Hendelse& h : g.hendelser) if (h.slag == Hendelse::Verksted && h.hva == int(smie::Hendelse::Sprakk)) sagt.push_back(h.tekst);
			Krev(sagt.size() == 1, "sprakk: sagt " + std::to_string(sagt.size()) + " ganger"); if (!sagt.empty()) Krev(sagt[0] == (jern == 4 ? "The iron cracked. Ned needs 1 more iron to try again" : "The iron cracked. Ned will try again"), "sprakk: " + sagt[0]); ++(jern == 4 ? uten : med); Regnskap(g, "sprakk");
		}
		Krev(uten >= 3 && med >= 3, "sprakk: skjedde for sjelden til å prøves");
		smie::Smie v; Krev(smie::Sprukket(v, {}, {4, 0, 0, 0}, "Ned") == "The iron cracked. Ned needs 3 more wood to try again" && smie::Sprukket(v, {smie::Bestilling::Smi, smie::Slag::Skjold, -1, -1}, {40, 0, 40, 0}, "Ned") == "The iron cracked. Ned needs coal to try again", "sprakk: ved og kull");
	}
	{ // trekkes bestillingen mens det hamres, brukes ingenting. Den som slutter, etterlater ingenting som ikke hentes
		Bygd g = Land(); const int s = Smia(g), a = g.NyFolk("Ned", 14, 12); g.GiVarer(s, JERN, 9); g.GiVarer(s, KULL, 5); g.GiVarer(s, VED, 5); g.GiOppgave(a, SX, SY); g.Bestill({}); Kjor(g, 100, "trukket"); Krev(g.Finn(a)->plan.begynt, "trukket: ikke i gang"); g.Avbestill(0); Kjor(g, 1000, "trukket", [&] { return g.Finn(a)->plan.gjor != Gjor::Arbeid; }); Krev(!g.brukt[JERN] && g.verksted.ting.empty(), "trukket: ingenting skal brukes"); g.GiJobb(a, Jobb::Baer); Kjor(g, DOGN, "tømmes"); Krev(!g.ting.at(s).sum() && g.Antall(JERN) == 9 && g.Antall(KULL) == 5, "tømmes: budet henter det igjen");
	}
}

// Verktøyet går i arv når noen gir opp og drar, og ligger ellers i smien til en annen trenger det
static void Arven()
{
	for (int m = 0; m < 2; ++m)
	{
		Bygd g = Land(); Smia(g); const int a = g.NyFolk("Rosa", 9, 14), b = g.NyFolk("Bo", 10, 14), c = g.NyFolk("Jo", 11, 14); g.GiVarer(Lager(g), JERN, 4); g.ting.at(Lager(g)).varer[JERN] -= 4; g.brukt[JERN] += 4; smie::Bestill(g.verksted, {smie::Bestilling::Smi, smie::Slag::Oks, a, -1}); while (g.verksted.ting.empty()) smie::Smi(g.verksted, {c, "Jo", 10000}, 0, {4, 1, 9, 1}, 1, 7);
		g.GiRedskap(1, a); g.GiJobb(c, Jobb::Hogg); if (m) { g.Finn(a)->partner = b; g.Finn(b)->partner = a; } g.tikk = DOGN - 1; g.Finn(a)->kulde = 0; Folk& r = *g.Finn(a); r.sult = 0; r.doegn.sulten = DOGN; r.doegn.maaltider = 0; r.liv.sult = livslop::KRITISK; g.hendelser.clear(); g.Tikk(); Krev(!g.Finn(a) && g.graver.size() == 1, "arv: Rosa døde ikke"); Regnskap(g, "arv");
		if (m) { Krev(g.verksted.ting[0].eier == b && g.verksted.ting[0].arv && g.verksted.ting[0].eiere.back() == "Bo", "arv: øksen til Bo"); bool sagt = false; for (auto& h : g.hendelser) sagt |= h.slag == Hendelse::Verksted && h.tekst == "Bo now carries Rosa's axe"; Krev(sagt, "arv: skal meldes"); }
		else { Krev(g.verksted.ting[0].eier < 0, "arv: ingen arving"); g.Finn(b)->sultet = 0; Kjor(g, DOGN, "utdeling"); Krev(g.verksted.ting[0].eier == c, "utdeling: tømmerhoggeren får øksen neste morgen"); }
	}
}

// En hel bygd som driver gruve og smie, mens spilleren ombestemmer seg. Lagringen gir samme fortsettelse
static void Bygda(uint32_t fro, int dager)
{
	std::mt19937 t(fro); const auto slump = [&](int n) { return int(t() % uint32_t(n)); }; const std::string hvor = "bygd " + std::to_string(fro);
	Bygd g = Land(120); g.NyTing(Slag::Berg, 33, 4); g.NyTing(Slag::Berg, 33, 16); for (int i = 0; i < 60; ++i) if (const int x = slump(40), y = 15 + slump(9); g.Fri(x, y) && !g.Paa(x, y) && y != 16) g.NyTing(Slag::Tre, x, y);
	const int h = Gruve(g), s = Smia(g); for (int i = 0; i < 9; ++i) g.NyFolk("F" + std::to_string(i), 9 + i % 4, 13 + i / 4); g.GiVarer(Lager(g), JERN, 20);
	std::map<int, long long> foer; long long aapnet = 0, lagret = 0;
	for (int i = 0; i < dager * DOGN; ++i)
	{
		if (i % DOGN == 0) { if (g.Mat() < 80) g.GiVarer(Lager(g), KAAL, std::min(60, Bygd::Rom() - g.ting.at(Lager(g)).varer[KAAL])); if (g.Antall(VED) < 60) g.GiVarer(Lager(g), VED, 40); }
		if (i % 700 == 0) for (Folk& f : g.folk) if (slump(5) == 0 || !i) { const Jobb J[] = {Jobb::Gruve, Jobb::Gruve, Jobb::Gruve, Jobb::Smi, Jobb::Smi, Jobb::Baer, Jobb::Baer, Jobb::Hogg, Jobb::Bygg}; g.GiJobb(f.id, J[slump(9)]); }
		if (i % 900 == 0) { smie::Bestilling b; b.hva = smie::Bestilling::Hva(slump(4)); b.slag = smie::Slag(slump(int(smie::Slag::Antall))); b.til = slump(2) ? g.folk[size_t(slump(int(g.folk.size())))].id : -1; b.redskap = 1 + slump(g.verksted.neste); g.Bestill(b); if (slump(3) == 0) g.Avbestill(slump(4)); if (!g.verksted.ting.empty()) g.GiRedskap(g.verksted.ting[size_t(slump(int(g.verksted.ting.size())))].id, slump(4) ? g.folk[size_t(slump(int(g.folk.size())))].id : -1); g.OnskeGruve(h, slump(smie::STOFFER + 1) - 1); }
		g.Tikk(); g.hendelser.clear(); if (i % 29 == 0) Regnskap(g, hvor);
		if (i % 1777 == 1000) { Bygd k; const std::string l = g.Lagre(); Krev(k.Last(l) && k.Lagre() == l, hvor + ": lagringen er ikke lik"); Krev(k.verksted == g.verksted && k.gruver == g.gruver, hvor + ": smien eller gruven er ikke lik"); if (++lagret % 3 == 0) { Bygd m = g; for (int j = 0; j < 700; ++j) { m.Tikk(); k.Tikk(); } Krev(m.Lagre() == k.Lagre(), hvor + ": går annerledes etter lasting"); } }
	}
	Regnskap(g, hvor); if (g.gruver.count(h)) aapnet = g.gruver.at(h).dybde; (void)s;
	Krev(aapnet >= 1 && g.verksted.neste > 3, hvor + ": for lite skjedde, dybde " + std::to_string(aapnet) + ", verktøy " + std::to_string(g.verksted.neste - 1)); printf("%s: dybde %lld, stein %lld, jern %lld, kull %lld, verktøy laget %d, tapt jern %d\n", hvor.c_str(), aapnet, g.laget[STEIN], g.laget[JERN], g.laget[KULL], g.verksted.neste - 1, g.verksted.tapt);
}

static void Lagringen()
{
	// delen i filen leses for seg, for kontrollsummen avviser alt som er rørt
	const auto delen = [](const Bygd& g) { const std::string l = g.Lagre(); std::istringstream i(l.substr(l.find("DEL GRUVE "))); std::string s; int v = 0; size_t n = 0; i >> s >> s >> v >> n; i.get(); std::string ut(n, ' '); i.read(ut.data(), std::streamsize(n)); return ut; };
	const auto les = [](Bygd g, const std::string& s) { std::istringstream i("GRUVE 1 " + std::to_string(s.size()) + ' ' + s + " SUM"); std::string neste; g.gruver.clear(); g.verksted = {}; return Deler::Les(g, i, neste) && neste == "SUM"; };
	Bygd g = Land(); const int h = Gruve(g); Smia(g); g.GiVarer(Lager(g), JERN, 5); g.GiVarer(Lager(g), KRYSTALL, 2); const int a = g.NyFolk("Bo", GX, GY + 3); g.GiOppgave(a, GX, GY); Kjor(g, 500, "lagring"); g.folk[0].evne[int(Jobb::Smi)] = 137; const std::string l = g.Lagre(); Bygd k;
	Krev(k.Last(l) && k.Lagre() == l && k.Antall(JERN) == 5 && k.Antall(KRYSTALL) == 2 && k.folk[0].evne[int(Jobb::Smi)] == 137 && k.gruver == g.gruver && !k.gruver.empty(), "lagring: varene, evnen eller gruven er ikke lik");
	const std::string d = delen(g); Krev(les(g, d), "lagring: delen kan ikke leses for seg"); Krev(!les(g, d.substr(0, d.find_last_not_of(' '))) || !les(g, d.substr(0, d.rfind(' ', d.find_last_not_of(' ')))), "lagring: en smie som mangler noe, skal avvises");
	const std::string nr = " 1 " + std::to_string(h) + " " + std::to_string(smie::DYPEST); const size_t f = d.rfind(nr); Krev(f != std::string::npos, "lagring: fant ikke gruven"); if (f != std::string::npos) { std::string q = d; q.replace(f, nr.size(), " 1 " + std::to_string(Lager(g)) + " " + std::to_string(smie::DYPEST)); Krev(!les(g, q), "lagring: en gruve som er et lager, skal avvises"); } Krev(!les(g, "-1" + d.substr(d.find(' '))), "lagring: negativt regnskap skal avvises");
	// en bygd fra før gruven kom, har ingen av de nye varene, og alle kan lære å smi
	std::ifstream fil("Tester/lagringer/GARD16.txt", std::ios::binary); const std::string gammel((std::istreambuf_iterator<char>(fil)), {}); Bygd n; Krev(n.Last(gammel) && !n.laget[JERN] && !n.laget[KULL] && !n.laget[KRYSTALL] && n.gruver.empty() && n.verksted == smie::Smie{}, "lagring: GARD16 skal ikke ha noe håndverk"); for (const Folk& q : n.folk) Krev(q.evne[int(Jobb::Smi)] >= 100, "lagring: evnen til å smi mangler");
	const auto resten = [](const std::string& q) { const size_t liv = q.find("LIV "); return q.substr(q.find(' '), q.find("BYER ") - q.find(' ')) + q.substr(liv, std::min(q.find("DEL "), q.find("SUM ")) - liv); }; { std::istringstream i(resten(gammel)), j(resten(n.Lagre())); std::string x, y; int ulike = 0; while (i >> x) { ulike += !(j >> y) || x != y; } Krev(!(j >> y) && ulike <= int(n.folk.size()), "lagring: resten av filen skal være som før"); } // hvor mye hver kan bære, regnes ut på nytt når vanene mangler. // merket er nyere, og tellerne i BYER er flere, for det er flere varer
}

int main()
{
	Plassering(); Gruven(); Smien(); Arven(); Lagringen(); printf("Enkeltprøver ferdige\n");
	for (uint32_t fro = 1; fro <= 6; ++fro) Bygda(fro, 14);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
