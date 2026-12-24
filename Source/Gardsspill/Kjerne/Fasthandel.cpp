#include "Bygd.h"

#include <algorithm>

// Bygda og den faste handelen: siden på skjermen, varene inn og ut, og hva som skjer hver morgen. Reglene står i Byhandel
namespace gard
{
byskjerm::Handelsside Bygd::Handelssiden(int by, const byhandel::Vilkaar& v, bool stemmer) const // bare det bygda vet
{
	using byhandel::Hinder; byskjerm::Handelsside p; const Hinder h = byhandel::Hindrer(byhandel, utland, Vi(), by); p.v = v; p.vet = byhandel::Vet(byhandel, by, Dag());
	if (const auto i = byhandel.avtaler.find(by); i != byhandel.avtaler.end()) { const byhandel::Avtale& a = i->second; p.v = a.v; p.avtale = true; p.slutt = a.slutt; p.venter = a.venter >= 0; p.siden = a.siden; p.neste = a.neste; p.handler = a.handler; p.uteblitt = a.uteblitt; }
	else if (const auto s = byhandel.spurt.find(by); s != byhandel.spurt.end()) p.v = s->second.v;
	else p.v.faarAntall = byhandel::Pris(byhandel, utland, by, v.gir, v.girAntall, v.faar, Dag());
	p.kan = byhandel::KanGi(Vi(), p.v); p.hvorfor = byhandel::Tekst(h); if (!stemmer) return p;
	avgjorelse::Spm om = OmAllianse(by); om.slag = avgjorelse::Slag::Handel; const avgjorelse::Utfall u = Stemmer(by, avgjorelse::Slag::Handel, p.v.gir == nabo::Mat); p.ja = u.stemmer[1]; p.nei = u.stemmer[0]; if (h == Hinder::Ingen && u.valg != 1) p.hvorfor = "Most of the adults say no";
	for (const avgjorelse::Svar& s : u.svar) for (const Folk& f : folk) if (f.id == s.id) p.stemmer.push_back({f.navn, s.valg == 1, s.poeng, tegn::Hvorfor(tegnbok, s, om)});
	std::stable_sort(p.stemmer.begin(), p.stemmer.end(), [](const auto& a, const auto& b) { return a.ja != b.ja ? !a.ja : a.poeng > b.poeng; }); return p; // de som er imot først, som for alliansene
}

void Bygd::Fortell(const byhandel::Nytt& n)
{
	byskjerm::Linje l; l.dag = Dag(); l.hendte = n.dag; l.by = n.by; l.slag = byhandel::Slaget(n); l.ord = byhandel::Tekst(utland, n); dagbok.Legg(l); bynytt.push_back(l);
}

// Varene fra hvert bytte går gjennom det samme regnskapet som annen handel
void Bygd::Fastbytte(const std::vector<byhandel::Nytt>& l)
{
	for (const byhandel::Nytt& n : l)
	{
		if (n.slag == byhandel::Nytt::Byttet) { int tar[nabo::GODS] = {}, faar[nabo::GODS] = {}; tar[n.v.gir] = n.v.girAntall; faar[n.v.faar] = n.v.faarAntall; Betal(tar); Motta(faar); ++teller.handler; allianse::Handlet(allianser, utland, n.by, Dag()); }
		Fortell(n);
	}
}
void Bygd::Handelsfrist() { Fastbytte(byhandel::Frist(byhandel, utland, Vi())); }
void Bygd::Handelsmorgen()
{
	Fastbytte(byhandel::NyMorgen(byhandel, utland, Vi())); Fastbytte(byhandel::Bytt(byhandel, utland, Vi()));
	for (const auto& [by, a] : byhandel.avtaler) if (a.venter == Dag()) { byhandel::Nytt n; n.slag = byhandel::Nytt::Venter; n.by = by; n.dag = Dag(); n.v = a.v; Fortell(n); }
}
}
