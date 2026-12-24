#include "Smie.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::smie
{
static_assert(LYS - LYS_DYPERE * (DYPEST - 1) > 0 && LAPP_FORSTE - LAPP_TAP * (LAPPER - 1) > 0 && MISLYKKET < 100, "smie");

// Ett tall utenfra blir til så mange kast som trengs
struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
	bool Pst(int n) { return Kast(100) < n; }
};
static bool Har(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }

// ------------------------------------------------ gruven
Gruve NyGruve(uint32_t slump)
{
	Terning t{slump}; Gruve g; g.jern = t.Kast(4) - 1; if (g.jern > 1) g.jern = 0; // halvparten er vanlig
	for (int d = 1; d <= DYPEST; ++d)
	{
		Nivaa n; const auto del = [&](Stoff s, int prosent) { n.igjen[int(s)] = NIVAA_STOFF * prosent / 100 * (80 + t.Kast(41)) / 100; };
		del(Stoff::Jern, JERN + JERN_DYPERE * (d - 1)); if (d > 1) del(Stoff::Kull, 8 + 3 * d);
		if (d > 3) del(Stoff::Krystall, 3 * (d - 3));
		n.igjen[int(Stoff::Stein)] = NIVAA_STOFF - n.Sum(); g.fjell.push_back(n);
	}
	return g;
}

Neste Nest(const Gruve& g)
{
	Neste n; const int d = g.dybde; if (d > int(g.fjell.size())) return n;
	if (d && g.fjell[size_t(d - 1)].Sum()) { n.steg = Steg::Hakk; n.ved = g.lys ? 0 : 1; n.arbeid = ARBEID_HAKK * (100 + DYPERE * (d - 1)) / 100; return n; }
	if (d == int(g.fjell.size())) return n;
	n.steg = Steg::Aapne; n.ved = VED_BJELKER + VED_BJELKER_DYPERE * d; n.arbeid = ARBEID_NIVAA * (d + 1); return n;
}

Funn Ferdig(Gruve& g, int ved, uint32_t slump)
{
	const Neste n = Nest(g); Funn f; if (n.steg == Steg::Tom || ved < n.ved) return f;
	f.ved = n.ved; if (n.steg == Steg::Aapne) { ++g.dybde; g.lys = 0; f.aapnet = true; return f; }
	if (!g.lys) g.lys = LYS - LYS_DYPERE * (g.dybde - 1);
	--g.lys; Nivaa& v = g.fjell[size_t(g.dybde - 1)]; int vekt[STOFFER], sum = 0; for (int i = 0; i < STOFFER; ++i) sum += vekt[i] = v.igjen[i] * (i == g.onske ? ONSKE : 1);
	Terning t{slump}; int k = t.Kast(sum), i = 0; while (k >= vekt[i]) k -= vekt[i++];
	f.stoff = Stoff(i); f.antall = std::min(GIR_HAKK, v.igjen[i]); v.igjen[i] -= f.antall; return f;
}

int Fakler(const Gruve& g) { return g.dybde * 2; }
const char* Jernnavn(int jern) { return jern < 0 ? "Brittle iron" : jern > 0 ? "Fine iron" : "Good iron"; }

// ------------------------------------------------ oppskriftene
static const Oppskrift OPPSKRIFTER[] = {
	{Slag::Oks, "axe", 4, 1, 60000, false}, {Slag::Hakke, "pickaxe", 4, 1, 60000, false}, {Slag::Hammer, "hammer", 4, 1, 50000, false},
	{Slag::Ljaa, "scythe", 4, 1, 60000, false}, {Slag::Spyd, "spear", 5, 2, 60000, false}, {Slag::Skjold, "shield", 7, 3, 100000, true},
};
static_assert(sizeof(OPPSKRIFTER) / sizeof(OPPSKRIFTER[0]) == size_t(Slag::Antall));
const Oppskrift& Lages(Slag s) { return OPPSKRIFTER[int(s)]; }
bool Vaapen(Slag s) { return s == Slag::Spyd || s == Slag::Skjold; }
bool Til(Slag s, Fag f)
{
	switch (s)
	{
	case Slag::Oks: return f == Fag::Hogg || f == Fag::Skogvokt;
	case Slag::Hakke: return f == Fag::Gruve;
	case Slag::Hammer: return f == Fag::Bygg || f == Fag::Smi;
	case Slag::Ljaa: return f == Fag::Dyrk;
	case Slag::Spyd: return f == Fag::Jakt || f == Fag::Vakt;
	default: return false;
	}
}

