#include "Krigstog.h"
#include "Bygd.h"
#include "Slagmark.h"

#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

// Når bygda angriper en by. Slaget står i den byen, på kartet, med de samme reglene som når bygda blir angrepet (Herjing). De som drar, er de samme folkene, og ferden deres venter til de er hjemme igjen.
// Byen er regnet ut av Byplan, så husene som brenner, er de samme som man ser der. Det som skjer med byen etterpå, står i nabo::Avgjort.
namespace gard
{
namespace krigstog
{
constexpr const char* HINDER[] = {"", "No one has been there yet", "No one lives there now", "They are our ally", "They already pay us", "We are under attack", "Our people are already at war", "Most of us don't want this war", "Too few want to go"};
static_assert(std::size(HINDER) == size_t(Hinder::Antall));
const char* Tekst(Hinder h) { return HINDER[int(h)]; }
std::string Tekst(Nytt n, const std::string& by, Maal maal, const std::vector<std::string>& navn)
{
	std::string hvem; for (size_t i = 0; i < navn.size(); ++i) hvem += (i ? i + 1 == navn.size() ? " and " : ", " : "") + navn[i];
	switch (n)
	{
	case Nytt::Foreslaar: return maal == Maal::Skatt ? "Many here want to go to war with " + by + " and make them pay" : "Many here want to go to war with " + by;
	case Nytt::Gikk: return hvem + " left to fight " + by;
	case Nytt::Blir: return "We will not go to war with " + by + ". Most of us changed our minds";
	default: return "We can't go to war with " + by + " now";
	}
}
const Tog* Finn(const Bok& b, int flokk) { for (const Tog& t : b.tog) if (t.flokk == flokk) return &t; return nullptr; }
Tog* Finn(Bok& b, int flokk) { return const_cast<Tog*>(Finn(std::as_const(b), flokk)); }
bool Tenkt(const Bok& b, int by, int dag) { return b.forslag.by == by || (b.tenktBy == by && dag - b.tenktDag < TENKER); }

static void Par(std::ostream& o, const std::vector<std::pair<int, int>>& l) { o << l.size() << ' '; for (const auto& [a, b] : l) o << a << ' ' << b << ' '; }
static bool Par(std::istream& i, std::vector<std::pair<int, int>>& l) { size_t n = 0; if (!(i >> n) || n > 10000) return false; while (n--) { int a = -1, b = 0; if (!(i >> a >> b) || a < 0 || b < 0) return false; l.push_back({a, b}); } return true; }
void Skriv(std::ostream& o, const Bok& b)
{
	o << b.tog.size() << ' '; for (const Tog& t : b.tog)
	{
		o << t.flokk << ' ' << t.by << ' ' << int(t.maal) << ' ' << t.slaatt << ' ' << t.vant << ' ' << t.falt.size() << ' '; for (const int id : t.falt) o << id << ' '; Par(o, t.saaret); Par(o, t.felte);
		o << t.av.size() << ' '; for (const auto& [id, q] : t.av) o << id << ' ' << q.fro << ' ' << q.nr << ' ' << q.alder << ' ' << int(q.biom) << ' ';
	}
	o << b.forslag.by << ' ' << b.forslag.dag << ' ' << b.forslag.frist << ' ' << int(b.forslag.maal) << ' ' << b.tenktBy << ' ' << b.tenktDag << ' ' << b.spurt.size() << ' '; for (const auto& [by, dag] : b.spurt) o << by << ' ' << dag << ' ';
}
bool Les(std::istream& i, Bok& ut, int byer)
{
	Bok b; size_t n = 0; int maal = 0; const auto riktig = [&] { return maal >= 0 && maal < int(Maal::Antall); }; if (!(i >> n) || n > 1000) return false;
	while (n--)
	{
		Tog t; size_t k = 0; if (!(i >> t.flokk >> t.by >> maal >> t.slaatt >> t.vant >> k) || t.flokk < 1 || t.by < 0 || t.by >= byer || !riktig() || k > 10000) return false; t.maal = Maal(maal);
		while (k--) { int id = -1; if (!(i >> id) || id < 0) return false; t.falt.push_back(id); } if (!Par(i, t.saaret) || !Par(i, t.felte) || !(i >> k) || k > 10000) return false;
		while (k--) { int id = -1, biom = 0; nabo::Innbygger q; if (!(i >> id >> q.fro >> q.nr >> q.alder >> biom) || id < 0 || q.alder < 0 || biom < 0 || biom >= ALLE_BIOMER) return false; q.biom = Biom(biom); t.av.push_back({id, q}); }
		b.tog.push_back(std::move(t));
	}
	if (!(i >> b.forslag.by >> b.forslag.dag >> b.forslag.frist >> maal >> b.tenktBy >> b.tenktDag >> n) || b.forslag.by < -1 || b.forslag.by >= byer || b.tenktBy < -1 || b.tenktBy >= byer || !riktig() || n > size_t(byer)) return false; b.forslag.maal = Maal(maal);
	while (n--) { int by = -1, dag = 0; if (!(i >> by >> dag) || by < 0 || by >= byer) return false; b.spurt[by] = dag; }
	ut = std::move(b); return true;
}
}

using herjing::Kar; using herjing::Flate;
constexpr int LUFTEN = 14;                       // så mye land er med rundt byen
constexpr int SER = 34;                          // så langt fra midten av byen ser de som er med
constexpr int VAAR_STYRKE = 80, VAART_MOT = 60;  // de som gikk, ville det selv
constexpr int DERES_STYRKE = 80, DERES_MOT = 34; // folk flest i en by. Lynnet til byen legges til
constexpr int UTE_PAA_JORDET = 5;                // to av fem er ute på jordene og kommer for sent, som i Nabo

const Folk* Bygd::Paatog(int id) const { return uteslag.flokk ? Borte(id) : nullptr; }

void Bygd::Uteslagstart()
{
	if (strid.flokk || uteslag.flokk) return;
	const auto f = std::find_if(utland.flokker.begin(), utland.flokker.end(), [](const nabo::Flokk& q) { return q.slaass && q.fra == nabo::VI && !q.hjem; }); if (f == utland.flokker.end()) return;
	const auto ferd = std::find_if(ferder.begin(), ferder.end(), [&](const Ferd& q) { return q.flokk == f->id; }); const nabo::By& by = utland.byer[size_t(f->til)]; if (ferd == ferder.end()) return;
	Avdekk(by.x + HjorneX(), by.y + HjorneY(), SER, nullptr); // det de ser, vet bygda når de er hjemme. Kartet viser det med en gang
	const byplan::Plan p = Planen(f->til); const int x0 = p.x0 - LUFTEN, y0 = p.y0 - LUFTEN, b = p.x1 - p.x0 + 1 + 2 * LUFTEN, h = p.y1 - p.y0 + 1 + 2 * LUFTEN;
	uteslag = {}; uteslag.flokk = f->id; uteslag.x = x0; uteslag.y = y0; herjing::Slag& s = uteslag.slag; s = herjing::NyttSlag(b, h, Kast());
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) { const int kx = x0 + x + HjorneX(), ky = y0 + y + HjorneY(); if (kx < 0 || ky < 0 || kx >= B || ky >= H || !Fri(kx, ky)) s.flate[size_t(y) * size_t(b) + size_t(x)] = Flate::Stengt; }
	for (const byplan::Sted& q : p.steder)
	{
		if (q.slag == byplan::Slag::Hus) { herjing::Hus n; n.id = q.nr; n.x = q.x - x0; n.y = q.y - y0; n.b = q.b; n.h = q.h; s.hus.push_back(n); }
		if (q.slag == byplan::Slag::Lager) { herjing::Lager n; n.id = q.nr; n.x = q.x - x0; n.y = q.y - y0; n.b = q.b; n.h = q.h; if (s.lager.empty()) std::copy_n(by.lager, int(nabo::GODS), n.gods); s.lager.push_back(n); }
	}
	herjing::Slagmark mark(s); if (!mark.Finn(by.x - x0, by.y + 1 - y0)) { uteslag = {}; nabo::Utfall ut; nabo::Avgjort(utland, Vi(), f->id, ut); return; } // de kom ikke fram, og går hjem

