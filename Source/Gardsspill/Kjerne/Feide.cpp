#include "Feide.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::feide
{
using person::Aarsak; using person::Akse; using person::Forhold; using person::Minne;
static_assert(FARE_VENT >= 2 && UTEN_BEVIS < BEVIS && MISTENKT <= UTEN_BEVIS, "spilleren skal rekke å gripe inn, og bare den skyldige kan få bevis mot seg");
static_assert(MINST_VOKSNE >= tall::MINST_FOLK + 2, "et offer og en forvist");

// Ett tall utenfra blir til så mange kast som trengs
struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
	bool Pst(int n) { return Kast(100) < n; }
};
static En* Finn(std::vector<En>& alle, int id) { for (En& e : alle) if (e.id == id && e.voksen) return &e; return nullptr; }
static bool Har(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }
static int T(const Person& p, Akse a) { return p.trekk[int(a)]; }
static bool Tungt(Aarsak a) { return a == Aarsak::Sjalusi || a == Aarsak::Mat || a == Aarsak::Svik || a == Aarsak::Arv || a == Aarsak::Mork; } // en krangel er ikke nok før feiden er gammel
static bool Naere(const En& e, int id) { return e.partner == id || Har(e.familie, id) || person::Til(*e.hvem, id) >= Forhold::Venn; }

int Knapphet(int matdager) { return std::clamp((KNAPP_DAGER - matdager) * 100 / KNAPP_DAGER, 0, 100); }
bool Farlig(uint32_t dal, int id) { return Terning{dal * 31u ^ uint32_t(id) * 2654435761u}.Kast(1000) < FARLIGE; }
int Press(const En& e, int dag, int knapp)
{
	const Person& p = *e.hvem; const bool sorg = p.tap > 0 && p.tapDod && dag - p.tapDag < person::SORG;
	return std::min(100, (e.sulten ? PRESS_SULT : knapp * PRESS_KNAPP / 100) + (e.fryser ? PRESS_FRYS : 0) + std::clamp(MISNOYD - e.humor, 0, PRESS_SINNE) + (sorg ? PRESS_SORG : 0) + (e.farlig ? PRESS_FARLIG : 0));
}

void NyttPar(std::vector<En>& alle, int a, int b, int dag, uint32_t slump)
{
	Terning t{slump}; En *x = Finn(alle, a), *y = Finn(alle, b); if (!x || !y) return;
	for (En& e : alle)
	{
		if (!e.voksen || e.id == a || e.id == b || e.partner >= 0) continue;
		for (auto [kjaer, rival] : {std::pair{x, y}, {y, x}})
		{
			const auto k = e.hvem->kjente.find(kjaer->id); if (k == e.hvem->kjente.end() || k->second.nivaa < Forhold::Venn || Har(e.aldri, kjaer->id) || Har(e.familie, kjaer->id) || Har(e.familie, rival->id)) continue;
			if (t.Pst(std::min(90, (k->second.nivaa == Forhold::NaerVenn ? 75 : 40) * HYPPIGHET / 100))) person::Endre(*e.hvem, rival->id, rival->navn, -(80 + t.Kast(30)), Aarsak::Sjalusi, dag);
		}
	}
}

bool Soner(const Feider& f, int id, int dag) { for (const Straff& s : f.straffer) if (s.id == id && s.dom == Dom::Soner && dag - s.dag < SONING) return true; return false; }

std::vector<int> Mistenkte(const Feider& f)
{
	std::vector<std::pair<int, int>> v; for (const Sak& s : f.saker) for (auto [id, n] : s.mistanke) if (n >= MISTENKT) v.push_back({-n, id});
	std::sort(v.begin(), v.end()); std::vector<int> ut; for (auto [n, id] : v) if (!Har(ut, id)) ut.push_back(id); return ut;
}

static bool Uvisst(const Sak& s) { return !s.avslort || s.domt >= 0; } // den skyldige går fri
bool Utrygg(const Feider& f, int dag) { for (const auto* v : {&f.saker, &f.gamle}) for (const Sak& s : *v) if (!s.skjult && dag >= s.dag && dag - s.dag < UTRYGG) return true; return false; }
bool Tynget(const Feider& f, int id, int dag) { for (const auto* v : {&f.saker, &f.gamle}) for (const Sak& s : *v) if ((s.skyldig == id && Uvisst(s)) || (!s.skjult && Har(s.sorg, id) && dag - s.dag < person::SORG)) return true; return false; }

std::vector<person::Grunn> Humor(const Feider& f, int id, int dag)
{
	std::vector<person::Grunn> g; if (Tynget(f, id, dag)) g.push_back({-8, "Sleeps badly"});
	if (Utrygg(f, dag)) g.push_back({-4, "Afraid after the murder"});
	return g;
}

std::vector<std::string> Historier(const Feider& f, int dag)
{
	std::vector<std::string> ut; for (const Sak& s : f.gamle) if (dag - s.dag >= person::AAR && s.domt < 0) ut.push_back("The children tell stories about who killed " + s.navn); return ut;
}

