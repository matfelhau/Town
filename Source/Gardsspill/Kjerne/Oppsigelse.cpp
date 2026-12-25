#include "Oppsigelse.h"
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard::oppsigelse
{
std::string Tekst(Nytt n, styre::Form f, const std::string& by)
{
	const std::string hvem = f == styre::Form::Hovding || f == styre::Form::Krone ? "Our leader" : f == styre::Form::Raad ? "The council" : ""; if (n == Nytt::Forslag) return (hvem.empty() ? "Many here want" : hvem + " wants") + " to end our alliance with " + by;
	return "We stay allies with " + by + " after all";
}
static constexpr const char* STYRER[] = {"All their adults decide for them", "Their chief decides for them, and can lose patience fast", "All their adults decide for them, led by a mayor", "Their council decides for them", "The one who wears their crown decides for them, and can lose patience fast"};
static constexpr const char* TILLITSLOS[] = {"They voted to leave. They no longer trust us enough", "Their chief no longer trusts us enough", "They voted to leave. They no longer trust us enough", "Their council no longer trusts us enough", "The one who wears their crown no longer trusts us enough"};
static_assert(std::size(STYRER) == size_t(styre::FORMER) && std::size(TILLITSLOS) == size_t(styre::FORMER));
styre::Form Styrt(const nabo::By& b)
{
	using styre::Form; const int n = int(b.folk.size()); const bool en = b.stridslyst >= HERSKER; if (en) return n >= styre::AAPNER[int(Form::Krone)] ? Form::Krone : n >= styre::AAPNER[int(Form::Hovding)] ? Form::Hovding : Form::Eldste;
	return n < styre::AAPNER[int(Form::Raad)] ? Form::Eldste : b.fro % 2 ? Form::Raad : Form::Ordforer;
}
std::string Styrer(styre::Form f) { return STYRER[int(f)]; }
const char* Tillitslos(styre::Form f) { return TILLITSLOS[int(f)]; }
void Skriv(std::ostream& o, const Bok& b) { o << b.by << ' ' << b.frist << ' ' << b.spurt.size() << ' '; for (const auto& [by, dag] : b.spurt) o << by << ' ' << dag << ' '; }
bool Les(std::istream& i, Bok& ut, int byer)
{
	Bok b; size_t n = 0; if (!(i >> b.by >> b.frist >> n) || b.by < -1 || b.by >= byer || n > size_t(byer)) return false;
	while (n--) { int by = -1, dag = 0; if (!(i >> by >> dag) || by < 0 || by >= byer) return false; b.spurt[by] = dag; } ut = std::move(b); return true;
}
}

// ------------------------------------------------ koblet til bygda
namespace gard
{
avgjorelse::Utfall Bygd::OmOppsigelse(int by) const { return Stemmer(avgjorelse::Slag::Allianse, by, true, OPPSIGELSE); } // nei er å si den opp
// Bestemmer ikke folkene over forsvaret, kan spilleren si den opp uten å spørre
bool Bygd::KanSiOpp(int by) const { return allianse::Tror(allianser, by) && (!Folkene(selvstyre::Omraade::Forsvar) || OmOppsigelse(by).valg == 0); }
bool Bygd::SiOpp(int by)
{
	if (!KanSiOpp(by)) return false; allianse::Nytt n = allianse::SagtOpp(allianser, utland, by, Dag(), oppsigelse::MISTER); if (oppsigelser.by == by) oppsigelser.by = -1; Fortell(n); return true;
}
void Bygd::Fortell(oppsigelse::Nytt n, int by)
{
	byskjerm::Linje l; l.dag = l.hendte = Dag(); l.by = by; l.slag = n == oppsigelse::Nytt::Forslag ? nabo::Nyhet::Brutt : nabo::Nyhet::Alliert; l.ord = oppsigelse::Tekst(n, styret.form, utland.byer[size_t(by)].navn); dagbok.Legg(l); bynytt.push_back(l);
}

// Hver morgen: er fristen ute, eller er det noen de har fått nok av?
void Bygd::Oppsigelsesmorgen()
{
	using oppsigelse::Nytt; oppsigelse::Bok& b = oppsigelser; const bool selv = Folkene(selvstyre::Omraade::Forsvar);
	if (b.by >= 0)
	{
		if (!selv || !allianse::Tror(allianser, b.by)) { b.by = -1; return; } if (Dag() < b.frist) return;
		const int by = b.by; b.by = -1; if (!SiOpp(by)) Fortell(Nytt::Blir, by); return;
	}
	if (!selv) return;
	for (const auto& [by, p] : allianser.pakter)
	{
		if (const auto s = b.spurt.find(by); s != b.spurt.end() && Dag() - s->second < oppsigelse::IGJEN) continue;
		if (OmOppsigelse(by).valg == 0) { b.by = by; b.frist = Dag() + oppsigelse::BETENKT[int(styret.form)]; b.spurt[by] = Dag(); Fortell(Nytt::Forslag, by); return; }
	}
}
saker::Bonn Bygd::Oppsigelsessak() const { saker::Bonn s; if (oppsigelser.by >= 0) { s.by = oppsigelser.by; s.frist = oppsigelser.frist; s.vil = OmOppsigelse(s.by).stemmer[0]; } return s; }
}