	// de som bor der, står der man ville sett dem i dag tidlig
	const auto figurer = byplan::Folk(p, by.folk, Dag(), int(tikk % DOGN), Tid() == Aarstid::Vinter);
	for (int i = 0; i < int(by.folk.size()); ++i)
	{
		const nabo::Innbygger& q = by.folk[size_t(i)]; const bool voksen = q.alder >= nabo::VOKSEN && q.alder < nabo::GAMMEL; if (voksen && Slump(UTE_PAA_JORDET) < 2) continue;
		const int r = mark.Plass(int(figurer[size_t(i)].x) - x0, int(figurer[size_t(i)].y) - y0); if (r < 0) break;
		Kar k; k.id = i; k.x = r % b; k.y = r / b; k.rolle = voksen ? herjing::Rolle::Voksen : q.alder < nabo::VOKSEN ? herjing::Rolle::Barn : herjing::Rolle::Gammel; k.styrke = DERES_STYRKE + Slump(21); k.mot = std::clamp(DERES_MOT + by.stridslyst / 3 + Slump(31), 0, 100);
		if (!s.hus.empty()) k.hjem = s.hus[size_t(i) % s.hus.size()].id;
		s.folk.push_back(k);
	}
	// våre kommer fra den kanten bygda ligger
	const nabo::Bygda vi = Vi(); const int port = mark.Innfall(vi.x - by.x, vi.y - by.y);
	for (const Folk& q : ferd->folk)
	{
		const int r = port < 0 ? -1 : mark.Plass(port % b, port / b); if (r < 0) break;
		Kar k; k.id = q.id; k.angriper = true; k.x = r % b; k.y = r / b; k.mot = std::clamp(VAART_MOT + 10 * q.person.trekk[int(person::Akse::Mot)], 0, 100);
		k.styrke = (VAAR_STYRKE + 8 * q.person.trekk[int(person::Akse::Kropp)]) * person::Kraft(q.person, q.alder) / 100 * smie::Styrke(verksted, q.id) / 100 * (100 + Bonus(q, kunnen::Slag::Vern)) / 100 * (100 + f->utstyr) / 100;
		s.folk.push_back(k);
	}
	s.minst = tall::MINST_FOLK; s.skaan = f->skaan; for (int y = -10; y <= 10; ++y) for (int x = -10; x <= 10; ++x) if (!Tomtegrunn(by.x + HjorneX() + x, by.y + HjorneY() + y)) s.slukk = 140;
	herjing::Start(s, false);
	if (const krigstog::Tog* t = krigstog::Finn(krigsbok, f->id); t && t->maal == krigstog::Maal::Skatt) { for (Kar& k : s.folk) if (k.angriper) k.vil = herjing::KREVER; for (auto& l : s.lager) std::fill_n(l.gods, herjing::SLAG, 0); } // de brenner og tar ingenting, for byen skal kunne betale
}