// ------------------------------------------------ oppgjøret
static Stemme Stem(const En& e, const Sak& s, const En& skyldig, bool igjen, int dag)
{
	const Person& p = *e.hvem; const auto k = p.kjente.find(skyldig.id); const int tall = k == p.kjente.end() ? 0 : k->second.tall; const bool sorg = Har(s.sorg, e.id), glad = e.partner == skyldig.id || Har(e.familie, skyldig.id);
	int mild = tall / 2 + (glad ? 40 : 0) - (sorg ? 45 : 0) + (s.aarsak == Aarsak::Mat ? 20 : 0) + (s.tilstod ? 15 : 0) + (s.sinne ? 20 : 0) + (dag - s.dag > SAK_DAGER ? 20 : 0) - (igjen ? 100 : 0);
	mild += 10 * T(p, Akse::Selskap) - 10 * T(p, Akse::Mot) - 10 * T(p, Akse::Flid) + 10;
	Stemme v; v.id = e.id; v.dom = mild >= 25 ? Dom::Tilgitt : mild >= -20 ? Dom::Soner : Dom::Forvist;
	if (v.dom == Dom::Forvist) v.grunn = igjen ? "It has happened before" : sorg ? "Mourns " + s.navn : tall < 0 ? "Does not trust " + skyldig.navn : "Wants the town to be safe";
	else if (v.dom == Dom::Tilgitt) v.grunn = glad ? "Loves " + skyldig.navn : tall > 0 ? "Is a friend of " + skyldig.navn : s.aarsak == Aarsak::Mat ? "Remembers the hunger" : s.sinne ? "Thinks it was a moment of anger" : "Believes in second chances";
	else v.grunn = s.tilstod ? "Respects the confession" : "Thinks work can make amends";
	return v;
}

static void Oppgjor(Feider& f, Sak& s, std::vector<En>& alle, int dag, Morgen& m)
{
	const int hvem = s.domt >= 0 ? s.domt : s.skyldig; En& skyldig = *Finn(alle, hvem); int antall[3] = {}, voksne = 0; bool igjen = false; for (const Straff& x : f.straffer) igjen |= x.id == hvem;
	for (const En& e : alle) { voksne += e.voksen; if (!e.voksen || e.id == hvem) continue; const Stemme v = Stem(e, s, skyldig, igjen, dag); ++antall[int(v.dom)]; m.stemmer.push_back(v); if (s.domt >= 0 && v.dom != Dom::Tilgitt) s.dommere.push_back(e.id); }
	// flest stemmer, og det mildeste når det er likt. Ingen sendes bort hvis bygda da blir for liten
	Dom d = Dom::Tilgitt; for (Dom x : {Dom::Soner, Dom::Forvist}) if (antall[int(x)] > antall[int(d)]) d = x;
	if (d == Dom::Forvist && (voksne - 1 < tall::MINST_FOLK || m.forvist >= 0)) d = Dom::Soner;
	f.straffer.push_back({hvem, d, dag}); person::Husk(*skyldig.hvem, Minne::Dom, dag, s.navn, int(d)); if (d == Dom::Forvist) m.forvist = hvem;
	Hendelse h; h.slag = Hendelse::Dommen; h.a = hvem; h.b = s.offer; h.dom = d; h.aNavn = skyldig.navn; h.bNavn = s.navn; m.hendelser.push_back(h);
}

// ------------------------------------------------ spor og mistanke
static Hendelse Om(const Sak& s, Hendelse::Slag slag, int a = -1, Aarsak aarsak = Aarsak::Ingen) { Hendelse h; h.slag = slag; h.a = a; h.b = s.offer; h.aarsak = aarsak; h.bNavn = s.navn; if (a >= 0) h.aNavn = a == s.skyldig ? s.skyldigNavn : a == s.domt ? s.domtNavn : ""; return h; }

// Bygda er sikker, men tar feil. Den skyldige går fri, og saken kan få svar mange år senere
static void Overbevist(Sak& s, std::vector<En>& alle, const En& uskyldig, int dag, Morgen& m)
{
	s.avslort = true; s.avslortDag = dag; s.domt = uskyldig.id; s.domtNavn = uskyldig.navn; m.hendelser.push_back(Om(s, Hendelse::Overbevist, uskyldig.id));
	for (En& e : alle) if (e.voksen && e.id != uskyldig.id && e.id != s.skyldig) person::Endre(*e.hvem, uskyldig.id, uskyldig.navn, Har(s.sorg, e.id) ? -50 : -15, Aarsak::Svik, dag);
}