// ------------------------------------------------ smien
Redskap* Smie::Finn(int id) { for (Redskap& r : ting) if (r.id == id) return &r; return nullptr; }
const Redskap* Smie::Finn(int id) const { return const_cast<Smie*>(this)->Finn(id); }

static int Lappet(const Redskap& r) { return r.helt / 100 * (LAPP_FORSTE - LAPP_TAP * r.lapper); } // levetiden det får tilbake

Kost Koster(const Smie& s, const Bestilling& b, const Raad& r)
{
	Kost k; const Redskap* t = b.hva == Bestilling::Smi ? nullptr : s.Finn(b.redskap); if (b.hva != Bestilling::Smi && !t) return k;
	if (b.hva == Bestilling::Slip) { k.nok = t->sloev > 0 && !t->Brukket(); return k; } // en slipestein er nok
	int jern = 0; if (b.hva == Bestilling::Smi) { jern = Lages(b.slag).jern; k.ved = Lages(b.slag).ved; } else if (b.hva == Bestilling::Lapp) { jern = LAPP_JERN; k.ved = LAPP_VED; if (!KanLappes(*t)) return k; }
	k.skrap = std::min(jern, s.skrap); k.jern = jern - k.skrap;
	if (r.kull > 0) k.kull = 1; else { k.ved += VED_ILD; if (b.hva == Bestilling::Smi && Lages(b.slag).kull) return k; }
	k.nok = k.jern <= r.jern && k.ved <= r.ved; return k;
}

bool KanLappes(const Redskap& r) { return r.lapper < LAPPER && r.liv < Lappet(r); }
int Arbeid(const Bestilling& b) { return b.hva == Bestilling::Smi ? Lages(b.slag).arbeid : b.hva == Bestilling::Lapp ? ARBEID_LAPP : b.hva == Bestilling::Slip ? ARBEID_SLIP : ARBEID_SMELT; }
int Velg(const Smie& s, const Raad& r) { for (size_t i = 0; i < s.ko.size(); ++i) if (Koster(s, s.ko[i], r).nok) return int(i); return -1; }

bool Bestill(Smie& s, const Bestilling& b)
{
	if (b.hva != Bestilling::Smi)
	{
		const Redskap* t = s.Finn(b.redskap); if (!t || (b.hva == Bestilling::Lapp && !KanLappes(*t)) || (b.hva == Bestilling::Slip && (!t->sloev || t->Brukket()))) return false;
		for (const Bestilling& a : s.ko) if (a.hva != Bestilling::Smi && a.redskap == b.redskap) return false;
	}
	else if (b.slag < Slag(0) || b.slag >= Slag::Antall) return false;
	else if (b.til >= 0 && std::find(s.ko.begin(), s.ko.end(), b) != s.ko.end()) return false;
	s.ko.push_back(b); return true;
}

static Redskap Nytt(Smie& s, Slag slag, int kvalitet, int jern, const Smed& hvem, int dag)
{
	Redskap t; t.id = s.neste++; t.slag = slag; t.kvalitet = std::clamp(kvalitet, 1, 100); t.jern = jern; t.helt = t.liv = SLIT * (LIV + LIV_KVALITET * t.kvalitet); t.dag = dag; t.smed = hvem.navn; return t;
}
static void Bort(Smie& s, int id) { std::erase_if(s.ting, [&](const Redskap& r) { return r.id == id; }); std::erase_if(s.ko, [&](const Bestilling& b) { return b.hva != Bestilling::Smi && b.redskap == id; }); }