void Bygd::Uteslagtikk()
{
	const bool morgen = tikk % DOGN == DOGN - 1; do herjing::Tikk(uteslag.slag); while (morgen && !uteslag.slag.ferdig); // som hjemme: det er alltid over før neste dag
	if (uteslag.slag.ferdig) Uteslagslutt();
}

// Slaget er over. Byen får vite sitt med en gang, og bygda når de er hjemme
void Bygd::Uteslagslutt()
{
	using krigstog::Maal; const herjing::Slag s = std::move(uteslag.slag); const int id = uteslag.flokk; uteslag = {}; const herjing::Utfall u = herjing::Resultat(s);
	const auto f = std::find_if(utland.flokker.begin(), utland.flokker.end(), [&](const nabo::Flokk& q) { return q.id == id; }); if (f == utland.flokker.end()) return;
	const int nr = f->til; nabo::By& by = utland.byer[size_t(nr)]; const auto der = [&](int i) { return i >= 0 && i < int(by.folk.size()); };
	krigstog::Tog* t = krigstog::Finn(krigsbok, id); if (!t) { krigstog::Tog n; n.flokk = id; n.by = nr; krigsbok.tog.push_back(n); t = &krigsbok.tog.back(); } // sendt av testpanelet
	nabo::Utfall ut; std::map<int, nabo::Gjerning> gjort; std::map<int, int> felte;
	for (const Kar& k : s.folk) if (k.angriper)
	{
		if (k.stand == herjing::Stand::Dod) continue;
		if (k.liv < 100 || k.stand != herjing::Stand::Ute) t->saaret.push_back({k.id, std::clamp(k.stand == herjing::Stand::Ute ? k.liv : 0, person::KRITISK, 100)}); // de som ble liggende, bæres hjem av de andre
	}
	for (const auto& d : u.drap)
	{
		if (!d.angriper) { if (der(d.offer)) { ut.doede.push_back(by.folk[size_t(d.offer)]); if (d.av >= 0) ++felte[d.av]; } continue; }
		if (int(t->falt.size()) >= f->folk / krigstog::FALLNE_DEL) { t->saaret.push_back({d.offer, person::KRITISK}); continue; }
		t->falt.push_back(d.offer); if (der(d.av)) { t->av.push_back({d.offer, by.folk[size_t(d.av)]}); auto& g = gjort[d.av]; g.hvem = by.folk[size_t(d.av)]; ++g.drap; }
	}
	for (const auto& g : gjort) if (std::none_of(ut.doede.begin(), ut.doede.end(), [&](const nabo::Innbygger& q) { return q.fro == g.second.hvem.fro && q.nr == g.second.hvem.nr; })) ut.gjort.push_back(g.second);
	t->felte.assign(felte.begin(), felte.end()); t->slaatt = true;
	t->vant = t->maal == Maal::Skatt ? std::any_of(s.folk.begin(), s.folk.end(), [](const Kar& k) { return k.angriper && k.vil == herjing::FIKK; }) : u.vant; // den som vil ha skatt, må holde stand til byen gir seg
	ut.vant = t->vant; ut.vaare = int(t->falt.size()); ut.saarede = int(std::count_if(t->saaret.begin(), t->saaret.end(), [](const auto& q) { return q.second < 50; })); ut.brent = std::min(int(u.brent.size()), by.hus);
	for (int g = 0; g < nabo::GODS; ++g) ut.gods[g] = std::min(u.stjaalet[g], by.lager[g]);
	if (nabo::Avgjort(utland, Vi(), id, ut)) { if (t->maal == Maal::Skatt) Betalerskatt(nr, int(ut.doede.size())); else by.skatt = 0; }
}