static void Avslor(Sak& s, std::vector<En>& alle, int dag, Morgen& m)
{
	s.avslort = true; s.avslortDag = dag; s.mistanke[s.skyldig] = BEVIS; En& skyldig = *Finn(alle, s.skyldig); person::Husk(*skyldig.hvem, Minne::Drepte, dag, s.navn);
	m.hendelser.push_back(Om(s, Hendelse::Avslort, s.skyldig, s.aarsak));
	for (En& e : alle) if (e.voksen && e.id != s.skyldig) person::Endre(*e.hvem, s.skyldig, skyldig.navn, Har(s.sorg, e.id) ? -60 : -20, Aarsak::Svik, dag);
	for (const auto& [id, n] : s.mistanke) if (id != s.skyldig && n >= MISTENKT) if (const En* u = Finn(alle, id)) { m.hendelser.push_back(Om(s, Hendelse::Renvasket, id)); for (En& e : alle) if (e.voksen && e.id != id) person::Endre(*e.hvem, id, u->navn, 5, Aarsak::Ingen, dag); }
}

static bool Etterforsk(Feider& f, Sak& s, std::vector<En>& alle, int dag, const Natt& natt, Morgen& m, Terning& t) // false når saken er over
{
	if (s.skjult) { if (dag < s.dag) return true; s.skjult = false; m.hendelser.push_back(Om(s, Hendelse::Funnet)); return true; }
	if (s.avslort)
	{
		if (dag <= s.avslortDag) return true;
		if (Har(natt.borte, s.domt >= 0 ? s.domt : s.skyldig)) return true; // ingen dømmes før de er hjemme
		if (Finn(alle, s.domt >= 0 ? s.domt : s.skyldig)) Oppgjor(f, s, alle, dag, m);
		if (s.domt >= 0) f.gamle.push_back(s);
		return false;
	}
	En* skyldig = Finn(alle, s.skyldig);
	if (!skyldig && dag - s.dag < SAK_DAGER && Har(natt.borte, s.skyldig)) { s.snoBorte |= natt.sno != Sno::Ligger || dag - s.dag > SNOSPOR; return true; } // den skyldige er på reise. Bygda vet det ikke, men leter videre når alle er hjemme
	if (!skyldig || dag - s.dag >= SAK_DAGER) { m.hendelser.push_back(Om(s, Hendelse::Uoppklart)); f.gamle.push_back(s); return false; }
	const auto legg = [&](int id, int n)
	{
		if (Har(s.alibi, id)) n = (n + 1) / 2; // noen var sammen med ham, eller sier det
		int& p = s.mistanke[id]; const int var = p; p = std::min(p + n, id == s.skyldig ? BEVIS : UTEN_BEVIS); if (var < MISTENKT && p >= MISTENKT && p < BEVIS) m.hendelser.push_back(Om(s, Hendelse::Mistanke, id));
	};
	const auto ferdig = [&] { if (s.mistanke[s.skyldig] >= BEVIS) Avslor(s, alle, dag, m); return true; };
	// noen klarer ikke å bære på det, og det blir tyngre med tiden
	const Person& p = *skyldig->hvem; const int tilstaa = 1 + (T(p, Akse::Selskap) > 0 ? 2 : 0) + (T(p, Akse::Mot) < 0 ? 2 : 0) + (skyldig->humor < 30 ? 2 : 0) + (dag - s.dag) * 4 / SAK_DAGER;
	if (t.Pst(tilstaa)) { s.tilstod = true; m.hendelser.push_back(Om(s, Hendelse::Tilstod, s.skyldig)); Avslor(s, alle, dag, m); return true; }
	// noen stikker av når folk begynner å snakke
	int voksne = 0; for (const En& e : alle) voksne += e.voksen;
	if (s.mistanke[s.skyldig] >= ROMMER && voksne - 1 >= tall::MINST_FOLK && m.forvist < 0 && t.Pst(ROMMER_SJANSE * (T(p, Akse::Mot) > 0 ? 2 : 1)))
	{
		m.hendelser.push_back(Om(s, Hendelse::Romte, s.skyldig)); Avslor(s, alle, dag, m); m.forvist = s.skyldig; f.romt.push_back({s.skyldig, s.skyldigNavn, s.navn, dag}); return false;
	}
	// en uskyldig er mest mistenkt, og folk er lei av å vente
	if (dag - s.dag >= FEIL_VENT) for (const auto& [id, n] : s.mistanke) if (id != s.skyldig && n >= UTEN_BEVIS && n > s.mistanke[s.skyldig]) if (const En* u = Finn(alle, id); u && t.Pst(FEIL_SJANSE)) { Overbevist(s, alle, *u, dag, m); return true; }
	// fotspor
	s.snoBorte |= natt.sno != Sno::Ligger || dag - s.dag > SNOSPOR;
	if (!s.snoBorte && t.Pst(SNOSJANSE)) { s.snoBorte = true; m.hendelser.push_back(Om(s, Hendelse::Snospor)); legg(s.skyldig, 45); return ferdig(); }
	// løgnen og vitnet
	if (const En* l = Finn(alle, s.logner); l && t.Pst(SPREKKER))
	{
		Hendelse h = Om(s, Hendelse::Lognen, s.logner); h.c = s.skyldig; m.hendelser.push_back(h); std::erase(s.alibi, s.skyldig); s.logner = -1; legg(s.skyldig, 40);
		for (En& e : alle) if (e.voksen && e.id != l->id && e.id != s.skyldig) person::Endre(*e.hvem, l->id, l->navn, -10, Aarsak::Svik, dag);
		return ferdig();
	}
	if (const En* v = Finn(alle, s.vitne); v && t.Pst(SNAKKER + (Har(s.sorg, v->id) ? SNAKKER_GLAD : 0))) { m.hendelser.push_back(Om(s, Hendelse::Snakker, s.vitne)); s.vitne = -1; legg(s.skyldig, 60); return ferdig(); }
	if (!t.Pst(SPOR)) return true;
	if (const En* e = Finn(alle, s.redskap); e && t.Pst(40)) { s.redskap = -1; m.hendelser.push_back(Om(s, Hendelse::Redskap, e->id)); legg(e->id, 30); return ferdig(); }
	if (std::vector<int> andre; t.Pst(35))
	{
		for (const auto& [id, n] : s.mistanke) if (id != s.skyldig && Finn(alle, id)) andre.push_back(id);
		if (!andre.empty()) { legg(andre[size_t(t.Kast(int(andre.size())))], 15 + t.Kast(15)); return true; } // et rykte om en uskyldig
	}
	m.hendelser.push_back(Om(s, t.Pst(50) ? Hendelse::Vitne : Hendelse::Funn)); legg(s.skyldig, 30 + t.Kast(20)); return ferdig();
}

