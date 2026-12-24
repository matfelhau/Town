#include "Skole.h"
#include <algorithm>
#include <istream>
#include <map>
#include <ostream>

namespace gard::skole
{
using person::Akse; using person::FAG; using person::Nytt;

struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
};
static En* Finn(std::vector<En>& alle, int id) { for (En& e : alle) if (e.id == id) return &e; return nullptr; }
static bool Skolebarn(const En& e) { return e.barn && Skolealder(e.alder); }
bool Skolealder(int alder) { return alder >= SKOLE_FRA && alder < UNG_FRA; }
bool Ung(int alder) { return alder >= UNG_FRA && alder < familie::VOKSEN_ALDER; }

// ------------------------------------------------ læreren
int Laererevne(const person::Person& p, const Skolegang& s, bool gammel)
{
	int fag = 0; for (int f = 1; f < FAG; ++f) fag += p.ferdighet[f] >= 3000;
	return std::clamp(85 + 15 * p.trekk[int(Akse::Laere)] + 10 * p.trekk[int(Akse::Selskap)] + 5 * std::min(fag, 4) + (gammel ? 10 : 0) + 15 * std::min(s.undervist, person::AAR) / person::AAR, 50, 140);
}
int BesteLaerer(const std::vector<En>& alle)
{
	int best = -1, poeng = 0;
	for (const En& e : alle) if (!e.barn && e.kan)
	{
		int egnet = 100; for (int f = 1; f < FAG; ++f) egnet = std::max(egnet, person::Egnet(*e.hvem, Fag(f)));
		const bool gammel = e.alder >= familie::ALDER_GAMMEL; const int n = Laererevne(*e.hvem, *e.skole, gammel) * 2 - egnet * person::Kraft(*e.hvem, e.alder) / 100;
		if (best < 0 || n > poeng) { best = e.id; poeng = n; }
	}
	return best;
}

// ------------------------------------------------ dagen
bool Lett(Fag f) { return f == Fag::Dyrk || f == Fag::Baer || f == Fag::Sank; }
bool TilSkolen(const En& e, int matdager, Hvorfor& hvorfor)
{
	const int laere = e.hvem->trekk[int(Akse::Laere)], lyst = VIL_SKOLE + VIL_LAERE * laere + VIL_FLID * e.hvem->trekk[int(Akse::Flid)] + (e.skole->dager ? VIL_BEGYNT : 0);
	if (matdager < NOD || lyst - VIL_TRANGT * std::max(0, TRANGT - matdager) <= 0) { hvorfor = matdager < NOD || lyst > 0 ? Hvorfor::Mat : Hvorfor::Virketrang; return false; }
	hvorfor = laere > 0 ? Hvorfor::Laerelyst : Hvorfor::Vanlig; return true;
}
// Det barnet liker, har anlegg for eller ser hjemme. Å bære er for dem som ikke har noe de heller vil
static Fag VelgArbeid(const En& e, const En* mor, const En* far, const std::vector<Fag>& lett)
{
	if (Lett(e.onske)) return e.onske;
	const person::Person& p = *e.hvem; Fag best = Fag::Ingen; int bp = 0;
	for (Fag f : lett) if (const int n = int(f); Lett(f))
	{
		const int poeng = (p.liker[0] == n || p.liker[1] == n ? 3 : 0) - (p.misliker == n ? 3 : 0) + (p.talent == n ? 2 : 0) + p.ferdighet[n] / 500 + ((mor && mor->arbeid == f) || (far && far->arbeid == f) ? 2 : 0) - (f == Fag::Baer);
		if (best == Fag::Ingen || poeng > bp) { best = f; bp = poeng; }
	}
	return best;
}
// ------------------------------------------------ nesten voksen
bool KanProve(Fag f) { return f > Fag::Ingen && f < Fag::Utforsk; }
static bool Passer(const person::Person& p, Fag f) { const int n = int(f); return p.misliker != n && (p.talent == n || p.liker[0] == n || p.liker[1] == n); }
int Best(const En& e)
{
	const Skolegang& s = *e.skole; if (s.passer != Fag::Ingen) return int(s.passer);
	int best = 0; for (int f = 1; f < FAG; ++f) if ((s.provd >> f & 1) && e.hvem->misliker != f && (!best || person::Egnet(*e.hvem, Fag(f)) > person::Egnet(*e.hvem, Fag(best)))) best = f; return best;
}
// Det som passet, eller det som prøves nå, eller noe nytt. Mange begynner med det en av foreldrene gjør
static Fag VelgProve(const En& e, const En* mor, const En* far, const std::vector<Fag>& alt, Hvorfor& h)
{
	const Skolegang& s = *e.skole; const auto Finnes = [&](Fag f) { return std::find(alt.begin(), alt.end(), f) != alt.end(); };
	if (e.vil == Vil::Arbeid && KanProve(e.onske)) { h = Hvorfor::Spilleren; return e.onske; }
	const bool tomt = s.passer != Fag::Ingen && s.prover == Fag::Ingen; // det var ingenting å gjøre der i går, så i dag prøves noe annet
	h = Hvorfor::Passer; if (Finnes(s.passer) && !tomt) return s.passer;
	h = Hvorfor::Prover; if (Finnes(s.prover) && s.provdager < PROVE_DAGER) return s.prover;
	Fag best = Fag::Ingen; int bp = 0;
	for (Fag f : alt) if (const int n = int(f); KanProve(f))
	{
		Terning t{uint32_t(e.id) * 0x9E3779B1u ^ uint32_t(n) * 0x85EBCA6Bu}; const int poeng = t.Kast(4) + ((mor && mor->arbeid == f) || (far && far->arbeid == f) ? 2 : 0) + Passer(*e.hvem, f) - (s.provd >> n & 1) * 10 - (e.hvem->misliker == n) * 5 - (tomt && f == s.passer) * 40;
		if (best == Fag::Ingen || poeng > bp) { best = f; bp = poeng; }
	}
	return best;
}