// De er hjemme. hvem er alle som gikk, og de finnes alle i folk
void Bygd::FraKrigstog(const std::vector<int>& hvem, int flokk)
{
	const krigstog::Tog* q = krigstog::Finn(krigsbok, flokk); if (!q) return; const krigstog::Tog t = *q; std::erase_if(krigsbok.tog, [&](const krigstog::Tog& a) { return a.flokk == flokk; }); if (!t.slaatt) return;
	const std::string& navn = utland.byer[size_t(t.by)].navn; std::vector<krigsfolk::Opplevd> opplevd; std::vector<hevn::Tap> tap; std::vector<minner::Vitne> der; std::vector<int> falt; const auto med = [&](int id) { return std::find(hvem.begin(), hvem.end(), id) != hvem.end(); };
	for (const int id : t.falt) if (med(id)) falt.push_back(id);
	for (const int id : hvem) if (std::find(falt.begin(), falt.end(), id) == falt.end())
	{
		Folk& f = *Finn(id); krigsfolk::Opplevd o; o.hvem = id; for (const auto& [a, n] : t.felte) if (a == id) o.drepte = n;
		for (const auto& [a, liv] : t.saaret) if (a == id) { const int var = f.person.helse; f.person.helse = std::min(var, liv); Saare(f, var - f.person.helse); o.saaret = liv < 50; }
		opplevd.push_back(o); der.push_back({id, o.saaret ? minner::Kilde::Rammet : minner::Kilde::Saa, o.saaret ? minner::Naer::Selv : minner::Naer::Andre, false}); smie::Kjempet(verksted, id);
	}
	auto alle = Krigerne(); for (const int id : falt)
	{
		const Folk& f = *Finn(id); hevn::Tap a{id, f.navn, f.barn, f.gammel, {}, ""}; for (const auto& [offer, av] : t.av) if (offer == id) { a.av = {av.fro, av.nr}; a.avNavn = Navnet(av); }
		tap.push_back(a); krigsfolk::Falt(krigsfolk, -1, id, f.navn, t.by, Dag());
	}
	Fortell(hevn::EtterSlag(hevner, alle, tap, t.by, Dag())); Fortell(krigsfolk::EtterSlag(krigsfolk, alle, opplevd, falt, t.by, Dag())); HuskTap(t.by, navn, der, tap);
	for (const int id : falt) Gravlegg(Bort(id, person::Dodsfall::Angrep));
	Verger();
}

