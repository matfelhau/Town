// Ulver og vakt i bygda. Hva ulvene gjør, står i Ulv.*; her får de vite hvor folk, mat og lys er, og bygda gjør det hendelsene sier.
// En vakt sover om morgenen og er våken hele natten, i et tårn eller der maten ligger mørkt.
#include "Bygd.h"
#include <algorithm>

namespace gard
{
static constexpr int BREDT = 44, HOYT = 34; // så langt fra bålet ulvene regnes ut. Må være mer enn ulv::KOMMER_FRA
static_assert(HOYT > ulv::KOMMER_FRA && tall::VAKT_SOVER < NATT, "ulvene kommer fra et sted i utsnittet, og en vakt er våken før natten");

bool Bygd::Sovetid(const Folk& f) const { return f.barn || f.jobb != Jobb::Vakt ? Natt() : tikk % DOGN < tall::VAKT_SOVER && tikk >= DOGN; }
// Når noen legger seg, og når de er oppe igjen. En vakt sover om dagen, og de andre følger sin egen arbeidstid
bool Bygd::Leggetid(const Folk& f) const { return Selvhjulpen(f) && (f.barn || f.jobb != Jobb::Vakt ? Kveld(f) : Sovetid(f)); }
bool Bygd::Oppe(const Folk& f) const { return !Sovetid(f) && (f.barn || f.jobb == Jobb::Vakt || tikk % DOGN >= person::Arbeidstid(f.person).start); }

bool Bygd::Lyser(const Ting& t) const
{
	const auto er = [&](Gjor g) { return std::any_of(folk.begin(), folk.end(), [&](const Folk& f) { return f.plan.gjor == g && f.plan.maal == t.id && f.bane.empty() && !f.steg; }); };
	switch (t.slag)
	{
	case Slag::Baal: return Tid() != Aarstid::Vinter || t.varme > 0 || Antall(VED) > 0;
	case Slag::Fakkel: return t.varme > 0;
	case Slag::Hus: case Slag::Legehytte: return er(Gjor::Sov);
	case Slag::Vakttaarn: return er(Gjor::Arbeid);
	case Slag::Kro: return Kroa(t.id) > 0;
	default: return false;
	}
}

// Alt ulvene ser akkurat nå. Regnes ut på nytt hver gang, så det alltid stemmer, også rett etter lasting
bool Bygd::Ulvenatt(Ulvesyn& s) const
{
	if (Alle(Slag::Baal).empty()) return false;
	const Ting& b = ting.at(Alle(Slag::Baal)[0]); ulv::Land& l = s.land; l.x = std::max(0, b.x - BREDT); l.y = std::max(0, b.y - HOYT); l.B = std::min(B, b.x + BREDT + 1) - l.x; l.H = std::min(H, b.y + HOYT + 1) - l.y;
	l.stengt.resize(size_t(l.B) * size_t(l.H)); for (int y = 0; y < l.H; ++y) for (int x = 0; x < l.B; ++x) l.stengt[size_t(y) * size_t(l.B) + size_t(x)] = std::as_const(sperret)[size_t(l.y + y) * size_t(B) + size_t(l.x + x)];
	std::vector<ulv::Lys> lys; const auto tenn = [&](Slag hva, int langt) { for (int id : Alle(hva)) if (const Ting& t = ting.at(id); Lyser(t)) lys.push_back({t.x + t.b / 2, t.y + t.h / 2, langt + std::max(t.b, t.h) / 2}); };
	tenn(Slag::Baal, ulv::BAAL_LYS); tenn(Slag::Fakkel, ulv::FAKKEL_LYS); for (const Slag s : {Slag::Hus, Slag::Legehytte, Slag::Kro}) tenn(s, ulv::HUS_LYS); tenn(Slag::Vakttaarn, ulv::TAARN_LYS); s.lys = ulv::Lyskart(l, lys);
	ulv::Naa& n = s.naa; n = {}; n.land = &s.land; n.lys = &s.lys; n.natt = Natt(); int voksne = 0;
	for (const Folk& f : folk)
	{
		ulv::En e; e.id = f.id; e.x = f.x; e.y = f.y; const bool framme = f.bane.empty() && !f.steg; const auto i = ting.find(f.plan.maal); const Slag hos = i == ting.end() ? Slag::Tre : i->second.slag; voksne += !f.barn;
		e.rolle = f.barn ? ulv::Rolle::Barn : f.jobb == Jobb::Vakt ? ulv::Rolle::Vakt : f.gammel ? ulv::Rolle::Gammel : ulv::Rolle::Voksen;
		e.vaaken = !(f.plan.gjor == Gjor::Sov && framme); e.inne = PaaKroa(f) || (!e.vaaken && (hos == Slag::Hus || hos == Slag::Legehytte)); e.taarn = framme && f.plan.gjor == Gjor::Arbeid && hos == Slag::Vakttaarn;
		e.styrke = smie::Styrke(verksted, f.id) * (100 + Bonus(f, kunnen::Slag::Vern)) / 100; e.mot = 50 + 25 * f.person.trekk[int(person::Akse::Mot)]; e.helse = f.person.helse; n.folk.push_back(e);
	}
	for (int id : Matsteder()) { const Ting& t = ting.at(id); if (const int m = t.varer[KAAL] + t.varer[FISK] + t.varer[BAER]) n.mat.push_back({id, t.x, t.y, t.b, t.h, m}); }
	n.tapbare = std::max(0, voksne - tall::MINST_FOLK); return true;
}

std::vector<int> Bygd::Utsatt() const { Ulvesyn s; if (!Ulvenatt(s)) return {}; const Ting& b = ting.at(Alle(Slag::Baal)[0]); return ulv::Utsatt(s.naa, b.x, b.y); }

// Om dagen har en vakt fri og rydder som andre. Om natten står den i tårnet, ved maten som ligger mørkt, eller går mot ulvene når noen har sett dem
bool Bygd::VelgVakt(Folk& f, const Ting* taarn)
{
	if (!Natt()) { f.grunn = Grunn::VenterNatt; return false; }
	Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Vakt; p.igjen = 3000;
	if (taarn) { p.maal = taarn->id; p.rute = Naa(*taarn); return p.rute >= 0 && !Unngaas(f, p.maal) && Sett(f, p); }
	const auto tatt = [&](int r) { return std::any_of(folk.begin(), folk.end(), [&](const Folk& a) { return a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.jobb == Jobb::Vakt && a.plan.rute == r; }); }; // to vakter står ikke på samme rute
	int bd = 1 << 29; const auto ved = [&](int x, int y, int langt) { for (int b = y - langt; b <= y + langt; ++b) for (int a = x - langt; a <= x + langt; ++a) if (Fri(a, b)) if (const int d = Avstand(b * B + a); d < bd && !tatt(b * B + a)) { bd = d; p.rute = b * B + a; } };
	if (ulver.ute && ulver.varslet) for (const ulv::Ulv& u : ulver.ulver) if (u.gjor != ulv::Gjor::Dod && u.gjor != ulv::Gjor::Borte && u.gjor != ulv::Gjor::Flykter) ved(u.x, u.y, 2);
	if (p.rute < 0)
	{
		// hver vakt har sin egen post
		int nr = 0; for (const Folk& a : folk) nr += a.jobb == Jobb::Vakt && a.id < f.id && !IHytte(a);
		if (const auto u = Utsatt(); !u.empty()) p.rute = Naa(ting.at(u[size_t(nr) % u.size()]));
		if (p.rute < 0 && !Alle(Slag::Baal).empty()) p.rute = Leie(ting.at(Alle(Slag::Baal)[0]), f);
		if (p.rute >= 0 && tatt(p.rute)) { const int x = p.rute % B, y = p.rute / B; p.rute = -1; ved(x, y, 3); }
	}
	if (p.rute < 0) p.rute = f.ty * B + f.tx; // er alle postene stengt av, holdes det vakt der man står
	if (Sett(f, p)) return true;
	f.grunn = Alle(Slag::Baal).empty() ? Grunn::TrengerOppgave : Grunn::Innestengt; return false;
}

// Når natten kommer: faklene tennes, og kanskje er ulvene på vei
void Bygd::Skumring()
{
	Krokveld();
	const int spares = Tid() == Aarstid::Vinter ? VedPerNatt() : 0; // folk skal ikke fryse for faklenes skyld
	for (int id : Alle(Slag::Fakkel)) if (Antall(VED) >= spares + ulv::FAKKEL_VED)
	{
		int n = ulv::FAKKEL_VED; for (int l : Alle(Slag::Lager)) { int& v = ting.at(l).varer[VED]; const int tar = std::min(n, v); v -= tar; brukt[VED] += tar; n -= tar; } ting.at(id).varme = DOGN - NATT;
	}
	const ulv::Kveld k{Dag(), Tid() == Aarstid::Vinter, int(folk.size()), fare * tall::ULVEFARE[int(vanskelighet)] / 100}; if (!ulv::Kommer(ulver, k, Kast())) return;
	Ulvesyn s; if (!Ulvenatt(s)) return;
	const Ting& b = ting.at(Alle(Slag::Baal)[0]); std::vector<ulv::Hendelse> h; ulv::Start(ulver, k, s.naa, b.x, b.y, Kast(), h); Ulvene(h);
}

void Bygd::Ulvetikk() { Ulvesyn s; std::vector<ulv::Hendelse> h; if (!Ulvenatt(s)) { ulver.ute = false; ulver.ulver.clear(); return; } ulv::Tikk(ulver, s.naa, h); if (!h.empty()) Ulvene(h); }

void Bygd::Ulvene(const std::vector<ulv::Hendelse>& alle)
{
	using U = ulv::Hendelse;
	for (const U& h : alle)
	{
		Folk* f = h.slag == U::Tok ? nullptr : Finn(h.hvem); std::string tekst = ulv::Tekst(h, f ? f->navn : "Someone");
		const auto si = [&] { Meld(Hendelse::Ulver, f); Hendelse& n = hendelser.back(); n.hva = int(h.slag); n.tall = h.tall; n.tekst = tekst; n.x = h.x; n.y = h.y; };
		switch (h.slag)
		{
		case U::Tok: { const auto i = ting.find(h.hvem); if (i == ting.end()) break; Ting& t = i->second; int n = h.tall; for (int v : {int(KAAL), int(FISK), int(BAER)}) { const int tar = std::min(n, t.varer[v]); t.varer[v] -= tar; brukt[v] += tar; teller.tapt[v] += tar; n -= tar; } tekst.clear(); si(); /* rapporten om morgenen sier hva de tok, én gang */ hendelser.back().tall -= n; if (t.slag == Slag::Haug && !t.sum()) TaBort(t.id); break; }
		case U::Varsel: si(); for (Folk& a : folk) if (a.jobb != Jobb::Vakt && Natt() && a.plan.gjor == Gjor::Arbeid) Avbryt(a, false); for (Folk& a : folk) if (a.jobb == Jobb::Vakt && !IHytte(a) && a.plan.jobb == Jobb::Vakt) Avbryt(a, false); break; // alle inn, og vaktene ut
		case U::Skremt: if (!f || f->jobb == Jobb::Vakt) break; si(); if (f->plan.gjor != Gjor::Sov) Avbryt(*f, false); break;
		case U::Bitt: { if (!f) break; const int skade = h.tall * (100 - Bonus(*f, kunnen::Slag::TryggVakt)) / 100; f->person.helse = std::max(1, f->person.helse - skade); si(); Saare(*f, skade); if (f->jobb == Jobb::Vakt) smie::Kjempet(verksted, f->id); else Avbryt(*f, false); break; } // legger seg et tryggere sted hvis det finnes
		case U::Drept: if (!f) break; tekst.clear(); si(); tekst = ulv::Tekst(h, f->navn); Gravlegg(Bort(f->id, person::Dodsfall::Ulver)); hendelser.back().tekst = tekst; Verger(); break; // graven melder hva som hendte
		case U::Felt: case U::Jaget: si(); if (f) smie::Kjempet(verksted, f->id); break;
		case U::Slutt: if (ulver.rapport.kom && (ulver.rapport.tatt || ulver.rapport.bitt || ulver.rapport.varslet)) { const auto g = std::find_if(graver.rbegin(), graver.rend(), [&](const livslop::Grav& q) { return q.hvem.id == ulver.rapport.drept; }); tekst = ulv::Tekst(ulver.rapport, ulver.rapport.drept < 0 || g == graver.rend() ? "" : g->hvem.navn); } si(); break;
		default: si(); break; // Kommer og Hyl
		}
	}
}

// ------------------------------------------------ lagring
void Bygd::SkrivUlver(std::ostream& o) const
{
	const auto evner = [&](const std::vector<Folk>& l) { for (const Folk& f : l) o << f.evne[int(Jobb::Vakt)] << ' '; }; evner(folk); for (const Ferd& f : ferder) evner(f.folk);
	o << fare; ulv::Skriv(o, ulver);
}
bool Bygd::LesUlver(std::istream& i)
{
	for (Folk* f : AlleFolk()) if (!(i >> f->evne[int(Jobb::Vakt)])) return false;
	return i >> fare && fare >= 0 && fare <= 1000 && ulv::Les(i, ulver);
}
}