Utfall Smi(Smie& s, const Smed& hvem, int nr, const Raad& r, int dag, uint32_t slump)
{
	Utfall u; if (nr < 0 || nr >= int(s.ko.size())) return u;
	const Bestilling b = s.ko[size_t(nr)]; const Kost k = Koster(s, b, r); if (!k.nok) return u;
	Terning t{slump}; u.gjort = true; u.brukt = k; u.hendelse.a = hvem.id; s.ko.erase(s.ko.begin() + nr); s.skrap -= k.skrap; s.inn += k.jern; const int jern = k.jern + k.skrap;
	if (b.hva == Bestilling::Smi)
	{
		if (t.Pst(MISLYKKET * std::max(0, STOE_HENDER - hvem.ferdighet) / STOE_HENDER)) { s.skrap += jern - 1; ++s.tapt; s.ko.insert(s.ko.begin(), b); u.hendelse.slag = Hendelse::Sprakk; return u; } // resten av jernet kan brukes igjen, og smeden prøver på nytt
		int kvalitet = 20 + hvem.ferdighet / 200 + hvem.godt + 10 * r.godt + (k.kull ? 10 : 0) + (Har(s.vet, hvem.id) ? HEMMELIG_KVALITET : 0) + t.Kast(17) - 8; if (!k.kull) kvalitet = std::min(kvalitet, UTEN_KULL);
		Redskap n = Nytt(s, b.slag, kvalitet, jern, hvem, dag); n.passer = b.til; u.redskap = n.id; s.ting.push_back(n); u.hendelse.slag = Hendelse::Laget; u.hendelse.b = b.til;
	}
	else
	{
		Redskap& v = *s.Finn(b.redskap); u.redskap = v.id; u.hendelse.b = v.eier;
		if (b.hva == Bestilling::Lapp) { v.jern += jern; v.liv = Lappet(v); ++v.lapper; v.sloev = 0; u.hendelse.slag = Hendelse::Lappet; }
		else if (b.hva == Bestilling::Slip) { v.sloev = 0; u.hendelse.slag = Hendelse::Slipt; }
		else { s.skrap += v.jern; Bort(s, v.id); u.redskap = -1; u.hendelse.slag = Hendelse::Smeltet; }
	}
	u.hendelse.redskap = u.redskap; return u;
}

static Slag Trenger(Fag f) { for (int i = 0; i < int(Slag::Antall); ++i) if (Til(Slag(i), f)) return Slag(i); return Slag::Antall; }
std::vector<Bestilling> Forslag(const Smie& s, const std::vector<Arbeider>& folk)
{
	std::vector<Bestilling> lapp, nye, slip; std::vector<int> tatt; const auto venter = [&](int id) { return std::any_of(s.ko.begin(), s.ko.end(), [&](const Bestilling& b) { return b.hva != Bestilling::Smi && b.redskap == id; }); };
	for (const Redskap& r : s.ting)
	{
		if (venter(r.id) || (r.Brukket() && r.eier < 0 && r.lapper >= LAPPER)) continue;
		if (r.liv < r.helt / 100 * GAMMELT && KanLappes(r) && r.eier >= 0) lapp.push_back({Bestilling::Lapp, r.slag, -1, r.id});
		else if (r.sloev >= SLOVT_ETTER / 2 && !r.Brukket() && r.eier >= 0) slip.push_back({Bestilling::Slip, r.slag, -1, r.id});
	}
	for (const Arbeider& a : folk)
	{
		const Slag v = Trenger(a.fag); if (v == Slag::Antall) continue;
		if (std::any_of(s.ting.begin(), s.ting.end(), [&](const Redskap& r) { return r.slag == v && r.eier == a.id && (!r.Brukket() || r.lapper < LAPPER); })) continue;
		if (std::any_of(s.ko.begin(), s.ko.end(), [&](const Bestilling& b) { return b.hva == Bestilling::Smi && b.slag == v && b.til == a.id; })) continue;
		const auto ledig = std::find_if(s.ting.begin(), s.ting.end(), [&](const Redskap& r) { return r.slag == v && r.eier < 0 && !r.Brukket() && !Har(tatt, r.id); }); // det ligger alt et i smien
		if (ledig != s.ting.end()) tatt.push_back(ledig->id); else nye.push_back({Bestilling::Smi, v, a.id, -1});
	}
	lapp.insert(lapp.end(), nye.begin(), nye.end()); lapp.insert(lapp.end(), slip.begin(), slip.end());
	for (const Redskap& r : s.ting) if (r.Brukket() && r.eier < 0 && !r.mester && !venter(r.id)) lapp.push_back({Bestilling::Smelt, r.slag, -1, r.id}); // gammelt jern blir nytt
	return lapp;
}

