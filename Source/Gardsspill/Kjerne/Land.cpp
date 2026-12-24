// Verden som vokser: landet lages felt for felt der folk ferdes, og er ukjent til noen har sett det.
// - Rammen er fast, så ingen ruter flytter på seg når landet vokser. Bare felt som er laget, koster noe.
// - Ukjent land er stengt for alle. Den som utforsker, går til kanten av det kjente, ser seg om og går videre derfra.
// - Hvert felt lages fra frøet på et bestemt tikk, og bare av hvor folk står. Derfor går spillet likt hver gang, også etter lasting.
#include "Bygd.h"
#include "Langs.h"

#include <algorithm>
#include <cstdlib>
#include <tuple>
#include <utility>

namespace gard
{
static const int UENDELIG = 1 << 29;
using tall::SYN;
constexpr int KANT = 8;                 // er noe ukjent så nær, er det noe å se her. Mindre enn SYN, så hver tur viser nytt land
constexpr int FORAN = 20;               // land lages så langt foran folk
constexpr int NAER = 300;               // så langt ut letes det i alle retninger etter noe nytt, før letingen går rett mot kanten
static_assert(KANT < SYN && SYN < FORAN);

void Bygd::Ramme(int felt) // den store verdenen er like bred som den er høy i ruter, og har noen få ruter til overs langs kanten som aldri blir land
{
	ramme = felt; rammeH = Flis<int>::Skift(size_t(B) * H) ? H / FELTH - 1 + H / FELTH % 2 : felt; laget_.assign(size_t(ramme) * rammeH, 0); felt_.clear(); ukjente = ramme ? ramme * FELTB * rammeH * FELTH : B * H;
}

void Bygd::NyttLand(uint32_t fro, int felt) // tomt og ukjent land
{
	const int n = felt >= STOR ? STOR : std::min(felt, 85) | 1; const bool stor = n == STOR; Start(stor ? STORB : n * FELTB, stor ? STORB : n * FELTH); Ramme(n); landfro = fro; startkart = std::make_shared<const Kart>(LagKart(fro)); steder.fro = fro;
	// ingenting er kjent, så alt er stengt til noen ser det
	kjent.assign(size_t(B) * H, 0); sperret.assign(size_t(B) * H, 1); omrFeil = true;
}

// Feltet slik det er fra naturens side. Er det alt gjort klart, tas det derfra
Felt Bygd::Feltet(int fx, int fy)
{
	if (klareFor == startkart) if (const auto i = klare.find({fx, fy}); i != klare.end()) { Felt f = std::move(i->second); klare.erase(i); return f; }
	return LagFelt(*startkart, fx - ramme / 2, fy - rammeH / 2);
}

// Alle feltene under en by settes inn på én gang, og å lage dem tar flere titalls millisekunder. Derfor gjøres de klare ett for ett mens noen nærmer seg.
// Feltene er like uansett når de lages, så ingenting av dette lagres eller merkes i spillet
void Bygd::GjorKlart()
{
	if (utland.byer.empty() || tikk % 2) return;
	if (klareFor != startkart) { klare.clear(); klareFor = startkart; }
	constexpr int N = FORAN + 40; for (const Folk& f : folk)
	{
		const int a = std::max(0, f.x - N) / FELTB, b = std::min(ramme - 1, (f.x + N) / FELTB), c = std::max(0, f.y - N) / FELTH, d = std::min(rammeH - 1, (f.y + N) / FELTH);
		for (int y = c; y <= d; ++y) for (int x = a; x <= b; ++x) if (!laget_[size_t(y) * ramme + x])
			for (int by = Byen(x * FELTB, y * FELTH, FELTB, FELTH); by >= 0; by = Byen(x * FELTB, y * FELTH, FELTB, FELTH, by + 1))
			{
				int x0, y0, x1, y1; Byramme(by, x0, y0, x1, y1);
				for (int v = y0 / FELTH; v <= y1 / FELTH; ++v) for (int u = x0 / FELTB; u <= x1 / FELTB; ++u) if (u < ramme && v < rammeH && !laget_[size_t(v) * ramme + u] && !klare.count({u, v})) { klare[{u, v}] = LagFelt(*startkart, u - ramme / 2, v - rammeH / 2); return; }
			}
	}
}

// Setter inn ett felt. fx og fy regnes fra hjørnet av rammen
void Bygd::LagLand(int fx, int fy)
{
	if (laget_[size_t(fy) * ramme + fx]) return;
	// står det en by her, lages alle feltene under den på én gang, så gatene alltid blir de samme. To byer er aldri så nær at de deler felt med en tredje
	struct Nytt { int fx, fy; Felt f; }; std::vector<Nytt> nye; std::vector<int> byer;
	const auto grunn = [&](int x, int y)
	{
		if (x < 0 || y < 0 || x >= ramme || y >= rammeH || laget_[size_t(y) * ramme + x]) return;
		laget_[size_t(y) * ramme + x] = 1; felt_.push_back(y * ramme + x); nye.push_back({x, y, Feltet(x, y)}); const Felt& f = nye.back().f; const int x0 = x * FELTB, y0 = y * FELTH;
		for (auto [fra, til] : {std::pair{&f.biom, &biom}, std::pair{&f.vann, &vann}, std::pair{&f.vad, &vad}}) for (int b = 0; b < FELTH; ++b) for (int a = 0; a < FELTB; ++a) (*til)[size_t(y0 + b) * B + x0 + a] = (*fra)[size_t(b) * FELTB + a];
	};
	grunn(fx, fy);
	for (size_t i = 0; i < nye.size(); ++i) for (int by = Byen(nye[i].fx * FELTB, nye[i].fy * FELTH, FELTB, FELTH); by >= 0; by = Byen(nye[i].fx * FELTB, nye[i].fy * FELTH, FELTB, FELTH, by + 1))
		if (std::find(byer.begin(), byer.end(), by) == byer.end()) { byer.push_back(by); int x0, y0, x1, y1; Byramme(by, x0, y0, x1, y1); for (int y = y0 / FELTH; y <= y1 / FELTH; ++y) for (int x = x0 / FELTB; x <= x1 / FELTB; ++x) grunn(x, y); }
	std::vector<byplan::Plan> planer; for (const int by : byer) planer.push_back(Planen(by));
	const int hx = HjorneX(), hy = HjorneY(); const auto ryddet = [&](int x, int y) { for (const byplan::Plan& p : planer) if (p.Ryddet(x - hx, y - hy)) return true; return false; };
	for (const Nytt& n : nye) for (auto [slag, p, mengde] : {std::tuple{Slag::Berg, &n.f.berg, 40}, std::tuple{Slag::Tre, &n.f.traer, 0}}) for (auto [x, y] : *p) { Ting t; t.slag = slag; t.x = n.fx * FELTB + x; t.y = n.fy * FELTH + y; t.mengde = mengde; if (!ryddet(t.x, t.y)) SettInn(t); }
}

// Lager land foran dem som er på vei utover. Høyst ett felt i hvert tikk, for det tar et par millisekunder
bool Bygd::Voks()
{
	for (const Folk& f : folk)
	{
		const int a = std::max(0, f.x - FORAN) / FELTB, b = std::min(ramme - 1, (f.x + FORAN) / FELTB), c = std::max(0, f.y - FORAN) / FELTH, d = std::min(rammeH - 1, (f.y + FORAN) / FELTH);
		for (int y = c; y <= d; ++y) for (int x = a; x <= b; ++x) if (!laget_[size_t(y) * ramme + x]) { LagLand(x, y); return true; }
	}
	return false;
}

// Alt innenfor langt ruter blir kjent. f er den som ser det, eller ingen når bygda settes opp
void Bygd::Avdekk(int x, int y, int langt, const Folk* f)
{
	bool nytt = false;
	for (int b = std::max(0, y - langt); b <= std::min(rammeH * FELTH - 1, y + langt); ++b) for (int a = std::max(0, x - langt); a <= std::min(ramme * FELTB - 1, x + langt); ++a)
	{
		const int r = b * B + a; if (kjent[r] || (a - x) * (a - x) + (b - y) * (b - y) > langt * langt) continue;
		LagLand(a / FELTB, b / FELTH); kjent[r] = 1; --ukjente;
		if (const uint32_t m = 1u << biom[r]; !(settBiom & m))
		{
			settBiom |= m; if (f) { Meld(Hendelse::Land, f); hendelser.back().biom = biom[r]; hendelser.back().x = a; hendelser.back().y = b; }
		}
		const Ting* t = oppslag[r] ? Paa(a, b) : nullptr; if (vann[r] || (t && Hindrer(t->slag))) continue;
		sperret[r] = 0; Aapnet(r); nytt = true;
	}
	if (nytt) vandretFra = -1;
}

void Bygd::Se(Folk& f) { const int r = f.y * B + f.x; if (r == f.saaFra) return; f.saaFra = r; const Biom her = BiomPaa(f.x, f.y);
	const int ser = Vokser() && (her == Biom::Orken || her == Biom::Salt) ? villfare::Syn(her, Stormer(f.x, f.y, Dag()), std::min(100, tikk % DOGN * 100 / NATT), Tid() == Aarstid::Vinter) : 100; // sanden og det hvite saltet gjør at de ser kortere
	Avdekk(f.x, f.y, (f.jobb == Jobb::Utforsk ? SYN + (SYN * Bonus(f, kunnen::Slag::SeLengre) + 50) / 100 : SYN) * ser / 100, &f); SeSteder(f); }

// Er det noe ukjent like ved?
bool Bygd::VedKanten(int x, int y) const
{
	constexpr int S = KANT * 7 / 10; const auto ukjent = [&](int a, int b) { return a >= 0 && b >= 0 && a < ramme * FELTB && b < rammeH * FELTH && !kjent[size_t(b) * B + a]; };
	return ukjent(x + KANT, y) || ukjent(x - KANT, y) || ukjent(x, y + KANT) || ukjent(x, y - KANT) || ukjent(x + S, y + S) || ukjent(x - S, y + S) || ukjent(x + S, y - S) || ukjent(x - S, y - S);
}

// Nærmeste sted med noe nytt å se, eller det som ligger nærmest dit spilleren pekte. Går aldri lenger enn at turen hjem rekkes før natten og før maten tar slutt
bool Bygd::VelgUtforsk(Folk& f)
{
	constexpr int IKKE_NAA = -2; // plassen i unngaa for «det er ikke noe å finne akkurat nå», så ingen leter i hvert tikk
	if (!ukjente) { f.grunn = Grunn::AltSett; return false; }
	if (Unngaas(f, IKKE_NAA)) { if (f.grunn < Grunn::AltSett) f.grunn = tikk % DOGN < NATT / 3 ? Grunn::ForLangt : Grunn::ForSent; return false; }
	if (lette == tikk) { f.grunn = Grunn::Opptatt; return false; } // høyst én leter i hvert tikk, for det kan bli langt
	lette = tikk;
	if (f.sult < tall::METT - tall::MAALTID && VelgMat(f, 200)) return true; // spis før turen, ikke midt i den
	int hjem = Hjem(f), dit = -1, langt = 0; if (hjem < 0 && !Alle(Slag::Baal).empty()) hjem = Alle(Slag::Baal)[0];
	if (hjem >= 0) { dit = Naa(ting.at(hjem)); if (dit >= 0) langt = Til(dit); }
	// Et skritt rett fram koster 5 og tar 4 tikk. Tur og retur er aldri lenger enn ut, samme vei tilbake og så hjem
	const auto rekker = [&](int t) { return (t * 5 / 4 - langt) / 2; };
	const int tid = rekker(NATT - tikk % DOGN - tall::UTFORSK_LUFT * (200 - person::Rekkevidde(f.person)) / 100 /* den modige kommer hjem i siste liten */), mat = rekker((f.sult - tall::SULT_SVAK) / (tall::SULT_DAG * (f.kulde ? tall::KULDE_SULT : 1)));
	if (VelgSted(f, tid, mat) || VelgVilt(f, tid, mat)) return true;
	if (f.gaaDit && Kjent(f.ox, f.oy)) if (const Ting* t = Paa(f.ox, f.oy); !t || t->slag != Slag::Sted || KanNaa(*t) || !steder.Nytt(t->mengde, Dag(), f.id)) f.gaaDit = false; // målet er sett, gå videre på egen hånd. Et sted som er sett på langt hold, må de finne veien til
	VelgRykte(f); int best = -1, bd = UENDELIG, sulten = -1; bool finnes = false;
	const auto se = [&](int r)
	{
		const int x = r % B, y = r / B; if (avst[r] > tid || !VedKanten(x, y) || Stormer(x, y, Dag())) return;
		finnes = true; for (const Folk& a : folk) if (a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.jobb == Jobb::Utforsk && std::max(std::abs(a.plan.rute % B - x), std::abs(a.plan.rute / B - y)) < SYN) return; // noen er alt på vei dit
		if (avst[r] > mat) { sulten = r; return; }
		const int u = std::abs(x - f.ox), v = std::abs(y - f.oy), d = avst[r] + (f.gaaDit ? 8 * std::max(u, v) + 4 * std::min(u, v) : 0); if (d < bd || (d == bd && r < best)) { bd = d; best = r; }
	};
	const bool stor = tid > NAER && Rot(); for (const int r : rort) if (avst[r] <= ferdig) se(r);
	while (iKoe && ferdig < (stor ? NAER : tid) && (f.gaaDit || (best < 0 && sulten < 0))) { Utover(); for (const int r : siste) se(r); }
	if (stor && ferdig < tid && (f.gaaDit || (best < 0 && sulten < 0))) // ingenting like ved. Gå rett mot de kantene som ligger nærmest, se Vei.cpp
	{
		const auto mot = [&](int r) { const int u = std::abs(r % B - f.ox), v = std::abs(r / B - f.oy); return f.gaaDit ? 8 * std::max(u, v) + 4 * std::min(u, v) : 0; };
		std::vector<int> andre; for (const Folk& a : folk) if (a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.jobb == Jobb::Utforsk) andre.push_back(a.plan.rute);
		const auto opptatt = [&](int r) { return std::any_of(andre.begin(), andre.end(), [&](int a) { return std::max(std::abs(a % B - r % B), std::abs(a / B - r / B)) < SYN; }); };
		std::vector<std::pair<int, int>> ledige; int naer = -1; size_t n = 0; for (const int r : kanter)
		{
			if (!VedKanten(r % B, r / B)) continue;
			kanter[n++] = r; if (sperret[r] || !KanNaa(r)) continue;
			const bool rekkes = 5 * std::max(std::abs(r % B - f.x), std::abs(r / B - f.y)) <= tid; finnes = finnes || rekkes;
			if (rekkes && !opptatt(r) && !Stormer(r % B, r / B, Dag())) { ledige.push_back({r, mot(r)}); naer = r; }
		}
		// Avstandene fra bålet sier hvor langt det minst er å gå. De som sikkert er for langt unna, er ikke med. Er den beste likevel for langt unna, prøves den nest beste
		kanter.resize(n); const int nok = std::min(tid, mat), hs = fraRot[vandretFra]; int r = -1, verdi = 0;
		ledige.erase(std::remove_if(ledige.begin(), ledige.end(), [&](const auto& k) { const int u = std::abs(k.first % B - f.x), v = std::abs(k.first / B - f.y); return std::abs(fraRot[k.first] - hs) > nok || 4 * std::max(u, v) + 2 * std::min(u, v) > nok; }), ledige.end());
		for (int i = 0; i < 4; ++i)
		{
			verdi = f.gaaDit ? bd : nok; r = Innover(ledige, verdi); if (r < 0 || verdi - mot(r) <= nok) break;
			ledige.erase(std::find_if(ledige.begin(), ledige.end(), [&](const auto& k) { return k.first == r; }));
		}
		if (r >= 0 && verdi - mot(r) <= nok) { if (verdi < bd || (verdi == bd && r < best)) { bd = verdi; best = r; } }
		else if (r >= 0) // fortsatt for langt. Se på alle de andre
		{
			int stopp = bd, lav = UENDELIG; for (const auto& [k, tillegg] : ledige) lav = std::min(lav, fraRot[k] + tillegg);
			Langs(nok, stopp, [&](int k) { return std::max(0, lav - fraRot[k]); }, [&](int k, int g)
			{
				const int d = g + mot(k); if (d > bd || (d == bd && k > best) || !VedKanten(k % B, k / B) || opptatt(k)) return;
				bd = d; best = k; stopp = std::min(stopp, d);
			});
		}
		if (best < 0 && mat < tid) sulten = naer; // det finnes noe, men maten rekker ikke så langt
	}
	if (best >= 0) { Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Utforsk; p.rute = best; p.igjen = tall::ARBEID_SE; return Sett(f, p); }
	if (sulten >= 0 && f.sult < tall::METT - tall::MAALTID && VelgMat(f)) return true;
	f.unngaa[IKKE_NAA] = tikk + 60; f.grunn = finnes ? Grunn::Opptatt : !iKoe ? Grunn::AltSett : tikk % DOGN < NATT / 3 ? Grunn::ForLangt : Grunn::ForSent;
	if (sulten >= 0) f.grunn = Grunn::ForLangt;
	if (dit < 0 || langt < 60) return false;
	const Grunn g = f.grunn; Plan p; p.gjor = Gjor::Gaa; p.jobb = Jobb::Utforsk; p.rute = dit; const bool gaar = Sett(f, p); f.grunn = g; return gaar;
}
}
