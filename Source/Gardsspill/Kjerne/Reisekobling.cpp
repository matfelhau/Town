// De reisende i bygda. Reglene og teksten står i Reisende.h
#include "Bygd.h"

#include <algorithm>

namespace gard
{
static constexpr person::Fag LAERES[] = {person::Fag::Hogg, person::Fag::Gruve, person::Fag::Fiske, person::Fag::Dyrk, person::Fag::Bygg, person::Fag::Sank, person::Fag::Skogvokt, person::Fag::Smi, person::Fag::Vakt}; // det en mester kan komme med. Å bære og utforske lærer man ikke av en mester

// Bygda slik de reisende ser den. fag er det mesteren kan, eller 0 når det skal velges
reisende::Bygda Bygd::Reisebygda(int fag) const
{
	reisende::Bygda b; b.dag = Dag(); b.aarstid = int(Tid()); b.tilVinter = DagerTilVinter(); if (Tid() == Aarstid::Vinter) for (int d = Dag(); Tid(d) == Aarstid::Vinter; ++d) ++b.vinterIgjen;
	b.folk = int(folk.size()); b.ledige = std::max(0, Sengene() - b.folk - Ute()); b.uro = strid.flokk || std::any_of(utland.flokker.begin(), utland.flokker.end(), [](const nabo::Flokk& f) { return f.aerend == nabo::Aerend::Angrep && f.til == nabo::VI && f.sett && !f.hjem; }); for (int v = 0; v < VARER; ++v) b.lager[v] = Antall(Vare(v));
	for (const Folk& f : folk) b.voksne += !f.barn && !f.gammel && !Sengeliggende(f);
	const nabo::Bygda vi = Vi(); for (int i = 0; i < int(utland.byer.size()); ++i)
	{
		const nabo::By& q = utland.byer[size_t(i)]; const bool venner = q.lever && q.kjenner && utland.vet[size_t(i)].dag >= 0 && q.tillit > nabo::UVENN; b.byer.push_back(venner ? q.navn : ""); if (!venner || b.by >= 0 || q.tillit < 0 || q.syk || q.sult || q.Voksne() < reisende::BYTTE_FOLK + 6 || nabo::Reise(utland, i, nabo::VI, vi) > 1) continue;
		if (std::none_of(utland.flokker.begin(), utland.flokker.end(), [&](const nabo::Flokk& f) { return (f.fra == i && f.til == nabo::VI) || (f.aerend == nabo::Aerend::Angrep && (f.fra == i || f.til == i)); })) b.by = i;
	}
	const auto best = [&](int f) { int n = 0; for (const Folk& q : folk) n = std::max(n, q.person.ferdighet[f]); return n; };
	if (!fag) { std::vector<int> kan; for (const person::Fag f : LAERES) if (best(int(f)) < reisende::UKJENT) kan.push_back(int(f)); if (!kan.empty()) fag = kan[size_t(Dag()) % kan.size()]; }
	b.fag = fag; if (!fag) return b;
	const auto smaker = [&](const person::Person& p) { return p.liker[0] == fag || p.liker[1] == fag ? 1 : p.misliker == fag ? -1 : 0; }; std::vector<const Folk*> v; for (const Folk& f : folk) if (!f.barn && !f.gammel) v.push_back(&f);
	std::stable_sort(v.begin(), v.end(), [&](const Folk* p, const Folk* q) { return smaker(p->person) > smaker(q->person); }); for (const Folk* f : v) b.elever.push_back({f->id, f->navn});
	return b;
}

void Bygd::Reiseutfall(const reisende::Utfall& u)
{
	for (int v = 0; v < VARER; ++v) { TaVare(v, u.ut[v]); Faa(v, u.inn[v]); }
	if (Folk* f = Finn(u.elev)) { person::Person& p = f->person; int &n = p.ferdighet[u.fag], &t = p.topp[u.fag]; n = std::max(n, reisende::LAERT); t = std::max(t, n); p.hvile[u.fag] = 0; Vis(*f); }
	if (u.flytter) { const auto& a = Alle(Slag::Baal); const int r = a.empty() ? -1 : NaermesteUte(ting.at(a[0]).x, ting.at(a[0]).y + 1, true); if (r >= 0 && Deler) { const int id = Innflytter(r % B, r / B); sistKom = Dag(); Meld(Hendelse::Kom, Finn(id)); } }
	if (u.laaner >= 0) nabo::SendLaan(utland, Vi(), u.laaner, reisende::BYTTE_FOLK);
	if (u.sender >= 0) { const int id = utland.nesteFlokk; if (nabo::SendArbeid(utland, Vi(), u.sender, reisende::BYTTE_FOLK)) SendUt(id, reisende::BYTTE_FOLK); }
	if (u.svikter >= 0) { nabo::By& q = utland.byer[size_t(u.svikter)]; q.tillit = std::max(-100, q.tillit - reisende::BYTTE_SVIK); }
	if (!u.tekst.empty()) Si(Hendelse::Nytt, u.tekst, Finn(u.elev), u.alvor);
}

// Byggerne fra nabobyen arbeider på det som har varene sine. De gjør det nesten ferdig, og en herfra gjør resten
void Bygd::Laanetikk()
{
	constexpr int HVER = 100; if (tikk % HVER || tikk % DOGN >= NATT) return;
	int n = 0; for (const nabo::Flokk& f : utland.flokker) if (f.aerend == nabo::Aerend::Laan && f.til == nabo::VI && f.vist && !f.hjem) n += f.folk;
	int igjen = n * HVER * reisende::BYTTE_ARBEID / 100; if (!igjen) return;
	for (const int id : Alle(Slag::Tomt)) { Ting& t = ting.at(id); if (ErMur(t.blir)) continue; const auto k = Trengs(t); if (t.varer[VED] < k.ved || t.varer[STEIN] < k.stein) continue; const int a = std::clamp(t.arbeid - 1, 0, igjen); t.arbeid -= a; igjen -= a; }
}

void Bygd::Reisemorgen() { if (!landfro || utland.byer.empty()) return; for (const reisende::Utfall& u : reisende::NyMorgen(reisen, Reisebygda(0), Kast())) Reiseutfall(u); } // i den faste dalen kommer det ingen

std::vector<reisende::Side> Bygd::Reisesider() const { std::vector<reisende::Side> ut; for (const reisende::Sak& s : reisen.saker) ut.push_back(reisende::Vis(s, Reisebygda(s.fag))); return ut; }

bool Bygd::SvarReisende(int nr, int svar)
{
	const auto s = std::find_if(reisen.saker.begin(), reisen.saker.end(), [&](const reisende::Sak& q) { return q.nr == nr; }); if (s == reisen.saker.end()) return false;
	reisende::Utfall u; if (!reisende::Svar(reisen, Reisebygda(s->fag), nr, svar, u)) return false; Reiseutfall(u); return true;
}
}