// ------------------------------------------------ å bruke det
bool Gi(Smie& s, int redskap, int til, const std::string& navn)
{
	Redskap* r = s.Finn(redskap); if (!r) return false;
	if (til >= 0) for (Redskap& a : s.ting) if (a.id != redskap && a.eier == til && a.slag == r->slag) a.eier = -1;
	r->eier = til; if (til >= 0 && (r->eiere.empty() || r->eiere.back() != navn)) r->eiere.push_back(navn);
	return true;
}

std::vector<Hendelse> Borte(Smie& s, int id, int arving, const std::string& navn)
{
	std::vector<Hendelse> ut; if (arving == id) arving = -1;
	for (size_t i = 0; i < s.ting.size(); ++i)
	{
		Redskap& r = s.ting[i]; if (r.passer == id && r.eier != id && r.eier < 0) r.passer = -1;
		if (r.eier != id) continue;
		const Redskap* har = nullptr; for (const Redskap& a : s.ting) if (arving >= 0 && a.eier == arving && a.slag == r.slag) har = &a;
		const bool faar = arving >= 0 && (!har || har->Brukket() || (!r.Brukket() && r.kvalitet > har->kvalitet)); // man bytter ikke til noe dårligere
		if (faar) { Gi(s, r.id, arving, navn); r.arv = true; ut.push_back({Hendelse::Arvet, arving, id, r.id}); } else r.eier = -1;
	}
	std::erase_if(s.ko, [&](const Bestilling& b) { return b.hva == Bestilling::Smi && b.til == id; });
	std::erase_if(s.laere, [&](const Laere& l) { return l.mester == id || l.laerling == id; });
	if (const auto m = s.mesterverk.find(id); m != s.mesterverk.end()) s.mesterverk.erase(m);
	if (std::erase(s.vet, id) && s.vet.empty()) ut.push_back({Hendelse::Glemt, id, -1, -1});
	return ut;
}

bool Mist(Smie& s, int redskap) { const Redskap* r = s.Finn(redskap); if (!r) return false; s.tapt += r->jern; Bort(s, redskap); return true; }

static int Nytte(const Redskap& r, int id) // prosent ekstra fart
{
	if (r.Brukket()) return 0;
	const int n = FART_LITE + (FART_MYE - FART_LITE) * r.kvalitet / 100; // et helt sløvt verktøy hjelper halvparten så mye
	return n * (2 * SLOVT_ETTER - r.sloev) / (2 * SLOVT_ETTER) + (r.passer < 0 ? 0 : r.passer == id ? PASSER : -PASSER);
}
const Redskap* Med(const Smie& s, int id, Fag f) { const Redskap* b = nullptr; if (id >= 0) for (const Redskap& r : s.ting) if (r.eier == id && Til(r.slag, f) && !r.Brukket() && (!b || Nytte(r, id) > Nytte(*b, id))) b = &r; return b; }
int Fart(const Smie& s, int id, Fag f) { const Redskap* r = Med(s, id, f); return 100 + (r ? std::max(0, Nytte(*r, id)) : 0); }

static bool Slit(Redskap& r, Terning& t)
{
	r.liv -= r.arv ? SLIT_ARV : SLIT; r.sloev = std::min(SLOVT_ETTER, r.sloev + 1);
	if (r.liv > 0 && r.liv < r.helt / 100 * GAMMELT && t.Pst(BREKKER)) r.liv = 0;
	r.liv = std::max(0, r.liv); return r.Brukket();
}
bool Bruk(Smie& s, int id, Fag f, uint32_t slump) { const Redskap* r = Med(s, id, f); Terning t{slump}; return r && Slit(*s.Finn(r->id), t); }

