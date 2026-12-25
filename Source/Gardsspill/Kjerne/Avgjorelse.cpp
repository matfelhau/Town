#include "Avgjorelse.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::avgjorelse
{
using person::Akse;

namespace
{
constexpr int MOT = 20, FORELDER = 25, GAMMEL = 10, SULTEN = 40, KNAPT = 20, MAGE = 8; // hvor mye hver grunn teller. Et minne teller med styrken sin
constexpr int FRED = 20, GIVER = 30, DELTE = 15, TRANGT = 30, TAR_IMOT = 10;
constexpr int NYTTIG = 20, KJENT = 30, UVENN = 8, UVENNER = 3, TAPT = 2, LOFTET = 15, FARLIG = 30, URETT = 35, SKATTEN = 10, UROLIG = 15; // allianser og skatt. TAPT ganger sinnet, så den som har mistet noen til dem, sier nei
constexpr int FOR_MYE[] = {0, 10, 40};          // hvor mye de synes det er å be om lite, vanlig og mye skatt

// Poengene én person gir, med grunnen til hvert av dem
struct Tavle
{
	struct Linje { int valg, poeng; Grunn grunn; int minne; }; std::vector<Linje> l;
	void Gi(int valg, int poeng, Grunn g, int minne = 0) { if (poeng > 0) l.push_back({valg, poeng, g, minne}); }
};
struct Alt { const Spm& s; const Velger& v; const Byen& byen; minner::Mening om; const minner::Minnebok& bok; int Trekk(Akse a) const { return v.hvem ? v.hvem->trekk[int(a)] : 0; } };
constexpr int NEI = 0, JA = 1;
constexpr int VANT = 12, NAERT = 90, NESTEN = 50, LEVE = 14, EGET_BARN = 20, OVERFLOD = 10; // lovene
constexpr int FELLES = 30, FRIVILLIG = 12, HJEM = 8, DOMMER = 30; // så langt må en holdning være fra midten før valget ytterst tar over
int Holdning(const Alt& a, holdning::Slag s) { return a.v.syn ? a.v.syn->Mener(s) : 0; }
// Det sterkeste minnet om noe slikt, uansett hvem som gjorde det
struct Merke { int styrke = 0, nr = 0; };

void Krig(const Alt& a, Tavle& t)
{
	t.Gi(JA, -a.om.tall, Grunn::Hevn, a.om.nr); t.Gi(NEI, a.om.tall, Grunn::Takk, a.om.nr);
	t.Gi(JA, a.Trekk(Akse::Mot) * MOT, Grunn::Modig); t.Gi(NEI, -a.Trekk(Akse::Mot) * MOT, Grunn::Redd);
	t.Gi(JA, a.byen.styrke / 4, Grunn::Sterke); t.Gi(NEI, -a.byen.styrke / 2, Grunn::Svake);
	t.Gi(NEI, FRED, Grunn::Rolig); if (a.v.barn) t.Gi(NEI, FORELDER, Grunn::Barna);
	if (a.v.gammel) t.Gi(NEI, GAMMEL, Grunn::Slitne);
	if (a.byen.matdager < SULT) t.Gi(NEI, KNAPT, Grunn::Sult);
}

void Fred(const Alt& a, Tavle& t)
{
	t.Gi(JA, FRED, Grunn::Slitne); t.Gi(NEI, -a.om.tall / 2, Grunn::Hevn, a.om.nr); t.Gi(JA, a.om.tall, Grunn::Takk, a.om.nr);
	t.Gi(NEI, a.Trekk(Akse::Mot) * MOT / 2, Grunn::Modig); t.Gi(JA, -a.Trekk(Akse::Mot) * MOT, Grunn::Redd);
	t.Gi(NEI, a.byen.styrke / 4, Grunn::Sterke); t.Gi(JA, -a.byen.styrke / 2, Grunn::Svake);
	if (a.v.barn) t.Gi(JA, FORELDER, Grunn::Barna);
	if (a.byen.matdager < SULT) t.Gi(JA, KNAPT, Grunn::Sult);
}

void Flyktninger(const Alt& a, Tavle& t)
{
	const person::Person* p = a.v.hvem;
	t.Gi(NEI, -a.om.tall, Grunn::Hevn, a.om.nr); t.Gi(JA, a.om.tall, Grunn::Takk, a.om.nr); t.Gi(JA, TAR_IMOT, Grunn::Gavmild);
	if (p && p->saertrekk == person::Saer::Gavmild) t.Gi(JA, GIVER, Grunn::Gavmild);
	if (p && p->deler) t.Gi(JA, DELTE, Grunn::Gavmild);
	t.Gi(JA, a.Trekk(Akse::Selskap) * MOT / 2, Grunn::Selskap); t.Gi(NEI, -a.Trekk(Akse::Selskap) * MOT / 2, Grunn::Rolig);
	if (a.byen.matdager < LITEN_MAT) t.Gi(NEI, a.byen.matdager < SULT ? SULTEN : KNAPT, Grunn::Sult);
	else t.Gi(JA, KNAPT / 2, Grunn::Rikelig);
	if (a.byen.senger > 0) t.Gi(JA, KNAPT / 2, Grunn::Senger);
	else t.Gi(NEI, TRANGT, Grunn::Fullt);
}

void Allianse(const Alt& a, Tavle& t)
{
	t.Gi(NEI, -a.om.tall * TAPT, Grunn::Hevn, a.om.nr); t.Gi(JA, a.om.tall, Grunn::Takk, a.om.nr); t.Gi(JA, NYTTIG, Grunn::Handel);
	if (a.v.venn) t.Gi(JA, KJENT, Grunn::Venn);
	t.Gi(JA, -a.byen.styrke / 4, Grunn::Svake); if (a.byen.matdager < SULT) t.Gi(JA, KNAPT, Grunn::Sult);
	t.Gi(JA, a.Trekk(Akse::Selskap) * MOT / 2, Grunn::Selskap); t.Gi(NEI, -a.Trekk(Akse::Selskap) * MOT, Grunn::Rolig);
	if (a.byen.uvenner) { t.Gi(NEI, std::min(a.byen.uvenner, UVENNER) * UVENN, Grunn::Uvenner); t.Gi(NEI, -a.Trekk(Akse::Mot) * MOT / 2, Grunn::Redd); }
}

// En fast avtale. Den som spør, sier fra om lite mat bare når det er mat vi skal gi
void Handel(const Alt& a, Tavle& t)
{
	t.Gi(NEI, -a.om.tall, Grunn::Hevn, a.om.nr); t.Gi(JA, a.om.tall, Grunn::Takk, a.om.nr); t.Gi(JA, NYTTIG, Grunn::Handel); if (a.v.venn) t.Gi(JA, KJENT, Grunn::Venn);
	if (a.byen.matdager < LITEN_MAT) t.Gi(NEI, a.byen.matdager < SULT ? SULTEN : KNAPT, Grunn::Sult);
	t.Gi(JA, a.Trekk(Akse::Selskap) * MOT / 2, Grunn::Selskap); t.Gi(NEI, -a.Trekk(Akse::Selskap) * MOT, Grunn::Rolig);
}

// Å gå til en alliert og slåss der. Bare de som kan gå, blir spurt
void Bistand(const Alt& a, Tavle& t)
{
	t.Gi(JA, LOFTET, Grunn::Loftet); t.Gi(NEI, -a.om.tall, Grunn::Hevn, a.om.nr); t.Gi(JA, a.om.tall / 3, Grunn::Takk, a.om.nr); if (a.v.venn) t.Gi(JA, KJENT, Grunn::Venn);
	t.Gi(JA, a.Trekk(Akse::Mot) * MOT, Grunn::Modig); t.Gi(NEI, -a.Trekk(Akse::Mot) * MOT, Grunn::Redd); t.Gi(JA, a.v.sint / 2, Grunn::Fienden);
	t.Gi(NEI, FARLIG, Grunn::Farlig); if (a.v.barn) t.Gi(NEI, FORELDER, Grunn::Barna);
	if (a.byen.matdager < SULT) t.Gi(NEI, KNAPT, Grunn::Sult);
}

// Å gå til en by og angripe den. De som ikke har gjort oss noe, er det vanskelig å få folk med på å gå imot
void Angrep(const Alt& a, Tavle& t)
{
	const int nag = std::max(-a.om.tall, a.v.sint); t.Gi(JA, nag, Grunn::Hevn, -a.om.tall >= a.v.sint ? a.om.nr : 0); t.Gi(NEI, a.om.tall, Grunn::Takk, a.om.nr); if (a.v.venn) t.Gi(NEI, KJENT, Grunn::Venn);
	t.Gi(JA, a.Trekk(Akse::Mot) * MOT, Grunn::Modig); t.Gi(NEI, -a.Trekk(Akse::Mot) * MOT, Grunn::Redd);
	t.Gi(JA, a.byen.styrke / 4, Grunn::Sterke); t.Gi(NEI, -a.byen.styrke / 2, Grunn::Svake); t.Gi(NEI, FRED, Grunn::Rolig); if (nag <= 0) t.Gi(NEI, URETT, Grunn::Urett);
	if (a.v.barn) t.Gi(NEI, FORELDER, Grunn::Barna); if (a.v.gammel) t.Gi(NEI, GAMMEL, Grunn::Slitne);
	if (a.byen.skatt) t.Gi(JA, SKATTEN, Grunn::Skatten); else if (a.byen.matdager < LITEN_MAT) t.Gi(JA, a.byen.matdager < SULT ? SULTEN : KNAPT, Grunn::Sult); // sulten går dit det er mat
}

// Å la en by fortsette å betale så mye skatt. Nei er å be om mindre, eller la dem slippe når de alt gir lite
void Skatt(const Alt& a, Tavle& t)
{
	const int nag = std::max(-a.om.tall, a.v.sint); t.Gi(JA, 2 * SKATTEN, Grunn::Skatten); t.Gi(JA, nag / 2, Grunn::Hevn, -a.om.tall >= a.v.sint ? a.om.nr : 0); t.Gi(NEI, a.om.tall, Grunn::Takk, a.om.nr); if (a.v.venn) t.Gi(NEI, KJENT, Grunn::Venn);
	if (a.byen.matdager < LITEN_MAT) t.Gi(JA, a.byen.matdager < SULT ? SULTEN : KNAPT, Grunn::Sult);
	t.Gi(NEI, FOR_MYE[std::clamp(a.byen.trinn, 0, 2)], Grunn::For_mye); t.Gi(NEI, a.Trekk(Akse::Selskap) * MOT / 2, Grunn::Gavmild); if (a.byen.uro >= 50) t.Gi(NEI, a.byen.uro >= 75 ? 2 * UROLIG : UROLIG, Grunn::Opproer);
}

Merke Husker(const Alt& a, std::initializer_list<minner::Slag> slag)
{
	Merke m; const auto i = a.bok.folk.find(a.v.id); if (i == a.bok.folk.end()) return m;
	for (const minner::Minne& q : i->second) if (const auto h = a.bok.hendt.find(q.nr); h != a.bok.hendt.end() && q.kilde != minner::Kilde::Gjorde && std::find(slag.begin(), slag.end(), h->second.slag) != slag.end()) if (const int n = minner::Styrke(q, a.s.dag); n > m.styrke) m = {n, q.nr};
	return m;
}

// Når det er lite mat: som før, halve måltider til alle, eller barna først
void Lovmat(const Alt& a, Tavle& t)
{
	const int d = Holdning(a, holdning::Slag::Deling); const Merke sult = Husker(a, {minner::Slag::Sultevinter}); t.Gi(a.s.naa, VANT, Grunn::Som_foer);
	t.Gi(0, d, Grunn::Nok_til_alle); t.Gi(1, -d, Grunn::Like_mye); t.Gi(1, sult.styrke / 3, Grunn::Sult, sult.nr); t.Gi(2, sult.styrke / 4, Grunn::Sult, sult.nr);
	if (a.v.barn) t.Gi(2, EGET_BARN, Grunn::Barna);
	if (a.byen.matdager < SULT) t.Gi(1, KNAPT, Grunn::Sult); else if (a.byen.matdager > 3 * LITEN_MAT) t.Gi(0, OVERFLOD, Grunn::Rikelig);
	t.Gi(2, OVERFLOD - std::abs(d) / 5, Grunn::Barna);
}

// Hvem som må dra i krig: bare de som vil, én fra hvert hjem, eller alle voksne
void Lovkrig(const Alt& a, Tavle& t)
{
	const int f = Holdning(a, holdning::Slag::Fremmede); const Merke m = Husker(a, {minner::Slag::Angrep, minner::Slag::Brann, minner::Slag::Forsvarslos}); t.Gi(a.s.naa, VANT, Grunn::Som_foer);
	t.Gi(0, FRIVILLIG - f / 3, Grunn::Fri); t.Gi(0, -a.Trekk(Akse::Mot) * MOT / 2, Grunn::Redd); if (a.v.barn) t.Gi(0, FORELDER / 4, Grunn::Barna);
	t.Gi(1, HJEM, Grunn::Bidra); t.Gi(1, f * 2 / 3, Grunn::Trygghet); t.Gi(1, m.styrke / 3, Grunn::Trygghet, m.nr); if (a.v.gammel) t.Gi(1, GAMMEL, Grunn::Bidra);
	t.Gi(2, f + (f - FELLES) / 2, Grunn::Trygghet); t.Gi(2, m.styrke / 3, Grunn::Trygghet, m.nr); t.Gi(2, a.Trekk(Akse::Mot) * MOT / 2, Grunn::Modig);
	t.Gi(1, -a.byen.styrke / 4, Grunn::Svake); t.Gi(2, -a.byen.styrke / 3, Grunn::Svake);
}

// Hvem som kan gifte seg: to voksne, eller bare mann og kvinne
void Lovekteskap(const Alt& a, Tavle& t)
{
	const int s = Holdning(a, holdning::Slag::Skikk); t.Gi(a.s.naa, VANT, Grunn::Som_foer); t.Gi(0, LEVE, Grunn::Leve);
	if (a.v.samme) t.Gi(0, NAERT, Grunn::Kjaerlighet); else if (a.v.naerSamme) t.Gi(0, NESTEN, Grunn::Naer_noen);
	t.Gi(0, -s / 2, Grunn::Leve); t.Gi(1, s, Grunn::Skikken); if (a.v.gammel) t.Gi(1, GAMMEL, Grunn::Skikken);
}

// Straffen for drap: hver sak for seg, forvist for livet, eller døden
void Lovdrap(const Alt& a, Tavle& t)
{
	const int s = Holdning(a, holdning::Slag::Straff); const Merke drap = Husker(a, {minner::Slag::Drap, minner::Slag::Forsvarslos}), feil = Husker(a, {minner::Slag::Frikjent}); t.Gi(a.s.naa, VANT, Grunn::Som_foer);
	t.Gi(0, DOMMER / 2 - s / 3, Grunn::Dommeren); t.Gi(0, feil.styrke / 3, Grunn::Uskyldig, feil.nr); t.Gi(1, feil.styrke / 4, Grunn::Uskyldig, feil.nr);
	t.Gi(1, DOMMER - std::abs(s - DOMMER) / 2, Grunn::Mild); t.Gi(1, drap.styrke / 5, Grunn::Trygghet, drap.nr);
	t.Gi(2, s - DOMMER / 3, Grunn::Streng); t.Gi(2, drap.styrke / 2, Grunn::Drept, drap.nr);
	if (a.v.naerDrapsmann) t.Gi(0, NAERT, Grunn::Naer_noen);
}

struct Rad { const char* sporsmaal; int antall; const char* valg[VALG]; void (*poeng)(const Alt&, Tavle&); };
constexpr Rad T[] =
{
	{"Go to war with %?", 2, {"Stay home", "Go to war"}, Krig},
	{"Make peace with %?", 2, {"Keep fighting", "Make peace"}, Fred},
	{"Take in people from %?", 2, {"Turn them away", "Let them stay"}, Flyktninger},
	{"Become allies with %?", 2, {"Stay on our own", "Become allies"}, Allianse},
	{"Trade with % every season?", 2, {"No deal", "Make the deal"}, Handel},
	{"Go and help %?", 2, {"Stay home", "Go and help"}, Bistand},
	{"Go to war with %?", 2, {"Stay home", "Go to war"}, Angrep},
	{"Keep the tribute from %?", 2, {"Ask for less", "Keep it as it is"}, Skatt},
	{"What do we do when food runs low?", 3, {"Everyone eats as usual", "Half portions for all", "Children eat first"}, Lovmat},
	{"Who has to go to war?", 3, {"Only volunteers", "One from each home", "Every adult"}, Lovkrig},
	{"Who can marry?", 2, {"Any two adults", "Only a man and a woman"}, Lovekteskap},
	{"What is the punishment for murder?", 3, {"Judge each case", "Banished for life", "Death penalty"}, Lovdrap},
};
static_assert(std::size(T) == size_t(Slag::Antall));
constexpr const char* HVORFOR[] =
{
	"Just a feeling", "Remembers what they did", "Remembers their kindness", "Is not afraid", "Is afraid", "Thinks of the children", "We are stronger", "They are stronger", "We are hungry", "We have plenty of food",
	"Wants to share", "We have empty beds", "We have no beds", "Likes company", "Wants a quiet life", "Is tired of fighting", "Listens to your advice", "Trade will be better", "Has a friend there", "They have enemies",
	"We gave them our word", "Is angry at their enemy", "It is not our fight", "We need firewood", "Winter is coming", "The storehouse is full", "Wants to know what is out there", "It has always been this way", "We are too many for the old ways", "We need someone strong", "Is tired of how we are led",
	"Is a good friend", "Is family", "Likes the promise", "A promise was broken", "We have been led well",
	"It works as it is", "Wants everyone to look after themselves", "Everyone should get the same", "No one should be forced", "Every home should do its part", "Wants the town to be safe", "It is about someone they love", "It would hurt someone close",
	"Likes the old ways", "Wants to let people live their lives", "Wants hard punishments", "Death is going too far", "Remembers the one who was killed", "Remembers that we were wrong", "No two cases are the same", "Agrees with a friend",
	"They have done nothing to us", "They can pay us every season", "It is too much to ask", "They may rise against us",
};
static_assert(std::size(HVORFOR) == size_t(Grunn::Antall));

// Litt ulikt syn fra person til person, men alltid det samme på det samme spørsmålet
int Mage(const Velger& v, Slag s) { uint32_t h = (v.hvem ? v.hvem->saer : 0u) ^ uint32_t(v.id) * 2654435761u ^ (uint32_t(s) + 1u) * 40503u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return int(h % uint32_t(2 * MAGE + 1)) - MAGE; }
}

Svar Mener(const Spm& s, const Velger& v, const minner::Minnebok& b, const Byen& byen, const Raad& r)
{
	const Rad& rad = T[int(s.slag)]; Tavle t; rad.poeng({s, v, byen, minner::Mener(b, v.id, s.gjelder, s.dag), b}, t);
	const int mage = Mage(v, s.slag); t.Gi(mage > 0 ? 1 + (mage & 1) * (rad.antall - 2) : 0, std::abs(mage), Grunn::Magefolelse); if (r.valg >= 0 && r.valg < rad.antall) t.Gi(r.valg, r.poeng, r.grunn);
	int sum[VALG] = {}; for (const auto& l : t.l) sum[l.valg] += l.poeng;
	const auto med = [&](int i) { return s.forslag < 0 || i == s.forslag || i == s.naa; }; Svar ut; ut.id = v.id; ut.valg = std::clamp(s.naa, 0, rad.antall - 1); for (int i = 0; i < rad.antall; ++i) if (med(i) && sum[i] > sum[ut.valg]) ut.valg = i;
	int nest = -1, tyngst = 0; for (int i = 0; i < rad.antall; ++i) if (i != ut.valg && med(i) && (nest < 0 || sum[i] > sum[nest])) nest = i;
	ut.poeng = nest < 0 ? 0 : sum[ut.valg] - sum[nest]; for (const auto& l : t.l) if (l.valg == ut.valg && l.poeng > tyngst) { tyngst = l.poeng; ut.grunn = l.grunn; ut.minne = l.minne; }
	return ut;
}

Utfall Avgjor(const Spm& s, const std::vector<Velger>& voksne, const minner::Minnebok& b, const Byen& byen, const Raad& r, Bestemmer hvem)
{
	std::vector<Svar> l; for (const Velger& v : voksne) l.push_back(Mener(s, v, b, byen, r)); return Tell(std::move(l), hvem, s.naa);
}

Utfall Tell(std::vector<Svar> svar, Bestemmer hvem, int naa)
{
	Utfall u; u.valg = naa; u.svar = std::move(svar); for (const Svar& s : u.svar) ++u.stemmer[s.valg];
	const int mest = *std::max_element(u.stemmer, u.stemmer + VALG), alle = int(u.svar.size()), best = int(std::find(u.stemmer, u.stemmer + VALG, mest) - u.stemmer); if (!alle) return u;
	switch (hvem)
	{
	case Bestemmer::Enige: if (mest == alle) u.valg = best; break;
	case Bestemmer::Flertall: if (mest * 2 > alle) u.valg = best; break;
	case Bestemmer::Alene: u.valg = u.svar.front().valg; break;
	case Bestemmer::Alle: default: if (std::count(u.stemmer, u.stemmer + VALG, mest) == 1) u.valg = best; // står det likt på topp, blir det som før
	}
	return u;
}

int Valgene(Slag s) { return T[int(s)].antall; }
const char* Valget(Slag s, int valg) { return valg >= 0 && valg < Valgene(s) ? T[int(s)].valg[valg] : ""; }
std::string Sporsmaal(const Spm& s) { std::string t = T[int(s.slag)].sporsmaal; const size_t p = t.find('%'); if (p != std::string::npos) t.replace(p, 1, s.navn.empty() ? "them" : s.navn); return t; }
const char* Hvorfor(Grunn g) { return HVORFOR[int(g)]; }

// ------------------------------------------------ det byen har bestemt
int Gjelder(const Vedtakene& v, Regel r) { const auto i = v.regler.find(int(r)); return i == v.regler.end() ? 0 : i->second.valg; }
void Vedta(Vedtakene& v, Regel r, int valg, int dag, const Utfall* u)
{
	Vedtak n; n.valg = valg; n.dag = dag; if (u) for (int i = 0; i < VALG; ++i) (i == valg ? n.med : n.mot) += u->stemmer[i];
	v.regler[int(r)] = n;
}
constexpr int VERSJON = 1;
void Skriv(std::ostream& o, const Vedtakene& v) { o << VERSJON << ' ' << v.regler.size() << ' '; for (const auto& [r, n] : v.regler) o << r << ' ' << n.valg << ' ' << n.dag << ' ' << n.med << ' ' << n.mot << ' '; }
bool Les(std::istream& i, Vedtakene& ut)
{
	Vedtakene v; int versjon = 0, n = 0; i >> versjon >> n; if (!i || versjon != VERSJON || n < 0 || n > int(Regel::Antall)) return false;
	while (n--) { int r = 0; Vedtak a; i >> r >> a.valg >> a.dag >> a.med >> a.mot; if (!i || r < 0 || r >= int(Regel::Antall) || a.valg < 0 || a.med < 0 || a.mot < 0 || !v.regler.emplace(r, a).second) return false; }
	ut = std::move(v); return true;
}
}
