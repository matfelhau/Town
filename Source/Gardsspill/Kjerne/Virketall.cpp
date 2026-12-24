// Tallene for feber og sår, skolen, smia og ulvene. Reglene for dem vet ikke at noen teller: her sammenlignes bygda med tikket før, som ellers i Statistikk.cpp.
// En ny rekke er én linje i LagRekker, og ett kall til Tell eller Sett her. Navnene spilleren ser, står i Virkerekker.
#include "Statistikk.h"

namespace gard::stat
{
const std::vector<Virkerekke>& Virkerekker()
{
	const Type N = Type::Nivaa, S = Type::Sum; static const std::vector<Virkerekke> R = {
		{R_SYKE, "syke", "Sick with a fever", Kort::Syke, N}, {R_SAARET, "saaret", "Wounded", Kort::Syke, N}, {R_TILSENGS, "tilsengs", "Staying in bed", Kort::Syke, N},
		{R_BLESYK, "blesyk", "Caught a fever", Kort::Helse, S}, {R_BLESAARET, "blesaaret", "Got wounded", Kort::Helse, S}, {R_STELT, "stelt", "Treated by a healer", Kort::Helse, S}, {R_BLEFRISK, "blefrisk", "Got well again", Kort::Helse, S},
		{R_ULVENETTER, "ulvenetter", "Nights with wolves", Kort::Ulver, S}, {R_ULVEMAT, "ulvemat", "Food taken", Kort::Ulver, S}, {R_ULVEBITT, "ulvebitt", "Bites", Kort::Ulver, S}, {R_ULVEFELT, "ulvefelt", "Wolves killed", Kort::Ulver, S},
		{R_SMIDD, "smidd", "Tools made", Kort::Smidd, S}, {R_VAAPEN, "vaapen", "Weapons made", Kort::Smidd, S}, {R_LAPPET, "lappet", "Mended", Kort::Smidd, S}, {R_SLIPT, "slipt", "Sharpened", Kort::Smidd, S}, {R_BRAKK, "brakk", "Broken", Kort::Smidd, S},
		{R_REDSKAPER, "redskaper", "Tools in use", Kort::Redskap, N}, {R_BEVAEPNET, "bevaepnet", "Weapons in use", Kort::Redskap, N}, {R_SLOVE, "slove", "Blunt", Kort::Redskap, N}, {R_SKRAP, "skrap", "Scrap iron", Kort::Redskap, N},
		{R_ELEVER, "elever", "At school", Kort::Skolen, N}, {R_BARNEHJELP, "barnehjelp", "Helping with work", Kort::Skolen, N}, {R_LAERERE, "laerere", "Teachers", Kort::Skolen, N},
		{R_SKOLEDAGER, "skoledager", "Days at school", Kort::Skolegang, S}, {R_UTLAERT, "utlaert", "Grew up with schooling", Kort::Skolegang, S},
	}; return R;
}

static bool Sloev(const smie::Redskap& r) { return r.sloev >= smie::SLOVT_ETTER / 2; } // da vil smeden slipe det

// Det som skjedde i dette tikket. Kalles før Fest, så foer og de andre er slik de var sist
void Statistikk::Virket(const Bygd& b)
{
	for (const Folk& f : b.folk) if (const auto i = foer.find(f.id); i != foer.end())
	{
		const Virke& g = i->second.virke; const Virke n = Virke::Av(f);
		if (n.syk && !g.syk) Tell(R_BLESYK); if (n.saar > g.saar && !f.saar.dager) Tell(R_BLESAARET); if (n.stelt && !g.stelt) Tell(R_STELT); // et sår som er blitt verre av seg selv, har dager
		if ((g.syk || g.saar) && !n.syk && !n.saar) Tell(R_BLEFRISK);
		Tell(R_SKOLEDAGER, std::max(0, n.skoledager - g.skoledager)); if (i->second.barn && !f.barn && n.skoledager) Tell(R_UTLAERT);
	}
	const ulv::Rapport& u = b.ulver.rapport; const bool ny = b.ulver.netter > ulvenetter; const ulv::Rapport g = ny ? ulv::Rapport{} : ulvene; // rapporten begynner på nytt hver natt de kommer
	Tell(R_ULVENETTER, ny ? b.ulver.netter - ulvenetter : 0); Tell(R_ULVEMAT, std::max(0, u.tatt - g.tatt)); Tell(R_ULVEBITT, std::max(0, u.bitt - g.bitt)); Tell(R_ULVEFELT, std::max(0, u.felt - g.felt));
	size_t k = 0; for (const smie::Redskap& r : b.verksted.ting) // begge er sortert etter id
	{
		if (r.id >= nesteRedskap) { Tell(smie::Vaapen(r.slag) ? R_VAAPEN : R_SMIDD); continue; }
		while (k < redskap.size() && redskap[k].id < r.id) ++k; if (k == redskap.size() || redskap[k].id != r.id) continue;
		const Brukt& q = redskap[k]; if (r.lapper > q.lapper) Tell(R_LAPPET); else if (r.sloev < q.sloev) Tell(R_SLIPT); if (r.Brukket() && !q.brukket) Tell(R_BRAKK);
	}
}

void Statistikk::Festvirket(const Bygd& b)
{
	ulvene = b.ulver.rapport; ulvenetter = b.ulver.netter; nesteRedskap = b.verksted.neste; redskap.clear(); for (const smie::Redskap& r : b.verksted.ting) redskap.push_back({r.id, r.lapper, r.sloev, r.Brukket()});
}

// Slik det er nå. Et nivå vises først når det har vært noe å vise, så totalt øker med det
void Statistikk::Virkenivaa(const Bygd& b)
{
	const auto visNaar = [&](int r, int n, bool vis) { Sett(r, 10LL * n); totalt[size_t(r)] += vis; }; const auto nivaa = [&](int r, int n) { visNaar(r, n, n > 0); };
	int syke = 0, saaret = 0, tilsengs = 0; for (const Folk& f : b.folk) { syke += f.syk.tyngde > 0; saaret += f.saar.dybde > 0; tilsengs += b.Sengeliggende(f); }
	nivaa(R_SYKE, syke); nivaa(R_SAARET, saaret); nivaa(R_TILSENGS, tilsengs);
	int elever = 0, hjelper = 0, laerere = 0; for (const Folk& f : b.folk) { elever += f.barn && f.skoledag.gjor == skole::Gjor::Skole; hjelper += f.barn && f.skoledag.gjor == skole::Gjor::Hjelper; laerere += f.jobb == Jobb::Laerer; }
	nivaa(R_ELEVER, elever); nivaa(R_BARNEHJELP, hjelper); nivaa(R_LAERERE, laerere);
	int verktoy = 0, vaapen = 0, slove = 0; for (const smie::Redskap& r : b.verksted.ting) if (r.eier >= 0 && !r.Brukket()) { ++(smie::Vaapen(r.slag) ? vaapen : verktoy); slove += Sloev(r); }
	const bool smia = !b.verksted.ting.empty(); visNaar(R_REDSKAPER, verktoy, smia); nivaa(R_BEVAEPNET, vaapen); visNaar(R_SLOVE, slove, smia); visNaar(R_SKRAP, b.verksted.skrap, b.verksted.skrap > 0);
}
}