// Et gammelt spor kan gi svaret lenge etterpå, også når alle det gjaldt, er borte
static bool Gammelt(Feider& f, Sak& s, std::vector<En>& alle, int dag, const Natt& natt, Morgen& m, Terning& t) // true når saken har fått svar
{
	if (Har(natt.borte, s.skyldig)) return false; // svaret kommer når den skyldige er hjemme og kan dømmes
	if (dag - s.dag < SAK_DAGER + person::AAR || t.Kast(100 * person::AAR) >= (s.domt >= 0 ? GAMMELT_FEIL : GAMMELT_SPOR)) return false;
	m.hendelser.push_back(Om(s, Hendelse::Gammelt, s.skyldig, s.aarsak));
	if (s.domt >= 0)
	{
		m.hendelser.push_back(Om(s, Hendelse::Angrer, s.domt)); const bool her = Finn(alle, s.domt) != nullptr; std::erase_if(f.straffer, [&](const Straff& x) { return x.id == s.domt && x.dag > s.avslortDag && x.dag <= s.avslortDag + 2; });
		for (En& e : alle) if (e.voksen && e.id != s.domt && e.id != s.skyldig) { if (Har(s.dommere, e.id)) person::Husk(*e.hvem, Minne::Angret, dag, s.domtNavn); if (her) person::Endre(*e.hvem, s.domt, s.domtNavn, 30, Aarsak::Hjelp, dag); }
		s.domt = -1;
	}
	s.avslort = false; if (Finn(alle, s.skyldig)) { std::erase_if(s.mistanke, [&](const auto& x) { return x.first != s.skyldig; }); Avslor(s, alle, dag, m); f.saker.push_back(s); }
	return true;
}

