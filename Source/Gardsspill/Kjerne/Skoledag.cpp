#include "Bygd.h"
#include <istream>
#include <map>
#include <ostream>

// Skolen i bygda: hvem som underviser, hvor barna er om dagen, og hva de har lært når den er over. Tallene og valgene står i Skole.
namespace gard
{
using person::Fag;
constexpr int SKOLE_START = NATT / 10, SKOLE_SLUTT = NATT * 55 / 100, MOETT = (SKOLE_SLUTT - SKOLE_START) / 4; // tikk etter soloppgang, og så lenge må et barn ha vært der for at dagen skal telle
constexpr int LEK_RUTER = 8, ARBEID_SLUTT = NATT * 70 / 100; // så langt ser et barn som leker, og så lenge arbeider de store. Resten av dagen er fri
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
	const auto i = ting.find(id); Folk* f = Finn(folkId); if (i == ting.end() || i->second.slag != Slag::Skole || !f || f->barn) return false; std::vector<int> flyttet; // klassen som var på denne skolen
	if (const Folk* l = Laereren(id)) { if (l->id == folkId) { f->skoledag.meldte = false; return true; } const int gammel = l->id; GiJobb(gammel, Jobb::Ingen); for (Folk& b : folk) if (b.barn && b.skoledag.gjor == skole::Gjor::Skole && b.skoledag.hos == gammel) { b.skoledag.hos = folkId; flyttet.push_back(b.id); } }
	GiJobb(folkId, Jobb::Laerer); f->hytte = id;
	// kommer læreren fra en annen skole, blir elevene derfra med så langt det er plass. De som ikke får plass, leker i dag og prøver igjen i morgen
	int n = 0; for (const bool her : {true, false}) for (Folk& b : folk) if (b.barn && b.skoledag.gjor == skole::Gjor::Skole && b.skoledag.hos == folkId && (std::find(flyttet.begin(), flyttet.end(), b.id) != flyttet.end()) == her && ++n > skole::PLASSER)
	{
		skole::Plan p; p.gjor = skole::Gjor::Leker; p.hvorfor = skole::Hvorfor::IkkePlass; b.skoledag.tid = 0; SettDag(b, p); if (b.plan.gjor == Gjor::Skole) Avbryt(b, false);
	}
	return true;
}