std::vector<Plan> Morgen(std::vector<En>& alle, const std::vector<int>& laerere, int matdager, const std::vector<Fag>& lett, const std::vector<Fag>& alt, std::vector<Hendelse>& nytt)
{
	std::vector<En*> barn; for (En& e : alle) if (e.barn) { if (e.alder <= SKOLE_FRA) e.skole->her = true; barn.push_back(&e); }
	// de spilleren har sendt på skolen, får plass først, og så de som har gått lengst. Ellers går de eldste foran, for de har kortest tid igjen
	std::sort(barn.begin(), barn.end(), [](const En* a, const En* b) { const bool sa = a->vil == Vil::Skole, sb = b->vil == Vil::Skole; return sa != sb ? sa : a->skole->dager != b->skole->dager ? a->skole->dager > b->skole->dager : a->alder != b->alder ? a->alder > b->alder : a->id < b->id; });
	std::vector<int> l; for (int id : laerere) if (const En* e = Finn(alle, id); e && !e->barn && e->kan && std::find(l.begin(), l.end(), id) == l.end()) l.push_back(id);
	std::map<int, int> elever; std::vector<Plan> ut; int hjemme = 0;
	for (En* e : barn)
	{
		Plan p; p.id = e->id; p.gjor = e->alder >= LEKER_FRA && e->kan ? Gjor::Leker : Gjor::Ingenting;
		if (e->kan && Ung(e->alder))
		{
			Skolegang& s = *e->skole; Hvorfor h; const Fag f = VelgProve(*e, Finn(alle, e->mor), Finn(alle, e->far), alt, h);
			if (f != s.prover) { s.prover = f; s.provdager = 0; } if (f != Fag::Ingen) { p.gjor = Gjor::Prover; p.fag = f; p.hvorfor = h; }
		}
		else if (Skolebarn(*e) && e->kan)
		{
			Hvorfor h = Hvorfor::Spilleren; const bool vil = e->vil == Vil::Selv ? TilSkolen(*e, matdager, h) : e->vil == Vil::Skole;
			int hos = -1; if (vil) for (int id : l) if (elever[id] < PLASSER && (hos < 0 || id == e->skole->laerer || (hos != e->skole->laerer && elever[id] < elever[hos]))) hos = id; // helst den samme læreren, ellers den med færrest
			if (hos >= 0) { ++elever[hos]; p.gjor = Gjor::Skole; p.hos = hos; p.hvorfor = h; if (!e->skole->dager) nytt.push_back({Hendelse::Begynte, e->id, hos, 0, Fag::Ingen}); }
			else
			{
				if (!vil && h == Hvorfor::Mat && matdager < NOD && !l.empty()) ++hjemme;
				if (vil) { h = Hvorfor::IkkePlass; if (!l.empty() && e->alder == SKOLE_FRA) nytt.push_back({Hendelse::Fullt, e->id, -1, 0, Fag::Ingen}); }
				p.fag = VelgArbeid(*e, Finn(alle, e->mor), Finn(alle, e->far), lett); if (p.fag != Fag::Ingen) { p.gjor = Gjor::Hjelper; p.hvorfor = h; }
			}
		}
		ut.push_back(p);
	}
	if (hjemme) nytt.push_back({Hendelse::Hjemme, -1, -1, hjemme, Fag::Ingen});
	std::sort(ut.begin(), ut.end(), [](const Plan& a, const Plan& b) { return a.id < b.id; }); return ut;
}