// ------------------------------------------------ hver morgen
Morgen NyMorgen(Feider& f, std::vector<En>& alle, int dag, const Natt& natt, uint32_t slump)
{
	Morgen m; Terning t{slump}; int voksne = 0; for (const En& e : alle) voksne += e.voksen;
	std::vector<Sak> aapne; for (Sak& s : f.saker) if (Etterforsk(f, s, alle, dag, natt, m, t)) aapne.push_back(s);
	f.saker = std::move(aapne);
	for (size_t i = 0; i < f.gamle.size();) { Sak s = f.gamle[i]; if (Gammelt(f, s, alle, dag, natt, m, t)) f.gamle.erase(f.gamle.begin() + long(i)); else ++i; }

	// den som sulter, ser hvem som er mett, og legger det på den han liker dårligst. Bare en han alt er på kant med, får skylden
	for (En& e : alle)
	{
		if (!e.voksen || !e.sulten) continue;
		const En* v = nullptr; int lavest = -1; for (const En& o : alle) if (o.voksen && o.mett && !o.sulten && o.id != e.id && !Naere(e, o.id)) { const auto k = e.hvem->kjente.find(o.id); const int n = k == e.hvem->kjente.end() ? 0 : k->second.tall; if (n < lavest || (!v && n == lavest)) { v = &o; lavest = n; } }
		if (v) person::Endre(*e.hvem, v->id, v->navn, -NID, Aarsak::Mat, dag);
	}

	// er det lite igjen på lageret, ryker de som alt misliker hverandre, sammen om maten før noen sulter
	if (natt.knapp > 0) for (En& e : alle)
	{
		if (!e.voksen || e.sulten || !t.Pst((KNAPP_KRANGEL * natt.knapp + 99) / 100)) continue;
		const En* v = nullptr; int lavest = 0; for (int id : e.naer) if (const auto k = e.hvem->kjente.find(id); k != e.hvem->kjente.end() && k->second.tall < lavest && !Naere(e, id)) if (const En* o = Finn(alle, id)) { v = o; lavest = k->second.tall; }
		if (v) person::Endre(*e.hvem, v->id, v->navn, -KNAPP_VONDT, Aarsak::Mat, dag);
	}
	// de få som er født farlige, henger seg opp i noen uten at noen skjønner hvorfor. Bare én om gangen
	for (En& e : alle) if (e.voksen && e.farlig && t.Pst(NYKK) && std::none_of(f.feider.begin(), f.feider.end(), [&](const Feiden& x) { return x.fra == e.id; }))
	{
		std::vector<const En*> naer; for (int id : e.naer) if (const En* o = Finn(alle, id); o && !Naere(e, id)) naer.push_back(o);
		if (!naer.empty()) { const En* v = naer[size_t(t.Kast(int(naer.size())))]; person::Endre(*e.hvem, v->id, v->navn, -NYKK_VONDT, Aarsak::Mork, dag); }
	}

	// den som har det vondt, lar det gå ut over uvennen like ved. Dårlig humør gjør uvenner til fiender, men vekker ikke noe som nettopp har roet seg. Sult og kulde går ut over alle man ikke liker, også fiender
	for (En& e : alle)
	{
		const bool noed = e.sulten || e.fryser; const int skyld = std::max({e.sulten ? SULTEN : 0, e.fryser ? FRYSER : 0, std::min(SKYLD, (MISNOYD - e.humor + 1) / 2)}); if (!e.voksen || skyld <= 0) continue;
		const En* v = nullptr; int lavest = 0;
		for (int id : e.naer) if (const auto k = e.hvem->kjente.find(id); k != e.hvem->kjente.end() && k->second.tall < lavest && !Naere(e, id) && (noed || (k->second.nivaa == Forhold::Uvenn && !k->second.hat && !Tungt(k->second.aarsak)))) if (const En* o = Finn(alle, id)) { v = o; lavest = k->second.tall; }
		if (v) person::Endre(*e.hvem, v->id, v->navn, -skyld * HYPPIGHET / 100, Aarsak::Krangel, dag);
	}

	const int langt = std::clamp(100 - SPREDT * (voksne - LITEN_BY), LANGT_FRA, 100);
	const std::vector<Feiden> foer = std::move(f.feider); f.feider.clear(); std::vector<Feiden*> farlige;
	for (En& e : alle)
	{
		if (!e.voksen) continue;
		std::vector<int> mot; for (const auto& [id, k] : e.hvem->kjente) if (k.nivaa <= Forhold::Uvenn) mot.push_back(id);
		for (const Feiden& x : foer) if (x.fra == e.id && !Har(mot, x.mot)) mot.push_back(x.mot);
		for (int id : mot)
		{
			const En* o = Finn(alle, id); if (!o) continue;
			Feiden x; x.fra = e.id; x.mot = id; for (const Feiden& y : foer) if (y.fra == x.fra && y.mot == x.mot) x = y;
			auto& k = e.hvem->kjente[id];
			if ((Tungt(k.aarsak) || k.hat >= GAMMEL_FEIDE) && Har(e.naer, id)) person::Endre(*e.hvem, id, o->navn, -HETE, Aarsak::Ingen, dag); // å være nær gjør det verre. Hver for seg går det over
			const int press = Press(e, dag, natt.knapp), humor = e.humor - press / PRESS_HUMOR;
			// venner snakker med den som er sint
			if (int forsok = MEGLERE; x.trinn >= Trussel::Nag) for (size_t n = alle.size(), start = size_t(t.Kast(int(n))), j = 0; j < n && forsok > 0; ++j)
			{
				En& v = alle[(start + j) % n];
				if (!v.voksen || v.id == e.id || v.id == id || person::Til(*e.hvem, v.id) < Forhold::Venn || person::Til(*v.hvem, id) <= Forhold::Uvenn) continue;
				--forsok;
				if (!t.Pst(((x.trinn == Trussel::Nag ? 3 : x.trinn == Trussel::Hat ? 21 : 34) + 3 * T(*v.hvem, Akse::Selskap)) * (Har(e.naer, v.id) ? 100 : langt) / 100 * (200 - natt.knapp) / 200)) continue; // er lageret tomt, har venner halvparten så mye tid til andres krangler
				person::Endre(*e.hvem, id, o->navn, 15 + t.Kast(11), Aarsak::Hjelp, dag); if (x.trinn >= Trussel::Hat && person::Trusselen(*e.hvem, id, humor) < x.trinn) { m.hendelser.push_back({Hendelse::Megling, v.id, e.id}); person::Husk(*v.hvem, Minne::Meglet, dag); } break;
			}
			const Trussel var = x.trinn; Trussel naa = std::min(person::Trusselen(*e.hvem, id, humor), Trussel(std::min(int(var) + 1, int(Trussel::Fare)))); // ett trinn om dagen, så ingen varsler hoppes over
			if (var == Trussel::Fare && naa == Trussel::Hat && humor < person::FARE_HUMOR && k.tall <= person::FARE_TALL + std::min(PRESS_MEST, press / PRESS_SITTER)) naa = var; // en som har mye å bære på, roer seg ikke av én samtale
			x.dager = naa == var ? x.dager + 1 : 1; x.trinn = naa;
			const auto varsle = [&](Hendelse::Slag s) { m.hendelser.push_back({s, e.id, id, -1, k.aarsak}); };
			if (naa > var && (!x.varslet[int(naa)] || dag - x.varslet[int(naa)] >= person::AAR / 2)) { x.varslet[int(naa)] = dag; varsle(naa == Trussel::Nag ? Hendelse::Nag : naa == Trussel::Hat ? Hendelse::Hat : Hendelse::Fare); }
			if (naa == Trussel::Ingen) { if (x.varslet[int(Trussel::Nag)]) varsle(Hendelse::Rolig); continue; }
			f.feider.push_back(x);
		}
	}
	// er den ene på reise, blir det ikke verre, men heller ikke glemt
	const auto finnes = [&](int id) { return Finn(alle, id) || Har(natt.borte, id); };
	for (Feiden x : foer) if ((Har(natt.borte, x.fra) || Har(natt.borte, x.mot)) && finnes(x.fra) && finnes(x.mot)) { x.dager = 0; f.feider.push_back(x); }
	// folk merker noe ved den som er farlig, og mest når det alt er noen hen har hengt seg opp i
	for (const En& e : alle) if (e.voksen && e.farlig)
	{
		const auto x = std::find_if(f.feider.begin(), f.feider.end(), [&](const Feiden& q) { return q.fra == e.id && Finn(alle, q.mot); });
		if (t.Pst(x != f.feider.end() ? 5 * URO : URO)) { m.hendelser.push_back({Hendelse::Uro, e.id, x != f.feider.end() ? x->mot : -1}); break; }
	}
	// slagsmål er langt vanligere enn drap, og et tydelig tegn på hva som kan komme. Høyst ett om dagen
	for (const Feiden& x : f.feider)
	{
		if (Har(natt.borte, x.fra) || Har(natt.borte, x.mot)) continue;
		En &a = *Finn(alle, x.fra), &b = *Finn(alle, x.mot); if (!Har(a.naer, x.mot) || !t.Pst(x.trinn == Trussel::Nag ? SLAASS : SLAASS_HAT)) continue;
		for (En* e : {&a, &b}) e->hvem->helse = std::max(std::min(e->hvem->helse, SAAR), e->hvem->helse - BLAMERKER); // ingen dør av det
		m.hendelser.push_back({Hendelse::Slagsmaal, a.id, b.id, -1, a.hvem->kjente[b.id].aarsak}); person::Endre(*b.hvem, a.id, a.navn, -SLAASS_SINNE, Aarsak::Krangel, dag); break;
	}
	for (Feiden& x : f.feider) if (x.trinn == Trussel::Fare && x.dager > FARE_VENT && Har(Finn(alle, x.fra)->naer, x.mot) && x.varslet[1] && x.varslet[2] && dag - x.varslet[3] >= FARE_VENT) farlige.push_back(&x);
	if (farlige.empty() || natt.rolig || m.forvist >= 0 || !f.saker.empty() || voksne < MINST_VOKSNE || dag - f.sistMord < FRED) return m;

	Feiden& x = *farlige[size_t(t.Kast(int(farlige.size())))]; En &a = *Finn(alle, x.fra), &b = *Finn(alle, x.mot); if (!t.Pst(std::min(90, FARE_SJANSE * HYPPIGHET / 100))) return m;
	// noen kan gripe inn: en venn av en av dem som er i nærheten, eller en vakt
	std::vector<const En*> kan; for (const En& e : alle) if (e.voksen && e.id != a.id && e.id != b.id && (Har(b.naer, e.id) || Har(a.naer, e.id)) && Naere(e, b.id)) kan.push_back(&e);
	const En* hjelper = !kan.empty() && t.Pst(GRIPER_INN) ? kan[size_t(t.Kast(int(kan.size())))] : nullptr;
	const bool stoppet = hjelper || t.Pst(std::min(80, 35 * natt.vakter)); const Aarsak hvorfor = a.hvem->kjente[b.id].aarsak;
	if (stoppet || !t.Pst(DODELIG))
	{
		// det gikk bra, og alle vet det. Sjokket tar det verste av sinnet
		if (!stoppet) b.hvem->helse = std::min(b.hvem->helse, SAAR);
		m.hendelser.push_back({Hendelse::Angrep, a.id, b.id, hjelper ? hjelper->id : -1, hvorfor});
		person::Endre(*a.hvem, b.id, b.navn, 60, Aarsak::Hjelp, dag); person::Endre(*b.hvem, a.id, a.navn, -50, Aarsak::Svik, dag); for (En& e : alle) if (e.voksen && e.id != a.id && e.id != b.id) person::Endre(*e.hvem, a.id, a.navn, Naere(e, b.id) ? -25 : -8, Aarsak::Svik, dag);
		x.dager = 0; return m;
	}
	Sak s; s.offer = b.id; s.skyldig = a.id; s.dag = dag; s.navn = b.navn; s.skyldigNavn = a.navn; s.aarsak = hvorfor; s.sinne = !Tungt(hvorfor);
	for (const En& e : alle) if (e.voksen && e.id != b.id) { if (Naere(e, b.id) && e.id != a.id) s.sorg.push_back(e.id); const Forhold n = person::Til(*e.hvem, b.id); if (n <= Forhold::Uvenn) s.mistanke[e.id] = n == Forhold::Fiende ? 35 : 20; }
	f.sistMord = dag; m.dod = b.id; std::erase_if(f.feider, [&](const Feiden& y) { return y.fra == s.offer || y.mot == s.offer; });
	for (const En& e : alle) if (e.voksen && e.id != a.id && std::any_of(e.naer.begin(), e.naer.end(), [&](int n) { return n != b.id && n != a.id; })) s.alibi.push_back(e.id);
	if (b.ute) { s.skjult = m.savnet = true; s.dag = dag + 1 + t.Kast(FUNNET_SENT); m.hendelser.push_back(Om(s, Hendelse::Savnet)); }
	const bool sett = !s.skjult && t.Pst(SETT); if (!s.skjult) m.hendelser.push_back(Om(s, Hendelse::Mord, sett ? a.id : -1, sett ? hvorfor : Aarsak::Ingen));
	if (!sett)
	{
		std::vector<int> saa, andre; for (const En& e : alle) if (e.voksen && e.id != a.id && e.id != b.id) { andre.push_back(e.id); if ((Har(e.naer, a.id) || Har(e.naer, b.id)) && (T(*e.hvem, Akse::Mot) < 0 || Naere(e, a.id))) saa.push_back(e.id); if (s.logner < 0 && Naere(e, a.id) && !Naere(e, b.id) && t.Pst(LYVER)) s.logner = e.id; }
		std::erase(saa, s.logner); if (!saa.empty() && t.Pst(VITNE)) s.vitne = saa[size_t(t.Kast(int(saa.size())))]; // redd, eller glad i den skyldige
		if (s.logner >= 0) s.alibi.push_back(a.id);
		if (t.Pst(REDSKAP)) s.redskap = t.Pst(REDSKAP_FEIL) && !andre.empty() ? andre[size_t(t.Kast(int(andre.size())))] : a.id;
	}
	if (sett) { b.voksen = false; Avslor(s, alle, dag, m); b.voksen = true; } // den døde skal ikke mene noe
	f.saker.push_back(s); return m;
}