// ------------------------------------------------ hvem som bestemmer
// Her, og bare her, avgjøres det om bygda går til krig. Nå er det flertallet av de voksne. Får byen en leder som bestemmer over krig (Bystyre), er det dette som endres
bool Bygd::VilAngripe(int by, krigstog::Maal maal) const { return Stemmer(avgjorelse::Slag::Angrep, by, true, int(maal)).valg == 1; }

std::vector<int> Bygd::Krigsfolket(int by, krigstog::Maal maal) const
{
	const int voksne = int(std::count_if(folk.begin(), folk.end(), [](const Folk& f) { return !f.barn && !f.gammel; })); std::vector<int> ut = Frivillige(Stemmer(avgjorelse::Slag::Angrep, by, true, int(maal)), std::min(voksne / krigstog::DEL, voksne - tall::MINST_FOLK)); if (int(ut.size()) < krigstog::MINST) ut.clear(); return ut;
}

krigstog::Hinder Bygd::Krigshinder(int by, krigstog::Maal maal) const
{
	using krigstog::Hinder; if (by < 0 || by >= int(utland.byer.size())) return Hinder::Ukjent; const nabo::Vet& k = utland.vet[size_t(by)];
	if (!k.sett) return Hinder::Ukjent; if (!k.lever) return Hinder::Tom; if (allianse::Gjelder(allianser, by)) return Hinder::Alliert; if (utland.byer[size_t(by)].skatt > Dag()) return Hinder::Betaler; // den som vil ha dem til fiende igjen, må først la dem slippe
	if (strid.flokk || bistand::Truet(utland)) return Hinder::Angrepet; if (!krigsbok.tog.empty()) return Hinder::Ute;
	return !VilAngripe(by, maal) ? Hinder::Flertall : Krigsfolket(by, maal).empty() ? Hinder::Faa : Hinder::Ingen;
}

void Bygd::Fortell(krigstog::Nytt n, int by, krigstog::Maal maal, const std::vector<std::string>& navn)
{
	byskjerm::Linje l; l.dag = l.hendte = Dag(); l.by = by; l.slag = n == krigstog::Nytt::Foreslaar ? nabo::Nyhet::Varsler : nabo::Nyhet::Paavei; l.ord = krigstog::Tekst(n, utland.byer[size_t(by)].navn, maal, navn); dagbok.Legg(l); bynytt.push_back(l);
}

