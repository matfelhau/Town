#include "Allianse.h"
#include "Oppsigelse.h"

#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::allianse
{
// ------------------------------------------------ teksten spilleren ser
// % er byen, og & er den andre byen det gjelder
static constexpr const char* SLUTT[] = {"", "They no longer trust us enough", "We kept trading with &, their enemy", "We attacked &", "No one lives there any more", "We said no when they needed us", "We ended it ourselves"};
static_assert(std::size(SLUTT) == size_t(Slutt::Antall));
static constexpr const char* HINDER[] = {"", "No one lives there", "They do not know us yet", "They do not trust us enough yet", "No one here has a friend there yet", "We are allies"};
static_assert(std::size(HINDER) == size_t(Hinder::Antall));
static constexpr const char *JA = "% said yes. We are allies now", *NEI = "% said no to an alliance. They want to trust us more first", *TOMT = "Our messenger found no one in %", *SPOR = "% fears its neighbours, and asks us for an alliance", *BRUTT = "Our alliance with % is over. ", *VARSEL = "Our allies in % saw fighters from & on their way here. ", *HJELPER = " on the way from % to help us against &", *FALT = " from % died defending our town";

static std::string Bytt(std::string t, char tegn, const std::string& ord) { const size_t p = t.find(tegn); if (p != std::string::npos) t.replace(p, 1, ord); return t; }
static bool Finnes(const Verden& v, int by) { return by >= 0 && by < int(v.byer.size()); }
static const nabo::By& Byen(const Verden& v, int by) { return v.byer[size_t(by)]; }

std::string Tekst(const Verden& v, const Nytt& n)
{
	const std::string by = Byen(v, n.by).navn, annen = !Finnes(v, n.annen) || v.vet[size_t(n.annen)].dag < 0 ? "a town we do not know" : n.annen == n.by ? "them" : Byen(v, n.annen).navn;
	switch (n.slag)
	{
	case Nytt::Sagt_ja: return Bytt(JA, '%', by);
	case Nytt::Sagt_nei: return Bytt(n.slutt == Slutt::Tom ? TOMT : NEI, '%', by);
	case Nytt::Spor: return Bytt(SPOR, '%', by);
	case Nytt::Varsler: return Bytt(Bytt(VARSEL, '%', by), '&', annen) + (n.tall <= 0 ? "They can be here today" : n.tall == 1 ? "They can be here tomorrow" : "They can be here in " + std::to_string(n.tall) + " days");
	case Nytt::Hjelper: return Bytt(Bytt(std::to_string(n.tall) + (n.tall == 1 ? " fighter is" : " fighters are") + HJELPER, '%', by), '&', annen);
	case Nytt::Falt: return n.navn + Bytt(FALT, '%', by);
	default: return Bytt(BRUTT, '%', by) + Bytt(n.slutt == Slutt::Tillit ? oppsigelse::Tillitslos(oppsigelse::Styrt(Byen(v, n.by))) : SLUTT[int(n.slutt)], '&', annen);
	}
}
const char* Tekst(Hinder h) { return HINDER[int(h)]; }
nabo::Nyhet::Slag Slaget(const Nytt& n) { return n.slag == Nytt::Sagt_ja ? nabo::Nyhet::Alliert : n.slag == Nytt::Spor ? nabo::Nyhet::Spor : n.slag == Nytt::Varsler ? nabo::Nyhet::Varsler : n.slag == Nytt::Hjelper ? nabo::Nyhet::Alliert : n.slag == Nytt::Falt ? nabo::Nyhet::Angrepet : nabo::Nyhet::Brutt; }

// ------------------------------------------------ hva som skal til
bool Gjelder(const Allianser& a, int by) { const auto i = a.pakter.find(by); return i != a.pakter.end() && i->second.slutt == Slutt::Ingen; }
bool Tror(const Allianser& a, int by) { return a.pakter.count(by) > 0; }
int Krever(const Allianser& a, const Verden& v, int by, int dag)
{
	const auto& naer = Byen(v, by).naboer; int n = TILLIT;
	for (const Svik& s : a.svik) if (dag - s.dag < HUSKES && (s.by == by || std::find(naer.begin(), naer.end(), s.by) != naer.end())) n += SVIKET;
	return std::min(n, 100);
}
const krigsfolk::Venn* Vennene(const krigsfolk::Krigsfolk& k, int by) { const krigsfolk::Venn* best = nullptr; for (const auto& q : k.venner) if (q.by == by && q.tall >= VENNSKAP && (!best || q.tall > best->tall)) best = &q; return best; }
static bool Strid(const Verden& v, int a, int b) { const auto i = v.vennskap.find({std::min(a, b), std::max(a, b)}); return i != v.vennskap.end() && i->second <= nabo::UVENN; }
static bool Venner(const Verden& v, int a, int b) { const auto i = v.vennskap.find({std::min(a, b), std::max(a, b)}); return i != v.vennskap.end() && i->second >= nabo::VENN; }
std::vector<int> Uvenner(const Verden& v, int by) { std::vector<int> ut; for (const int i : Byen(v, by).naboer) if (v.vet[size_t(i)].dag >= 0 && v.vet[size_t(i)].lever && Strid(v, i, by)) ut.push_back(i); return ut; }

Hinder Hindrer(const Allianser& a, const Verden& v, const krigsfolk::Krigsfolk& k, int by, int dag)
{
	const nabo::Vet& q = v.vet[size_t(by)]; if (Tror(a, by)) return Hinder::Alliert;
	if (!q.lever) return Hinder::Tom;
	if (!q.kjenner) return Hinder::Ukjent;
	if (q.tillit < Krever(a, v, by, dag)) return Hinder::Tillit;
	return Vennene(k, by) ? Hinder::Ingen : Hinder::Venn;
}

// ------------------------------------------------ inn i en allianse
void Merk(const Allianser& a, Verden& v) { for (size_t i = 0; i < v.byer.size(); ++i) { v.byer[i].alliert = Gjelder(a, int(i)); v.vet[i].alliert = Tror(a, int(i)); } }
void Inngaa(Allianser& a, Verden& v, int by, int dag) { Pakt p; p.siden = dag; a.pakter[by] = p; if (a.tilbud == by) a.tilbud = -1; Merk(a, v); }
Nytt Svaret(Allianser& a, Verden& v, int by, int dag)
{
	const nabo::Vet& q = v.vet[size_t(by)]; Nytt n; n.by = by; n.dag = q.dag; const bool ja = q.lever && q.tillit >= Krever(a, v, by, dag); // det budet så da det var der
	n.slag = ja ? Nytt::Sagt_ja : Nytt::Sagt_nei; if (!q.lever) n.slutt = Slutt::Tom; if (ja && !Tror(a, by)) Inngaa(a, v, by, q.dag); return n;
}
bool Spurt(Allianser& a, const Verden& v, const krigsfolk::Krigsfolk& k, int by, int dag)
{
	const nabo::By& b = Byen(v, by); if (a.tilbud >= 0 || Tror(a, by) || !b.lever || b.tillit < Krever(a, v, by, dag) || !Vennene(k, by)) return false;
	if (const auto i = a.spurt.find(by); i != a.spurt.end() && dag - i->second < SPOR_IGJEN) return false;
	if (std::none_of(b.naboer.begin(), b.naboer.end(), [&](int i) { return Byen(v, i).lever && (Strid(v, i, by) || (Byen(v, i).stridslyst > KRIGERSK && !Venner(v, i, by))); })) return false;
	a.tilbud = by; a.frist = dag + VENTER; a.spurt[by] = dag; return true;
}

// ------------------------------------------------ ut av den igjen
static void Bryt(Allianser& a, Verden& v, int by, Pakt& p, Slutt hvorfor, int skyld, int dag)
{
	p.slutt = hvorfor; p.skyld = skyld; p.sluttdag = dag; if (hvorfor != Slutt::Handel && hvorfor != Slutt::Angrep && hvorfor != Slutt::Hjelp) return;
	a.svik.push_back({by, dag}); nabo::By& b = v.byer[size_t(by)]; b.tillit = std::max(-100, b.tillit - STRAFF); // vi brøt løftet, og det snakkes det om
}
Nytt Sviktet(Allianser& a, Verden& v, int by, int dag)
{
	Nytt n; n.slag = Nytt::Brutt; n.by = by; n.dag = dag; n.slutt = Slutt::Hjelp; if (const auto i = a.pakter.find(by); i != a.pakter.end()) { Bryt(a, v, by, i->second, Slutt::Hjelp, -1, dag); a.pakter.erase(i); } Merk(a, v); nabo::Mistet(v, by, 0); return n;
}
Nytt SagtOpp(Allianser& a, Verden& v, int by, int dag, int mister) { Nytt n; n.slag = Nytt::Brutt; n.by = by; n.dag = dag; n.slutt = Slutt::Selv; a.pakter.erase(by); nabo::By& b = v.byer[size_t(by)]; b.tillit = std::max(-100, b.tillit - mister); Merk(a, v); return n; }
void Handlet(Allianser& a, const Verden& v, int by, int dag) { for (auto& [i, p] : a.pakter) if (p.slutt == Slutt::Ingen && i != by && Strid(v, i, by)) p.bytter[dag] = by; }

std::vector<Nytt> NyMorgen(Allianser& a, Verden& v, int dag)
{
	std::vector<Nytt> ut; std::erase_if(a.svik, [&](const Svik& s) { return dag - s.dag >= HUSKES; }); if (a.tilbud >= 0 && (dag > a.frist || !Byen(v, a.tilbud).lever)) a.tilbud = -1;
	for (auto& [by, p] : a.pakter) if (p.slutt == Slutt::Ingen)
	{
		const nabo::By& b = Byen(v, by); std::erase_if(p.bytter, [&](const auto& q) { return dag - q.first >= BYTTETID; }); p.lavt = b.tillit < TILLIT ? p.lavt + 1 : 0;
		int angrepet = -1; for (const nabo::Flokk& f : v.flokker) if (f.fra == nabo::VI && f.aerend == nabo::Aerend::Angrep && (f.hjem || f.slaass) && (f.til == by || Venner(v, f.til, by))) angrepet = f.til;
		if (!b.lever) Bryt(a, v, by, p, Slutt::Tom, -1, dag);
		else if (angrepet >= 0) Bryt(a, v, by, p, Slutt::Angrep, angrepet, dag);
		else if (int(p.bytter.size()) >= BYTTER) Bryt(a, v, by, p, Slutt::Handel, p.bytter.rbegin()->second, dag);
		else if (p.lavt >= oppsigelse::TAALER[int(oppsigelse::Styrt(b))]) Bryt(a, v, by, p, Slutt::Tillit, -1, dag);
	}
	Merk(a, v);
	// en alliert som ser noen gå mot bygda, sender en løper
	for (const nabo::Flokk& f : v.flokker) if (f.til == nabo::VI && f.fra >= 0 && f.aerend == nabo::Aerend::Angrep && !f.hjem && !f.sett && !f.slaass)
		for (const int by : Byen(v, f.fra).naboer) if (Gjelder(a, by)) { nabo::SeFlokk(v, f.id); Nytt n; n.slag = Nytt::Varsler; n.by = by; n.annen = f.fra; n.dag = dag; n.tall = f.framme - dag; ut.push_back(n); break; }
	// at det er slutt, får bygda først vite av noen som har vært der etterpå
	for (auto i = a.pakter.begin(); i != a.pakter.end();)
	{
		const Pakt& p = i->second; if (p.slutt == Slutt::Ingen || v.vet[size_t(i->first)].dag < p.sluttdag) { ++i; continue; }
		Nytt n; n.slag = Nytt::Brutt; n.by = i->first; n.annen = p.skyld; n.dag = p.sluttdag; n.slutt = p.slutt; ut.push_back(n); i = a.pakter.erase(i);
	}
	Merk(a, v); return ut;
}

// ------------------------------------------------ lagring
void Skriv(std::ostream& o, const Allianser& a)
{
	o << a.tilbud << ' ' << a.frist << ' ' << a.pakter.size() << ' '; for (const auto& [by, p] : a.pakter) { o << by << ' ' << p.siden << ' ' << p.lavt << ' ' << int(p.slutt) << ' ' << p.sluttdag << ' ' << p.skyld << ' ' << p.bytter.size() << ' '; for (const auto& [dag, hvem] : p.bytter) o << dag << ' ' << hvem << ' '; }
	o << a.svik.size() << ' '; for (const Svik& s : a.svik) o << s.by << ' ' << s.dag << ' '; o << a.spurt.size() << ' '; for (const auto& [by, dag] : a.spurt) o << by << ' ' << dag << ' ';
}
bool Les(std::istream& i, Allianser& ut, int byer)
{
	Allianser a; int n = 0; const auto by = [&](int b) { return b >= 0 && b < byer; }; const auto antall = [&](int mest) { i >> n; return i && n >= 0 && n <= mest; };
	i >> a.tilbud >> a.frist; if (!i || (a.tilbud != -1 && !by(a.tilbud)) || !antall(byer)) return false;
	for (int k = n; k > 0; --k)
	{
		int b = 0, slutt = 0; Pakt p; i >> b >> p.siden >> p.lavt >> slutt >> p.sluttdag >> p.skyld; if (!i || !by(b) || p.lavt < 0 || slutt < 0 || slutt >= int(Slutt::Antall) || (p.skyld != -1 && !by(p.skyld)) || !antall(BYTTETID)) return false; p.slutt = Slutt(slutt);
		for (int j = n; j > 0; --j) { int dag = 0, hvem = 0; i >> dag >> hvem; if (!i || !by(hvem) || !p.bytter.emplace(dag, hvem).second) return false; }
		if (!a.pakter.emplace(b, std::move(p)).second) return false;
	}
	if (!antall(10000)) return false; for (int k = n; k > 0; --k) { Svik s; i >> s.by >> s.dag; if (!i || !by(s.by)) return false; a.svik.push_back(s); }
	if (!antall(byer)) return false; for (int k = n; k > 0; --k) { int b = 0, dag = 0; i >> b >> dag; if (!i || !by(b) || !a.spurt.emplace(b, dag).second) return false; }
	ut = std::move(a); return true;
}
}
