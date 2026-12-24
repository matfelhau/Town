#include "Bygd.h"

// Skolen i bygda: hvem som underviser, hvor barna er om dagen, og hva de har lært når den er over. Tallene og valgene står i Skole.
namespace gard
{
using person::Fag;
constexpr int SKOLE_START = NATT / 10, SKOLE_SLUTT = NATT * 55 / 100, MOETT = (SKOLE_SLUTT - SKOLE_START) / 4; // tikk etter soloppgang, og så lenge må et barn ha vært der for at dagen skal telle
constexpr int LEK_RUTER = 8, HAND_RUTER = 3;      // så langt ser et barn som leker, og så nær må det stå for å hjelpe
constexpr int KAN_AVBRYTES = 1 << 20;             // plan.igjen for det som når som helst kan legges fra seg for mat og behov

static bool Framme(const Folk& f, Gjor g) { return f.plan.gjor == g && f.plan.begynt && f.bane.empty() && !f.steg; }
static bool Skoletid(int tikk) { const int t = tikk % DOGN; return t >= SKOLE_START && t < SKOLE_SLUTT; }
bool Bygd::IKlassen(const Folk& f) { return Framme(f, Gjor::Skole); }

const Folk* Bygd::Laereren(int id) const { if (id >= 0) for (const Folk& f : folk) if (f.jobb == Jobb::Laerer && f.hytte == id) return &f; return nullptr; }
std::vector<int> Bygd::Elever(int id) const
{
	std::vector<int> ut; const Folk* l = Laereren(id); if (!l) return ut;
	for (const Folk& f : folk) if (f.barn && f.skoledag.gjor == skole::Gjor::Skole && f.skoledag.hos == l->id) ut.push_back(f.id);
	return ut;
}

// Den nærmeste skolen uten lærer, i luftlinje
int Bygd::LedigSkole(const Folk& f) const
{
	int best = -1, bd = 1 << 29; for (int id : Alle(Slag::Skole)) if (!Laereren(id)) { const Ting& t = ting.at(id); if (const int d = std::max(std::abs(t.x - f.x), std::abs(t.y - f.y)); d < bd) { bd = d; best = id; } }
	return best;
}

// Spilleren velger. Den som hadde jobben, blir ledig, og klassen fortsetter med den nye samme dag
bool Bygd::VelgLaerer(int id, int folkId)
{
	const auto i = ting.find(id); Folk* f = Finn(folkId); if (i == ting.end() || i->second.slag != Slag::Skole || !f || f->barn) return false;
	if (const Folk* l = Laereren(id)) { if (l->id == folkId) { f->skoledag.meldte = false; return true; } const int gammel = l->id; GiJobb(gammel, Jobb::Ingen); for (Folk& b : folk) if (b.barn && b.skoledag.gjor == skole::Gjor::Skole && b.skoledag.hos == gammel) b.skoledag.hos = folkId; }
	GiJobb(folkId, Jobb::Laerer); f->hytte = id; return true;
}

// Alle slik modulen vil ha dem. Øvelsen folk får på jobb, står i evne, så ferdighetene hentes derfra først
std::vector<skole::En> Bygd::Klassen()
{
	std::vector<skole::En> ut; ut.reserve(folk.size());
	for (Folk& f : folk)
	{
		for (int j = 1; j < int(Jobb::Antall); ++j) { int &n = f.person.ferdighet[j], &t = f.person.topp[j]; n = std::max(n, person::FraEvne(f.evne[j])); t = std::max(t, n); }
		skole::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.skole = &f.skolegang; e.alder = f.alder; e.barn = f.barn; e.kan = !f.kulde; e.mor = f.mor; e.far = f.far;
		if (!f.barn && f.jobb > Jobb::Ingen && f.jobb < Jobb::Utforsk) e.arbeid = Fag(int(f.jobb));
		if (f.barn) for (const Folk& v : folk) if (!v.barn && v.jobb > Jobb::Ingen && v.jobb < Jobb::Utforsk && std::abs(v.ox - f.ox) <= LEK_RUTER && std::abs(v.oy - f.oy) <= LEK_RUTER) if (const Fag g = Fag(int(v.jobb)); std::find(e.naer.begin(), e.naer.end(), g) == e.naer.end()) e.naer.push_back(g);
		ut.push_back(std::move(e));
	}
	return ut;
}

void Bygd::MeldSkole(const std::vector<skole::Hendelse>& nytt)
{
	for (const skole::Hendelse& h : nytt)
	{
		const Folk *a = Finn(h.a), *b = Finn(h.b); if (h.a >= 0 && !a) continue;
		Meld(Hendelse::Skole, a); hendelser.back().tekst = skole::Tekst(h, a ? a->navn : "", b ? b->navn : "someone");
	}
}

// Dagen er over. Bare de som faktisk var der, har lært noe
void Bygd::Skolekveld()
{
	std::vector<skole::Plan> plan;
	for (Folk& f : folk)
	{
		auto& d = f.skoledag; if (f.barn && d.gjor != skole::Gjor::Ingenting) { const bool var = d.gjor == skole::Gjor::Leker || d.tid >= MOETT; plan.push_back({f.id, var ? d.gjor : skole::Gjor::Leker, var ? d.hos : -1}); }
		d.gjor = skole::Gjor::Ingenting; d.hos = -1; d.tid = 0;
	}
	if (plan.empty()) return;
	auto alle = Klassen(); std::vector<skole::Hendelse> nytt; skole::Kveld(alle, plan, Dag() - 1, Kast(), nytt);
	for (Folk& f : folk) if (f.barn) for (int j = 1; j < int(Jobb::Antall); ++j) f.evne[j] = std::max(f.evne[j], 100 + f.person.ferdighet[j] / 100);
	MeldSkole(nytt);
}

// Hver morgen. Mangler det en lærer, melder den ledige voksne som passer best, seg selv
void Bygd::Skolemorgen()
{
	int barn = 0, laerere = 0; bool nye = false; for (const Folk& f : folk) if (f.barn && f.alder >= skole::SKOLE_FRA) { ++barn; nye |= f.alder == skole::SKOLE_FRA; }
	for (Folk& f : folk) if (f.jobb == Jobb::Laerer) { const auto i = ting.find(f.hytte); if (i == ting.end() || i->second.slag != Slag::Skole) f.hytte = LedigSkole(f); laerere += f.hytte >= 0; }
	const int matdager = Mat() / std::max(1, MatPerDag()); auto alle = Klassen(); std::vector<skole::Hendelse> nytt;
	while (matdager >= skole::NOD && laerere * skole::PLASSER < barn && laerere < int(Alle(Slag::Skole).size()))
	{
		std::vector<skole::En> ledige; for (size_t i = 0; i < folk.size(); ++i) if (!folk[i].barn && folk[i].jobb == Jobb::Ingen) ledige.push_back(alle[i]);
		const int id = skole::BesteLaerer(ledige); Folk* f = Finn(id); if (!f) { if (nye) { Meld(Hendelse::Skole); hendelser.back().tekst = "The school needs a teacher"; } break; }
		const int hvor = LedigSkole(*f); if (hvor < 0) break;
		GiJobb(id, Jobb::Laerer); f->hytte = hvor; f->skoledag.meldte = true; ++laerere; Meld(Hendelse::Skole, f); hendelser.back().tekst = f->navn + " offered to teach at the school";
	}
	std::vector<int> l; for (const Folk& f : folk) if (f.jobb == Jobb::Laerer && f.hytte >= 0) l.push_back(f.id);
	for (const skole::Plan& p : skole::Morgen(alle, l, matdager, nytt)) if (Folk* f = Finn(p.id))
	{
		f->skoledag.gjor = p.gjor; f->skoledag.hos = p.hos;
		if (p.gjor == skole::Gjor::Hjelper) if (Folk* v = Finn(p.hos)) v->skoledag.hos = f->id; // den voksne vet hvem som hjelper
	}
	MeldSkole(nytt);
	// den som meldte seg selv, går tilbake til å være ledig når det ikke er noen å undervise
	for (const int id : l) if (Folk* f = Finn(id); f && f->skoledag.meldte && Elever(f->hytte).empty()) GiJobb(id, Jobb::Ingen);
}

// Barnet er voksent fra i dag
void Bygd::FerdigPaaSkolen(Folk& f)
{
	auto alle = Klassen(); skole::En *ny = nullptr, *l = nullptr; for (skole::En& e : alle) { if (e.id == f.id) ny = &e; if (e.id == f.skolegang.laerer) l = &e; }
	if (ny) if (const skole::Hendelse h = skole::BlirVoksen(*ny, l, Dag()); h.slag != skole::Hendelse::Antall) MeldSkole({h});
}

// Læreren og elevene går til skolen og blir der til den er ut. Kalles fra Velg, så avstandene gjelder fra f
bool Bygd::VelgSkole(Folk& f)
{
	if (!f.barn)
	{
		if (const auto i = ting.find(f.hytte); i == ting.end() || i->second.slag != Slag::Skole) f.hytte = LedigSkole(f);
		if (f.hytte < 0) { f.grunn = Grunn::IngenSkole; return false; }
	}
	const Folk* l = f.barn ? Finn(f.skoledag.hos) : &f; if (!l || l->jobb != Jobb::Laerer) return false;
	const auto i = ting.find(l->hytte); if (i == ting.end() || i->second.slag != Slag::Skole) return false;
	const int r = Naa(i->second); if (r < 0) { f.grunn = Grunn::IngenSkole; return false; }
	if (!f.barn) { f.ox = r % B; f.oy = r / B; if (Elever(f.hytte).empty()) { f.grunn = Grunn::IngenElever; return false; } }
	if (!Skoletid(tikk)) { f.grunn = Grunn::SkolenUt; return false; }
	Plan p; p.gjor = Gjor::Skole; p.maal = i->first; p.rute = r; p.igjen = KAN_AVBRYTES; return !Unngaas(f, i->first) && Sett(f, p);
}

bool Bygd::VelgBarnedag(Folk& f)
{
	if (f.skoledag.gjor == skole::Gjor::Skole) return VelgSkole(f);
	if (f.skoledag.gjor != skole::Gjor::Hjelper) return false;
	const Folk* v = Finn(f.skoledag.hos); if (!v || !Framme(*v, Gjor::Arbeid)) return false; // leker til den voksne er i gang
	int best = -1, bd = 1 << 29; for (int y = v->y - 1; y <= v->y + 1; ++y) for (int x = v->x - 1; x <= v->x + 1; ++x) if ((x != v->x || y != v->y) && Fri(x, y) && Avstand(y * B + x) < bd) { bd = avst[y * B + x]; best = y * B + x; }
	if (best < 0) return false;
	Plan p; p.gjor = Gjor::Hjelp; p.rute = best; p.igjen = KAN_AVBRYTES; return Sett(f, p);
}

// Er på skolen, eller ved siden av den voksne
void Bygd::VaerMed(Folk& f)
{
	f.plan.begynt = true; const Folk* hos = f.barn ? Finn(f.skoledag.hos) : &f; bool blir = hos != nullptr;
	if (f.plan.gjor == Gjor::Skole) blir = blir && Skoletid(tikk) && hos->jobb == Jobb::Laerer && hos->hytte == f.plan.maal;
	else blir = blir && hos->plan.gjor == Gjor::Arbeid && std::abs(hos->x - f.x) <= HAND_RUTER && std::abs(hos->y - f.y) <= HAND_RUTER;
	if (!blir) { Avbryt(f, false); return; }
	if (f.barn && Framme(*hos, f.plan.gjor == Gjor::Skole ? Gjor::Skole : Gjor::Arbeid)) ++f.skoledag.tid;
}

// Prosent fart, med hjelpen fra et barn som står ved siden av
int Bygd::Farten(const Folk& f) const
{
	if (f.plan.jobb >= Jobb::Antall) return 100;
	int n = f.evne[int(f.plan.jobb)]; if (f.barn || f.skoledag.hos < 0 || f.plan.gjor != Gjor::Arbeid) return n;
	for (const Folk& b : folk) if (b.id == f.skoledag.hos) { if (b.barn && b.skoledag.hos == f.id && Framme(b, Gjor::Hjelp)) n += n * skole::Hjelp(b.alder) / 100; break; }
	return n;
}

// Den som har gått på skole, lærer opp til dobbelt så fort. De som vokste opp her uten skole, stopper litt under de beste
void Bygd::Oevelse(Folk& f, Jobb j)
{
	int& e = f.evne[int(j)]; const int tak = std::max(e, 100 + skole::Tak(f.skolegang) / 100); auto& rest = f.skolegang.rest;
	int n = 1; rest += skole::Skolering(f.skolegang); if (rest >= 100) { rest -= 100; ++n; }
	e = std::min(tak, e + n);
}
}
