#include "Livslop.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::livslop
{
static_assert(KRITISK > VARSLET && VARSLET >= 1 && BARN_EKSTRA >= 0, "to varsler før noen dør, og barn er de siste");
static_assert(HELSE_VARSLET < person::FRISK && HELSE_KRITISK < person::KRITISK, "helsen skal vise det samme som varselet");

// Ett tall utenfra blir til så mange kast som trengs
struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
};

int Trinn(const Liv& l, Dodsfall av) { return av == Dodsfall::Sult ? std::min(l.sult, KRITISK) : av == Dodsfall::Kulde ? std::min(l.kulde, KRITISK) : av == Dodsfall::Alder ? std::min(l.skropelig, VARSLET) : 0; }
int Forst(bool barn, const Liv& l) { return (barn ? 10 : 0) + std::max(Trinn(l, Dodsfall::Sult), Trinn(l, Dodsfall::Kulde)); }

Morgen NyMorgen(std::vector<En>& alle, uint32_t slump)
{
	Morgen m; Terning t{slump}; int voksne = 0; for (const En& e : alle) voksne += !e.dogn.barn;
	// hvor ille det står til etter døgnet som gikk. Den som har fått et måltid, blir aldri verre av sult
	for (En& e : alle)
	{
		const Dogn& d = e.dogn; Liv& l = *e.liv;
		const auto flytt = [&](int& n, Dodsfall av, int vei) { const int var = Trinn(l, av); n = std::max(0, n + vei); if (Trinn(l, av) != var) m.varsler.push_back({e.id, av, Trinn(l, av)}); };
		flytt(l.sult, Dodsfall::Sult, d.tom < TOM_DAG ? -1 : d.maaltider ? 0 : 1);
		flytt(l.kulde, Dodsfall::Kulde, d.frost < tall::KALD_NATT ? -1 : 1);
		if (person::Fase(*e.hvem, d.alder) == person::Livsfase::Skropelig) flytt(l.skropelig, Dodsfall::Alder, 1);
	}
	// sult og kulde: den som har hatt det verst lengst. Et barn dør aldri så lenge en voksen har det like ille
	const En* v = nullptr; int verst = 0; Dodsfall av = Dodsfall::Sult; bool voksenKritisk = false;
	for (const En& e : alle) voksenKritisk |= !e.dogn.barn && std::max(e.liv->sult, e.liv->kulde) >= KRITISK;
	if (voksne > tall::MINST_FOLK) for (const En& e : alle)
	{
		const int n = std::max(e.liv->sult, e.liv->kulde) - (e.dogn.barn ? BARN_EKSTRA : 0); if (n <= KRITISK || (e.dogn.barn && voksenKritisk)) continue;
		if (!v || n > verst || (n == verst && (e.hvem->helse < v->hvem->helse || (e.hvem->helse == v->hvem->helse && e.id < v->id)))) { v = &e; verst = n; av = e.liv->sult >= e.liv->kulde ? Dodsfall::Sult : Dodsfall::Kulde; }
	}
	// alder: sjansen øker for hver dag etter at freden er over
	if (!v && voksne > tall::MINST_FOLK) for (const En& e : alle)
	{
		const int over = e.liv->skropelig - ALDER_FRED; if (over <= 0 || e.dogn.barn) continue;
		const long long sjanse = 1570000LL * over / (ALDER_SNITT * ALDER_SNITT); // per million. Gir ALDER_SNITT dager i snitt
		if (t.Kast(1000000) < sjanse && (!v || e.liv->skropelig > v->liv->skropelig)) { v = &e; av = Dodsfall::Alder; }
	}
	if (v) { m.dod = v->id; m.av = av; std::erase_if(m.varsler, [&](const Varsel& x) { return x.id == m.dod; }); }
	// ingen teller videre enn til dagen etter det siste trinnet, så ett godt døgn alltid hjelper
	for (En& e : alle)
	{
		Liv& l = *e.liv; const int tak = KRITISK + 1 + (e.dogn.barn ? BARN_EKSTRA : 0); l.sult = std::min(l.sult, tak); l.kulde = std::min(l.kulde, tak);
		const int s = std::max(Trinn(l, Dodsfall::Sult), Trinn(l, Dodsfall::Kulde)); if (s) e.hvem->helse = std::min(e.hvem->helse, s == KRITISK ? HELSE_KRITISK : HELSE_VARSLET);
	}
	return m;
}