// ------------------------------------------------ lagring. Et tomt navn skrives som en strek
static std::string Ord(std::string s) { std::replace(s.begin(), s.end(), ' ', '_'); return s.empty() ? "-" : s; }
static bool Ord(std::istream& i, std::string& s) { i >> s; if (s == "-") s.clear(); std::replace(s.begin(), s.end(), '_', ' '); return bool(i); }
static bool Antall(std::istream& i, int& n) { i >> n; return i && n >= 0 && n <= 10000; }

static void Skriv(std::ostream& o, const Sak& s)
{
	o << s.offer << ' ' << s.skyldig << ' ' << s.dag << ' ' << Ord(s.navn) << ' ' << Ord(s.skyldigNavn) << ' ' << int(s.aarsak) << ' ' << s.sinne << ' ' << s.skjult << ' ' << s.snoBorte << ' ' << s.vitne << ' ' << s.redskap << ' ' << s.logner << ' ' << s.domt << ' ' << Ord(s.domtNavn) << ' ' << s.avslort << ' ' << s.tilstod << ' ' << s.avslortDag << ' ';
	o << s.mistanke.size() << ' '; for (auto [id, n] : s.mistanke) o << id << ' ' << n << ' ';
	for (const auto* v : {&s.sorg, &s.alibi, &s.dommere}) { o << v->size() << ' '; for (int id : *v) o << id << ' '; }
}