static const Redskap* Best(const Smie& s, int id, Slag v) { const Redskap* b = nullptr; for (const Redskap& r : s.ting) if (r.eier == id && r.slag == v && !r.Brukket() && (!b || r.kvalitet > b->kvalitet)) b = &r; return b; }
int Styrke(const Smie& s, int id)
{
	int n = 100; if (id < 0) return n;
	if (const Redskap* r = Best(s, id, Slag::Spyd)) n += SPYD_STYRKE * (50 + r->kvalitet) / 150 * (2 * SLOVT_ETTER - r->sloev) / (2 * SLOVT_ETTER);
	if (const Redskap* r = Best(s, id, Slag::Skjold)) n += SKJOLD_STYRKE * (50 + r->kvalitet) / 150;
	return n;
}
void Kjempet(Smie& s, int id) { if (id >= 0) for (Slag v : {Slag::Spyd, Slag::Skjold}) if (const Redskap* b = Best(s, id, v)) { Redskap& r = *s.Finn(b->id); r.liv = std::max(1, r.liv - 5 * SLIT); r.sloev = std::min(SLOVT_ETTER, r.sloev + 5); } } // det brekker ikke midt i kampen
int Utstyr(const Smie& s, const std::vector<int>& voksne) { int n = 0; for (int id : voksne) n += Styrke(s, id) - 100; return voksne.empty() ? 0 : n / int(voksne.size()); }

// ------------------------------------------------ mestere og lærlinger
bool Slipedag(int dag) { return dag % tall::AARSDAGER == 0; }
std::vector<Hendelse> NyDag(Smie& s, const std::vector<Smed>& smeder, const std::vector<int>& ledig, int& jern, int dag, uint32_t slump)
{
	Terning t{slump}; std::vector<Hendelse> ut; std::erase_if(s.ko, [&](const Bestilling& b) { return b.hva == Bestilling::Slip && s.Finn(b.redskap)->Brukket(); });
	if (s.vet.empty() && !s.funnet) for (const Smed& a : smeder) if (a.ferdighet >= person::MESTER && t.Pst(HEMMELIG_SJANSE)) { s.vet.push_back(a.id); s.funnet = true; ut.push_back({Hendelse::Hemmelighet, a.id, -1, -1}); break; }
	// hemmeligheten fortelles til bare én
	if (s.vet.size() == 1) for (const Smed& a : smeder) if (a.id == s.vet[0]) for (const Smed& b : smeder)
	{
		if (b.id == a.id || s.vet.size() > 1) continue;
		auto l = std::find_if(s.laere.begin(), s.laere.end(), [&](const Laere& x) { return x.mester == a.id && x.laerling == b.id; }); if (l == s.laere.end()) l = s.laere.insert(l, {a.id, b.id, 0});
		if (++l->dager >= LAERETID && b.ferdighet >= LAERLING) { s.vet.push_back(b.id); s.laere.clear(); ut.push_back({Hendelse::Laerte, a.id, b.id, -1}); break; }
	}
	// en mester med god tid arbeider på mesterstykket sitt, og lager bare ett i livet
	for (const Smed& a : smeder) if (a.ferdighet >= person::MESTER && Har(ledig, a.id))
	{
		int& d = s.mesterverk[a.id]; if (d < 0 || (d + 1 >= MESTER_DAGER && s.skrap + jern < MESTER_JERN)) continue; // det siste arbeidet venter på jernet
		if (++d < MESTER_DAGER) continue;
		d = -1; const int nytt = std::max(0, MESTER_JERN - s.skrap); jern -= nytt; s.inn += nytt; s.skrap -= MESTER_JERN - nytt; Redskap r = Nytt(s, Slag(t.Kast(int(Slag::Antall))), 100, MESTER_JERN, a, dag); r.mester = true; r.liv = r.helt *= 2; s.ting.push_back(r); ut.push_back({Hendelse::Mester, a.id, -1, r.id});
	}
	return ut;
}