// Barnet blir litt flinkere, men aldri over taket. Talentet vises når det er brukt nok, som i person::Ov
static void Laer(En& e, Fag f, int poeng, int tak, int dag, std::vector<Hendelse>& nytt)
{
	person::Person& p = *e.hvem; int &n = p.ferdighet[int(f)], &t = p.topp[int(f)]; p.hvile[int(f)] = 0; if (n >= tak) return;
	n = std::min(tak, n + std::max(1, poeng * person::Laerefart(p, f) / 100)); t = std::max(t, n);
	if (p.talent == int(f) && !p.talentKjent && t >= person::TALENT_VISES) { p.talentKjent = true; person::Husk(p, person::Minne::Talent, dag, "", int(f)); nytt.push_back({Hendelse::Talent, e.id, -1, 0, f}); }
}
static int Velg(const int (&vekt)[FAG], Terning& t)
{
	int sum = 0; for (int v : vekt) sum += v; if (!sum) return 0;
	int n = t.Kast(sum); for (int f = 1; f < FAG; ++f) if ((n -= vekt[f]) < 0) return f; return 0;
}

void Kveld(std::vector<En>& alle, const std::vector<Plan>& plan, int dag, uint32_t slump, std::vector<Hendelse>& nytt)
{
	std::vector<int> undervist;
	for (const Plan& d : plan)
	{
		En* e = Finn(alle, d.id); if (!e || !e->barn) continue; person::Person& p = *e->hvem; Terning t{slump ^ (uint32_t(e->id) * 0x9E3779B1u)}; En* hos = d.hos < 0 ? nullptr : Finn(alle, d.hos); int vekt[FAG] = {};
		const auto Lyst = [&](int f) { return (p.liker[0] == f || p.liker[1] == f ? 3 : 0) + (p.misliker == f ? -2 : 0) + (p.talent == f ? 4 : 0); };
		if (d.gjor == Gjor::Skole && hos)
		{
			// læreren kan bare lære bort det hen kan selv. Barna velger det de har anlegg for, det de liker, og det de ser hjemme
			const En* const far = Finn(alle, e->far), * const mor = Finn(alle, e->mor); const auto Tak = [&](int f) { return std::min(ELEV_TAK, hos->hvem->ferdighet[f] * 2 / 3); };
			for (int f = 1; f < FAG; ++f) if (p.ferdighet[f] < Tak(f)) vekt[f] = std::max(1, 2 + Lyst(f) + std::max(far ? far->hvem->ferdighet[f] : 0, mor ? mor->hvem->ferdighet[f] : 0) / 2000);
			if (const int f = Velg(vekt, t)) Laer(*e, Fag(f), LAERER_ELEV * Laererevne(*hos->hvem, *hos->skole, hos->alder >= familie::ALDER_GAMMEL) / 100, Tak(f), dag, nytt);
			++e->skole->dager; e->skole->laerer = hos->id; if (std::find(undervist.begin(), undervist.end(), hos->id) == undervist.end()) undervist.push_back(hos->id);
			std::fill(vekt, vekt + FAG, 0);
		}
		else if (d.gjor == Gjor::Hjelper) { ++e->skole->hjalp; if (Lett(d.fag)) Laer(*e, d.fag, HJELP, HJELP_TAK, dag, nytt); continue; } // sliten etterpå
		else if (d.gjor == Gjor::Prover && KanProve(d.fag))
		{
			Skolegang& s = *e->skole; Laer(*e, d.fag, PROVE, PROVE_TAK, dag, nytt); if (d.fag != s.prover || ++s.provdager < PROVE_DAGER) continue;
			const bool ny = !(s.provd >> int(d.fag) & 1); s.provd |= 1 << int(d.fag); if (s.passer == d.fag || !ny || !Passer(p, d.fag)) continue; // det passer, og da merkes også talentet
			s.passer = d.fag; if (p.talent == int(d.fag) && !p.talentKjent) { p.talentKjent = true; person::Husk(p, person::Minne::Talent, dag, "", int(d.fag)); } nytt.push_back({Hendelse::Fant, e->id, -1, 0, d.fag}); continue;
		}
		// leken kommer i tillegg til skolen
		if (d.gjor == Gjor::Leker || d.gjor == Gjor::Skole) { for (Fag f : e->naer) if (f > Fag::Ingen && f < Fag::Antall) vekt[int(f)] = std::max(1, 2 + Lyst(int(f))); if (const int f = Velg(vekt, t)) Laer(*e, Fag(f), LEK, LEK_TAK, dag, nytt); }
	}
	for (int id : undervist) if (En* l = Finn(alle, id)) { ++l->skole->undervist; person::Takk(*l->hvem, dag); }
}

int Hjelp(int alder) { return alder < SKOLE_FRA ? 0 : alder >= UNG_FRA ? UNG_FART : HAND_MIN + (HAND_MAKS - HAND_MIN) * (alder - SKOLE_FRA) / (SKOLETID - 1); }

