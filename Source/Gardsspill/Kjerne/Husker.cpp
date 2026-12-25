#include "Bygd.h"

#include <algorithm>
#include <istream>
#include <ostream>

// Det bygda husker: her blir det som hender i bygda, til minner hos dem som var der eller fikk høre det. Reglene for hvor sterkt og hvor lenge står i Minner.
// Minneboken inneholder bare det folk vet. Hvem som egentlig drepte noen, og hvem som så det og tier, står i saken i Feide til det kommer fram, så ingen skjerm kan røpe det ved et uhell.
namespace gard
{
using minner::Hvem; using minner::Kilde; using minner::Naer; using minner::Vitne; using Hukommelse = minner::Slag; using FH = feide::Hendelse;
constexpr int FERSKT = AARSDAGER;               // så gammelt kan noe være og fortsatt gå fra munn til munn. Uten en grense ville alt gå rundt for alltid
constexpr int HARDVINTER = 3;                   // en tredel må ha sultet for at det blir en sultevinter, eller så må noen ha dødd av det

static Hvem Her(int id) { Hvem h; h.id = id; return h; }
static Hvem Byhvem(int by, hevn::Fremmed f = {}) { Hvem h; h.by = by; h.fremmed = f; return h; }

// Hvor nær en her står den det gikk ut over, også når den er død eller ute og reiser
Naer Bygd::Naerheten(const Folk& f, int offer) const
{
	if (offer < 0) return Naer::Andre;
	if (f.id == offer) return Naer::Selv;
	if (f.partner == offer || f.mor == offer || f.far == offer) return Naer::Familie;
	const auto slekt = [&](int partner, int mor, int far) { return partner == f.id || mor == f.id || far == f.id || familie::Sosken(mor, far, f.mor, f.far); };
	const auto q = std::find_if(folk.begin(), folk.end(), [&](const Folk& a) { return a.id == offer; }); if (const Folk* a = q != folk.end() ? &*q : Borte(offer)) { if (slekt(a->partner, a->mor, a->far)) return Naer::Familie; }
	else for (const auto* l : {&graver, &savnede}) for (const auto& g : *l) if (g.hvem.id == offer && slekt(g.hvem.partner, g.hvem.mor, g.hvem.far)) return Naer::Familie;
	return person::Til(f.person, offer) >= person::Forhold::Venn ? Naer::Venn : Naer::Andre;
}

int Bygd::Husk(Hukommelse s, const Hvem& av, const std::string& avNavn, const Hvem& mot, const std::string& motNavn, const std::vector<Vitne>& vitner, bool skjult)
{
	minner::Hendelse h; h.slag = s; h.dag = Dag(); h.av = av; h.mot = mot; h.avNavn = avNavn; h.motNavn = motNavn; h.skjult = skjult; return minner::Skjedde(minnebok, h, vitner);
}

// ------------------------------------------------ uvennskap og drap. Kalles mens alle det gjelder, fortsatt finnes
void Bygd::Husk(const feide::Morgen& m)
{
	const auto navnet = [&](int id, const std::string& ellers) { const Folk* f = Finn(id); return f ? f->navn : ellers; };
	const auto drapet = [&](int offer) { int nr = 0; for (const auto& [n, h] : minnebok.hendt) if (h.slag == Hukommelse::Drap && h.mot.id == offer) nr = n; return nr; };
	const auto tror = [&](int offer, int hvem, int tiltro) { const int nr = drapet(offer); if (nr) for (auto& [id, l] : minnebok.folk) for (minner::Minne& x : l) if (x.nr == nr) { x.tror = Her(hvem); x.tiltro = tiltro; } return nr; };
	for (const FH& h : m.hendelser)
	{
		const std::string a = navnet(h.a, h.aNavn), b = navnet(h.b, h.bNavn); const auto to = [&](Hukommelse s, bool skjult = false) { return Husk(s, Her(h.a), a, Her(h.b), b, {{h.a, Kilde::Gjorde}, {h.b, Kilde::Rammet, Naer::Selv}}, skjult); };
		switch (h.slag)
		{
		case FH::Slagsmaal: to(Hukommelse::Slagsmaal); break;
		case FH::Megling: to(Hukommelse::Megling, true); break; // en samtale mellom to, som andre bare får vite om når noen forteller det
		case FH::Angrep: to(Hukommelse::Angrep); if (h.c >= 0) Husk(Hukommelse::Reddet, Her(h.c), navnet(h.c, ""), Her(h.b), b, {{h.c, Kilde::Gjorde}, {h.b, Kilde::Rammet, Naer::Selv}}); break;
		case FH::Mord: case FH::Funnet:
		{
			// alle voksne får vite det med en gang, og familien også når de er barn. Ingen vet hvem, uten at noen så det. Den skyldige husker det samme som de andre til det kommer fram
			std::vector<Vitne> v; for (const Folk& f : folk) if (f.id != h.b && f.id != m.dod) if (const Naer n = Naerheten(f, h.b); !f.barn || n == Naer::Familie) { Vitne x{f.id, Kilde::Hoerte, n, f.barn, true}; if (h.slag == FH::Mord && h.a >= 0) x.tror = Her(h.a); v.push_back(x); }
			int skyldig = h.a; std::string navn = a; for (const feide::Sak& s : uvenner.saker) if (s.offer == h.b) { skyldig = s.skyldig; navn = s.skyldigNavn; }
			Husk(Hukommelse::Drap, Her(skyldig), navn, Her(h.b), b, v); if (h.slag == FH::Funnet) Husk(Hukommelse::Lik, {}, "", Her(h.b), b, {}); break;
		}
		case FH::Overbevist: tror(h.b, h.a, 80); break; // og bygda kan ta feil
		case FH::Tilstod: Husk(Hukommelse::Tilstaaelse, Her(h.a), a, Her(h.b), b, {{h.a, Kilde::Gjorde}}); break;
		case FH::Avslort: case FH::Gammelt: if (const int nr = tror(h.b, h.a, 100)) if (const auto l = minnebok.folk.find(h.a); l != minnebok.folk.end()) for (minner::Minne& x : l->second) if (x.nr == nr) { x.kilde = Kilde::Gjorde; x.styrke = 100; x.varer = minner::ALLTID; } break;
		case FH::Dommen: Husk(h.dom == feide::Dom::Tilgitt ? Hukommelse::Frikjent : Hukommelse::Dom, {}, "", Her(h.a), a, {{h.a, Kilde::Rammet, Naer::Selv}}); break;
		case FH::Angrer: Husk(Hukommelse::Frikjent, {}, "", Her(h.a), a, {}); break; // den som ble dømt, har kanskje dratt
		default: break;
		}
	}
}

// ------------------------------------------------ andre byer
void Bygd::Husk(const nabo::Nyhet& n)
{
	using nabo::Nyhet; if (n.by < 0) return; const std::string& navn = utland.byer[size_t(n.by)].navn;
	if (n.slag == Nyhet::Hjelper) Husk(n.gods[nabo::Mat] > 0 ? Hukommelse::Mat : Hukommelse::Gave, Byhvem(n.by), navn, {}, "", {});
	else if (n.slag == Nyhet::Hjem && n.ranet) Husk(Hukommelse::Tyveri, Byhvem(n.by), navn, {}, "", {});
	else if (n.slag == Nyhet::Fred) Husk(Hukommelse::Megling, Byhvem(n.by), navn, {}, "", {});
}
void Bygd::Husk(const allianse::Nytt& n)
{
	using allianse::Nytt; using allianse::Slutt; const std::string& navn = utland.byer[size_t(n.by)].navn;
	if (n.slag == Nytt::Varsler || n.slag == Nytt::Hjelper) Husk(Hukommelse::AvtaleHoldt, Byhvem(n.by), navn, {}, "", {});
	else if (n.slag == Nytt::Brutt && n.slutt == Slutt::Tillit) Husk(Hukommelse::AvtaleBrutt, Byhvem(n.by), navn, {}, "", {});
	else if (n.slag == Nytt::Brutt && n.slutt != Slutt::Tom && n.slutt != Slutt::Selv) Husk(Hukommelse::AvtaleBrutt, {}, "", Byhvem(n.by), navn, {}); // det var vi som svek dem, så ingen her er sint på dem for det
}
void Bygd::Husk(const krigsfolk::Hendelse& h)
{
	using K = krigsfolk::Hendelse; if (h.by < 0 || h.by >= int(utland.byer.size())) return;
	Hvem fange = Byhvem(h.by); for (const auto& q : fanger) if (q.nr == h.tall && Navnet(q) == h.fremmed) fange.fremmed = {q.fro, q.nr};
	if (h.slag == K::Hjelper) { const Folk* a = Finn(h.a); Husk(Hukommelse::FangeGodt, Her(h.a), a ? a->navn : "", fange, h.fremmed, {{h.a, Kilde::Gjorde}}, true); }
	else if (h.slag == K::Blir || h.slag == K::Hjem) Husk(Hukommelse::FangeGodt, {}, "", fange, h.fremmed, {});
	else if (h.slag == K::Dode) Husk(Hukommelse::FangeIlle, {}, "", fange, h.fremmed, {});
}
// Etter et slag, mens de falne fortsatt finnes. De som var der, så det, og resten hører det neste morgen
void Bygd::HuskSlag(const herjing::Slag& s, int by, const std::vector<hevn::Tap>& tap)
{
	if (by < 0) return;
	const std::string& navn = utland.byer[size_t(by)].navn; const auto falt = [&](int id) { return std::any_of(tap.begin(), tap.end(), [&](const hevn::Tap& t) { return t.offer == id; }); };
	std::vector<Vitne> der, brant; for (const herjing::Kar& k : s.folk) if (!k.angriper && !falt(k.id)) if (const Folk* f = Finn(k.id))
	{
		const bool saaret = k.liv < 50; der.push_back({k.id, saaret ? Kilde::Rammet : Kilde::Saa, saaret ? Naer::Selv : Naer::Andre, f->barn});
		const bool mitt = std::any_of(s.hus.begin(), s.hus.end(), [&](const herjing::Hus& h) { return h.nede && h.id == k.hjem; }); brant.push_back({k.id, mitt ? Kilde::Rammet : Kilde::Saa, mitt ? Naer::Selv : Naer::Andre, f->barn});
	}
	Husk(Hukommelse::Angrep, Byhvem(by), navn, {}, "", der);
	if (std::any_of(s.hus.begin(), s.hus.end(), [](const herjing::Hus& h) { return h.nede; })) Husk(Hukommelse::Brann, Byhvem(by), navn, {}, "", brant);
	HuskTap(by, navn, der, tap);
}
// De som falt for noen fra byen. der er dem som så det
void Bygd::HuskTap(int by, const std::string& navn, const std::vector<Vitne>& der, const std::vector<hevn::Tap>& tap)
{
	const auto falt = [&](int id) { return std::any_of(tap.begin(), tap.end(), [&](const hevn::Tap& t) { return t.offer == id; }); };
	for (const hevn::Tap& t : tap)
	{
		std::vector<Vitne> v; for (const Folk& f : folk) if (!falt(f.id))
		{
			const Naer n = Naerheten(f, t.offer); const bool saa = std::any_of(der.begin(), der.end(), [&](const Vitne& x) { return x.id == f.id; });
			if (saa || (f.barn && n == Naer::Familie)) v.push_back({f.id, saa ? Kilde::Saa : Kilde::Hoerte, n, f.barn});
		}
		Husk(t.barn || t.gammel ? Hukommelse::Forsvarslos : Hukommelse::Drap, Byhvem(by, t.av), t.av.nr ? t.avNavn : navn, Her(t.offer), t.navn, v);
	}
}

// ------------------------------------------------ hver dag
// Den ene forteller den andre det sterkeste hen vet som er nytt for den andre, eller som den andre er usikker på
void Bygd::Fortell(const Folk& a, const Folk& b)
{
	if (a.barn || b.barn) return;
	const auto l = minnebok.folk.find(a.id); if (l == minnebok.folk.end()) return;
	int best = 0, tyngst = 0; for (const minner::Minne& m : l->second)
	{
		const minner::Hendelse* h = minner::Sannhet(minnebok, m.nr); if (!h || m.tier || Dag() - h->dag > FERSKT || h->mot.id == b.id || h->av.id == b.id) continue; // den det gjelder, vet det best selv
		const minner::Minne* har = minner::Vet(minnebok, b.id, m.nr); if (har && (har->kilde != Kilde::Hoerte || har->tiltro >= 100 || har->fra == a.id || !m.tror.Kjent())) continue; // å høre det av den samme to ganger gjør ingen sikrere
		if (const int n = minner::Styrke(m, Dag()) + (har ? 0 : 100); n > tyngst) { tyngst = n; best = m.nr; }
	}
	if (best) minner::Fortell(minnebok, a.id, b.id, best, Naerheten(b, minner::Sannhet(minnebok, best)->mot.id), Dag());
}

// Litt ut på hver morgen, for det første tikket i døgnet har nok å gjøre: det alle nå har hørt, det som er glemt, og avtalene og vintrene som er gått
void Bygd::Minnemorgen()
{
	if (Tid() == Aarstid::Vinter) { for (const Folk& f : folk) if (livslop::Trinn(f.liv, person::Dodsfall::Sult) > 0) sultet.insert(f.id); }
	else if (!sultet.empty() || Tid(Dag() - 1) == Aarstid::Vinter)
	{
		const bool dod = std::any_of(graver.begin(), graver.end(), [&](const livslop::Grav& g) { return g.av == person::Dodsfall::Sult && g.dag > Dag() - AARSDAGER && Tid(g.dag) == Aarstid::Vinter; });
		std::vector<Vitne> v; int n = 0; for (const Folk& f : folk) { const bool s = sultet.count(f.id) > 0; n += s; v.push_back({f.id, s ? Kilde::Rammet : Kilde::Saa, s ? Naer::Selv : Naer::Andre, f.barn}); }
		if (dod || (n && n * HARDVINTER >= int(folk.size()))) Husk(Hukommelse::Sultevinter, {}, "", {}, "", v);
		sultet.clear();
	}
	for (const auto& [by, p] : allianser.pakter) if (Dag() > p.siden && (Dag() - p.siden) % AARSDAGER == 0 && allianse::Tror(allianser, by)) Husk(Hukommelse::AvtaleHoldt, Byhvem(by), utland.byer[size_t(by)].navn, {}, "", {});
	std::vector<int> voksne; for (const Folk& f : folk) if (!f.barn) voksne.push_back(f.id);
	minner::NyMorgen(minnebok, voksne, [&](int id, const minner::Hendelse& h) { const Folk* f = Finn(id); return f ? Naerheten(*f, h.mot.id) : Naer::Andre; }, Dag());
}

// ------------------------------------------------ til skjermen: det sterkeste først, slik personen tror det var
std::vector<std::string> Bygd::Husker(const Folk& f, int hoyst) const
{
	std::vector<std::string> ut; for (const minner::Minne* m : minner::Om(minnebok, f.id, {}, Dag()))
	{
		if (int(ut.size()) >= hoyst) break;
		const minner::Hendelse& h = *minner::Sannhet(minnebok, m->nr); std::string hvem; if (m->tror == h.av) hvem = h.avNavn; else if (const auto q = std::find_if(folk.begin(), folk.end(), [&](const Folk& a) { return a.id == m->tror.id; }); q != folk.end()) hvem = q->navn;
		const std::string av = hvem.empty() ? "" : " by " + hvem, fra = hvem.empty() ? "" : " from " + hvem, mot = h.mot.id == f.id ? "me" : h.motNavn; const bool meg = m->kilde == Kilde::Gjorde; std::string t;
		switch (h.slag)
		{
		case Hukommelse::Drap: case Hukommelse::Forsvarslos: t = meg ? "I killed " + mot : mot + " was killed" + av; break;
		case Hukommelse::Angrep: t = meg ? "I attacked " + mot : h.mot.Kjent() ? "The attack on " + mot + av : "The attack" + fra; break;
		case Hukommelse::Slagsmaal: t = meg ? "My fight with " + mot : h.mot.id == f.id ? "My fight with " + hvem : hvem + " fought " + mot; break;
		case Hukommelse::Brann: t = "Homes burned" + av; break;
		case Hukommelse::Reddet: t = meg ? "I saved " + mot : hvem + " saved " + mot; break;
		case Hukommelse::Mat: t = hvem + " sent us food"; break;
		case Hukommelse::Gave: t = "A gift" + fra; break;
		case Hukommelse::Sultevinter: t = "The hungry winter"; break;
		case Hukommelse::AvtaleHoldt: t = hvem + " kept their word"; break;
		case Hukommelse::AvtaleBrutt: t = hvem.empty() ? "We let " + mot + " down" : hvem + " broke with us"; break;
		case Hukommelse::Tyveri: t = "Robbed" + av; break;
		case Hukommelse::FangeGodt: t = "We were kind to " + mot; break;
		case Hukommelse::FangeIlle: t = mot + " died a prisoner"; break;
		case Hukommelse::Lik: t = mot + " was found dead"; break;
		case Hukommelse::Tilstaaelse: t = meg ? "I confessed" : hvem + " confessed"; break;
		case Hukommelse::Dom: t = h.mot.id == f.id ? "The town judged me" : mot + " was judged"; break;
		case Hukommelse::Frikjent: t = h.mot.id == f.id ? "The town pardoned me" : mot + " was pardoned"; break;
		case Hukommelse::Megling: t = h.mot.id == f.id ? hvem + " talked sense to me" : h.mot.Kjent() ? meg ? "I calmed " + mot : hvem + " calmed " + mot : "Peace with " + hvem; break;
		default: t = hvem.empty() ? "An old grudge" : "A grudge against " + hvem; break;
		}
		ut.push_back(std::move(t));
	}
	return ut;
}

// ------------------------------------------------ delen MINNER i lagringen. Mangler den, er boken laget av sinnet i hevner, se LesKrig
void Bygd::SkrivMinner(std::ostream& o) const { minner::Skriv(o, minnebok); o << sultet.size() << ' '; for (const int id : sultet) o << id << ' '; }
bool Bygd::LesMinner(std::istream& i)
{
	size_t n = 0; if (!minner::Les(i, minnebok) || !(i >> n) || n > 10000) return false;
	while (n--) { int id = -1; if (!(i >> id) || id < 0) return false; sultet.insert(id); }
	return true;
}
}
