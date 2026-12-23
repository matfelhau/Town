#include "Feide.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::feide
{
using person::Aarsak; using person::Akse; using person::Forhold; using person::Minne;
static_assert(FARE_VENT >= 2 && UTEN_BEVIS < BEVIS && MISTENKT <= UTEN_BEVIS, "spilleren skal rekke å gripe inn, og ingen uskyldig skal dømmes");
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
static bool Tungt(Aarsak a) { return a == Aarsak::Sjalusi || a == Aarsak::Mat || a == Aarsak::Svik; } // en krangel er ikke nok før feiden er gammel
static bool Naere(const En& e, int id) { return e.partner == id || Har(e.familie, id) || person::Til(*e.hvem, id) >= Forhold::Venn; }

void NyttPar(std::vector<En>& alle, int a, int b, int dag, uint32_t slump)
{
	Terning t{slump}; En *x = Finn(alle, a), *y = Finn(alle, b); if (!x || !y) return;
	for (En& e : alle)
	{
		if (!e.voksen || e.id == a || e.id == b || e.partner >= 0) continue;
		for (auto [kjaer, rival] : {std::pair{x, y}, {y, x}})
		{
			const auto k = e.hvem->kjente.find(kjaer->id); if (k == e.hvem->kjente.end() || k->second.nivaa < Forhold::Venn || Har(e.familie, kjaer->id) || Har(e.familie, rival->id)) continue;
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

// ------------------------------------------------ oppgjøret
static Stemme Stem(const En& e, const Sak& s, const En& skyldig, bool igjen)
{
	const Person& p = *e.hvem; const auto k = p.kjente.find(s.skyldig); const int tall = k == p.kjente.end() ? 0 : k->second.tall; const bool sorg = Har(s.sorg, e.id), glad = e.partner == s.skyldig || Har(e.familie, s.skyldig);
	int mild = tall / 2 + (glad ? 40 : 0) - (sorg ? 45 : 0) + (s.aarsak == Aarsak::Mat ? 20 : 0) + (s.tilstod ? 15 : 0) - (igjen ? 100 : 0);
	mild += 10 * T(p, Akse::Selskap) - 10 * T(p, Akse::Mot) - 10 * T(p, Akse::Flid) + 10;
	Stemme v; v.id = e.id; v.dom = mild >= 25 ? Dom::Tilgitt : mild >= -20 ? Dom::Soner : Dom::Forvist;
	if (v.dom == Dom::Forvist) v.grunn = igjen ? "It has happened before" : sorg ? "Grieves for " + s.navn : tall < 0 ? "Does not trust " + skyldig.navn : "Wants the village to be safe";
	else if (v.dom == Dom::Tilgitt) v.grunn = glad ? "Loves " + skyldig.navn : tall > 0 ? "Is a friend of " + skyldig.navn : s.aarsak == Aarsak::Mat ? "Remembers the hunger" : "Believes in second chances";
	else v.grunn = s.tilstod ? "Respects the confession" : "Thinks work can make amends";
	return v;
}

static void Oppgjor(Feider& f, const Sak& s, std::vector<En>& alle, int dag, Morgen& m)
{
	En& skyldig = *Finn(alle, s.skyldig); int antall[3] = {}, voksne = 0; bool igjen = false; for (const Straff& x : f.straffer) igjen |= x.id == s.skyldig;
	for (const En& e : alle) { voksne += e.voksen; if (!e.voksen || e.id == s.skyldig) continue; const Stemme v = Stem(e, s, skyldig, igjen); ++antall[int(v.dom)]; m.stemmer.push_back(v); }
	// flest stemmer, og det mildeste når det er likt. Ingen sendes bort hvis bygda da blir for liten
	Dom d = Dom::Tilgitt; for (Dom x : {Dom::Soner, Dom::Forvist}) if (antall[int(x)] > antall[int(d)]) d = x;
	if (d == Dom::Forvist && voksne - 1 < tall::MINST_FOLK) d = Dom::Soner;
	f.straffer.push_back({s.skyldig, d, dag}); person::Husk(*skyldig.hvem, Minne::Dom, dag, s.navn, int(d)); if (d == Dom::Forvist) m.forvist = s.skyldig;
	Hendelse h; h.slag = Hendelse::Dommen; h.a = s.skyldig; h.b = s.offer; h.dom = d; m.hendelser.push_back(h);
}

// ------------------------------------------------ spor og mistanke
static void Avslor(Sak& s, std::vector<En>& alle, int dag, Morgen& m)
{
	s.avslort = true; s.avslortDag = dag; s.mistanke[s.skyldig] = BEVIS; En& skyldig = *Finn(alle, s.skyldig); person::Husk(*skyldig.hvem, Minne::Drepte, dag, s.navn);
	m.hendelser.push_back({Hendelse::Avslort, s.skyldig, s.offer, -1, s.aarsak});
	for (En& e : alle) if (e.voksen && e.id != s.skyldig) person::Endre(*e.hvem, s.skyldig, skyldig.navn, Har(s.sorg, e.id) ? -60 : -20, Aarsak::Svik, dag);
	for (const auto& [id, n] : s.mistanke) if (id != s.skyldig && n >= MISTENKT) if (const En* u = Finn(alle, id)) { m.hendelser.push_back({Hendelse::Renvasket, id, s.offer}); for (En& e : alle) if (e.voksen && e.id != id) person::Endre(*e.hvem, id, u->navn, 5, Aarsak::Ingen, dag); }
}

static bool Etterforsk(Feider& f, Sak& s, std::vector<En>& alle, int dag, Morgen& m, Terning& t) // false når saken er over
{
	En* skyldig = Finn(alle, s.skyldig);
	if (!skyldig || (!s.avslort && dag - s.dag >= SAK_DAGER)) { if (!s.avslort) m.hendelser.push_back({Hendelse::Uoppklart, -1, s.offer}); return false; }
	if (s.avslort) { if (dag <= s.avslortDag) return true; Oppgjor(f, s, alle, dag, m); return false; }
	const auto legg = [&](int id, int n) { int& p = s.mistanke[id]; const int var = p; p = std::min(p + n, id == s.skyldig ? BEVIS : UTEN_BEVIS); if (var < MISTENKT && p >= MISTENKT && p < BEVIS) m.hendelser.push_back({Hendelse::Mistanke, id, s.offer}); };
	// noen klarer ikke å bære på det
	const Person& p = *skyldig->hvem; const int tilstaa = 1 + (T(p, Akse::Selskap) > 0 ? 2 : 0) + (T(p, Akse::Mot) < 0 ? 2 : 0) + (skyldig->humor < 30 ? 2 : 0);
	if (t.Pst(tilstaa)) { s.tilstod = true; m.hendelser.push_back({Hendelse::Tilstod, s.skyldig, s.offer}); Avslor(s, alle, dag, m); return true; }
	if (!t.Pst(SPOR)) return true;
	if (std::vector<int> andre; t.Pst(35))
	{
		for (const auto& [id, n] : s.mistanke) if (id != s.skyldig && Finn(alle, id)) andre.push_back(id);
		if (!andre.empty()) { legg(andre[size_t(t.Kast(int(andre.size())))], 15 + t.Kast(15)); return true; } // et rykte om en uskyldig
	}
	m.hendelser.push_back({t.Pst(50) ? Hendelse::Vitne : Hendelse::Funn, -1, s.offer}); legg(s.skyldig, 30 + t.Kast(20)); if (s.mistanke[s.skyldig] >= BEVIS) Avslor(s, alle, dag, m);
	return true;
}

// ------------------------------------------------ hver morgen
Morgen NyMorgen(Feider& f, std::vector<En>& alle, int dag, bool rolig, int vakter, uint32_t slump)
{
	Morgen m; Terning t{slump}; int voksne = 0; for (const En& e : alle) voksne += e.voksen;
	std::vector<Sak> aapne; for (Sak& s : f.saker) if (Etterforsk(f, s, alle, dag, m, t)) aapne.push_back(s);
	f.saker = std::move(aapne);

	// den som sulter, ser hvem som er mett, og legger det på den han liker dårligst. Bare en han alt er på kant med, får skylden
	for (En& e : alle)
	{
		if (!e.voksen || !e.sulten) continue;
		const En* v = nullptr; int lavest = -1; for (const En& o : alle) if (o.voksen && o.mett && !o.sulten && o.id != e.id && !Naere(e, o.id)) { const auto k = e.hvem->kjente.find(o.id); const int n = k == e.hvem->kjente.end() ? 0 : k->second.tall; if (n < lavest || (!v && n == lavest)) { v = &o; lavest = n; } }
		if (v) person::Endre(*e.hvem, v->id, v->navn, -NID, Aarsak::Mat, dag);
	}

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
			// venner snakker med den som er sint
			if (x.trinn >= Trussel::Nag) for (En& v : alle)
			{
				if (!v.voksen || v.id == e.id || v.id == id || person::Til(*e.hvem, v.id) < Forhold::Venn || person::Til(*v.hvem, id) <= Forhold::Uvenn) continue;
				if (!t.Pst((x.trinn == Trussel::Nag ? 3 : x.trinn == Trussel::Hat ? 14 : 24) + 3 * T(*v.hvem, Akse::Selskap))) continue;
				person::Endre(*e.hvem, id, o->navn, 15 + t.Kast(11), Aarsak::Hjelp, dag); if (x.trinn >= Trussel::Hat && person::Trusselen(*e.hvem, id, e.humor) < x.trinn) { m.hendelser.push_back({Hendelse::Megling, v.id, e.id}); person::Husk(*v.hvem, Minne::Meglet, dag); } break;
			}
			const Trussel var = x.trinn, naa = std::min(person::Trusselen(*e.hvem, id, e.humor), Trussel(std::min(int(var) + 1, int(Trussel::Fare)))); // ett trinn om dagen, så ingen varsler hoppes over
			x.dager = naa == var ? x.dager + 1 : 1; x.trinn = naa;
			const auto varsle = [&](Hendelse::Slag s) { m.hendelser.push_back({s, e.id, id, -1, k.aarsak}); };
			if (naa > var && (!x.varslet[int(naa)] || dag - x.varslet[int(naa)] >= person::AAR / 2)) { x.varslet[int(naa)] = dag; varsle(naa == Trussel::Nag ? Hendelse::Nag : naa == Trussel::Hat ? Hendelse::Hat : Hendelse::Fare); }
			if (naa == Trussel::Ingen) { if (x.varslet[int(Trussel::Nag)]) varsle(Hendelse::Rolig); continue; }
			f.feider.push_back(x);
		}
	}
	for (Feiden& x : f.feider) if (x.trinn == Trussel::Fare && Har(Finn(alle, x.fra)->naer, x.mot) && x.dager > FARE_VENT && x.varslet[1] && x.varslet[2] && dag - x.varslet[3] >= FARE_VENT) farlige.push_back(&x);
	if (farlige.empty() || rolig || !f.saker.empty() || voksne < MINST_VOKSNE || dag - f.sistMord < FRED) return m;

	Feiden& x = *farlige[size_t(t.Kast(int(farlige.size())))]; En &a = *Finn(alle, x.fra), &b = *Finn(alle, x.mot); if (!t.Pst(std::min(90, FARE_SJANSE * HYPPIGHET / 100))) return m;
	// noen kan gripe inn: en venn av en av dem som er i nærheten, eller en vakt
	const En* hjelper = nullptr; for (const En& e : alle) if (e.voksen && e.id != a.id && e.id != b.id && (Har(b.naer, e.id) || Har(a.naer, e.id)) && Naere(e, b.id) && t.Pst(40)) { hjelper = &e; break; }
	const bool stoppet = hjelper || t.Pst(std::min(80, 35 * vakter)); const Aarsak hvorfor = a.hvem->kjente[b.id].aarsak;
	if (stoppet || !t.Pst(DODELIG))
	{
		// det gikk bra, og alle vet det. Sjokket tar det verste av sinnet
		if (!stoppet) b.hvem->helse = std::min(b.hvem->helse, SAAR);
		m.hendelser.push_back({Hendelse::Angrep, a.id, b.id, hjelper ? hjelper->id : -1, hvorfor});
		person::Endre(*a.hvem, b.id, b.navn, 60, Aarsak::Hjelp, dag); person::Endre(*b.hvem, a.id, a.navn, -50, Aarsak::Svik, dag); for (En& e : alle) if (e.voksen && e.id != a.id && e.id != b.id) person::Endre(*e.hvem, a.id, a.navn, Naere(e, b.id) ? -25 : -8, Aarsak::Svik, dag);
		x.dager = 0; return m;
	}
	Sak s; s.offer = b.id; s.skyldig = a.id; s.dag = dag; s.navn = b.navn; s.aarsak = hvorfor;
	for (const En& e : alle) if (e.voksen && e.id != b.id) { if (Naere(e, b.id) && e.id != a.id) s.sorg.push_back(e.id); const Forhold n = person::Til(*e.hvem, b.id); if (n <= Forhold::Uvenn) s.mistanke[e.id] = n == Forhold::Fiende ? 35 : 20; }
	f.sistMord = dag; m.dod = b.id; std::erase_if(f.feider, [&](const Feiden& y) { return y.fra == s.offer || y.mot == s.offer; });
	const bool sett = t.Pst(SETT); m.hendelser.push_back({Hendelse::Mord, sett ? a.id : -1, b.id, -1, sett ? hvorfor : Aarsak::Ingen}); if (sett) { b.voksen = false; Avslor(s, alle, dag, m); b.voksen = true; } // den døde skal ikke mene noe
	f.saker.push_back(s); return m;
}

// ------------------------------------------------ lagring. Et tomt navn skrives som en strek
void Skriv(std::ostream& o, const Feider& f)
{
	o << f.sistMord << ' ' << f.feider.size() << ' '; for (const Feiden& x : f.feider) { o << x.fra << ' ' << x.mot << ' ' << int(x.trinn) << ' ' << x.dager << ' '; for (int v : x.varslet) o << v << ' '; }
	o << f.saker.size() << ' ';
	for (const Sak& s : f.saker)
	{
		o << s.offer << ' ' << s.skyldig << ' ' << s.dag << ' ' << (s.navn.empty() ? "-" : s.navn) << ' ' << int(s.aarsak) << ' ' << s.avslort << ' ' << s.tilstod << ' ' << s.avslortDag << ' ';
		o << s.mistanke.size() << ' '; for (auto [id, n] : s.mistanke) o << id << ' ' << n << ' ';
		o << s.sorg.size() << ' '; for (int id : s.sorg) o << id << ' ';
	}
	o << f.straffer.size() << ' '; for (const Straff& s : f.straffer) o << s.id << ' ' << int(s.dom) << ' ' << s.dag << ' ';
}

bool Les(std::istream& i, Feider& ut)
{
	Feider f; int n = 0, k = 0; const auto antall = [&](int& x) { i >> x; return i && x >= 0 && x <= 10000; };
	i >> f.sistMord; if (!antall(n)) return false;
	while (n--) { Feiden x; i >> x.fra >> x.mot >> k >> x.dager; for (int& v : x.varslet) i >> v; if (!i || k < 0 || k > int(Trussel::Fare)) return false; x.trinn = Trussel(k); f.feider.push_back(x); }
	if (!antall(n)) return false;
	while (n--)
	{
		Sak s; int a = 0; i >> s.offer >> s.skyldig >> s.dag >> s.navn >> a >> s.avslort >> s.tilstod >> s.avslortDag; if (!i || a < 0 || a >= int(Aarsak::Antall)) return false;
		if (s.navn == "-") s.navn.clear();
		s.aarsak = Aarsak(a);
		if (!antall(k)) return false;
		while (k--) { int id = 0, p = 0; i >> id >> p; if (!i || p < 0 || p > BEVIS) return false; s.mistanke[id] = p; }
		if (!antall(k)) return false;
		while (k--) { int id = 0; i >> id; if (!i) return false; s.sorg.push_back(id); }
		f.saker.push_back(s);
	}
	if (!antall(n)) return false;
	while (n--) { Straff s; i >> s.id >> k >> s.dag; if (!i || k < 0 || k >= int(Dom::Antall)) return false; s.dom = Dom(k); f.straffer.push_back(s); }
	ut = std::move(f); return true;
}

// ------------------------------------------------ tekst
const char* Domnavn(Dom d) { return d == Dom::Tilgitt ? "Forgive" : d == Dom::Soner ? "Make amends" : "Send away"; }

std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b, const std::string& c)
{
	const char* hvorfor = person::Aarsaktekst(h.aarsak); const std::string fordi = *hvorfor ? std::string(" ") + hvorfor : "";
	switch (h.slag)
	{
	case Hendelse::Nag: return a + " holds a grudge against " + b + fordi;
	case Hendelse::Hat: return a + " is consumed by hatred for " + b + ". Keep them apart";
	case Hendelse::Fare: return a + " could do something terrible to " + b + ". Keep them apart!";
	case Hendelse::Rolig: return a + " no longer hates " + b;
	case Hendelse::Megling: return a + " talked sense into " + b;
	case Hendelse::Angrep: return a + " attacked " + b + (c.empty() ? ", who got away" : ", but " + c + " stepped in");
	case Hendelse::Mord: return h.a < 0 ? b + " was murdered. Nobody knows who did it" : b + " was murdered by " + a + fordi;
	case Hendelse::Vitne: return "Someone saw something the night " + b + " died";
	case Hendelse::Funn: return "A clue was found where " + b + " died";
	case Hendelse::Mistanke: return "People suspect that " + a + " killed " + b;
	case Hendelse::Tilstod: return a + " confessed to killing " + b;
	case Hendelse::Avslort: return "The truth is out: " + a + " killed " + b + fordi;
	case Hendelse::Dommen: return h.dom == Dom::Tilgitt ? "The village has forgiven " + a : h.dom == Dom::Soner ? "The village decided that " + a + " must make amends" : "The village sent " + a + " away";
	case Hendelse::Uoppklart: return "Nobody ever found out who killed " + b;
	case Hendelse::Renvasket: return a + " was innocent all along";
	default: return "";
	}
}
}