Hendelse FerdigPaaSkolen(En& ny, En* laerer, int dag)
{
	const Skolegang& s = *ny.skole; if (!s.dager) return {Hendelse::Antall, ny.id, -1, 0, Fag::Ingen};
	int f = 1; for (int g = 2; g < FAG; ++g) if (ny.hvem->ferdighet[g] > ny.hvem->ferdighet[f]) f = g;
	if (laerer && laerer->id == s.laerer) person::Endre(*ny.hvem, laerer->id, laerer->navn, GLAD, person::Aarsak::Hjelp, dag);
	return {Hendelse::Ferdig, ny.id, s.laerer, s.dager, ny.hvem->ferdighet[f] ? Fag(f) : Fag::Ingen};
}

// ------------------------------------------------ livet etterpå
int Skolering(const Skolegang& s) { return std::min(s.dager, SKOLETID) * 100 / SKOLETID; }
int Tak(const Skolegang& s) { return s.her ? UTEN_TAK + (person::TAK - UTEN_TAK) * Skolering(s) / 100 : person::TAK; }
Nytt Ov(person::Person& p, Skolegang& s, Fag f, int dag)
{
	if (f <= Fag::Ingen || f >= Fag::Antall) return Nytt::Ingen;
	int &n = p.ferdighet[int(f)], &t = p.topp[int(f)]; const int tak = std::max(Tak(s), n), topp = std::max(tak, t);
	Nytt ut = person::Ov(p, f, dag); s.rest += Skolering(s); if (s.rest >= 100) { s.rest -= 100; if (const Nytt m = person::Ov(p, f, dag); m != Nytt::Ingen) ut = m; }
	n = std::min(n, tak); t = std::min(t, topp); return ut;
}

// ------------------------------------------------ tekst og lagring
static std::string Dager(int n) { return std::to_string(n) + (n == 1 ? " day" : " days"); }
std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b)
{
	switch (h.slag)
	{
	case Hendelse::Begynte: return a + " started school with " + b;
	case Hendelse::Fullt: return "There is no room for " + a + " at school. Another school and teacher would help";
	case Hendelse::Hjemme: return h.tall == 1 ? "Food is short, so a child is kept home from school to help" : "Food is short, so " + std::to_string(h.tall) + " children are kept home from school to help";
	case Hendelse::Talent: return a + " has a gift for " + person::Fagnavn(h.fag);
	case Hendelse::Ferdig: return a + " finished school after " + Dager(h.tall) + (h.fag == Fag::Ingen ? "" : std::string(". Best at ") + person::Fagnavn(h.fag));
	case Hendelse::Fant: return a + " tried " + person::Fagnavn(h.fag) + " and wants to keep doing it";
	default: return "";
	}
}
const char* Tekst(Hvorfor h) { static const char* T[] = {"", "Goes along to school", "Loves to learn", "Helps because food is short", "Would rather work than study", "No place at a school", "You decided this", "Trying this out for two days", "Found something that fits"}; static_assert(sizeof(T) / sizeof(*T) == int(Hvorfor::Antall)); return T[int(h)]; }
std::string Tekst(const Skolegang& s, bool barn)
{
	if (s.undervist) return "Has taught for " + Dager(s.undervist);
	if (barn) return s.dager ? "At school for " + Dager(s.dager) : s.hjalp ? "Has worked for " + Dager(s.hjalp) : "";
	return s.dager >= SKOLETID ? "Finished school and learns fast" : s.dager ? "Went to school for " + Dager(s.dager) : s.her ? "Never went to school" : "";
}
void Skriv(std::ostream& o, const Skolegang& s) { o << s.her << ' ' << s.dager << ' ' << s.hjalp << ' ' << s.undervist << ' ' << s.laerer << ' ' << s.rest << ' ' << s.provd << ' ' << int(s.prover) << ' ' << s.provdager << ' ' << int(s.passer) << ' '; }
bool Les(std::istream& i, Skolegang& ut) { Skolegang s; int p = 0, q = 0; i >> s.her >> s.dager >> s.hjalp >> s.undervist >> s.laerer >> s.rest >> s.provd >> p >> s.provdager >> q; s.prover = Fag(p); s.passer = Fag(q); if (!i || !Gyldig(s)) return false; ut = s; return true; }
bool Gyldig(const Skolegang& s) { return !(s.dager < 0 || s.hjalp < 0 || s.undervist < 0 || s.laerer < -1 || s.rest < 0 || s.rest >= 100 || s.provd < 0 || s.provd >= 1 << FAG || s.provdager < 0 || (s.prover != Fag::Ingen && !KanProve(s.prover)) || (s.passer != Fag::Ingen && !KanProve(s.passer))); }
}