static bool Les(std::istream& i, Sak& s)
{
	int a = 0, k = 0; i >> s.offer >> s.skyldig >> s.dag; if (!Ord(i, s.navn) || !Ord(i, s.skyldigNavn)) return false;
	i >> a >> s.sinne >> s.skjult >> s.snoBorte >> s.vitne >> s.redskap >> s.logner >> s.domt; if (!Ord(i, s.domtNavn)) return false;
	i >> s.avslort >> s.tilstod >> s.avslortDag; if (!i || a < 0 || a >= int(Aarsak::Antall)) return false;
	s.aarsak = Aarsak(a); if (!Antall(i, k)) return false;
	while (k--) { int id = 0, p = 0; i >> id >> p; if (!i || p < 0 || p > BEVIS) return false; s.mistanke[id] = p; }
	for (auto* v : {&s.sorg, &s.alibi, &s.dommere}) { if (!Antall(i, k)) return false; while (k--) { int id = 0; i >> id; if (!i) return false; v->push_back(id); } }
	return true;
}

void Skriv(std::ostream& o, const Feider& f)
{
	o << f.sistMord << ' ' << f.feider.size() << ' '; for (const Feiden& x : f.feider) { o << x.fra << ' ' << x.mot << ' ' << int(x.trinn) << ' ' << x.dager << ' '; for (int v : x.varslet) o << v << ' '; }
	for (const auto* v : {&f.saker, &f.gamle}) { o << v->size() << ' '; for (const Sak& s : *v) Skriv(o, s); }
	o << f.straffer.size() << ' '; for (const Straff& s : f.straffer) o << s.id << ' ' << int(s.dom) << ' ' << s.dag << ' ';
	o << f.romt.size() << ' '; for (const Romling& r : f.romt) o << r.id << ' ' << Ord(r.navn) << ' ' << Ord(r.offer) << ' ' << r.dag << ' ';
}