// ------------------------------------------------ lagring
static void Ord(std::ostream& o, const std::string& s) { o << ' ' << s.size() << ' ' << s; }
static bool Ord(std::istream& i, std::string& s) { size_t n = 0; if (!(i >> n) || n > 200 || i.get() != ' ') return false; s.resize(n); return n == 0 || bool(i.read(s.data(), std::streamsize(n))); }
static bool Antall(std::istream& i, int& n, int mest) { return i >> n && n >= 0 && n <= mest; }

void Skriv(std::ostream& o, const Gruve& g)
{
	o << ' ' << g.fjell.size() << ' ' << g.dybde << ' ' << g.lys << ' ' << g.jern << ' ' << g.onske << ' ' << STOFFER; for (const Nivaa& n : g.fjell) for (int v : n.igjen) o << ' ' << v;
}
bool Les(std::istream& i, Gruve& g)
{
	g = {}; int n = 0, stoffer = 0; if (!Antall(i, n, 100) || !Antall(i, g.dybde, n) || !Antall(i, g.lys, 1000) || !(i >> g.jern >> g.onske) || g.jern < -1 || g.jern > 1 || g.onske < -1 || g.onske >= STOFFER || !Antall(i, stoffer, STOFFER)) return false;
	g.fjell.resize(size_t(n)); for (Nivaa& v : g.fjell) for (int k = 0; k < stoffer; ++k) if (!Antall(i, v.igjen[k], 100000)) return false;
	return true;
}

void Skriv(std::ostream& o, const Smie& s)
{
	o << ' ' << s.neste << ' ' << s.skrap << ' ' << s.inn << ' ' << s.tapt << ' ' << s.funnet << ' ' << s.ting.size();
	for (const Redskap& r : s.ting) { o << ' ' << r.id << ' ' << int(r.slag) << ' ' << r.kvalitet << ' ' << r.jern << ' ' << r.liv << ' ' << r.helt << ' ' << r.sloev << ' ' << r.lapper << ' ' << r.eier << ' ' << r.passer << ' ' << r.dag << ' ' << r.mester << ' ' << r.arv; Ord(o, r.smed); o << ' ' << r.eiere.size(); for (const std::string& e : r.eiere) Ord(o, e); }
	o << ' ' << s.ko.size(); for (const Bestilling& b : s.ko) o << ' ' << int(b.hva) << ' ' << int(b.slag) << ' ' << b.til << ' ' << b.redskap;
	o << ' ' << s.vet.size(); for (int id : s.vet) o << ' ' << id;
	o << ' ' << s.laere.size(); for (const Laere& l : s.laere) o << ' ' << l.mester << ' ' << l.laerling << ' ' << l.dager;
	o << ' ' << s.mesterverk.size(); for (auto [id, d] : s.mesterverk) o << ' ' << id << ' ' << d;
}
bool Les(std::istream& i, Smie& s)
{
	constexpr int MANGE = 1000000; s = {}; int n = 0; if (!Antall(i, s.neste, 1 << 30) || !Antall(i, s.skrap, 1 << 30) || !Antall(i, s.inn, 1 << 30) || !Antall(i, s.tapt, 1 << 30) || !(i >> s.funnet) || !Antall(i, n, MANGE)) return false;
	long long jern = (long long)s.skrap + s.tapt;
	while (n--)
	{
		Redskap r; int slag = 0, e = 0; if (!(i >> r.id) || r.id < 1 || r.id >= s.neste || s.Finn(r.id) || !Antall(i, slag, int(Slag::Antall) - 1) || !Antall(i, r.kvalitet, 100) || !Antall(i, r.jern, 1000) || !Antall(i, r.liv, 1 << 28) || !Antall(i, r.helt, 1 << 24) || r.liv > r.helt || !Antall(i, r.sloev, SLOVT_ETTER) || !Antall(i, r.lapper, 1000) || !(i >> r.eier >> r.passer >> r.dag >> r.mester >> r.arv) || !Ord(i, r.smed) || !Antall(i, e, 10000)) return false;
		r.slag = Slag(slag); jern += r.jern; while (e--) { std::string navn; if (!Ord(i, navn)) return false; r.eiere.push_back(navn); } s.ting.push_back(r);
	}
	if (jern != s.inn || !Antall(i, n, MANGE)) return false;
	while (n--) { Bestilling b; int hva = 0, slag = 0; if (!Antall(i, hva, 3) || !Antall(i, slag, int(Slag::Antall) - 1) || !(i >> b.til >> b.redskap) || (hva && !s.Finn(b.redskap))) return false; b.hva = Bestilling::Hva(hva); b.slag = Slag(slag); s.ko.push_back(b); }
	if (!Antall(i, n, 2)) return false;
	while (n--) { int id = 0; if (!(i >> id)) return false; s.vet.push_back(id); }
	if (!Antall(i, n, MANGE)) return false;
	while (n--) { Laere l; if (!(i >> l.mester >> l.laerling >> l.dager)) return false; s.laere.push_back(l); }
	if (!Antall(i, n, MANGE)) return false;
	while (n--) { int id = 0, d = 0; if (!(i >> id >> d)) return false; s.mesterverk[id] = d; }
	return true;
}

