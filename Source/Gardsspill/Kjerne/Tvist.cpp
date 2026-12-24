#include "Tvist.h"
#include "Marked.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::tvist
{
using person::Aarsak; using person::Akse; using person::Forhold;
constexpr int NOK = 2, RIKELIG = 8;          // dager med mat. En vanlig bygd har tre til ni på det store kartet. Under NOK krangler ingen om eiendom, og fra RIKELIG er det så vanlig som det blir
constexpr int ARVESTRID = 60, LURT = 18;      // prosent for at arvinger ryker sammen, og for at den ene i et bytte føler seg lurt, når det er rikelig
constexpr int ORDNER = 20, OMGANG = 6, BLUSSER = 25; // prosent om dagen når de er sammen: at de ordner opp, mer for den som er selskapelig, og at det blusser opp igjen
constexpr int GLEMMER = 12, LENGST = 2 * person::AAR; // prosent om dagen når de ikke ser hverandre, og så mange dager går det før det uansett er glemt
constexpr int AAPNE = 3;                     // flere enn dette på en gang blir støy

struct Terning { uint32_t s; int Kast(int n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return n > 0 ? int(s % uint32_t(n)) : 0; } bool Pst(int p) { return Kast(100) < p; } };
static Terning Ny(uint32_t slump) { return {slump * 2654435761u | 1u}; }
static En* Finn(std::vector<En>& l, int id) { const auto i = std::find_if(l.begin(), l.end(), [&](const En& e) { return e.id == id; }); return i == l.end() ? nullptr : &*i; }
static int Trekk(const En& e, Akse a) { return e.hvem->trekk[int(a)]; }
static Aarsak Hvorfor(const Tvist& t) { return t.slag == Slag::Arv ? Aarsak::Arv : Aarsak::Handel; }
static bool Mellom(const Tilstand& t, int a, int b) { return std::any_of(t.begin(), t.end(), [&](const Tvist& x) { return (x.fra == a && x.mot == b) || (x.fra == b && x.mot == a); }); }
static bool Opptatt(const Tilstand& t, const En& a, const En& b) // de har nok fra før
{
	return int(t.size()) >= AAPNE || person::Til(*a.hvem, b.id) == Forhold::Fiende || Mellom(t, a.id, b.id);
}

int Overflod(int matdager) { return std::clamp((matdager - NOK) * 100 / (RIKELIG - NOK), 0, 100); }

std::vector<Hendelse> Arvet(Tilstand& t, std::vector<En>& arvinger, int hus, int dag, int overflod, uint32_t slump)
{
	Terning k = Ny(slump); En *fra = nullptr, *mot = nullptr; int verst = 1 << 30;
	for (En& a : arvinger) for (En& b : arvinger) if (a.id != b.id && (!a.bor || b.bor) && !Opptatt(t, a, b)) // den som ikke bor der, mot den som sitter i huset. Ellers de to som er dårligst venner
	{
		const auto i = a.hvem->kjente.find(b.id); const int n = (a.bor || !b.bor ? 1000 : 0) + (i == a.hvem->kjente.end() ? 0 : i->second.tall); if (n < verst) { verst = n; fra = &a; mot = &b; }
	}
	if (!fra || !k.Pst(ARVESTRID * overflod / 100)) return {};
	const Tvist x{Slag::Arv, fra->id, mot->id, hus, dag, 0}; t.push_back(x);
	person::Endre(*fra->hvem, mot->id, mot->navn, -(45 + k.Kast(21)), Aarsak::Arv, dag); person::Endre(*mot->hvem, fra->id, fra->navn, -(15 + k.Kast(16)), Aarsak::Arv, dag);
	return {{Hendelse::Arv, x, fra->navn, mot->navn}};
}

std::vector<Hendelse> Handlet(Tilstand& t, std::vector<En>& folk, const std::vector<Bytte>& bytter, int dag, int overflod, uint32_t slump)
{
	Terning k = Ny(slump);
	for (const Bytte& b : bytter) for (const bool snudd : {false, true})
	{
		En *fra = Finn(folk, snudd ? b.b : b.a), *mot = Finn(folk, snudd ? b.a : b.b); if (!fra || !mot || Opptatt(t, *fra, *mot)) continue;
		const Forhold f = person::Til(*fra->hvem, mot->id); const int p = LURT * (f <= Forhold::Uvenn ? 3 : f >= Forhold::Venn ? 1 : 2) / 2; if (!k.Pst(p * overflod / 100)) continue; // man tror det verste om den man ikke liker
		const Tvist x{Slag::Handel, fra->id, mot->id, snudd ? b.gir : b.faar, dag, 0}; t.push_back(x);
		person::Endre(*fra->hvem, mot->id, mot->navn, -(30 + k.Kast(16)), Aarsak::Handel, dag); return {{Hendelse::Lurt, x, fra->navn, mot->navn}};
	}
	return {};
}

std::vector<Hendelse> Morgen(Tilstand& t, std::vector<En>& folk, int dag, uint32_t slump)
{
	std::vector<Hendelse> ut; if (t.empty()) return ut;
	Terning k = Ny(slump);
	for (size_t i = 0; i < t.size();)
	{
		Tvist& x = t[i]; En *a = Finn(folk, x.fra), *b = Finn(folk, x.mot); bool ferdig = dag - x.dag > LENGST;
		if (a && b && x.dag != dag && !ferdig)
		{
			if (person::Til(*a->hvem, b->id) == Forhold::Fiende || person::Til(*b->hvem, a->id) == Forhold::Fiende) ferdig = true; // nå er det en feide, og den går sin egen vei
			else if (std::find(a->naer.begin(), a->naer.end(), b->id) == a->naer.end()) ferdig = k.Pst(GLEMMER);
			else if (k.Pst(ORDNER + OMGANG * (Trekk(*a, Akse::Selskap) + Trekk(*b, Akse::Selskap))))
			{
				ferdig = true; ut.push_back({Hendelse::Ordnet, x, a->navn, b->navn});
				for (auto [p, o] : {std::pair{a, b}, std::pair{b, a}}) if (const auto n = p->hvem->kjente.find(o->id); n != p->hvem->kjente.end()) person::Endre(*p->hvem, o->id, o->navn, std::max(15, 10 - n->second.tall), Aarsak::Hjelp, dag);
			}
			else if (k.Pst(BLUSSER)) { ++x.runder; person::Endre(*a->hvem, b->id, b->navn, -(14 + k.Kast(9)), Hvorfor(x), dag); person::Endre(*b->hvem, a->id, a->navn, -(8 + k.Kast(7)), Hvorfor(x), dag); }
		}
		if (ferdig) t.erase(t.begin() + long(i)); else ++i;
	}
	return ut;
}

void Borte(Tilstand& t, int id) { std::erase_if(t, [&](const Tvist& x) { return x.fra == id || x.mot == id; }); }

std::string Tekst(const Hendelse& h)
{
	static const char* const FEIL[] = {"The jar was cracked", "The scarf came apart", "The honey was mostly water", "The basket fell apart", "The candle would not light", "The toy broke the same day"}; static_assert(sizeof FEIL / sizeof *FEIL == size_t(marked::TING));
	switch (h.slag)
	{
	case Hendelse::Arv: return h.fra + " and " + h.mot + " are quarrelling over the house they inherited";
	case Hendelse::Lurt: return h.fra + " feels cheated by " + h.mot + " at the market. " + FEIL[h.t.hva];
	case Hendelse::Ordnet: return h.fra + " and " + h.mot + (h.t.slag == Slag::Arv ? " have agreed about the house" : " have settled the bad trade");
	}
	return "";
}

void Skriv(std::ostream& o, const Tilstand& t) { o << t.size() << ' '; for (const Tvist& x : t) o << int(x.slag) << ' ' << x.fra << ' ' << x.mot << ' ' << x.hva << ' ' << x.dag << ' ' << x.runder << ' '; }

bool Les(std::istream& i, Tilstand& t)
{
	size_t n = 0; if (!(i >> n) || n > 1000) return false; Tilstand ny;
	while (n--)
	{
		Tvist x; int s = 0; if (!(i >> s >> x.fra >> x.mot >> x.hva >> x.dag >> x.runder) || s < 0 || s >= int(Slag::Antall) || x.fra < 0 || x.mot < 0 || x.fra == x.mot || x.hva < 0 || x.dag < 0 || x.runder < 0) return false;
		x.slag = Slag(s); if (x.slag == Slag::Handel && x.hva >= marked::TING) return false;
		if (int(ny.size()) < AAPNE && !Mellom(ny, x.fra, x.mot)) ny.push_back(x); // for mange, eller to om det samme paret, ville sperret for nye. Bygda skal åpnes likevel
	}
	t = std::move(ny); return true;
}
}
