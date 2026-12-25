// Lovene koblet til bygda: hvem som stemmer og hva de vet, det som skjer hver morgen, og stedene der bygda spør om en lov. Reglene står i Lov.h, og matloven brukes i Bystyre.cpp
#include "Bygd.h"
#include <algorithm>
#include <iterator>

namespace gard
{
using lov::Lov; using selvstyre::Omraade;

// Området loven hører til. Bestemmer spilleren over det, gjelder ikke loven, og ingen tar den opp
static Omraade Omraadet(Lov l) { return l == Lov::Mat ? Omraade::Mat : l == Lov::Ekteskap ? Omraade::Venner : Omraade::Forsvar; }
int Bygd::Loven(Lov l) const { return Folkene(Omraadet(l)) ? lov::Gjelder(vedtatt, l) : 0; }

std::vector<lov::Borger> Bygd::Velgerne() const
{
	std::map<int, const Folk*> alle; for (const Folk& f : folk) alle[f.id] = &f; for (const Ferd& q : ferder) for (const Folk& f : q.folk) alle[f.id] = &f;
	const auto samme = [](const Folk& f) { const auto l = Legningen(f); return familie::Passer(f.kvinne, l, f.kvinne, l); };
	std::set<int> foreldre; for (const auto& [id, f] : alle) if (f->barn) { foreldre.insert(f->mor); foreldre.insert(f->far); }
	std::vector<lov::Borger> ut; for (const auto& [id, f] : alle) if (!f->barn)
	{
		lov::Borger b; b.v.id = id; b.v.hvem = &f->person; b.v.gammel = f->gammel; b.v.barn = foreldre.count(id) > 0; b.alder = f->alder; b.partner = f->partner; b.mor = f->mor; b.far = f->far; b.v.samme = samme(*f);
		for (const auto& [n, k] : f->person.kjente) if (k.nivaa >= person::Forhold::NaerVenn) if (const auto q = alle.find(n); q != alle.end()) b.v.naerSamme |= !q->second->barn && samme(*q->second);
		ut.push_back(b);
	}
	return ut;
}

lov::Sted Bygd::Lovsted() const
{
	const styre::Byen b = Styrebyen(); lov::Sted s; s.byen.matdager = b.matdager; s.byen.senger = b.senger - b.folk; s.byen.uvenner = b.uvenner;
	for (int l = 0; l < lov::LOVER; ++l) s.spilleren[l] = !Folkene(Omraadet(Lov(l))); return s;
}

void Bygd::Lovmorgen()
{
	const auto voksne = Velgerne(); std::vector<int> borte; for (const auto& [id, s] : lovbok.syn) if (std::none_of(voksne.begin(), voksne.end(), [id = id](const lov::Borger& b) { return b.v.id == id; })) borte.push_back(id);
	const styre::Myndighet m = styre::Hvem(styret, Borgerne(), styre::Emne::Lov);
	for (const lov::Hendelse& h : lov::NyMorgen(lovbok, vedtatt, voksne, minnebok, Lovsted(), {m.hvordan, m.hvem, m.folket}, Dag())) { const Folk* f = Finn(h.av); if (!f) f = Borte(h.av); Si(Hendelse::Nytt, lov::Tekst(h, f ? f->navn : ""), Finn(h.av), h.slag == lov::Hendelse::Vedtatt || h.slag == lov::Hendelse::Bestemt ? 0 : 1); }
	for (const int id : borte) lov::Borte(lovbok, id); // etterpå, så den som blir voksen i dag, rekker å arve litt av synet
}

// Hvem som drar når bygda går til krig: de som vil, og så dem loven kaller inn, de sterkeste først
std::vector<int> Bygd::Innkalt(const std::vector<int>& villige) const
{
	const auto kan = [&](const Folk& f) { return !f.barn && !Sengeliggende(f) && sykdom::Trinnet(f.syk) == sykdom::Trinn::Frisk; };
	std::vector<int> ut; for (const int id : villige) for (const Folk& f : folk) if (f.id == id && kan(f) && std::find(ut.begin(), ut.end(), id) == ut.end()) ut.push_back(id);
	if (!Loven(Lov::Krig)) return ut;
	const auto med = [](const std::vector<int>& l, int id) { return std::find(l.begin(), l.end(), id) != l.end(); }; std::map<int, int> styrke; for (const styre::Borger& b : Borgerne()) styrke[b.id] = styre::Kamp(b);
	std::vector<lov::Mann> l; for (const Folk& f : folk) if (kan(f)) l.push_back({f.id, Hjem(f), styrke[f.id], f.gammel, med(ut, f.id)});
	std::vector<int> kalt; for (const int id : lov::Innkalt(vedtatt, l)) if (!med(ut, id)) kalt.push_back(id);
	std::stable_sort(kalt.begin(), kalt.end(), [&](int a, int b) { return styrke[a] > styrke[b]; });
	for (const Folk& b : folk) if (b.barn) // loven tar aldri den siste som passer på et barn
	{
		int blir = -1; bool noen = false; for (const Folk& f : folk) if (!f.barn && (f.id == b.mor || f.id == b.far || f.id == b.verge)) { if (med(kalt, f.id)) { if (blir < 0 || styrke[f.id] < styrke[blir]) blir = f.id; } else noen |= !med(ut, f.id); }
		if (!noen && blir >= 0) std::erase(kalt, blir);
	}
	ut.insert(ut.end(), kalt.begin(), kalt.end()); return ut;
}

void Bygd::SkrivLover(std::ostream& o) const { lov::Skriv(o, lovbok); avgjorelse::Skriv(o, vedtatt); }
bool Bygd::LesLover(std::istream& i) { return lov::Les(i, lovbok) && avgjorelse::Les(i, vedtatt) && lovbok.sist < Dag() && std::all_of(std::begin(lovbok.stemt), std::end(lovbok.stemt), [&](int d) { return d <= Dag(); }); }
}