bool Bygd::GaaTilKrig(int by, krigstog::Maal maal)
{
	if (Krigshinder(by, maal) != krigstog::Hinder::Ingen) return false;
	const std::vector<int> hvem = Krigsfolket(by, maal); const int flokk = utland.nesteFlokk; if (!nabo::Angrip(utland, Vi(), by, int(hvem.size()), 0, 0, true)) return false;
	krigstog::Tog t; t.flokk = flokk; t.by = by; t.maal = maal; krigsbok.tog.push_back(t); krigsbok.forslag = {}; std::vector<std::string> navn; for (const int id : hvem) navn.push_back(Finn(id)->navn);
	SendUt(flokk, int(hvem.size()), hvem); Fortell(krigstog::Nytt::Gikk, by, maal, navn); return true;
}
void Bygd::TenkPaaKrig(int by) { if (by >= 0 && by < int(utland.byer.size())) { krigsbok.tenktBy = by; krigsbok.tenktDag = Dag(); } }

// Hver morgen: går de som ville det, eller er det noen folk er så sinte på at de vil i krig?
void Bygd::Krigsforslag()
{
	using namespace krigstog; if (utland.byer.empty()) return; Forslag& f = krigsbok.forslag;
	if (f.by >= 0)
	{
		if (Dag() < f.frist) return; const Forslag q = f; f = {}; const Hinder h = Krigshinder(q.by, q.maal); if (h == Hinder::Ingen && GaaTilKrig(q.by, q.maal)) return;
		if (h != Hinder::Tom) Fortell(h == Hinder::Flertall ? Nytt::Blir : Nytt::Kunneikke, q.by, q.maal, {}); return;
	}
	if (!FORESLAAR || !krigsbok.tog.empty()) return;
	int best = -1, sint = SINNE; for (int i = 0; i < int(utland.byer.size()); ++i)
	{
		if (const auto s = krigsbok.spurt.find(i); s != krigsbok.spurt.end() && Dag() - s->second < IGJEN) continue;
		int sum = 0, n = 0; for (const Folk& q : folk) if (!q.barn) { sum += hevn::MotBy(hevner, q.id, i); ++n; } if (n && sum / n >= sint && Krigshinder(i, Maal::Varer) == Hinder::Ingen) { sint = sum / n + 1; best = i; }
	}
	if (best < 0) return;
	const auto ja = [&](Maal m) { return Stemmer(avgjorelse::Slag::Angrep, best, true, int(m)).stemmer[1]; };
	f.by = best; f.dag = Dag(); f.frist = Dag() + BETENKT; f.maal = ja(Maal::Skatt) > ja(Maal::Varer) && Krigshinder(best, Maal::Skatt) == Hinder::Ingen ? Maal::Skatt : Maal::Varer; krigsbok.spurt[best] = Dag(); Fortell(Nytt::Foreslaar, best, f.maal, {});
}

saker::Bonn Bygd::Krigssak() const { saker::Bonn s; if (const krigstog::Forslag& f = krigsbok.forslag; f.by >= 0) { s.by = f.by; s.frist = f.frist; s.maal = int(f.maal); s.vil = Stemmer(avgjorelse::Slag::Angrep, f.by, true, int(f.maal)).stemmer[1]; } return s; }