// ------------------------------------------------ tekst
const char* Stoffnavn(Stoff s) { static const char* N[] = {"Stone", "Iron", "Coal", "Crystal"}; static_assert(sizeof(N) / sizeof(N[0]) == STOFFER); return N[int(s)]; }
std::string Navn(const Redskap& r)
{
	const std::string n = Lages(r.slag).navn; if (r.mester) return r.smed + "'s masterpiece " + n;
	return (r.Brukket() ? "Broken " : r.kvalitet < 30 ? "Crude " : r.kvalitet < 55 ? "Plain " : r.kvalitet < 80 ? "Fine " : "Superb ") + n;
}
std::string Om(const Redskap& r)
{
	std::string s = "Made by " + r.smed; if (r.lapper) s += r.lapper == 1 ? ", mended once" : ", mended " + std::to_string(r.lapper) + " times";
	if (r.eiere.size() > 1) { s += ". Once used by "; for (size_t i = 0; i + 1 < r.eiere.size(); ++i) s += (i ? i + 2 == r.eiere.size() ? " and " : ", " : "") + r.eiere[i]; }
	return s;
}
std::string Sprukket(const Smie& s, const Bestilling& b, const Raad& r, const std::string& a)
{
	const Kost k = Koster(s, b, r); if (k.nok) return "The iron cracked. " + a + " will try again";
	std::string m; const auto legg = [&](int n, const char* hva) { if (n > 0) m += (m.empty() ? "" : " and ") + std::to_string(n) + " more " + hva; };
	legg(k.jern - r.jern, "iron"); legg(k.ved - r.ved, "wood"); if (m.empty()) m = "coal"; // bare det som må ha kull, stopper uten at noe annet mangler
	return "The iron cracked. " + a + " needs " + m + " to try again";
}

std::string Tekst(const Hendelse& h, const Smie& s, const std::string& a, const std::string& b)
{
	const Redskap* r = s.Finn(h.redskap); const std::string t = r ? Lages(r->slag).navn : "tool", en = (t[0] == 'a' ? "an " : "a ") + t;
	switch (h.slag)
	{
	case Hendelse::Laget: return a + " made " + en + (b.empty() ? "" : " for " + b);
	case Hendelse::Sprakk: return "The iron cracked. " + a + " will try again";
	case Hendelse::Lappet: return a + " mended " + en;
	case Hendelse::Slipt: return a + " sharpened " + en;
	case Hendelse::Smeltet: return a + " melted down old iron";
	case Hendelse::Brakk: return a + "'s " + t + " broke";
	case Hendelse::Hemmelighet: return a + " found a secret way to harden steel";
	case Hendelse::Laerte: return a + " taught " + b + " the secret of the steel";
	case Hendelse::Glemt: return "The secret of the steel is gone with " + a;
	case Hendelse::Mester: return a + " finished a masterpiece: " + en;
	case Hendelse::Arvet: return a + " now carries " + b + "'s " + t;
	default: return "";
	}
}
}
