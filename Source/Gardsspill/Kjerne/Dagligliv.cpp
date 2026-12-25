#include "Bygd.h"

// Det folk gjør for seg selv og hverandre: de tar seg av behovene sine, prater, blir venner og uvenner, og følger ordrer fra spilleren. Tallene og valgene står i Behov, og følelsene i Person.
namespace gard
{
using Trang = behov::Slag; using behov::Ordre; using behov::Sted; using person::Forhold;
constexpr int NAER_RUTER = 5, SAMTALE_RUTER = 2, SE_HVER = 50; // like ved, nær nok til å prate, og tikk mellom hver gang man ser seg rundt
constexpr int NAER_TID = NATT / 6;                // så lenge må to arbeide ved siden av hverandre på en dag før det betyr noe for dem
constexpr int GANG_LAVT = 170, GANG_KRITISK = 600; // så langt går noen for et behov. En rute koster fem
constexpr int VENT = 200, ORDRE_FRIST = 2000;     // tikk før man leter igjen, og før en ordre gis opp
constexpr int UTE = 5;                            // ruter til bålet før man går bak et tre
constexpr behov::Dekning SAMTALE{Trang::Prat, 120, 55, Trang::Moro, 20};

bool Bygd::Ute(const Folk& f, const Folk& m) const { return std::abs(f.tx - m.tx) <= SAMTALE_RUTER && std::abs(f.ty - m.ty) <= SAMTALE_RUTER; }
static bool Sover(const Folk& f) { return f.plan.gjor == Gjor::Sov && f.bane.empty() && !f.steg; }
static int Smaken(const Folk& f) { const int n = int(Bygd::Faget(f.jobb)); return !n ? 0 : f.person.liker[0] == n || f.person.liker[1] == n ? 1 : f.person.misliker == n ? -1 : 0; }

// ------------------------------------------------ hvert tikk
void Bygd::SeRundt(Folk& f)
{
	const bool naa = (tikk + f.id) % SE_HVER == 0; int d = 1 << 20; for (int id : Alle(Slag::Baal)) { const Ting& t = ting.at(id); d = std::min(d, std::max(std::abs(t.x - f.x), std::abs(t.y - f.y))); }
	f.hjemmefra = d < 1 << 20 ? d : 0; f.selskap = false; if (f.plan.gjor == Gjor::Sov) return;
	person::Sted s; s.folk = 0; s.langtUnna = f.hjemmefra > behov::LANGT; s.klokke = tikk % DOGN * 100 / NATT; const bool arbeider = f.plan.gjor == Gjor::Arbeid && f.plan.begynt;
	for (const Folk& m : folk)
	{
		if (m.id == f.id || m.plan.gjor == Gjor::Sov || std::abs(m.x - f.x) > NAER_RUTER || std::abs(m.y - f.y) > NAER_RUTER) continue;
		const Forhold til = person::Til(f.person, m.id); if (til > Forhold::Uvenn) f.selskap = true;
		if (!arbeider || m.plan.gjor != Gjor::Arbeid || !m.plan.begynt) continue;
		if (naa) f.naer[m.id] += SE_HVER;
		++s.folk; s.venner += til >= Forhold::Venn; s.uvenner += til <= Forhold::Uvenn;
	}
	if (arbeider) f.fart = std::max(1, person::Fart(f.person, Faget(f.plan.jobb), s, Humor(f)) * person::Kraft(f.person, f.alder) / 100 * (f.barn ? skole::Hjelp(f.alder) : 100) / 100);
}

void Bygd::Lev(Folk& f)
{
	if ((tikk + f.id) % SE_HVER == 0) SeRundt(f);
	if (f.steg && tikk % person::OVE_TIKK == f.id % person::OVE_TIKK) { if (f.plan.jobb == Jobb::Utforsk) Ov(f, Jobb::Utforsk); else if (f.jobb == Jobb::Baer && f.antall) Ov(f, Jobb::Baer); } // de øver mens de går
	behov::Stund s; s.selskap = f.selskap; s.hjemmefra = f.hjemmefra;
	if (Sover(f)) { const auto t = ting.find(f.plan.maal); s.leie = t == ting.end() ? behov::Leie::Bakke : t->second.slag == Slag::Hus || t->second.slag == Slag::Legehytte ? behov::Leie::Seng : behov::Leie::Baal; }
	else if (f.plan.gjor == Gjor::Arbeid && f.plan.begynt)
	{
		const Jobb j = f.plan.jobb; s.arbeider = true; s.smak = Smaken(f);
		s.tungt = j == Jobb::Hogg || j == Jobb::Gruve || j == Jobb::Bygg || j == Jobb::Skog; s.skittent = s.tungt || j == Jobb::Dyrk;
	}
	else if (f.plan.gjor == Gjor::Ingenting) // fritiden gir litt av alt det hyggelige
	{
		if (f.fritid == Fritid::Prat) behov::Dekk(f.behov, SAMTALE, 1);
		else if (f.fritid == Fritid::Sitt && f.bane.empty() && !f.steg) behov::Dekk(f.behov, behov::Dekker(Sted::Baal, Trang::Moro, false), 1);
		else if (f.fritid == Fritid::Laer) Laer(f);
		else if (f.barn && (tikk + f.id) % 2) behov::Dekk(f.behov, {Trang::Moro, 200, 50, Trang::Prat, f.selskap ? 25 : 0}, 1); // barn leker
	}
	const int skjedde = int(behov::Tikk(f.behov, f.person, s));
	const bool sovnet = (skjedde & int(behov::Skjedde::Sovnet)) != 0;
	if (skjedde & int(behov::Skjedde::Uhell))
	{
		Meld(Hendelse::Uhell, &f);
		if (!sovnet && f.plan.gjor == Gjor::Dekk && f.plan.behov == int(Trang::Do)) Avbryt(f, false);
	}
	if (sovnet)
	{
		// legger seg der man står, og sover til man klarer å stå på beina
		Avbryt(f, false); LeggNed(f); f.ordre = Ordre::Ingen; f.plan.gjor = Gjor::Sov; f.plan.rute = f.ty * B + f.tx; f.plan.igjen = 2; f.grunn = Grunn::Ingen; Meld(Hendelse::Sovnet, &f);
	}
}

// ------------------------------------------------ å ta seg av et behov
// Ser utover til langt, og velger det stedet som gir mest for tiden, med veien fram og tilbake
bool Bygd::VelgDekk(Folk& f, Trang s, int langt)
{
	Vandre(f); if (s != Trang::Do) while (iKoe && ferdig < langt) Utover();
	const bool vinter = Tid() == Aarstid::Vinter; Plan p; p.gjor = Gjor::Dekk; p.behov = int(s); long long best = 0;
	const auto prov = [&](Sted hvor, int r, int maal, int ekstra = 0)
	{
		const behov::Dekning d = behov::Dekker(hvor, s, vinter); if (!d.tikk || avst[r] > langt) return;
		const long long verdi = 1000000LL * std::min(d.gir, 100 - behov::Verdi(f.behov, s, 0)) / (2 * avst[r] + d.tikk + ekstra); if (verdi <= best) return;
		best = verdi; p.hvor = int(hvor); p.rute = r; p.maal = maal; p.igjen = d.tikk;
	};
	const auto tatt = [&](int r) { for (const Folk& a : folk) if (a.id != f.id && ((a.ty * B + a.tx == r && a.plan.gjor != Gjor::Arbeid) || a.plan.rute == r)) return true; return false; };
	if (s == Trang::Vask || s == Trang::Moro) for (int id : Alle(Slag::Baal))
	{
		const Ting& t = ting.at(id); int r = -1;
		for (int y = std::max(0, t.y - 2); y <= std::min(H - 1, t.y + 2); ++y) for (int x = std::max(0, t.x - 3); x <= std::min(B - 1, t.x + 3); ++x)
			if (const int q = y * B + x; std::abs(x - t.x) + std::abs(y - t.y) > 1 && Fri(x, y) && !oppslag[q] && avst[q] <= langt && (r < 0 || avst[q] < avst[r]) && !tatt(q)) r = q;
		if (r >= 0) prov(Sted::Baal, r, id);
	}
	if (s == Trang::Do || s == Trang::Vask)
	{
		const auto baal = [&](int x, int y) { for (int id : Alle(Slag::Baal)) { const Ting& t = ting.at(id); if (std::abs(t.x - x) <= UTE && std::abs(t.y - y) <= UTE) return true; } return false; };
		int bd = langt + 1, br = -1; bool tre = false;
		const auto se = [&](int r)
		{
			if (avst[r] > langt || oppslag[r]) return;
			const int x = r % B, y = r / B; bool ved = false;
			for (int i = 0; i < 4 && !ved; ++i)
			{
				const int a = x + (i == 0) - (i == 1), b = y + (i == 2) - (i == 3); if (a < 0 || b < 0 || a >= B || b >= H) continue;
				if (s == Trang::Vask) ved = vann[b * B + a] != 0; else if (const Ting* t = Paa(a, b)) ved = t->slag == Slag::Tre;
			}
			if (s == Trang::Vask) { if (!ved || avst[r] > bd || (avst[r] == bd && r > br)) return; }
			else { if (ved < tre || (ved == tre && (avst[r] > bd || (avst[r] == bd && r > br))) || baal(x, y)) return; } // helst bak et tre, ellers et stykke unna bålet
			if (tatt(r)) return;
			bd = avst[r]; br = r; tre = ved;
		};
		// om morgenen må alle på do samtidig. Rutene kommer i rekkefølge etter avstand, så det første ledige treet er det nærmeste
		for (const int r : rort) if (avst[r] <= ferdig) se(r);
		while (s == Trang::Do && !tre && iKoe && ferdig < langt) { Utover(); for (const int r : siste) se(r); }
		if (br >= 0) prov(s == Trang::Do ? Sted::Skog : Sted::Elv, br, -1);
		else if (s == Trang::Do && !baal(f.tx, f.ty)) prov(Sted::Skog, f.ty * B + f.tx, -1);
	}
	return best > 0 && Sett(f, p);
}

// Går bort til noen, helst en venn som står stille. hvem er -1 for den som passer best
bool Bygd::VelgPrat(Folk& f, int hvem, int langt)
{
	Vandre(f); while (iKoe && ferdig < langt) Utover();
	Plan p; p.gjor = Gjor::Dekk; p.behov = int(Trang::Prat); p.igjen = SAMTALE.tikk; int best = 1 << 28;
	for (const Folk& m : folk)
	{
		if (m.id == f.id || (hvem >= 0 && m.id != hvem) || m.plan.gjor == Gjor::Sov || (hvem < 0 && (f.unna.count(m.id) || m.ordre != Ordre::Ingen))) continue;
		const int lyst = behov::Lyst(f.person, m.id); if (hvem < 0 && lyst == behov::NEI) continue;
		const bool rolig = m.bane.empty() && !m.steg && (m.plan.gjor == Gjor::Ingenting || m.plan.begynt); if (hvem < 0 && !rolig) continue;
		const int pris = -4 * lyst - (m.plan.gjor == Gjor::Ingenting ? 60 : 0) - (behov::Verdi(m.behov, Trang::Prat, 0) < behov::KVELD_LAVT ? 30 : 0);
		for (int dy = -1; dy <= 1; ++dy) for (int dx : {-1, 1, -2, 2, 0})
		{
			const int x = m.tx + dx, y = m.ty + dy; if ((!dx && !dy) || !Fri(x, y)) continue;
			const int r = y * B + x, n = avst[r] + pris + (dy ? 6 : 0) + (dx == 0 ? 6 : 0) + (oppslag[r] ? 12 : 0); if (avst[r] > langt || n >= best) continue;
			bool tatt = false; for (const Folk& a : folk) tatt |= a.id != f.id && a.ty * B + a.tx == r;
			if (!tatt) { best = n; p.rute = r; p.hvor = m.id; }
		}
	}
	return p.rute >= 0 && Sett(f, p);
}

bool Bygd::VelgBehov(Folk& f)
{
	if (tikk < f.behovVent) return false;
	uint32_t kan = Selvhjulpen(f) ? ~0u : 1u << int(Trang::Prat); if (!f.barn && !Folkene(selvstyre::Omraade::Venner)) kan &= ~(1u << int(Trang::Prat));
	for (Trang s; (s = behov::Haster(f.behov, Klokke(), kan, f.ordre == Ordre::Arbeid)) != Trang::Antall; kan &= ~(1u << int(s)))
	{
		const bool kritisk = behov::Nivaaet(f.behov, s, 0) <= behov::Nivaa::Kritisk; if (f.antall && !kritisk) continue; // leverer først
		const int langt = kritisk ? GANG_KRITISK : GANG_LAVT;
		if (s == Trang::Sovn) { VelgSeng(f, true); if (f.plan.gjor == Gjor::Sov) return true; }
		else if ((s == Trang::Prat || s == Trang::Moro) && Folkene(selvstyre::Omraade::Venner) && VelgKro(f)) return true;
		else if (s == Trang::Prat ? VelgPrat(f, -1, langt) : VelgDekk(f, s, langt)) return true;
		f.behovVent = tikk + VENT; Vandre(f);
	}
	return false;
}

bool Bygd::MaaPause(const Folk& f) const // midt i et arbeid stopper man bare når kroppen sier fra
{
	if (!Selvhjulpen(f) || tikk < f.behovVent || Sovetid(f) || (f.plan.begynt && f.plan.igjen <= 1500)) return false;
	return behov::Haster(f.behov, 0, 1u << int(Trang::Do) | 1u << int(Trang::Sovn), true) != Trang::Antall;
}

// Er framme, og gjør det man kom for. Virkningen kommer litt etter litt, så den som blir avbrutt, har fått noe igjen for det
void Bygd::Dekk(Folk& f)
{
	Plan& p = f.plan; const Trang s = Trang(p.behov);
	if (s != Trang::Prat)
	{
		if (p.maal >= 0 && !ting.count(p.maal)) { Avbryt(f, false); return; }
		const behov::Dekning d = behov::Dekker(Sted(p.hvor), s, Tid() == Aarstid::Vinter); const bool kro = Sted(p.hvor) == Sted::Vertshus; if (kro && !p.begynt) { if (Natt()) { Avbryt(f, false); return; } InnPaaKroa(f); }
		p.begynt = true; behov::Dekk(f.behov, d, 1); if (--p.igjen > 0 && (f.behov.tall[int(s)] < behov::FULLT || (kro && f.behov.tall[int(d.ogsaa)] < behov::FULLT))) return;
		Ferdig(f, s == Trang::Do ? Ordre::Do : s == Trang::Vask ? Ordre::Vask : Ordre::Slapp); Avbryt(f, false); return;
	}
	Folk* m = Finn(p.hvor); if (!m || Sover(*m) || !Ute(f, *m) || m->steg) { if (!m || Sover(*m)) f.ordre = Ordre::Ingen; Avbryt(f, false); f.grunn = Grunn::TrengerOppgave; f.neste = tikk + 3; return; } // gikk sin vei: prøv igjen
	if (!p.begynt)
	{
		p.begynt = true; f.fritid = Fritid::Prat; f.med = m->id;
		if (m->plan.gjor == Gjor::Ingenting) { Plan q; q.gjor = Gjor::Dekk; q.behov = p.behov; q.hvor = f.id; q.rute = m->ty * B + m->tx; q.igjen = p.igjen; q.begynt = true; m->bane.clear(); m->plan = q; m->grunn = Grunn::Ingen; m->fritid = Fritid::Prat; m->med = f.id; }
		const bool krangel = Samtale(f, *m); Merket(f, *m, krangel);
		if (krangel)
		{
			Ferdig(f, Ordre::Prat); if (m->plan.gjor == Gjor::Dekk && m->plan.behov == p.behov && m->plan.hvor == f.id) Avbryt(*m, false);
			Avbryt(f, false); f.behovVent = tikk + VENT; return;
		}
	}
	// den andre får like mye igjen for praten, også mens arbeidet går. Snakker de med hverandre, tar hver av dem sin egen del
	const bool sammen = m->plan.gjor == Gjor::Dekk && m->plan.behov == p.behov && m->plan.hvor == f.id;
	const auto gi = [](Folk& til, const Folk& fra) { behov::Dekning d = SAMTALE; d.gir = d.gir * behov::Hyggelig(fra.behov) / 100; behov::Dekk(til.behov, d, 1); };
	gi(f, *m); if (!sammen) gi(*m, f);
	if (--p.igjen <= 0) { Ferdig(f, Ordre::Prat); Avbryt(f, false); }
}

// ------------------------------------------------ ferdigheter og vaner
void Bygd::Ov(Folk& f, Jobb j)
{
	if (f.barn) return; // barna får det de har lært når dagen er over, se Skolekveld
	const person::Fag fag = Faget(j); if (fag == person::Fag::Ingen) return; // legen øver ikke ennå
	const auto n = skole::Ov(f.person, f.skolegang, fag, Dag()); f.evne[int(j)] = 100 + f.person.ferdighet[int(fag)] / 100;
	if (n != person::Nytt::Ingen) { Meld(n == person::Nytt::Talent ? Hendelse::Talent : Hendelse::Mester, &f); hendelser.back().fag = int(fag); }
}

// En hard vinter eller et dødsfall kan forandre den bedagelige
void Bygd::Preges(Folk& f)
{
	const int& flid = f.person.trekk[int(person::Akse::Flid)]; if (!f.barn && flid < 0 && person::StorHendelse(f.person, Dag(), Kast()) && flid > 0) Meld(Hendelse::Vendte, &f);
}

// Den gavmilde gir måltidet sitt til en like ved som sulter mer enn en selv. Maten er alt tatt fra lageret, så den føres ikke en gang til
bool Bygd::GirBort(Folk& f)
{
	Folk* til = nullptr; for (Folk& m : folk) if (m.id != f.id && m.sult < f.sult && std::abs(m.x - f.x) <= NAER_RUTER && std::abs(m.y - f.y) <= NAER_RUTER && !f.unna.count(m.id) && person::DelerMat(f.person, f.sult, person::Til(f.person, m.id), m.sult) && (!til || m.sult < til->sult)) til = &m;
	if (!til) return false;
	til->sult = std::min(tall::METT, til->sult + (f.plan.vare < 0 ? f.plan.antall : tall::MAALTID)); ++til->doegn.maaltider; behov::Spiste(til->behov); person::Delte(f.person, f.id, f.navn, til->person, til->id, til->navn, Dag()); MeldTo(Hendelse::Delte, f, *til);
	for (Folk& m : folk) if (m.id != f.id && m.id != til->id && std::abs(m.x - f.x) <= NAER_RUTER && std::abs(m.y - f.y) <= NAER_RUTER) person::SaaDeling(m.person, f.id);
	Ferdig(f, Ordre::Spis); Avbryt(f, false); return true;
}

// ------------------------------------------------ ordre
void Bygd::Ferdig(Folk& f, Ordre o) { if (f.ordre == o) f.ordre = Ordre::Ingen; }

bool Bygd::VelgOrdre(Folk& f)
{
	if (f.ordre == Ordre::Ingen) return false;
	if (tikk >= f.ordreFrist || (f.ordre == Ordre::Arbeid && Sovetid(f))) { f.ordre = Ordre::Ingen; return false; }
	bool ok = false; const Trang s = behov::Gjelder(f.ordre);
	switch (f.ordre)
	{
	case Ordre::Arbeid: return false; // jobben velges som vanlig
	case Ordre::Spis: ok = f.sult <= tall::METT - tall::MAALTID / 2 && VelgMat(f); break;
	case Ordre::Sov: VelgSeng(f, true); ok = f.plan.gjor == Gjor::Sov; break;
	case Ordre::Prat: ok = VelgPrat(f, f.ordreMaal, 1 << 28); break;
	case Ordre::Gaa: { Plan p; p.gjor = Gjor::Gaa; p.rute = f.ordreMaal; ok = Avstand(p.rute) < 1 << 28 && Sett(f, p); break; }
	default: ok = (s == Trang::Moro && VelgKro(f)) || VelgDekk(f, s, GANG_KRITISK); break; // om kvelden er kroa det beste stedet å slappe av
	}
	if (!ok) { f.ordre = Ordre::Ingen; Vandre(f); }
	return ok;
}

bool Bygd::GiOrdre(int id, Ordre o, int maal)
{
	Folk* f = Finn(id); if (!f || o < Ordre::Ingen || o >= Ordre::Antall) return false;
	if (o == Ordre::Ingen) { if (f->ordre != o && f->ordre != Ordre::Arbeid) Avbryt(*f, false); f->ordre = o; return true; }
	if (o == Ordre::Arbeid && (f->barn || f->jobb == Jobb::Ingen || Sovetid(*f))) return false;
	if (o == Ordre::Prat && maal >= 0 && (maal == id || !Finn(maal))) return false;
	if (o == Ordre::Gaa) { if (maal < 0 || maal >= B * H || !Kjent(maal % B, maal / B)) return false; if (!Fri(maal % B, maal / B)) maal = NaermesteFri(maal % B, maal / B, false); if (maal < 0) return false; }
	if (o == Ordre::Do && behov::Verdi(f->behov, Trang::Do, 0) > 90) return false; // trenger ikke
	const auto gi = [&](Folk& m) { m.ordre = o; m.ordreMaal = maal; m.ordreFrist = tikk + (o == Ordre::Arbeid || o == Ordre::Sov ? DOGN : ORDRE_FRIST); m.behovVent = 0; };
	if (o == Ordre::Arbeid) { if (f->plan.gjor != Gjor::Arbeid) Avbryt(*f, false); gi(*f); return true; }
	if (o == Ordre::Spis && f->plan.gjor == Gjor::Spis) { gi(*f); return true; }
	// Prøv på en kopi først. Selv et mislykket veisøk kan tømme veien til det gamle målet.
	Folk ny = *f; ny.plan = {}; gi(ny); Vandre(ny); if (!VelgOrdre(ny)) return false;
	Avbryt(*f, false); gi(*f); f->plan = ny.plan; f->bane.swap(ny.bane); f->grunn = ny.grunn; f->friTid = ny.friTid; return true;
}

int Bygd::GiOrdre(const std::vector<int>& hvem, Ordre o) { int n = 0; for (const int id : hvem) n += GiOrdre(id, o); return n; }

std::vector<Bygd::Nod> Bygd::Trenger() const
{
	std::vector<std::pair<int, Nod>> l; if (Folkene(selvstyre::Omraade::Behov)) return {};
	for (const Folk& f : folk)
	{
		if (Selvhjulpen(f) || HarNoeAGjore(f) || Sover(f) || f.plan.gjor == Gjor::Spis || f.plan.gjor == Gjor::Dekk) continue;
		std::pair<int, Nod> v{behov::LAVT, {f.id}}; // hvor mye som er igjen, i prosent. Det en kan dø eller sovne av, teller mest
		const auto se = [&](int igjen, Ordre o, int foran) { if (igjen - foran < v.first && igjen < behov::LAVT) v = {igjen - foran, {f.id, o, igjen <= behov::KRITISK}}; };
		se(int(100LL * f.sult / tall::METT), Ordre::Spis, 15); se(behov::Verdi(f.behov, Trang::Sovn, 0), Ordre::Sov, 5); se(behov::Verdi(f.behov, Trang::Do, 0), Ordre::Do, 5); se(behov::Verdi(f.behov, Trang::Vask, 0), Ordre::Vask, 0); se(behov::Verdi(f.behov, Trang::Moro, 0), Ordre::Slapp, 0);
		if (!Folkene(selvstyre::Omraade::Venner)) se(behov::Verdi(f.behov, Trang::Prat, 0), Ordre::Prat, 0);
		if (v.second.ordre != Ordre::Ingen) l.push_back(v);
	}
	std::stable_sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
	std::vector<Nod> ut; for (const auto& p : l) ut.push_back(p.second); return ut;
}

bool Bygd::HoldUnna(int a, int b, bool paa)
{
	Folk *f = Finn(a), *m = Finn(b); if (!f || !m || f == m) return false;
	for (auto [en, to] : {std::pair{f, m}, std::pair{m, f}}) { if (paa) en->unna.insert(to->id); else en->unna.erase(to->id); }
	return true;
}

// ------------------------------------------------ forhold
bool Bygd::Familie(const Folk& a, const Folk& b) const { return a.mor == b.id || a.far == b.id || b.mor == a.id || b.far == a.id; } // foreldre og barn er glade i hverandre uansett

void Bygd::MeldTo(Hendelse::Slag s, const Folk& a, const Folk& b) { Meld(s, &a); hendelser.back().med = b.id; hendelser.back().medNavn = b.navn; }

void Bygd::Endte(Hendelse::Slag s, Folk& a, Folk& b) { a.utfall = {int(s), b.id, tikk}; b.utfall = {int(s), a.id, tikk}; } // snakkeboblene viser det, se Replikk.h

// To snakker sammen. Forholdet endrer seg høyst én gang om dagen. true når de kranglet
bool Bygd::Samtale(Folk& a, Folk& b)
{
	if (a.id == b.id || Familie(a, b) || !a.pratet.insert(b.id).second) return false;
	b.pratet.insert(a.id); const Forhold fa = person::Til(a.person, b.id), fb = person::Til(b.person, a.id);
	person::Forsones(a.person, a.id, a.navn, b.person, b.id, b.navn, Dag(), Kast());
	const bool krangel = person::Prat(a.person, a.id, a.navn, Humor(a), b.person, b.id, b.navn, Humor(b), Dag(), Kast()); if (!krangel) Kjenner(a, b, familie::KJENT_PRAT, true);
	const Forhold na = person::Til(a.person, b.id), nb = person::Til(b.person, a.id); const auto begge = [&](Forhold f, bool opp) { return opp ? na >= f && nb >= f && (fa < f || fb < f) : (na <= f || nb <= f) && fa > f && fb > f; };
	const auto endte = [&](Hendelse::Slag s) { MeldTo(s, a, b); Endte(s, a, b); };
	if (begge(Forhold::Venn, true)) endte(Hendelse::Venner); else if (begge(Forhold::Uvenn, false)) endte(Hendelse::Uvenner);
	else if (na > Forhold::Uvenn && nb > Forhold::Uvenn && (fa <= Forhold::Uvenn || fb <= Forhold::Uvenn)) endte(Hendelse::Forsonet); else if (krangel) endte(Hendelse::Krangel);
	if (!krangel && tikk % DOGN) { Fortell(a, b); Fortell(b, a); } // det som regnes om morgenen, er at de har vært i nærheten av hverandre, ikke en ordentlig prat
	return krangel;
}

std::vector<person::Grunn> Bygd::Grunner(const Folk& f) const
{
	person::Tilstand t; t.mett = f.sult; t.kald = f.kald(); t.vinter = Tid() == Aarstid::Vinter; const auto& hjem = Hjemmene(); const auto mitt = hjem.find(f.id); t.eget = mitt != hjem.end(); t.seng = t.eget || Sengene() >= int(folk.size());
	t.partner = f.partner >= 0; for (const Folk& a : folk) t.barn += a.barn && (a.mor == f.id || a.far == f.id); t.fag = f.barn ? person::Fag::Fiske : Faget(f.jobb); t.dag = Dag();
	t.kolleger = 0; for (const auto& [id, n] : f.naer) if (n >= NAER_TID) for (const Folk& a : folk) if (a.id == id) { ++t.kolleger; t.pratsomme += a.person.trekk[int(person::Akse::Selskap)] > 0; }
	if (f.barn) { t.fag = person::Fag::Ingen; } // barn har ingen jobb å være lei av
	auto g = person::Grunner(f.person, t); if (f.barn || f.jobb == Jobb::Laerer) std::erase_if(g, [](const person::Grunn& x) { return x.tekst == "Nothing useful to do"; });
	for (auto& x : behov::Grunner(f.behov)) g.push_back(std::move(x));
	if (t.eget) { int bor = 0; for (const auto& [id, h] : hjem) bor += h == mitt->second; for (auto& x : husbygg::Trivsel(Huset(mitt->second), bor, t.dag)) g.push_back(std::move(x)); }
	for (auto& x : {hevn::Humor(hevner, f.id), krigsfolk::Humor(krigsfolk, f.id, Dag())}) if (x.poeng) g.push_back(x);
	if (auto x = rasjon::Humor(porsjon, f.barn, t.barn > 0, Dag()); x.poeng) g.push_back(std::move(x));
	{ std::string naer; for (const Folk& a : folk) if (a.id != f.id && (a.id == f.partner || a.mor == f.id || a.far == f.id || a.id == f.mor || a.id == f.far) && sykdom::Trinnet(a.syk) >= sykdom::Trinn::Verre) { naer = a.navn; break; } if (auto x = sykdom::Humor(f.syk, naer); x.poeng) g.push_back(std::move(x)); }
	if (const auto k = kroer.glad.find(f.id); k != kroer.glad.end() && t.dag - k->second <= vertshus::GLAD_DAGER) g.push_back({vertshus::GLAD, "A good evening at the inn"});
	std::stable_sort(g.begin(), g.end(), [](const person::Grunn& a, const person::Grunn& b) { return std::abs(a.poeng) > std::abs(b.poeng); }); return g;
}

// Hver morgen: de som arbeidet side om side i går uten å snakke ordentlig sammen, har likevel fått et inntrykk av hverandre. Så begynner et nytt døgn
void Bygd::NyttDoegn()
{
	const int dag = Dag(); const bool vaar = Tid() == Aarstid::Vaar && dag - 1 > nullDag && Tid(dag - 1) != Aarstid::Vaar; bool hard = false; for (const Folk& f : folk) hard |= f.doegn.sulten > 0 || f.kulde > 0;
	if (Folkene(selvstyre::Omraade::Venner)) for (size_t i = 0; i < folk.size(); ++i) for (const auto& [id, n] : std::map<int, int>(folk[i].naer)) if (n >= NAER_TID && id > folk[i].id) if (Folk* m = Finn(id)) Samtale(folk[i], *m);
	for (Folk& f : folk)
	{
		person::Tilstand t; t.mett = f.doegn.lavest < tall::SULT_SPISER / 2 ? f.doegn.lavest : tall::METT; /* alle er litt under grensen når de går for å spise */ t.kald = f.kulde > 0; t.seng = Sover(f) && ting.count(f.plan.maal) && (ting.at(f.plan.maal).slag == Slag::Hus || ting.at(f.plan.maal).slag == Slag::Legehytte); t.dag = dag;
		person::NyDag(f.person, dag); person::NyHelse(f.person, t, f.barn ? f.alder : std::max(f.alder, familie::VOKSEN_ALDER)); /* den som ble voksen da det tok ett år, er det fortsatt */ if (vaar) person::Vaar(f.person, dag, hard);
		if (vaar && hard) Preges(f);
		Vis(f); // det som ikke brukes, glemmes litt etter litt
		f.pratet.clear(); f.naer.clear(); f.doegn = {}; f.doegn.lavest = f.sult;
	}
}

// ------------------------------------------------ delen VANER i lagringen
void Bygd::SkrivVaner(std::ostream& o) const { const char* m = ""; const auto alle = [&](const std::vector<Folk>& l) { for (const Folk& f : l) { o << m << f.id << ' ' << f.fart; m = " "; } }; alle(folk); for (const Ferd& f : ferder) alle(f.folk); }
bool Bygd::LesVaner(std::istream& i)
{
	for (Folk* f : AlleFolk()) { int id = 0; if (!(i >> id >> f->fart) || id != f->id || f->fart < 1 || f->fart > 1000) return false; }
	return true;
}
}