// Det siden på skjermen viser. Bare det bygda vet
byskjerm::Krigsside Bygd::Krigssiden(int by, int maal) const
{
	const krigstog::Maal m = krigstog::Maal(maal); byskjerm::Krigsside p; const nabo::Vet& k = utland.vet[size_t(by)]; const avgjorelse::Spm om = Om(avgjorelse::Slag::Angrep, by);
	p.maal = maal; p.folk = k.folk; p.krigere = k.krigere; p.alder = std::max(0, Dag() - k.dag); p.reise = nabo::Reise(utland, nabo::VI, by, Vi()); p.frist = krigsbok.forslag.by == by && krigsbok.forslag.maal == m ? std::max(0, krigsbok.forslag.frist - Dag()) : -1;
	const avgjorelse::Utfall u = Stemmer(om.slag, by, true, maal); p.ja = u.stemmer[1]; p.nei = u.stemmer[0]; for (const int id : Krigsfolket(by, m)) for (const Folk& f : folk) if (f.id == id) p.gaar.push_back(f.navn);
	for (const avgjorelse::Svar& s : u.svar) for (const Folk& f : folk) if (f.id == s.id) p.stemmer.push_back({f.navn, s.valg == 1, s.poeng, tegn::Hvorfor(tegnbok, s, om)});
	std::stable_sort(p.stemmer.begin(), p.stemmer.end(), [](const auto& a, const auto& b) { return a.ja != b.ja ? !a.ja : a.poeng > b.poeng; });
	// det de har gjort mot oss: angrepet, de falne og de som er lovet hevn
	if (utland.byer[size_t(by)].Angrepnylig(Dag())) p.urett.push_back("They attacked us " + (Dag() == utland.byer[size_t(by)].angrep ? std::string("today") : Dag() - utland.byer[size_t(by)].angrep == 1 ? std::string("yesterday") : std::to_string(Dag() - utland.byer[size_t(by)].angrep) + " days ago"));
	std::vector<std::string> savnet; for (const auto& [id, s] : hevner.folk) for (const hevn::Fiende& f : s.fiender) if (f.by == by && !f.offer.empty() && std::find(savnet.begin(), savnet.end(), f.offer) == savnet.end()) savnet.push_back(f.offer);
	for (size_t i = 0; i < savnet.size() && i < 2; ++i) p.urett.push_back("They killed " + savnet[i]); if (savnet.size() > 2) p.urett.push_back("And " + std::to_string(savnet.size() - 2) + " more of us");
	if (p.urett.empty()) { int sum = 0, n = 0; for (const Folk& f : folk) if (!f.barn) { sum += hevn::MotBy(hevner, f.id, by); ++n; } if (n && sum / n >= krigstog::SINNE) p.urett.push_back("Many of us are still angry with them"); } // det er lenge siden, men ikke glemt
	p.hvorfor = krigstog::Tekst(Krigshinder(by, m)); return p;
}

// ------------------------------------------------ lagring
bool Bygd::HarKrigstog() const { return uteslag.flokk || !krigsbok.Tom(); }
void Bygd::SkrivKrigstog(std::ostream& o) const { krigstog::Skriv(o, krigsbok); o << uteslag.flokk << ' '; if (uteslag.flokk) { o << uteslag.x << ' ' << uteslag.y << ' '; herjing::Skriv(o, uteslag.slag); } }
bool Bygd::LesKrigstog(std::istream& i)
{
	if (!krigstog::Les(i, krigsbok, int(utland.byer.size())) || !(i >> uteslag.flokk) || uteslag.flokk < 0) return false; if (!uteslag.flokk) return true;
	if (!(i >> uteslag.x >> uteslag.y) || !herjing::Les(i, uteslag.slag)) return false;
	const auto f = std::find_if(utland.flokker.begin(), utland.flokker.end(), [&](const nabo::Flokk& q) { return q.id == uteslag.flokk && q.slaass && q.fra == nabo::VI && q.til >= 0; }); if (f == utland.flokker.end()) return false;
	const int bor = int(utland.byer[size_t(f->til)].folk.size()); for (const Kar& k : uteslag.slag.folk) { if (k.angriper ? !Borte(k.id) : k.id < 0 || k.id >= bor) return false; for (int g = 0; g < herjing::SLAG; ++g) if (k.gods[g] < 0 || (g >= nabo::GODS && k.gods[g])) return false; }
	return true;
}
}