bool Les(std::istream& i, Feider& ut)
{
	Feider f; int n = 0, k = 0; i >> f.sistMord; if (!Antall(i, n)) return false;
	while (n--) { Feiden x; i >> x.fra >> x.mot >> k >> x.dager; for (int& v : x.varslet) i >> v; if (!i || k < 0 || k > int(Trussel::Fare)) return false; x.trinn = Trussel(k); f.feider.push_back(x); }
	for (auto* v : {&f.saker, &f.gamle}) { if (!Antall(i, n)) return false; while (n--) { Sak s; if (!Les(i, s)) return false; v->push_back(s); } }
	if (!Antall(i, n)) return false;
	while (n--) { Straff s; i >> s.id >> k >> s.dag; if (!i || k < 0 || k >= int(Dom::Antall)) return false; s.dom = Dom(k); f.straffer.push_back(s); }
	if (!Antall(i, n)) return false;
	while (n--) { Romling r; i >> r.id; if (!Ord(i, r.navn) || !Ord(i, r.offer)) return false; i >> r.dag; if (!i) return false; f.romt.push_back(r); }
	ut = std::move(f); return true;
}

// ------------------------------------------------ tekst
const char* Domnavn(Dom d) { return d == Dom::Tilgitt ? "Forgive" : d == Dom::Soner ? "Make amends" : "Send away"; }

std::string Tekst(const Hendelse& h, const std::string& a_, const std::string& b_, const std::string& c)
{
	const std::string &a = a_.empty() ? h.aNavn : a_, &b = b_.empty() ? h.bNavn : b_;
	const char* hvorfor = person::Aarsaktekst(h.aarsak); const std::string fordi = *hvorfor ? std::string(" ") + hvorfor : "";
	switch (h.slag)
	{
	case Hendelse::Nag: return a + " holds a grudge against " + b + fordi;
	case Hendelse::Hat: return a + " is consumed by hatred for " + b + ". Keep them apart";
	case Hendelse::Fare: return a + " could do something terrible to " + b + ". Keep them apart now";
	case Hendelse::Rolig: return a + " no longer hates " + b;
	case Hendelse::Megling: return a + " talked sense into " + b;
	case Hendelse::Angrep: return a + " attacked " + b + (c.empty() ? ", who got away" : ", but " + c + " stepped in");
	case Hendelse::Slagsmaal: return a + " and " + b + " got into a fight" + fordi;
	case Hendelse::Uro: return h.b < 0 ? "People go quiet when " + a + " walks by" : a + " was seen standing outside " + b + "'s door in the night";
	case Hendelse::Mord: return h.a < 0 ? b + " was murdered. No one knows who did it" : b + " was murdered by " + a + fordi;
	case Hendelse::Vitne: return "Someone saw something the night " + b + " died";
	case Hendelse::Funn: return "A clue was found where " + b + " died";
	case Hendelse::Mistanke: return "People suspect that " + a + " killed " + b;
	case Hendelse::Tilstod: return a + " confessed to killing " + b;
	case Hendelse::Avslort: return "The truth is out: " + a + " killed " + b + fordi;
	case Hendelse::Dommen: return h.dom == Dom::Tilgitt ? "The town has forgiven " + a : h.dom == Dom::Soner ? "The town decided that " + a + " must make amends" : "The town sent " + a + " away";
	case Hendelse::Uoppklart: return "No one ever found out who killed " + b;
	case Hendelse::Renvasket: return a + " was innocent all along";
	case Hendelse::Savnet: return b + " did not come home last night";
	case Hendelse::Funnet: return b + " was found dead, far from town. It was murder";
	case Hendelse::Snospor: return "Someone found footprints in the snow where " + b + " died";
	case Hendelse::Snakker: return a + " has kept quiet, but now tells what happened to " + b;
	case Hendelse::Redskap: return "A tool that belongs to " + a + " has been washed a little too well";
	case Hendelse::Lognen: return a + " admits to lying for " + c;
	case Hendelse::Overbevist: return "The town is certain that " + a + " killed " + b;
	case Hendelse::Romte: return a + " fled in the night";
	case Hendelse::Gammelt: return "An old clue gives the answer: " + a + " killed " + b + fordi;
	case Hendelse::Angrer: return a + " was innocent. The town blamed the wrong person";
	default: return "";
	}
}
}
