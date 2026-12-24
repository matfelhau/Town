#include "Reisende.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::reisende
{
static const char* const ORD[VARER] = {"wood", "stone", "fish", "cabbage", "berries", "iron", "coal", "crystals"};
static std::string Vare(int n, int v) { return std::to_string(n) + " " + (v == KRYSTALL && n == 1 ? "crystal" : ORD[v]); }
static std::string Tall(int n, const char* en, const char* mange) { return std::to_string(n) + " " + (n == 1 ? en : mange); }
static uint32_t Neste(uint32_t& s, uint32_t n) { const uint32_t r = s % n; s = (s / n) * 2654435761u + 0x9e3779b9u; s ^= s >> 15; return r; } // flere tall av ett kast
static std::string Faget(int f) { std::string s = person::Fagnavn(person::Fag(f)); if (!s.empty()) s[0] = char(s[0] | 32); return s; } // med liten bokstav, for det står midt i en setning
static bool Matvare(int v) { return v == FISK || v == KAAL || v == BAER; }
static const Regel& R(Slag s) { return REGLER[int(s)]; }

bool Sak::operator==(const Sak& s) const
{
	return slag == s.slag && gjor == s.gjor && nr == s.nr && dag == s.dag && frist == s.frist && vare == s.vare && antall == s.antall && faar == s.faar && faarAntall == s.faarAntall && fag == s.fag && by == s.by
		&& std::equal(elever.begin(), elever.end(), s.elever.begin(), s.elever.end(), [](const Elev& a, const Elev& b) { return a.id == b.id && a.navn == b.navn; });
}

static std::string Byen(const Bygda& b, int by) { return by >= 0 && by < int(b.byer.size()) ? b.byer[size_t(by)] : std::string(); }

// ------------------------------------------------ hvem som kommer
static bool Passer(const Tilstand& t, const Bygda& b, Slag s)
{
	if (!R(s).paa || !R(s).vekt[b.aarstid] || int(s) == t.sist || b.dag < t.borte[int(s)]) return false;
	switch (s)
	{
	case Slag::Mester: return !b.elever.empty();
	case Slag::Bestilling: case Slag::Krita: return b.tilVinter > R(s).venter + LANGE && std::none_of(t.avtaler.begin(), t.avtaler.end(), [&](const Sak& a) { return a.slag == s; });
	case Slag::Bytte: return !Byen(b, b.by).empty() && b.voksne >= BYTTE_FOLK * 2 && b.tilVinter > BYTTE_FOER + R(s).venter + LANGE + 1 && std::none_of(t.avtaler.begin(), t.avtaler.end(), [&](const Sak& a) { return a.slag == s; });
	case Slag::Vaerfast: return b.vinterIgjen > 1;
	default: return false;
	}
}

static Sak Lag(const Bygda& b, Slag s, uint32_t slump)
{
	Sak k; k.slag = s; k.dag = b.dag; k.frist = b.dag + R(s).venter;
	if (s == Slag::Mester) { k.fag = b.fag; k.elever = b.elever; if (k.elever.size() > 2) k.elever.resize(2); k.vare = KAAL; k.antall = MESTER_MAT; }
	else if (s == Slag::Bestilling)
	{
		const int verdt = std::clamp(b.folk * PER_FOLK, MINST, MEST); static constexpr int VIL[] = {VED, STEIN, FISK, KAAL}; k.vare = VIL[Neste(slump, 4)]; k.antall = k.vare == VED ? verdt : verdt / 2;
		k.faar = Neste(slump, 2) ? int(KRYSTALL) : int(JERN); k.faarAntall = k.faar == KRYSTALL ? KRYSTALLER : std::max(2, verdt / JERN_PER);
	}
	else if (s == Slag::Krita)
	{
		k.faar = b.Mat() < b.folk * 6 ? int(KAAL) : b.lager[VED] < b.lager[STEIN] * 2 ? int(VED) : int(STEIN); k.faarAntall = std::clamp(b.folk * KRITA_PER_FOLK, MINST, MEST) * (k.faar == VED ? 2 : 1);
		const int verdt = k.faarAntall * (k.faar == VED ? 1 : 2) * RENTE / 100; k.vare = k.faar == KAAL ? int(VED) : int(KAAL); k.antall = k.vare == VED ? verdt : verdt / 2; // mat før jorda gir noe, mot ved. Ellers mat etter innhøstingen
	}
	else if (s == Slag::Vaerfast) { k.antall = VAERFAST_FOLK + int(Neste(slump, 2)); k.faarAntall = std::min(VAERFAST_DAGER + int(Neste(slump, 2)), b.vinterIgjen); }
	else if (s == Slag::Bytte) { k.by = b.by; k.antall = BYTTE_FOLK; }
	return k;
}

static void Ut(Utfall& u, const Bygda& b, int v, int n) // av maten tas det alltid av den det er mest av
{
	if (!Matvare(v)) { u.ut[v] += n; return; }
	for (; n > 0; --n) { int best = KAAL; for (const int q : {FISK, BAER}) if (b.lager[q] - u.ut[q] > b.lager[best] - u.ut[best]) best = q; ++u.ut[best]; }
}
static int Har(const Bygda& b, int v) { return Matvare(v) ? b.Mat() : b.lager[v]; }

static void Borte(Tilstand& t, const Bygda& b, const Sak& s, std::vector<Utfall>& ut) // de fikk ikke det de ble lovet
{
	Utfall u; u.alvor = 1;
	if (s.slag == Slag::Krita) { t.borte[int(s.slag)] = ALDRI; u.tekst = "The merchant left without being paid, and will never come back"; }
	else if (s.slag == Slag::Bytte) { t.borte[int(s.slag)] = b.dag + 4 * tall::AARSDAGER; u.svikter = s.by; u.tekst = Byen(b, s.by) + " lent us builders, and we sent nobody back"; }
	else { t.borte[int(s.slag)] = b.dag + 4 * tall::AARSDAGER; u.tekst = "The stranger left without the " + std::string(ORD[s.vare]) + " we promised"; }
	ut.push_back(std::move(u));
}

std::vector<Utfall> NyMorgen(Tilstand& t, const Bygda& b, uint32_t slump)
{
	std::vector<Utfall> ut;
	if (t.gjester) // de spiste og hjalp til i går
	{
		Utfall u; const int mat = std::min(t.gjester * GJEST_MAT, b.Mat()); const bool tomt = mat < t.gjester * GJEST_MAT; Ut(u, b, KAAL, mat); u.inn[VED] = t.gjester * GJEST_VED;
		if (b.dag > t.til || tomt || b.aarstid != 3)
		{
			const int n = t.gjester; t.gjester = t.til = 0; t.neste = b.dag + MELLOM; u.tekst = tomt ? "There is no food left for the travellers, so they have gone" : "The storm is over, and the travellers have moved on";
			if (!tomt && R(Slag::Blir).paa && b.ledige > 0 && int(Neste(slump, 100)) < VIL_BLI) { Sak s; s.slag = Slag::Blir; s.dag = b.dag; s.frist = b.dag + R(Slag::Blir).venter; s.nr = t.nummer++; t.saker.push_back(s); u.tekst = n > 1 ? "The storm is over. One of the travellers wants to stay" : "The storm is over, and the traveller wants to stay"; }
		}
		ut.push_back(std::move(u));
	}
	for (size_t i = 0; i < t.saker.size();) // fristen er ute
	{
		const Sak s = t.saker[i]; if (b.dag <= s.frist) { ++i; continue; } t.saker.erase(t.saker.begin() + long(i)); t.neste = std::max(t.neste, b.dag + MELLOM - 1); if (s.gjor) Borte(t, b, s, ut);
	}
	for (size_t i = 0; i < t.avtaler.size();) // de er tilbake dagen før fristen
	{
		Sak s = t.avtaler[i]; if (b.dag < s.frist - 1) { ++i; continue; } t.avtaler.erase(t.avtaler.begin() + long(i)); if (s.slag == Slag::Bytte && Byen(b, s.by).empty()) continue; // ingen å holde løftet til
		s.gjor = true; s.nr = t.nummer++; s.frist = std::max(s.frist, b.dag); t.saker.push_back(s);
		if (s.slag == Slag::Bytte) { Utfall u; u.tekst = Byen(b, s.by) + " asks for the workers we promised"; u.alvor = b.voksne < BYTTE_FOLK * 2; ut.push_back(std::move(u)); continue; }
		Utfall u; u.tekst = (s.slag == Slag::Krita ? "The merchant is back to be paid " : "The stranger is back for ") + Vare(s.antall, s.vare); u.alvor = Har(b, s.vare) < s.antall; ut.push_back(std::move(u));
	}
	if (!t.saker.empty() || t.gjester || b.uro || b.folk < MIN_FOLK || b.dag < t.neste || int(Neste(slump, 100)) >= SJANSE) return ut;
	int sum = 0; for (int s = 0; s < SLAG; ++s) if (Passer(t, b, Slag(s))) sum += R(Slag(s)).vekt[b.aarstid];
	if (!sum) { t.sist = -1; return ut; } // det samme kan komme igjen når det ikke er noe annet
	int n = int(Neste(slump, uint32_t(sum))); for (int s = 0; s < SLAG; ++s) if (Passer(t, b, Slag(s)) && (n -= R(Slag(s)).vekt[b.aarstid]) < 0)
	{
		Sak k = Lag(b, Slag(s), slump); k.nr = t.nummer++; t.sist = s; Utfall u; u.tekst = Vis(k, b).tittel; t.saker.push_back(std::move(k)); ut.push_back(std::move(u)); break;
	}
	return ut;
}

// ------------------------------------------------ svaret
int Svarene(const Sak& s) { return s.slag == Slag::Mester ? int(s.elever.size()) + 1 : 2; }

std::string Hindrer(const Sak& s, const Bygda& b, int svar)
{
	if (svar == Svarene(s) - 1) return {};
	if (s.slag == Slag::Mester) return b.Mat() < s.antall ? "Not enough food" : std::none_of(b.elever.begin(), b.elever.end(), [&](const Elev& e) { return e.id == s.elever[size_t(svar)].id; }) ? "Not here any more" : "";
	if (s.slag == Slag::Bytte) return Byen(b, s.by).empty() ? "They are gone" : s.gjor && b.voksne < BYTTE_FOLK * 2 ? "Too few adults here" : "";
	if (s.gjor) return Har(b, s.vare) < s.antall ? std::string("Not enough ") + ORD[s.vare] : "";
	if (s.slag == Slag::Vaerfast) return b.Mat() < s.antall * GJEST_MAT ? "Not enough food" : "";
	return s.slag == Slag::Blir && b.ledige < 1 ? "No free beds" : "";
}

bool Svar(Tilstand& t, const Bygda& b, int nr, int svar, Utfall& ut)
{
	const auto i = std::find_if(t.saker.begin(), t.saker.end(), [&](const Sak& s) { return s.nr == nr; }); if (i == t.saker.end() || svar < 0 || svar >= Svarene(*i) || !Hindrer(*i, b, svar).empty()) return false;
	const Sak s = *i; t.saker.erase(i); t.neste = b.dag + MELLOM; ut = {};
	if (svar == Svarene(s) - 1) { if (s.gjor) { std::vector<Utfall> u; Borte(t, b, s, u); ut = u[0]; } return true; }
	switch (s.slag)
	{
	case Slag::Mester: Ut(ut, b, s.vare, s.antall); ut.elev = s.elever[size_t(svar)].id; ut.fag = s.fag; ut.tekst = s.elever[size_t(svar)].navn + " has learned " + Faget(s.fag) + " from a master"; break;
	case Slag::Bestilling: case Slag::Krita:
		if (s.gjor) { Ut(ut, b, s.vare, s.antall); if (s.slag == Slag::Bestilling) ut.inn[s.faar] = s.faarAntall; ut.tekst = s.slag == Slag::Bestilling ? "The stranger paid with " + Vare(s.faarAntall, s.faar) : "The merchant is paid, and will come again"; break; }
		{ if (s.slag == Slag::Krita) ut.inn[s.faar] = s.faarAntall; Sak a = s; a.frist = b.dag + b.tilVinter - 1; t.avtaler.push_back(a); } break; // den siste høstdagen
	case Slag::Vaerfast: t.gjester = s.antall; t.til = b.dag + s.faarAntall - 1; break;
	case Slag::Bytte: if (s.gjor) ut.sender = s.by; else { ut.laaner = s.by; Sak a = s; a.frist = b.dag + b.tilVinter - BYTTE_FOER; t.avtaler.push_back(a); } break;
	case Slag::Blir: ut.flytter = true; break;
	default: break;
	}
	return true;
}

// ------------------------------------------------ teksten
Side Vis(const Sak& s, const Bygda& b)
{
	Side u; u.nr = s.nr; u.dager = std::max(0, s.frist - b.dag); u.frist = u.dager ? Tall(u.dager, "day", "days") : "Today"; std::vector<std::string> ja; std::string nei = "No thanks"; const std::string gir = Vare(s.antall, s.vare), faar = Vare(s.faarAntall, s.faar);
	switch (s.slag)
	{
	case Slag::Mester:
	{
		const std::string fag = Faget(s.fag); u.tittel = "A travelling master is here"; u.kort = "Can teach " + fag; u.linjer = {"The master can teach one of us " + fag + ". Nobody here knows it well.", "The master eats " + std::to_string(s.antall) + " food while teaching."};
		for (const Elev& e : s.elever) ja.push_back("Teach " + e.navn); break;
	}
	case Slag::Bestilling:
		if (s.gjor) { u.tittel = "The stranger is back"; u.kort = "Wants the " + gir; u.linjer = {"We promised " + gir + ". The stranger pays with " + faar + ".", "We have " + std::to_string(Har(b, s.vare)) + "."}; ja = {"Hand it over"}; nei = "Keep it"; }
		else { u.tittel = "A stranger wants to buy"; u.kort = gir + " for " + faar; u.linjer = {"The stranger wants " + gir + " before the first snow, and pays with " + faar + ".", "If we promise and do not deliver, the stranger stays away for a year."}; ja = {"Promise it"}; }
		break;
	case Slag::Krita:
		if (s.gjor) { u.tittel = "The merchant wants to be paid"; u.kort = "We owe " + gir; u.linjer = {"We owe the merchant " + gir + ".", "We have " + std::to_string(Har(b, s.vare)) + ". If we do not pay, the merchant never comes back."}; ja = {"Pay"}; nei = "Do not pay"; }
		else { u.tittel = "A merchant offers credit"; u.kort = faar + " now"; u.linjer = {"We get " + faar + " now, and pay " + gir + " at the end of autumn.", "If we do not pay, the merchant never comes back."}; ja = {"Take it"}; }
		break;
	case Slag::Vaerfast:
		u.tittel = "Travellers are stuck in the snow"; u.kort = Tall(s.antall, "person asks", "people ask") + " for shelter"; u.linjer = {Tall(s.antall, "traveller asks", "travellers ask") + " to stay for " + Tall(s.faarAntall, "day", "days") + ".", "Each day they eat " + std::to_string(s.antall * GJEST_MAT) + " food and chop " + std::to_string(s.antall * GJEST_VED) + " wood. We have " + std::to_string(b.Mat()) + " food."}; ja = {"Let them in"}; nei = "Send them on"; break;
	case Slag::Bytte:
	{
		const std::string by = Byen(b, s.by), n = std::to_string(s.antall);
		if (s.gjor) { u.tittel = by + " needs our help"; u.kort = "We promised " + n + " workers"; u.linjer = {"They lent us builders. Now they want " + n + " of us for the harvest.", "It takes a few days before they are home again. If nobody goes, " + by + " trusts us less."}; ja = {"Send them"}; nei = "Keep them here"; }
		else { u.tittel = by + " offers builders"; u.kort = n + " builders for " + n + " workers later"; u.linjer = {n + " builders come here and work on everything that has its materials ready.", "In return, " + n + " of us go to help them before the winter."}; ja = {"Agree"}; }
		break;
	}
	case Slag::Blir: u.tittel = "A traveller wants to stay"; u.kort = "Asks for a home here"; u.linjer = {"One of the travellers likes it here and asks for a home.", b.ledige > 0 ? "We have " + Tall(b.ledige, "free bed", "free beds") + "." : "Everyone who lives here needs the beds we have."}; ja = {"Welcome"}; nei = "Say no"; break;
	default: break;
	}
	ja.push_back(nei); for (size_t i = 0; i < ja.size(); ++i) { const std::string h = Hindrer(s, b, int(i)); u.knapper.push_back({ja[i], h, h.empty()}); }
	return u;
}

// ------------------------------------------------ lagring
static void Skriv(std::ostream& o, const Sak& s) { o << ' ' << int(s.slag) << ' ' << s.gjor << ' ' << s.nr << ' ' << s.dag << ' ' << s.frist << ' ' << s.vare << ' ' << s.antall << ' ' << s.faar << ' ' << s.faarAntall << ' ' << s.fag << ' ' << s.by << ' ' << s.elever.size(); for (const Elev& e : s.elever) o << ' ' << e.id << ' ' << e.navn.size() << ' ' << e.navn; }
void Skriv(std::ostream& o, const Tilstand& t)
{
	o << t.neste << ' ' << t.nummer << ' ' << t.sist << ' ' << t.gjester << ' ' << t.til << ' ' << SLAG; for (const int n : t.borte) o << ' ' << n;
	for (const auto* l : {&t.saker, &t.avtaler}) { o << ' ' << l->size(); for (const Sak& s : *l) Skriv(o, s); }
}
static bool Les(std::istream& i, Sak& s, int dag, int byer)
{
	int slag = 0; size_t n = 0; if (!(i >> slag >> s.gjor >> s.nr >> s.dag >> s.frist >> s.vare >> s.antall >> s.faar >> s.faarAntall >> s.fag >> s.by >> n) || slag < 0 || slag >= SLAG || s.nr < 1 || s.dag < 0 || s.dag > dag || s.frist < s.dag || s.frist > dag + 100) return false;
	if (s.vare < 0 || s.vare >= VARER || s.faar < 0 || s.faar >= VARER || s.antall < 0 || s.antall > 1000 || s.faarAntall < 0 || s.faarAntall > 1000 || s.fag < 0 || s.fag >= person::FAG || s.by < -1 || s.by >= byer || (s.by >= 0) != (Slag(slag) == Slag::Bytte) || n > 2 || (Slag(slag) == Slag::Mester) != (n > 0)) return false;
	s.slag = Slag(slag); while (n--) { Elev e; size_t l = 0; if (!(i >> e.id >> l) || l > 200 || i.get() != ' ') return false; e.navn.resize(l); if (!i.read(e.navn.data(), std::streamsize(l))) return false; s.elever.push_back(std::move(e)); }
	return true;
}
bool Les(std::istream& i, Tilstand& t, int dag, int byer)
{
	Tilstand n; int slag = 0; if (!(i >> n.neste >> n.nummer >> n.sist >> n.gjester >> n.til >> slag) || n.nummer < 1 || n.sist < -1 || n.sist >= SLAG || n.gjester < 0 || n.gjester > 20 || slag < 0 || slag > SLAG) return false;
	for (int s = 0; s < slag; ++s) if (!(i >> n.borte[s])) return false;
	for (auto* l : {&n.saker, &n.avtaler}) { size_t k = 0; if (!(i >> k) || k > 20) return false; while (k--) { Sak s; if (!Les(i, s, dag, byer)) return false; l->push_back(std::move(s)); } }
	t = std::move(n); return true;
}
}