// Alle slik modulen vil ha dem. Øvelsen folk får på jobb, står i evne, så ferdighetene hentes derfra først
std::vector<skole::En> Bygd::Klassen()
{
	std::vector<skole::En> ut; ut.reserve(folk.size());
	for (Folk& f : folk)
	{
		for (int j = 1; j < int(Jobb::Antall); ++j) if (const int fag = int(Faget(Jobb(j)))) { int &n = f.person.ferdighet[fag], &t = f.person.topp[fag]; n = std::max(n, person::FraEvne(f.evne[j])); t = std::max(t, n); }
		skole::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.skole = &f.skolegang; e.alder = f.alder; e.barn = f.barn; e.kan = !f.kulde && sykdom::Arbeider(f.syk, sykvalg); e.mor = f.mor; e.far = f.far; e.vil = f.skoledag.vil; e.onske = Fag(int(f.skoledag.onske));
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
	std::vector<skole::Plan> plan; std::vector<int> ferdige; // nesten voksne som ennå gikk på skolen: bare i lagringer fra før 0.10
	for (Folk& f : folk)
	{
		auto& d = f.skoledag; if (f.barn && d.gjor != skole::Gjor::Ingenting) { const bool var = d.gjor == skole::Gjor::Leker || d.tid >= MOETT; plan.push_back({f.id, var ? d.gjor : skole::Gjor::Leker, var ? d.hos : -1, var ? Fag(int(f.jobb)) : Fag::Ingen, d.hvorfor});
			if (d.gjor == skole::Gjor::Prover && !var) { auto& s = f.skolegang; s.provd |= 1 << int(f.jobb); s.prover = Fag::Ingen; s.provdager = 0; } } // det var ingenting å gjøre, så i morgen prøver hen noe annet
		if (Ung(f) && (d.gjor == skole::Gjor::Skole || (d.gjor == skole::Gjor::Prover && d.hos >= 0)))
		{
			ferdige.push_back(f.id); if (d.vil == skole::Vil::Skole) d.vil = skole::Vil::Selv;
		}
		d.gjor = skole::Gjor::Ingenting; d.hos = -1; d.tid = 0; d.hvorfor = skole::Hvorfor::Ingen;
	}
	if (plan.empty()) return;
	auto alle = Klassen(); std::vector<skole::Hendelse> nytt; skole::Kveld(alle, plan, Dag() - 1, Kast(), nytt);
	for (Folk& f : folk) if (f.barn) for (int j = 1; j < int(Jobb::Antall); ++j) if (const int fag = int(Faget(Jobb(j)))) f.evne[j] = std::max(f.evne[j], 100 + f.person.ferdighet[fag] / 100);
	MeldSkole(nytt); for (const int id : ferdige) if (Folk* f = Finn(id)) FerdigPaaSkolen(*f);
}

// Hver morgen. Mangler det en lærer, melder den ledige voksne som passer best, seg selv
void Bygd::Skolemorgen()
{
	int barn = 0, laerere = 0; bool nye = false; for (const Folk& f : folk) if (Skolebarn(f)) { ++barn; nye |= f.alder == skole::SKOLE_FRA; }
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
	for (const skole::Plan& p : skole::Morgen(alle, l, matdager, Arbeidet(true), Arbeidet(false), nytt)) if (Folk* f = Finn(p.id)) SettDag(*f, p);
	MeldSkole(nytt);
	// den som meldte seg selv, går tilbake til å være ledig når det ikke er noen å undervise
	for (const int id : l) if (Folk* f = Finn(id); f && f->skoledag.meldte && Elever(f->hytte).empty()) GiJobb(id, Jobb::Ingen);
}

// Skolen er over for den som er nesten voksen
void Bygd::FerdigPaaSkolen(Folk& f)
{
	auto alle = Klassen(); skole::En *ny = nullptr, *l = nullptr; for (skole::En& e : alle) { if (e.id == f.id) ny = &e; if (e.id == f.skolegang.laerer) l = &e; }
	if (ny) if (const skole::Hendelse h = skole::FerdigPaaSkolen(*ny, l, Dag()); h.slag != skole::Hendelse::Antall) MeldSkole({h});
}

// Læreren og elevene går til skolen og blir der til den er ut. Kalles fra Velg, så avstandene gjelder fra f
bool Bygd::VelgSkole(Folk& f)
{
	if (f.barn && f.skoledag.gjor != skole::Gjor::Skole) return false;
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

bool Bygd::Arbeidstid(const Folk& f) const { const int t = tikk % DOGN; return f.barn && f.skoledag.gjor >= skole::Gjor::Hjelper && f.jobb != Jobb::Ingen && t >= SKOLE_START && t < ARBEID_SLUTT; }

// Arbeidet som finnes i dag, enten bare det lette eller alt en nesten voksen kan prøve. Å bære er alltid til hjelp når det er et lager
std::vector<Fag> Bygd::Arbeidet(bool lett) const
{
	std::vector<Fag> ut; const bool vinter = Tid() == Aarstid::Vinter;
	const auto Plass = [&](Jobb j) { const Arbeidsplass* a = Plassen(j); for (int id : Alle(a->slag)) { int voksne = 0; for (const Folk& f : folk) voksne += f.hytte == id && !f.barn; if (voksne < a->folk) return true; } return false; };
	if (!vinter && !Alle(Slag::Aaker).empty()) ut.push_back(Fag::Dyrk);
	if (!vinter && Plass(Jobb::Sank)) ut.push_back(Fag::Sank);
	if (!Alle(Slag::Lager).empty()) ut.push_back(Fag::Baer);
	if (lett) return ut;
	for (Fag f : {Fag::Hogg, Fag::Gruve, Fag::Fiske}) ut.push_back(f);
	if (!Alle(Slag::Tomt).empty()) ut.push_back(Fag::Bygg);
	if (Plass(Jobb::Skog)) ut.push_back(Fag::Skogvokt);
	return ut;
}
bool Bygd::Kan(const Folk& f, Jobb j) { return Gyldig(j) && (Ung(f) ? skole::KanProve(Faget(j)) : skole::Lett(Faget(j))); }

void Bygd::SettDag(Folk& f, const skole::Plan& p)
{
	const Jobb j = p.gjor >= skole::Gjor::Hjelper ? Jobb(int(p.fag)) : Jobb::Ingen; auto& d = f.skoledag; d.gjor = p.gjor; d.hos = p.hos; d.hvorfor = p.hvorfor;
	f.jobb = j; f.hytte = -1; f.unngaa.clear(); // plassen i hytta er ledig for en voksen hver morgen
}

// Spilleren bestemmer for et barn som er stort nok. Gjelder fra nå, og til noe annet er valgt. Selv gjelder fra neste morgen
bool Bygd::VelgDag(int id, skole::Vil vil, Jobb j)
{
	Folk* f = Finn(id); if (!f || !f->barn || f->alder < skole::SKOLE_FRA || (vil == skole::Vil::Skole && Ung(*f)) || (vil == skole::Vil::Arbeid && j != Jobb::Ingen && !Kan(*f, j))) return false;
	auto& d = f->skoledag; d.vil = vil; d.onske = vil == skole::Vil::Arbeid ? j : Jobb::Ingen; if (vil == skole::Vil::Selv || f->kulde || !sykdom::Arbeider(f->syk, sykvalg)) return true;
	skole::Plan p; p.id = id; p.hvorfor = skole::Hvorfor::Spilleren;
	if (vil == skole::Vil::Arbeid) { p.gjor = Ung(*f) ? skole::Gjor::Prover : skole::Gjor::Hjelper; p.fag = Fag(int(j)); if (j == Jobb::Ingen) { const auto l = Arbeidet(!Ung(*f)); if (l.empty()) return true; p.fag = l[0]; } }
	else { const Folk* hos = Finn(d.hos); if (d.gjor == skole::Gjor::Skole && hos && hos->jobb == Jobb::Laerer && hos->hytte >= 0) { d.hvorfor = p.hvorfor; return true; } for (const Folk& l : folk) if (l.jobb == Jobb::Laerer && l.hytte >= 0 && int(Elever(l.hytte).size()) < skole::PLASSER) { p.gjor = skole::Gjor::Skole; p.hos = l.id; break; } if (p.hos < 0) { d.hvorfor = skole::Hvorfor::IkkePlass; return true; } } // ellers prøver barnet igjen i morgen
	// Husk læreren fra den gamle klassen til Skolekveld, også ved flere jobbvalg og ny lagring. Vanlig jobbprøving har ingen lærer.
	if (p.gjor == skole::Gjor::Prover) p.hos = d.hos;
	if (d.gjor != p.gjor || f->jobb != (p.gjor >= skole::Gjor::Hjelper ? Jobb(int(p.fag)) : Jobb::Ingen)) d.tid = 0; // tiden gjelder bare det siste arbeidet
	SettDag(*f, p); if (f->plan.gjor != Gjor::Sov && !(f->plan.gjor == Gjor::Spis && f->plan.begynt)) Avbryt(*f, false);
	return true;
}

// Voksen fra i dag. Den som har prøvd seg fram, fortsetter med det som passet best, og ellers er hen ledig. Skolegangen blir med
void Bygd::Oppvokst(Folk& f) { skole::En e; e.id = f.id; e.hvem = &f.person; e.skole = &f.skolegang; f.jobb = Jobb(skole::Best(e)); f.hytte = -1; f.skoledag = {}; f.grunn = Grunn::TrengerOppgave; }

// Er på skolen til den er ut
void Bygd::VaerMed(Folk& f)
{
	f.plan.begynt = true; const Folk* hos = f.barn ? Finn(f.skoledag.hos) : &f;
	if (!hos || !Skoletid(tikk) || hos->jobb != Jobb::Laerer || hos->hytte != f.plan.maal) { Avbryt(f, false); return; }
	if (f.barn && IKlassen(*hos)) ++f.skoledag.tid;
}

// Barn og nesten voksne bærer mindre, men alltid nok til at det er til hjelp
int Bygd::Baerer(const Folk& f) const { return !f.barn ? f.plass + (f.jobb == Jobb::Baer ? (f.plass * Bonus(f, kunnen::Slag::MerLast) + 99) / 100 : 0) : std::max(2, Ung(f) ? f.plass * 4 / 5 : f.plass / 2); }

// Delen SKOLE i lagringen: de som har noe å huske, også når de er ute og reiser. De andre er som nye
static bool Husker(const Folk& f)
{
	const auto& d = f.skoledag; return f.skolegang != skole::Skolegang{} || d.gjor != skole::Gjor::Ingenting || d.hos != -1 || d.tid || d.meldte || d.vil != skole::Vil::Selv || d.onske != Jobb::Ingen || d.hvorfor != skole::Hvorfor::Ingen;
}

static std::vector<const Folk*> Skolefolk(const std::vector<Folk>& hjemme, const auto& ferder)
{
	std::vector<const Folk*> ut; const auto ta = [&](const std::vector<Folk>& l) { for (const Folk& f : l) if (Husker(f)) ut.push_back(&f); };
	ta(hjemme); for (const auto& t : ferder) ta(t.folk); return ut;
}

bool Bygd::HarSkolegang() const { return !Skolefolk(folk, ferder).empty(); }

void Bygd::SkrivSkole(std::ostream& o) const
{
	const auto alle = Skolefolk(folk, ferder); o << alle.size();
	for (const Folk* f : alle) { const auto& s = f->skolegang; const auto& d = f->skoledag; for (int n : {f->id, int(s.her), s.dager, s.hjalp, s.undervist, s.laerer, s.rest, int(d.gjor), d.hos, d.tid, int(d.meldte), int(d.vil), int(d.onske), int(d.hvorfor), s.provd, int(s.prover), s.provdager, int(s.passer)}) o << ' ' << n; }
}

// Versjon 2: det de nesten voksne har prøvd
bool Bygd::LesSkole(std::istream& i, int versjon)
{
	size_t antall = 0; i >> antall; if (!i || antall > 100000) return false;
	std::map<int, Folk*> alle; for (Folk& f : folk) alle[f.id] = &f; for (Ferd& t : ferder) for (Folk& f : t.folk) alle[f.id] = &f;
	while (antall--)
	{
		int id = -1, her = 0, gjor = 0, meldte = 0, vil = 0, onske = 0, hvorfor = 0, prover = 0, passer = 0; skole::Skolegang s; Folk::Skoledag d;
		for (int* n : {&id, &her, &s.dager, &s.hjalp, &s.undervist, &s.laerer, &s.rest, &gjor, &d.hos, &d.tid, &meldte, &vil, &onske, &hvorfor}) i >> *n;
		if (versjon >= 2) for (int* n : {&s.provd, &prover, &s.provdager, &passer}) i >> *n;
		const auto hvem = alle.find(id); if (!i || hvem == alle.end()) return false;
		if (her < 0 || her > 1 || gjor < 0 || gjor > int(skole::Gjor::Prover) || d.hos < -1 || d.tid < 0 || meldte < 0 || meldte > 1 || vil < 0 || vil > int(skole::Vil::Arbeid) || hvorfor < 0 || hvorfor >= int(skole::Hvorfor::Antall)) return false;
		s.her = her != 0; s.prover = Fag(prover); s.passer = Fag(passer); if (!skole::Gyldig(s) || onske < 0 || onske >= int(Jobb::Antall) || (onske && !Kan(*hvem->second, Jobb(onske)))) return false;
		d.gjor = skole::Gjor(gjor); d.meldte = meldte != 0; d.vil = skole::Vil(vil); d.onske = Jobb(onske); d.hvorfor = skole::Hvorfor(hvorfor);
		hvem->second->skolegang = s; hvem->second->skoledag = d; alle.erase(hvem); // samme person kan ikke stå to ganger
	}
	return true;
}
}