// ------------------------------------------------ de som er igjen
int Verge(const familie::Folkeliste& alle, const familie::Folkeliste& doede, const std::vector<int>& verger, int barn, int naa)
{
	const auto finn = [](const familie::Folkeliste& l, int id) -> const familie::Person* { if (id >= 0) for (const auto& p : l) if (p.id == id) return &p; return nullptr; };
	const auto kjent = [&](int id) { const auto* p = finn(alle, id); return p ? p : finn(doede, id); };
	const familie::Person* k = kjent(barn); if (!k) return -1;
	const auto felles = [](const familie::Person& a, const familie::Person& b) { for (int x : {a.mor, a.far}) if (x >= 0 && (x == b.mor || x == b.far)) return true; return false; };
	const auto naerhet = [&](const familie::Person& p)
	{
		if (p.id == k->mor || p.id == k->far) return 5;
		int n = felles(p, *k) ? 3 : 0; // søsken
		for (int f : {k->mor, k->far}) if (const auto* q = kjent(f)) { if (p.id == q->mor || p.id == q->far) n = std::max(n, 4); if (felles(p, *q)) n = std::max(n, 2); } // besteforeldre, og tante eller onkel
		return n;
	};
	const familie::Person* v = nullptr; int best = 0;
	for (const auto& p : alle)
	{
		if (p.barn || p.id == barn) continue;
		const int n = naerhet(p) * 10000 + (p.id == naa ? 5000 : 0) - 10 * int(std::count(verger.begin(), verger.end(), p.id)) - (p.gammel ? 5 : 0);
		if (!v || n > best || (n == best && p.id < v->id)) { v = &p; best = n; }
	}
	return v ? v->id : -1;
}

int NyeOmVaaren(int voksne) { return std::clamp(LITEN_BYGD - voksne, 0, NYE_VAAR); }

const familie::Voksen* NyInnflytter(const familie::Folkeliste& alle, const familie::Folkeliste& doede, uint32_t slump)
{
	familie::Folkeliste l = alle; l.insert(l.end(), doede.begin(), doede.end());
	const familie::Voksen* v = familie::NyInnflytter(l, slump); return v ? v : familie::NyInnflytter(alle, slump); // går navnene tomme, får noen et navn som har vært her før
}

// ------------------------------------------------ lagring. Tomme navn skrives som en strek, og mellomrom i navn som _
void Skriv(std::ostream& o, const Liv& l) { o << l.sult << ' ' << l.kulde << ' ' << l.skropelig << ' '; }
bool Les(std::istream& i, Liv& ut) { Liv l; i >> l.sult >> l.kulde >> l.skropelig; if (!i || l.sult < 0 || l.kulde < 0 || l.skropelig < 0) return false; ut = l; return true; }

void Skriv(std::ostream& o, const Grav& g)
{
	const auto ord = [](std::string s) { std::replace(s.begin(), s.end(), ' ', '_'); return s.empty() ? std::string("-") : s; }; const familie::Person& p = g.hvem;
	o << p.id << ' ' << ord(p.navn) << ' ' << ord(p.figur) << ' ' << p.kvinne << ' ' << p.gammel << ' ' << p.barn << ' ' << p.alder << ' ' << p.partner << ' ' << p.mor << ' ' << p.far << ' ' << int(g.av) << ' ' << g.dag << ' ' << g.aar << ' ' << g.x << ' ' << g.y << ' ';
	o << g.historie.size() << ' '; for (const auto& m : g.historie) o << int(m.slag) << ' ' << m.dag << ' ' << m.tall << ' ' << ord(m.navn) << ' ';
}

bool Les(std::istream& i, Grav& ut)
{
	Grav g; familie::Person& p = g.hvem; int av = 0, n = 0; const auto ord = [&](std::string& s) { i >> s; if (s == "-") s.clear(); std::replace(s.begin(), s.end(), '_', ' '); };
	i >> p.id; ord(p.navn); ord(p.figur); i >> p.kvinne >> p.gammel >> p.barn >> p.alder >> p.partner >> p.mor >> p.far >> av >> g.dag >> g.aar >> g.x >> g.y >> n;
	if (!i || av < 0 || av >= int(Dodsfall::Antall) || n < 0 || n > person::MINNER) return false;
	g.av = Dodsfall(av);
	while (n--) { person::Minne m; int s = 0; i >> s >> m.dag >> m.tall; ord(m.navn); if (!i || s < 0 || s >= person::Minne::Antall || (s == person::Minne::Mester && (m.tall < 0 || m.tall >= person::FAG))) return false; m.slag = person::Minne::Slag(s); g.historie.push_back(m); }
	ut = std::move(g); return true;
}

// ------------------------------------------------ tekst
std::string Tekst(const std::string& navn, const Varsel& v)
{
	if (v.av == Dodsfall::Alder) return navn + " is growing frail with age";
	if (!v.trinn) return navn + (v.av == Dodsfall::Sult ? " is no longer starving" : " is warm again");
	if (v.av == Dodsfall::Sult) return navn + (v.trinn == KRITISK ? " is dying of hunger. Get food to the storage today" : " is weak from hunger. A meal will help");
	return navn + (v.trinn == KRITISK ? " is freezing to death. Store firewood before tonight" : " is weak from the cold. Firewood will help");
}

std::string Tekst(const Grav& g)
{
	static const char* const N[] = {"died of old age", "died of hunger", "died of the cold", "died of sickness", "died in an attack", "was murdered", "died of thirst", "died of a snakebite", "was killed by wolves"}; static_assert(sizeof N / sizeof *N == size_t(Dodsfall::Antall));
	return g.hvem.navn + " " + N[int(g.av)] + " in year " + std::to_string(g.aar);
}
}
