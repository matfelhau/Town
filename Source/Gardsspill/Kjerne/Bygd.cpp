#include "Bygd.h"
#include "Deler.h"

#ifndef GARD_FEIL
#define GARD_FEIL 0 // 1 og 2 legger inn kjente feil, saa provene kan bevises
#endif
#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <queue>
#include <set>
#include <unordered_map>
#include <sstream>

namespace gard
{
static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
static const int UENDELIG = 1 << 29, HASTER = 1000; // et slitt hus går foran nye rom, så lenge det ikke er for langt unna

int Bygd::Slump(int n) { rng = rng * 1664525u + 1013904223u; return int((rng >> 8) % uint32_t(n)); }
void Bygd::Storrelse(Slag s, int& b, int& h) { if (s == Slag::Vakttaarn) { b = h = 2; return; } if (s == Slag::Brygge) { b = h = 3; return; } if (s == Slag::Skole || s == Slag::Kro) { b = 5; h = 3; return; } if (s == Slag::Port) { b = 2; h = 1; return; } const bool t = s == Slag::Lager || Plassen(s), stor = s == Slag::Hus || s == Slag::Smie; b = stor ? 4 : t ? 3 : 1; h = stor ? 3 : t ? 2 : 1; }
void Bygd::Pris(Slag s, int& ved, int& stein) { if (s == Slag::Brygge) { int arbeid; Bryggepris(ved, stein, arbeid); return; } if (s == Slag::Skole) { ved = skole::SKOLE_VED; stein = skole::SKOLE_STEIN; return; } if (s == Slag::Kro) { ved = vertshus::KRO_VED; stein = vertshus::KRO_STEIN; return; } if (s == Slag::Gruvehus) { ved = tall::GRUVE_VED; stein = tall::GRUVE_STEINEN; return; } if (s == Slag::Smie) { ved = tall::SMIE_VED; stein = tall::SMIE_STEIN; return; } if (s == Slag::Vakttaarn) { ved = tall::TAARN_VED; stein = tall::TAARN_STEIN; return; } if (s == Slag::Legehytte) { ved = tall::LEGE_VED; stein = tall::LEGE_STEIN; return; } if (s == Slag::Fakkel) { ved = tall::FAKKEL_VEDEN; stein = 0; return; } if (ErMur(s)) { ved = s == Slag::Mur ? tall::MUR_VED : tall::PORT_VED; stein = 0; return; } ved = s == Slag::Hus ? husbygg::HUS_VED : s == Slag::Lager ? tall::LAGER_VED : Plassen(s) ? tall::HYTTE_VED : 0; stein = s == Slag::Hus ? husbygg::HUS_STEIN : Plassen(s) ? tall::HYTTE_STEIN : 0; }
int Bygd::Arbeid(Slag s) { if (s == Slag::Brygge) { int ved, stein, arbeid; Bryggepris(ved, stein, arbeid); return arbeid; } return s == Slag::Skole ? skole::ARBEID_SKOLE : s == Slag::Kro ? vertshus::ARBEID_KRO : s == Slag::Hus ? husbygg::ARBEID_HUS : s == Slag::Lager ? tall::ARBEID_LAGER : s == Slag::Mur ? tall::ARBEID_MUR : s == Slag::Port ? tall::ARBEID_PORT : s == Slag::Smie ? tall::ARBEID_SMIE : s == Slag::Vakttaarn ? tall::ARBEID_TAARN : s == Slag::Legehytte ? tall::ARBEID_LEGE : s == Slag::Fakkel ? tall::ARBEID_FAKKEL : Plassen(s) ? tall::ARBEID_HYTTE : 0; }
int Bygd::Gir(Jobb j, int& v) { v = j == Jobb::Hogg ? VED : j == Jobb::Gruve ? STEIN : j == Jobb::Fiske ? FISK : KAAL; return j == Jobb::Hogg ? tall::GIR_VED : j == Jobb::Gruve ? tall::GIR_STEIN : j == Jobb::Fiske ? tall::GIR_FISK : tall::GIR_KAAL; }

void Bygd::Start(int b, int h)
{
	const long long nr = endretNr + (long long)(endret.size()) + 1; *this = Bygd(); endretNr = nr; B = b; H = h; for (auto* v : {&vann, &biom, &vad}) v->assign(size_t(b) * h, 0);
	kjent.assign(size_t(b) * h, 1);
	Oppdater();
}

const Ting* Bygd::Paa(int x, int y) const
{
	if (x < 0 || y < 0 || x >= B || y >= H) return nullptr;
	auto i = ting.find(oppslag[y * B + x]); return i == ting.end() ? nullptr : &i->second;
}

int Bygd::NyTing(Slag s, int x, int y, int b, int h)
{
	Ting t; t.id = nesteId++; t.slag = s; t.x = x; t.y = y; t.b = b; t.h = h;
	if (s == Slag::Berg) t.mengde = 40; if (s == Slag::Hus) hus[t.id] = husbygg::Gammelt(); // fire senger, så en bygd som settes opp, er som før
	ting[t.id] = t; Oppdater(); Logg(t, -1, int(s)); return t.id;
}

// Utseendet til en voksen som er kjent på navnet. Gamle lagringer har ikke dette med
static void Utseende(Folk& f)
{
	const familie::Voksen* v = familie::FinnVoksen(f.navn); f.kvinne = v && v->kvinne; f.gammel = v && v->gammel; f.alder = f.gammel ? familie::ALDER_GAMMEL : familie::ALDER_VOKSEN;
	f.figur = v ? v->figur : f.navn; if (!v) for (char& c : f.figur) if (c >= 'A' && c <= 'Z') c = char(c + 32);
	if (f.figur.empty()) f.figur = "bo";
}

int Bygd::NyFolk(const std::string& navn, int x, int y)
{
	Folk f; f.id = nesteId++; f.navn = navn; Utseende(f); f.x = f.tx = f.ox = x; f.y = f.ty = f.oy = y;
	// det de fire første er gode på
	if (navn == "Ida") { f.plass = 10; f.evne[int(Jobb::Bygg)] = 130; }
	if (navn == "Bo") f.evne[int(Jobb::Hogg)] = 160;
	if (navn == "Ned") f.evne[int(Jobb::Dyrk)] = 150;
	if (navn == "Ada") f.evne[int(Jobb::Fiske)] = 160;
	f.behov = behov::Start(uint32_t(f.id)); folk.push_back(f); Kjennetegn(); return f.id;
}

void Bygd::GiVarer(int id, Vare v, int n) { ting.at(id).varer[v] += n; laget[v] += n; }

void Bygd::NyDal(uint32_t fro)
{
	Start(48, 34); rng = fro * 7919u + 17u;
	for (int y = 0; y < H; ++y) { const int m = 37 + (y % 17 < 8 ? 0 : 1) + (y > 22 ? 1 : 0); for (int x = m; x < m + 4; ++x) vann[y * B + x] = 1; }
	Oppdater(); const int cx = 21, cy = 17;
	NyTing(Slag::Baal, cx, cy); NyTing(Slag::Berg, cx + 6, cy - 3); NyTing(Slag::Berg, cx + 8, cy - 3); NyTing(Slag::Berg, cx + 7, cy - 5);
	{ const int l = NyTing(Slag::Lager, cx - 5, cy - 2, 3, 2); GiVarer(l, VED, tall::START_VED); GiVarer(l, KAAL, tall::START_KAAL); }
	for (int i = 0; i < 14; ++i) { const int x = 27 + Slump(8), y = 2 + Slump(5); if (!Paa(x, y) && Fri(x, y)) { const int r = Naermest(x, y, [&](int k) { const int a = k % B, b = k / B; if (!Fri(a, b)) return false; for (int j = -1; j < 2; ++j) for (int m = -1; m < 2; ++m) if (const Ting* t = Paa(a + m, b + j); t && t->slag == Slag::Berg) return false; return true; }); if (r >= 0) NyTing(Slag::Berg, r % B, r / B); } }
	// en romslig lysning, noen små glenner rundt om, og skog som er tykk uten å være en vegg
	int gx[7], gy[7], gr[7]; for (int i = 0; i < 7; ++i) { gx[i] = 3 + Slump(32); gy[i] = 2 + Slump(30); gr[i] = 4 + Slump(9); }
	for (int r = 0; r < B * H; ++r)
	{
		const int x = r % B, y = r / B, dx = x - cx, dy = y - cy; bool glenne = false; for (int i = 0; i < 7; ++i) glenne |= (x - gx[i]) * (x - gx[i]) + (y - gy[i]) * (y - gy[i]) * 2 < gr[i];
		if (Paa(x, y) || !Fri(x, y) || glenne || dx * dx + dy * dy * 2 < 118 + Slump(26) || Slump(100) < 26) continue;
		bool ved = false; for (int b = -1; b <= 2; ++b) for (int a = -1; a <= 1; ++a) if (const Ting* t = Paa(x - a, y - b); t && t->slag == Slag::Berg) ved |= ForNaer(a, b); // luft rundt bergene, se Kart.h
		if (ved || TreVedVann(x, y)) continue;
		Ting t; t.id = nesteId++; t.x = x; t.y = y; ting[t.id] = t;
	}
	Oppdater();
	Startfolk(cx, cy);
}

void Bygd::NyVerden(uint32_t fro, int felt)
{
	int cx, cy;
	if (felt > 3)
	{
		NyttLand(fro, felt); rng = fro * 7919u + 17u; NyeNaboer(); const int m = ramme / 2, mh = rammeH / 2; cx = startkart->sx + (m - 1) * FELTB; cy = startkart->sy + (mh - 1) * FELTH;
		for (int y = mh - 1; y <= mh + 1; ++y) for (int x = m - 1; x <= m + 1; ++x) LagLand(x, y);
	}
	else
	{
		Kart k = LagKart(fro); Start(k.B, k.H); rng = fro * 7919u + 17u; cx = k.sx; cy = k.sy;
		vann = std::move(k.vann); vad = std::move(k.vad); biom = std::move(k.biom);
		const auto legg = [&](Slag s, const std::vector<Kart::Punkt>& p, int mengde) { for (auto [x, y] : p) { Ting t; t.id = nesteId++; t.slag = s; t.x = x; t.y = y; t.mengde = mengde; ting.emplace_hint(ting.end(), t.id, t); } };
		legg(Slag::Berg, k.berg, 40); legg(Slag::Tre, k.traer, 0); // rett inn, for NyTing går over hele kartet hver gang
	}
	NyTing(Slag::Baal, cx, cy); { const int l = NyTing(Slag::Lager, cx - 5, cy - 2, 3, 2); GiVarer(l, VED, tall::START_VED); GiVarer(l, KAAL, tall::START_KAAL); }
	if (Vokser()) Avdekk(cx, cy, tall::SYN_BAAL, nullptr);
	Startfolk(cx, cy);
}

Folk* Bygd::Finn(int id) { for (Folk& f : folk) if (f.id == id) return &f; return nullptr; }
int Bygd::Antall(Vare v) const { int n = 0; for (int id : Alle(Slag::Lager)) n += ting.at(id).varer[v]; return n; }

// ------------------------------------------------ året, maten og veden
int Bygd::DagerTilVinter() const { return std::max(0, 4 * AARSDAGER - Vinterdager() - (Dag() - 1 - nullDag) % (4 * AARSDAGER)); }
int Bygd::MatPerDag() const
{
	int n = 0; for (const Folk& f : folk) n += f.barn ? familie::BARN_PORSJON : 100; // prosent av en voksen
	return (n * ((NATT * tall::SULT_DAG + (DOGN - NATT) * tall::SULT_NATT) / 100) + tall::MAALTID - 1) / tall::MAALTID;
}

int Bygd::VedPerNatt() const
{
	std::vector<int> v; for (int id : Alle(Slag::Hus)) v.push_back(Vinterved(husbygg::VedPerNatt(Huset(id))));
	if (!Alle(Slag::Legehytte).empty() && std::any_of(folk.begin(), folk.end(), [&](const Folk& f) { return Sengeliggende(f); })) for (int id : Alle(Slag::Legehytte)) if (!Leger(id).empty() || !Pasienter(id).empty()) v.push_back(Vinterved(tall::VED_BAAL)); // legehytta varmes når noen ligger der
	const size_t n = folk.size(); if (v.size() > n) { std::sort(v.rbegin(), v.rend()); v.resize(n); } // flere hus enn folk: de som bruker mest
	int sum = int(n) > Sengene() ? Vinterved(tall::VED_BAAL) : 0; for (int k : v) sum += k; return sum;
}

void Bygd::Meld(Hendelse::Slag s, const Folk* f)
{
	Hendelse h; h.slag = s;
	if (f) { h.folk = f->id; h.navn = f->navn; h.x = f->x; h.y = f->y; }
	else if (!Alle(Slag::Baal).empty()) { const Ting& t = ting.at(Alle(Slag::Baal)[0]); h.x = t.x; h.y = t.y; }
	if (hendelser.size() >= 100) hendelser.erase(hendelser.begin()); // ingen skjerm som tømmer
	hendelser.push_back(h);
}

// ------------------------------------------------ ingen skal bli stengt inne
// Hvilke av rutene i maal henger sammen med start? Bare svaret for dem er sikkert.
// Det letes ett steg om gangen fra start og fra hvert mål, og de som møtes, slår seg sammen. Er noen stengt inne, går den lille siden tom først.
// Derfor koster det etter hvor stor bygda eller lommen er, ikke etter hvor mye land som finnes. Ingen sniker gjennom hjørner, så det holder å gå rett fram
Flis<uint8_t> Bygd::Herfra(const Flis<uint8_t>& vegg, int start, const std::vector<int>& maal) const
{
	Flis<uint8_t> ut(vegg.size(), 0); if (vegg[start]) return ut;
	struct Let { int far; size_t neste; std::vector<int> ko; }; std::vector<Let> let; std::vector<int> besokt;
	static thread_local Flis<int> hos; if (hos.size() < vegg.size()) hos.assign(vegg.size(), -1); // hvem som har vært på ruten. Tømmes etterpå, så ingen må gå over hele kartet
	const int her = Omraade(start); const auto fra = [&](int r) { if (vegg[r] || hos[r] >= 0 || Omraade(r) != her) return; hos[r] = int(let.size()); let.push_back({hos[r], 0, {r}}); besokt.push_back(r); };
	const auto finn = [&](int n) { while (let[n].far != n) n = let[n].far = let[let[n].far].far; return n; };
	const auto steg = [&](int n) // n er alltid den første i sin gruppe, så start er 0 hele veien
	{
		const int r = let[n].ko[let[n].neste++], x = r % B;
		const auto til = [&](int k)
		{
			if (vegg[k]) return;
			if (hos[k] < 0) { hos[k] = n; let[n].ko.push_back(k); besokt.push_back(k); return; }
			int a = n, b = finn(hos[k]); if (a == b) return; if (b < a) std::swap(a, b);
			Let &A = let[a], &C = let[b]; C.far = a; if (A.ko.size() - A.neste < C.ko.size() - C.neste) { std::swap(A.ko, C.ko); std::swap(A.neste, C.neste); }
			A.ko.insert(A.ko.end(), C.ko.begin() + std::ptrdiff_t(C.neste), C.ko.end()); C.ko.clear(); C.neste = 0; n = a;
		};
		if (x) til(r - 1);
		if (x + 1 < B) til(r + 1);
		if (r >= B) til(r - B);
		if (r + B < B * H) til(r + B);
	};
	fra(start); for (int r : maal) fra(r);
	std::vector<int> igjen; for (int n = 1; n < int(let.size()); ++n) igjen.push_back(n);
	const auto tom = [&](int n) { return let[n].neste == let[n].ko.size(); };
	while (!igjen.empty() && !tom(0))
	{
		size_t k = 0; for (int n : igjen) { if (let[n].far != n || tom(n)) continue; steg(n); igjen[k++] = n; }
		igjen.resize(k); if (k && !tom(0)) steg(0);
	}
	ut[start] = 1; for (int r : maal) if (hos[r] >= 0 && !finn(hos[r])) ut[r] = 1;
	for (int r : besokt) hos[r] = -1;
	return ut;
}

template <class F> static void Rundt(const Ting& t, int B, int H, F f) // rutene langs sidene
{
	if (Bygd::ErBrygge(t)) { const auto [x, y] = Bygd::Bryggefot(t); if (x >= 0 && y >= 0 && x < B && y < H) f(y * B + x); return; } // bare fra land
	for (int x = t.x; x < t.x + t.b; ++x) { if (t.y) f((t.y - 1) * B + x); if (t.y + t.h < H) f((t.y + t.h) * B + x); }
	for (int y = t.y; y < t.y + t.h; ++y) { if (t.x) f(y * B + t.x - 1); if (t.x + t.b < B) f(y * B + t.x + t.b); }
}
static bool Dekker(const Ting& t, int x, int y) { return x >= t.x && y >= t.y && x < t.x + t.b && y < t.y + t.h; }
static bool Naabar(const Flis<uint8_t>& n, const Ting& t, int B, int H)
{
	bool ut = false; if (!Bygd::Vegger(t.slag) && !Bygd::Vegger(t.blir)) for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) ut |= n[y * B + x] != 0;
	Rundt(t, B, H, [&](int r) { ut |= n[r] != 0; }); return ut;
}

std::vector<int> Bygd::VedBaalet(const Flis<uint8_t>& vegg) const
{
	std::vector<int> ut; for (int id : Alle(Slag::Baal)) for (int i = 0; i < 4; ++i) { const Ting& t = ting.at(id); const int x = t.x + DX[i], y = t.y + DY[i]; if (x >= 0 && y >= 0 && x < B && y < H && !vegg[y * B + x]) ut.push_back(y * B + x); }
	// en lomme mellom bålet og husene er ikke ute: bare sidene som når et lager teller, hvis det finnes noen
	std::vector<int> med, maal; for (int id : Alle(Slag::Lager)) { const Ting& t = ting.at(id); Rundt(t, B, H, [&](int r) { maal.push_back(r); }); for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) maal.push_back(y * B + x); }
	for (int r : ut) { const auto n = Herfra(vegg, r, maal); if (std::any_of(maal.begin(), maal.end(), [&](int m) { return n[m] != 0; })) med.push_back(r); }
	return med.empty() ? ut : med;
}

// Ville bygget stenge noen eller noe ute fra bålet? Hus og hytter som er planlagt, regnes som ferdige, så to tomter ikke kan gjøre det sammen
bool Bygd::Stenger(Slag s, int x, int y, int b, int h) const
{
	Ting ny; const bool vegg = Vegger(s) || s == Slag::Plante; ny.slag = vegg ? s == Slag::Mur ? s : Slag::Hus : Slag::Aaker; ny.blir = ny.slag; ny.x = x; ny.y = y; ny.b = b; ny.h = h; return StengerAlle({ny}, vegg);
}
bool Bygd::StengerAlle(const std::vector<Ting>& nye, bool vegg) const
{
	std::vector<const Ting*> mitt; Flis<uint8_t> naa = sperret; bool planer = false, inntil = false, mur = nye[0].slag == Slag::Mur; // det spilleren har satt opp
	for (Slag hva : {Slag::Lager, Slag::Hus, Slag::Tomt, Slag::Aaker, Slag::Haug, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Skole, Slag::Kro, Slag::Gruvehus, Slag::Smie, Slag::Vakttaarn, Slag::Legehytte, Slag::Brygge, Slag::Mur, Slag::Port}) for (int id : Alle(hva))
	{
		const Ting& t = ting.at(id); const Ting& ny = nye[0]; mitt.push_back(&t); inntil |= vegg && t.x <= ny.x + ny.b && t.x + t.b >= ny.x && t.y <= ny.y + ny.h && t.y + t.h >= ny.y; // bygget kan ta den siste ruten ved naboen
		mur |= ErMur(t.slag) || (t.slag == Slag::Tomt && ErMur(t.blir));
		if (t.slag == Slag::Tomt && Vegger(t.blir)) { planer = true; for (int j = t.y; j < t.y + t.h; ++j) for (int i = t.x; i < t.x + t.b; ++i) naa[j * B + i] = 1; }
	}
	if (!planer && nye.size() == 1)
	{
		if (!vegg) return false;
		// henger rutene rundt huset sammen, kan alle gå rundt det
		const Ting& ny = nye[0]; std::vector<std::pair<int, int>> ring; const int x = ny.x, y = ny.y, X = x + ny.b, Y = y + ny.h;
		for (int i = x - 1; i <= X; ++i) ring.push_back({i, y - 1});
		for (int j = y; j <= Y; ++j) ring.push_back({X, j});
		for (int i = X - 1; i >= x - 1; --i) ring.push_back({i, Y});
		for (int j = Y - 1; j >= y; --j) ring.push_back({x - 1, j});
		int biter = 0; bool foer = Fri(ring.back().first, ring.back().second); for (auto [i, j] : ring) { const bool f = Fri(i, j); biter += f && !foer; foer = f; }
		if (biter <= 1 && !inntil) return false;
	}
	Flis<uint8_t> da = naa; if (vegg) for (const Ting& ny : nye) for (int j = ny.y; j < ny.y + ny.h; ++j) for (int i = ny.x; i < ny.x + ny.b; ++i) da[j * B + i] = 1;
	std::vector<int> maal; const auto med = [&](const Ting& t) { Rundt(t, B, H, [&](int r) { maal.push_back(r); }); for (int j = t.y; j < t.y + t.h; ++j) for (int i = t.x; i < t.x + t.b; ++i) maal.push_back(j * B + i); };
	for (const Ting& ny : nye) med(ny); const size_t kant = maal.size(); for (const Ting* t : mitt) med(*t); for (const Folk& f : folk) maal.push_back(f.ty * B + f.tx);
	bool baal = false;
	for (int start : VedBaalet(naa))
	{
		baal = true; const auto foer = Herfra(naa, start, maal), siden = Herfra(da, start, maal); bool tapt = false;
		for (const Ting* t : mitt) if (Naabar(foer, *t, B, H) && !Naabar(siden, *t, B, H)) { tapt = true; break; }
		for (const Folk& f : folk) if (const int r = f.ty * B + f.tx; foer[r] && !siden[r] && std::none_of(nye.begin(), nye.end(), [&](const Ting& ny) { return Dekker(ny, f.tx, f.ty); })) tapt = true;
		if (!tapt) { Flis<uint8_t> uten; for (const Ting& ny : nye) if (!tapt && !Naabar(siden, ny, B, H)) { if (uten.empty()) uten = Herfra(sperret, start, maal); tapt = Naabar(uten, ny, B, H); } } // selve bygget
		// med mur rundt bygda er det ikke nok at tingene kan nås: noen må også kunne komme ut til skogen og vannet
		if (!tapt && mur && vegg) for (size_t i = 0; i < kant && !tapt; ++i) if (const int r = maal[i]; foer[r] && !siden[r] && !da[r]) tapt = Stor(da, r);
		if (!tapt) return false; // går det bra fra én side av bålet, går det bra
	}
	return baal;
}

// Et hus eller en hytte blir ikke ferdig før alle er på riktig side av det. Byggeren går selv rundt
bool Bygd::Ferdig(Folk& f, const Ting& t)
{
	if (!Vegger(t.blir)) return true;
	Flis<uint8_t> da = sperret; for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) da[y * B + x] = 1;
	const auto start = VedBaalet(da); if (start.empty()) return true;
	std::vector<int> maal; Rundt(t, B, H, [&](int r) { maal.push_back(r); }); for (const Folk& a : folk) maal.push_back(a.ty * B + a.tx);
	Flis<uint8_t> siden(da.size(), 0); for (int s : start) if (!siden[s]) { const auto n = Herfra(da, s, maal); for (int r : maal) siden[r] |= n[r]; siden[s] = 1; }
	const auto inne = [&](const Folk& a) { const int r = a.ty * B + a.tx; return !siden[r] && !Dekker(t, a.tx, a.ty) && VedVei(start, r); };
	if (inne(f))
	{
		Vandre(f); int best = -1; Rundt(t, B, H, [&](int r) { if (siden[r] && Avstand(r) < UENDELIG && (best < 0 || Til(r) < Til(best))) best = r; });
		if (best < 0) return true;
		Plan p = f.plan; p.rute = best; Sett(f, p); return false;
	}
	for (const Folk& a : folk) if (inne(a)) return false;
	return true;
}

// Den som sto der huset kom, går ut på den siden som henger sammen med bålet
int Bygd::NaermesteUte(int x, int y, bool utenTing) const
{
	const auto start = VedBaalet(sperret); if (start.empty()) return NaermesteFri(x, y, utenTing);
	return Naermest(x, y, [&](int r) { return (!utenTing || !oppslag[r]) && VedVei(start, r); });
}

// Henger ruta sammen med en av disse?
bool Bygd::VedVei(const std::vector<int>& start, int r) const { const int o = Omraade(r); if (o >= 0) for (int s : start) if (Omraade(s) == o) return true; return false; }

// Noen som ikke kan gå til noe lager, rydder seg vei gjennom trær og berg. Barn klatrer over, og gjennom et hus kan alle gå når det ikke finnes noen annen vei
bool Bygd::Ut(Folk& f)
{
	const int s = f.ty * B + f.tx; std::unordered_map<int, std::pair<int, int>> sett; using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> q; sett[s] = {0, -1}; q.push({0, s}); int maal = -1;
	while (!q.empty() && maal < 0)
	{
		const auto [n, r] = q.top(); q.pop(); if (n > sett[r].first) continue;
		const int x = r % B, y = r / B; if (const Ting* t = Paa(x, y); t && t->slag == Slag::Lager) { maal = r; break; }
		for (int i = 0; i < 4; ++i)
		{
			const int a = x + DX[i], b = y + DY[i], k = b * B + a; if (a < 0 || b < 0 || a >= B || b >= H || vann[k] || !kjent[k]) continue;
			const Ting* t = sperret[k] ? Paa(a, b) : nullptr; if (sperret[k] && !t) continue;
			const int pris = n + (!t ? 1 : f.barn || Vegger(t->slag) || t->slag == Slag::Baal ? 100000 : t->slag == Slag::Berg ? 30 + 20 * t->mengde : 30);
			if (const auto [i2, ny] = sett.try_emplace(k, pris, r); ny || pris < i2->second.first) { i2->second = {pris, r}; q.push({pris, k}); }
		}
	}
	if (maal < 0) return false;
	std::vector<int> vei; for (int r = maal; r >= 0; r = sett[r].second) vei.push_back(r);
	std::reverse(vei.begin(), vei.end()); size_t i = 0; while (i < vei.size() && !sperret[vei[i]]) ++i;
	if (!i || i >= vei.size()) return false;
	const Ting* t = Paa(vei[i] % B, vei[i] / B); Plan p; p.rute = vei[i - 1];
	if (!f.barn && (t->slag == Slag::Tre || t->slag == Slag::Berg))
	{
		f.grunn = Grunn::Innestengt; if (Tatt(t->id, f)) { if (f.antall && f.jobb != Jobb::Ingen) { f.tilTomt = -1; LeggNed(f); Vandre(f); } if (f.jobb == Jobb::Ingen || !VelgJobb(f, f.jobb, false)) f.grunn = Grunn::Innestengt; return true; } // noen er alt i gang med det. Imens kan man gjøre jobben sin her inne
		p.gjor = Gjor::Arbeid; p.jobb = t->slag == Slag::Tre ? Jobb::Hogg : Jobb::Gruve; p.maal = t->id; p.antall = Gir(p.jobb, p.vare); p.igjen = t->arbeid ? t->arbeid : t->slag == Slag::Tre ? tall::ARBEID_TRE : tall::ARBEID_BERG; return Sett(f, p);
	}
	if (p.rute != s) { p.gjor = Gjor::Gaa; return Sett(f, p); }
	while (i < vei.size() && sperret[vei[i]]) ++i;
	if (i >= vei.size()) return false;
	f.x = f.tx = vei[i] % B; f.y = f.ty = vei[i] / B; return true;
}

// ------------------------------------------------ hva er opptatt? regnes ut fra planene
bool Bygd::Unngaas(const Folk& f, int id) const { auto i = f.unngaa.find(id); return i != f.unngaa.end() && i->second > tikk; }

bool Bygd::Tatt(int id, const Folk& f) const
{
#if GARD_FEIL == 1
	return false;
#endif
	for (const Folk& a : folk) if (a.id != f.id && a.plan.maal == id && a.plan.gjor == Gjor::Arbeid) return true;
	return false;
}

int Bygd::Ledig(const Ting& l, int v, const Folk& f) const
{
	int n = l.varer[v];
	for (const Folk& a : folk) if (a.id != f.id && a.plan.maal == l.id && a.plan.vare == v && (a.plan.gjor == Gjor::Hent || (a.plan.gjor == Gjor::Spis && !a.plan.begynt))) n -= a.plan.antall;
	return n;
}

int Bygd::Plass(const Folk& f, int v) const
{
	int n = 0;
	for (int id : Alle(Slag::Lager)) if (const Ting& t = ting.at(id); KanNaa(t)) n += Rommer(t) - t.varer[v];
	for (const Folk& a : folk)
	{
		if (a.id == f.id) continue;
		if (const auto h = ting.find(a.hytte); h != ting.end()) if (const Arbeidsplass* p = Plassen(h->second.slag); p && p->Gir(v)) continue; // det skal i hytta
		if (a.tilTomt < 0 && a.vare == v) n -= a.antall;
		if (a.plan.vare != v) continue;
		if (a.plan.gjor == Gjor::Arbeid) n -= a.plan.antall;
		if (a.plan.gjor == Gjor::Hent && a.tilTomt < 0) n -= a.plan.antall;
	}
	return n - (f.tilTomt < 0 && f.vare == v ? f.antall : 0);
}

int Bygd::Mangler(const Ting& t, int v, const Folk& f) const
{
	const auto k = Trengs(t); int n = (Plassen(t.slag) && !Trinnet(t.id).bygger ? Onsker(t, v) : v == VED ? k.ved : v == STEIN ? k.stein : 0) - Kommet(t, v);
	for (const Folk& a : folk) if (a.id != f.id && a.tilTomt == t.id) { if (a.vare == v) n -= a.antall; if (a.plan.gjor == Gjor::Hent && a.plan.vare == v) n -= a.plan.antall; }
	return n;
}

// ------------------------------------------------ familier
familie::Folkeliste Bygd::Liste() const
{
	familie::Folkeliste l; l.reserve(folk.size());
	for (const Folk& f : folk) { familie::Person p; p.id = f.id; p.navn = f.navn; p.figur = f.figur; p.kvinne = f.kvinne; p.gammel = f.gammel; p.barn = f.barn; p.alder = f.alder; p.partner = f.partner; p.mor = f.mor; p.far = f.far; p.legning = Legningen(f); l.push_back(p); }
	return l;
}

// To voksne blir bedre kjent, og til slutt kanskje et par. Den med lavest id husker det for begge
void Bygd::Kjenner(Folk& a, Folk& b, int n, bool prat)
{
	if (a.id > b.id) { Kjenner(b, a, n, prat); return; }
	if (a.id == b.id || a.barn || b.barn || a.partner >= 0 || b.partner >= 0 || !Passer(a, b) || person::Til(a.person, b.id) <= person::Forhold::Uvenn || person::Til(b.person, a.id) <= person::Forhold::Uvenn) return;
	auto& [grad, dag] = a.kjent.try_emplace(b.id, 0, 0).first->second; if (prat) { if (dag == Dag()) return; dag = Dag(); }
	grad = std::min(grad + n, familie::PAR_KJENT); if (grad < familie::PAR_KJENT || !familie::KanBliPar(Liste(), a.id, b.id, Foer())) return;
	a.partner = b.id; b.partner = a.id; person::Husk(a.person, person::Minne::Par, Dag(), b.navn); person::Husk(b.person, person::Minne::Par, Dag(), a.navn); Meld(Hendelse::Par, &a); Endte(Hendelse::Par, a, b);
	{ const auto alle = Liste(), foer = Foer(); std::vector<feide::En> l; for (Folk& f : folk) { feide::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.voksen = !f.barn; e.partner = f.partner; for (const Folk* k : {&a, &b}) if (f.id != k->id && (!Passer(f, *k) || familie::Slekt(alle, f.id, k->id, foer))) e.aldri.push_back(k->id); l.push_back(std::move(e)); } feide::NyttPar(l, a.id, b.id, Dag(), Kast()); }
	for (Folk& f : folk) { if (f.id == a.id || f.id == b.id) f.kjent.clear(); f.kjent.erase(a.id); f.kjent.erase(b.id); }
}

// Par og barna deres får et hus sammen så lenge det finnes et med plass til alle. De største familiene først
std::map<int, int> Bygd::FinnHjemmene() const
{
	const auto her = [&](int id) -> const Folk* { if (id >= 0) for (const Folk& f : folk) if (f.id == id) return &f; return nullptr; };
	std::map<int, std::vector<int>> fam; std::map<int, int> ut, ledig;
	for (const Folk& f : folk)
	{
		const Folk* v = &f; if (f.barn) { v = her(f.mor); if (!v) v = her(f.far); if (!v) v = her(f.verge); if (!v) v = &f; }
		fam[v->partner >= 0 ? std::min(v->id, v->partner) : v->id].push_back(f.id);
	}
	int flest = 0; for (int id : Alle(Slag::Hus)) flest = std::max(flest, ledig[id] = husbygg::Senger(Huset(id)));
	for (int n = flest; n >= 2; --n) for (auto& [k, hvem] : fam)
	{
		if (int(hvem.size()) != n) continue;
		for (auto& [bolig, l] : ledig) if (l >= n) { l -= n; for (int id : hvem) ut[id] = bolig; break; }
	}
	return ut;
}

// Hver samtale spør om dette to ganger, og om morgenen er det mange samtaler. Alt svaret bygger på, sammenlignes hver gang, så ingen trenger å si fra om en endring
const std::map<int, int>& Bygd::Hjemmene() const
{
	hjemNy.clear(); for (const Folk& f : folk) for (int n : {f.id, int(f.barn), f.mor, f.far, f.verge, f.partner}) hjemNy.push_back(n);
	hjemNy.push_back(-2); for (int id : Alle(Slag::Hus)) { hjemNy.push_back(id); hjemNy.push_back(husbygg::Senger(Huset(id))); }
	if (hjemNy != hjemNokkel) { hjemSvar = FinnHjemmene(); hjemNokkel.swap(hjemNy); }
	return hjemSvar;
}

int Bygd::Hjem(const Folk& f) const { const auto& h = Hjemmene(); const auto i = h.find(f.id); return i == h.end() ? -1 : i->second; }

// ------------------------------------------------ velge hva man skal gjøre
bool Bygd::Sett(Folk& f, Plan p)
{
	if (!Bane(f, p.rute)) return false;
	f.plan = p; f.grunn = Grunn::Ingen; f.fritid = Fritid::Staa; f.friTid = 0; f.med = -1; return true;
}

bool Bygd::Forsyn(Folk& f, int bareTomt)
{
	// arbeidsplassene får det de trenger av et bud, eller av den som arbeider der og mangler noe
	std::vector<int> plasser = Byggeplasser(); for (Slag s : {Slag::Gruvehus, Slag::Smie}) for (int id : Alle(s)) if (id == bareTomt || (bareTomt < 0 && f.jobb == Jobb::Baer)) plasser.push_back(id);
	const auto Reparasjon = [&](const Ting& t) { return t.slag == Slag::Hus && Huset(t.id).bygger == husbygg::Del::Reparasjon; };
	Plan best; int bd = UENDELIG, tomt = -1; if (plasser.empty()) return false;
	const auto varested = Varesteder(); int ved = 0, murspar = -1; for (int id : Alle(Slag::Lager)) ved += Ledig(ting.at(id), VED, f);
	for (int id : plasser)
	{
		const Ting& t = ting.at(id); if ((bareTomt >= 0 && id != bareTomt) || Unngaas(f, id) || !KanNaa(t)) continue;
		for (int k = 0; k < VARER; ++k)
		{
			const int v = Plassen(t.slag) ? VARER - 1 - k : k; /* kull og jern før ved */ int m = Mangler(t, v, f); if (m <= 0) continue;
			if (v == VED) if (const int spar = !ErMur(t.blir) ? Vedreserve(t) : murspar < 0 ? murspar = Vedreserve(t) : murspar) { if (ved <= spar) { if (tomt < 0) f.grunn = Grunn::SparerVed; continue; } m = std::min(m, ved - spar); }
			bool finnes = false;
			for (int lid : varested)
			{
				const Ting& l = ting.at(lid); if (!l.varer[v]) continue;
				const int n = std::min({m, Ledig(l, v, f), Baerer(f)}); if (n <= 0 || Unngaas(f, lid)) continue;
				const int r = Naa(l); if (r < 0) continue;
				finnes = true; const int d = Til(r) + 4 * (std::abs(t.x - f.ox) + std::abs(t.y - f.oy)) - (Reparasjon(t) ? HASTER : 0);
				if (d < bd) { bd = d; tomt = id; best.gjor = Gjor::Hent; best.jobb = Jobb::Bygg; best.maal = lid; best.rute = r; best.vare = v; best.antall = n; }
			}
			if (!finnes && Bygges(t)) f.grunn = v == VED ? Grunn::ManglerVed : Grunn::ManglerStein;
		}
	}
	if (tomt < 0) return false;
	if (ErMur(ting.at(tomt).blir)) { int m = 0; for (int id : plasser) if (m < Baerer(f) && ErMur(ting.at(id).blir) && ting.at(id).slag == Slag::Tomt) m += std::max(0, Mangler(ting.at(id), VED, f)); const Ting& l = ting.at(best.maal); best.antall = std::max(best.antall, std::min({m, Baerer(f), Ledig(l, VED, f), l.slag == Slag::Lager && murspar > 0 ? ved - murspar : f.plass})); } // ved til flere ruter i samme tur
	f.tilTomt = tomt; return Sett(f, best);
}

bool Bygd::VelgBaer(Folk& f, bool bareHauger)
{
	Plan best; int bd = UENDELIG, plass[VARER]; bool noe = false; std::fill(plass, plass + VARER, -1); const auto Rommer = [&](int v) { return plass[v] < 0 ? plass[v] = std::max(0, Plass(f, v)) : plass[v]; };
	for (int id : Alle(Slag::Haug))
	{
		const Ting& t = ting.at(id); if (Unngaas(f, id)) continue;
		int kan[VARER] = {}; bool noen = false; for (int v = 0; v < VARER; ++v) if (t.varer[v] > 0 && (!bareHauger || Rommer(v) > 0)) if (const int l = Ledig(t, v, f); l > 0) { kan[v] = std::min({l, Baerer(f), Rommer(v)}); noen |= kan[v] > 0 || !bareHauger; }
		if (!noen) continue; // å finne veien er dyrt, så det gjøres sist
		const int r = Naa(t); if (r < 0) continue;
		noe = true;
		for (int v = 0; v < VARER; ++v)
		{
			const int n = kan[v]; if (n <= 0) continue;
			if (Til(r) < bd) { bd = Til(r); best.gjor = Gjor::Hent; best.jobb = Jobb::Baer; best.maal = id; best.rute = r; best.vare = v; best.antall = n; }
		}
	}
	if (bd < UENDELIG) return Sett(f, best);
	if (!bareHauger) f.grunn = Grunn::IngentingAaBaere; // Forsyn sier fra hvis den sparer på veden
	if (!bareHauger && (FraHytter(f, true, noe) || Forsyn(f, -1) || FraHytter(f, false, noe))) return true;
	if (!bareHauger) f.grunn = noe ? Grunn::FulltLager : f.grunn == Grunn::SparerVed ? Grunn::SparerVed : Grunn::IngentingAaBaere;
	return false;
}

// Gjelder det fulltved sier, også for f? Da ville f ha funnet det, eller noe nærmere, ved å gå utover
bool Bygd::FortsattLedig(const Folk& f, Jobb j, bool bare) const
{
	const int her = vandretFra, l = fulltved[int(j)]; if (!huskLedig || l < 0 || her < 0 || sperret[her]) return false;
	if (j == Jobb::Fiske)
	{
		if (sperret[l] || oppslag[l] || !KanNaa(l)) return false;
		for (int i = 0; i < 4; ++i) if (Fiskevann(l % B + DX[i], l / B + DY[i])) return true;
		return false;
	}
	const auto i = ting.find(l); if (i == ting.end() || i->second.slag != (j == Jobb::Hogg ? Slag::Tre : Slag::Berg) || (bare && !merket.count(l)) || Unngaas(f, l)) return false;
	const Ting& t = i->second; for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) if (oppslag[y * B + x] != l || !kjent[y * B + x]) return false;
	return KanNaa(t);
}

// mer: har allerede noe i hendene og ser etter mer av det samme like ved
bool Bygd::VelgJobb(Folk& f, Jobb j, bool mer)
{
	if (Storm() && Utearbeid(j)) { f.grunn = Grunn::Uvaer; return false; }
	if (j == Jobb::Baer) return !mer && VelgBaer(f, false);
	if (j == Jobb::Utforsk) return !mer && VelgUtforsk(f);
	if (j == Jobb::Laerer) return !mer && VelgSkole(f);
	if (j == Jobb::Fiske && j == f.jobb && !IHytte(f) && !Alle(Slag::Brygge).empty()) TilBrygga(f);
	if (IHytte(f) && j == f.jobb) return VelgHytte(f, mer);
	if (j == Jobb::Vakt) return !mer && VelgVakt(f, nullptr);
	if (j == Jobb::Bygg)
	{
		if (mer) return false;
		const auto Reparasjon = [&](const Ting& t) { return t.slag == Slag::Hus && Huset(t.id).bygger == husbygg::Del::Reparasjon; };
		bool tomt = false; f.grunn = Grunn::IngenTomt; int bd = UENDELIG; Plan p;
		for (int id : Byggeplasser())
		{
			const Ting& t = ting.at(id); if (Unngaas(f, id)) continue;
			const int r = Naa(t); if (r < 0) continue;
			tomt = true; if (const auto k = Trengs(t); Kommet(t, VED) < k.ved || Kommet(t, STEIN) < k.stein) continue;
			if (const bool mur = ErMur(t.slag) || (t.slag == Slag::Tomt && ErMur(t.blir)); (mur || Boligarbeid(t)) && Byggere(id, &f) >= (mur ? t.b * t.h : husbygg::BYGGERE)) continue; // én på hver rute av muren
			const int d = Til(r) + 4 * (std::abs(t.x - f.ox) + std::abs(t.y - f.oy)) - (Reparasjon(t) ? HASTER : 0);
			if (d < bd) { bd = d; p.gjor = Gjor::Arbeid; p.jobb = j; p.maal = id; p.rute = r; p.igjen = 4000; }
		}
		if (bd < UENDELIG) return Sett(f, p);
		if (tomt) f.grunn = Grunn::Opptatt;
		return (tomt && Forsyn(f, -1)) || VelgVei(f);
	}
	// er noe merket, tar de det først, også når lageret er fullt: da legges det på bakken. Den som har noe i hendene, går hjem med det før hen tar det neste langt unna
	const bool bare = MerketTil(f, j);
	int v; const int gir = Gir(j, v); const bool rom = (bare || Plass(f, v) >= gir) && f.antall + gir <= Baerer(f);
	bool finnes = false, naar = false, lager = false; Plan best; int bd = mer ? 40 : UENDELIG; best.gjor = Gjor::Arbeid; best.jobb = j;
	for (int id : Alle(Slag::Lager)) if (KanNaa(ting.at(id))) lager = true;
	auto prov = [&](int id, int r, int arbeid, int antall)
	{
		naar = true; if (antall && !rom && j != Jobb::Dyrk) return;
		const int halv = id >= 0 ? ting.at(id).arbeid : f.kast; if (halv) arbeid = std::min(arbeid, halv);
		const int d = Til(r) + (mer || bare ? 0 : 3 * (std::abs(r % B - f.ox) + std::abs(r / B - f.oy))) - (halv && id >= 0 ? 100 : 0); // helst det som er halvferdig
		if (d < bd || (d == bd && best.rute >= 0 && (id != best.maal ? id < best.maal : r < best.rute))) { bd = d; best.maal = id; best.rute = r; best.igjen = arbeid; best.vare = antall ? v : -1; best.antall = antall; }
	};
	bool opptatt = false, fullt = false, kaldt = false;
	// det de andre er i gang med, samlet én gang. Tatt leser alle folkene for hvert sted, og her kan det bli mange steder. Ingen planer endres før Sett
	std::vector<int> tatt; tatt.reserve(folk.size());
	for (const Folk& a : folk) if (a.id != f.id && a.plan.gjor == Gjor::Arbeid)
	{
		if (j == Jobb::Fiske) { if (a.plan.jobb == j) tatt.push_back(a.plan.rute); }
#if GARD_FEIL != 1
		else tatt.push_back(a.plan.maal);
#endif
	}
	const auto Opptatt = [&tatt](int sted) { return std::find(tatt.begin(), tatt.end(), sted) != tatt.end(); };
	if (j == Jobb::Dyrk) for (int id : Alle(Slag::Aaker))
	{
		const Ting& t = ting.at(id); const int r = Naa(t); if (r < 0) continue;
		finnes = true; if (Opptatt(id) || Unngaas(f, id)) { opptatt = true; continue; }
		if (t.saadd && t.mengde >= Moden(t)) { const int n = avling::SLAG[t.avling].gir; const bool plass = (bare || Plass(f, v) >= n) && f.antall + n <= Baerer(f); if (plass) prov(id, r, tall::ARBEID_JORD, n); else naar = fullt = true; }
		else if (Tid() == Aarstid::Vinter) kaldt = true;
		else if (!mer && (!t.saadd || !t.vaat)) prov(id, r, tall::ARBEID_JORD, 0);
	}
	else
	{
		// trær, berg og strender finnes rute for rute utover. Ingen lenger unna enn bd kan være bedre, bortsett fra de halvferdige, som trekker 100 fra
		const int gis = j == Jobb::Fiske && Tid() == Aarstid::Vinter ? Vinterfisk() : gir;
		const auto se = [&](int r)
		{
			const int x = r % B, y = r / B;
			if (j == Jobb::Fiske)
			{
				if (oppslag[r]) return;
				bool strand = false; for (int i = 0; i < 4; ++i) { const int a = x + DX[i], b = y + DY[i]; strand |= Fiskevann(a, b); }
				if (!strand) return;
				finnes = true;
				if (Opptatt(r)) opptatt = true; else { prov(-1, r, Tid() == Aarstid::Vinter ? tall::ARBEID_FISK_VINTER : tall::ARBEID_FISK, gis); fullt |= !rom; if (!rom) fulltved[int(j)] = r; }
				return;
			}
			for (int i = 0; i < 4; ++i)
			{
				const int a = x + DX[i], b = y + DY[i]; if (a < 0 || b < 0 || a >= B || b >= H || !sperret[b * B + a] || !oppslag[b * B + a] || !kjent[b * B + a]) continue;
				// har noen av de andre rutene ved siden av kortere vei, hører treet til den. Det avgjør de fleste uten å slå opp treet
				bool annen = false; for (int k = 0; k < 4; ++k) { const int c = a + DX[k], e = b + DY[k]; if (c < 0 || e < 0 || c >= B || e >= H) continue; const int q = e * B + c; annen |= avst[q] < avst[r] && !sperret[q]; } if (annen) continue;
				const Ting& t = ting.at(oppslag[b * B + a]); if (t.slag != (j == Jobb::Hogg ? Slag::Tre : Slag::Berg) || (bare && !merket.count(t.id)) || Naa(t) != r) continue;
				finnes = true; if (Opptatt(t.id) || Unngaas(f, t.id)) { opptatt = true; continue; }
				prov(t.id, r, j == Jobb::Hogg ? tall::ARBEID_TRE : tall::ARBEID_BERG, gir); fullt |= !rom; if (!rom) fulltved[int(j)] = t.id;
			}
		};
		// Er det ikke rom for mer, blir det ikke noe arbeid uansett. Letingen skal bare si om det var lageret det sto på, og det spør mange om hele tiden når lageret er fullt og skogen langt unna
		if (!rom && !mer && gis > 0 && !Opptatt(fulltved[int(j)]) && FortsattLedig(f, j, bare)) fullt = true;
		else
		{
			for (const int r : rort) if (avst[r] <= ferdig) se(r);
			while (iKoe && ferdig - (j == Jobb::Fiske ? 0 : 100) < bd && !(fullt && !rom)) { Utover(); for (const int r : siste) se(r); }
		}
	}
	if (best.rute >= 0) return Sett(f, best);
	f.grunn = fullt ? (lager ? Grunn::FulltLager : Grunn::IngenLager) : kaldt ? Grunn::ForKaldt : opptatt ? Grunn::Opptatt : j == Jobb::Hogg ? Grunn::IngenTraer : j == Jobb::Gruve ? Grunn::IngenStein : j == Jobb::Fiske ? Grunn::IngenVann : finnes ? Grunn::Vokser : Grunn::IngenAaker;
	(void)naar; return false;
}

// Bare når det finnes mat å nå, og ikke når arbeidet er ferdig om et øyeblikk
bool Bygd::SpiserFoerst(const Folk& f)
{
	if (!Selvhjulpen(f) || (!FaarMat(f) && Villmat() < 0) || f.sult >= tall::SULT_SPISER || (f.plan.begynt && f.plan.igjen <= 1500 && f.sult >= tall::SULT_SVAK)) return false;
	bool sett = false; if (Villmat() >= 0) { Vandre(f); sett = true; for (int id : Alle(Slag::Lager)) if (Naa(ting.at(id)) >= 0) return true; }
	if (!FaarMat(f)) return false;
	for (int id : Matsteder())
	{
		const Ting& t = ting.at(id); if (Ledig(t, KAAL, f) <= 0 && Ledig(t, FISK, f) <= 0 && Ledig(t, BAER, f) <= 0) continue;
		if (!sett) { Vandre(f); sett = true; }
		if (Naa(t) >= 0) return true;
	}
	return false;
}

bool Bygd::VelgMat(Folk& f, int langt) // den nærmeste maten, hvis den ikke er lenger unna enn langt
{
	if (VelgVillmat(f, langt)) return true; // det som er hentet langt ute, er utenom rasjonene
	if (f.ordre != behov::Ordre::Spis && !FaarMat(f)) return false;
	Plan p; int bd = UENDELIG;
	for (int id : Matsteder())
	{
		const Ting& t = ting.at(id); if (!t.varer[KAAL] && !t.varer[FISK] && !t.varer[BAER]) continue;
		const int r = Naa(t); if (r < 0) continue;
		for (int v : {int(KAAL), int(FISK), int(BAER)}) if (Ledig(t, v, f) > 0 && Til(r) < bd) { bd = Til(r); p.gjor = Gjor::Spis; p.maal = id; p.rute = r; p.vare = v; p.antall = 1; p.igjen = 2500; }
	}
	if (bd >= langt) return false;
	p.rute = Foran(f, ting.at(p.maal), p.rute); return Sett(f, p);
}

constexpr int SYKESENG = 3; // igjen i planen til en såret eller syk som hviler om dagen. 1 er en lur, og 2 er den som sovnet der den sto
// Et sted å sove. hvil er sann for den som legger seg om dagen, og da sover man til man er uthvilt
void Bygd::VelgSeng(Folk& f, bool hvil)
{
	Plan p;
	// helst hjemme hos familien, så en seng ingen familie trenger, så en hvilken som helst seng, så bålet, ellers der man står
	const auto& hjem = Hjemmene(); const auto bor = [&](int id) { const auto i = hjem.find(id); return i == hjem.end() ? -1 : i->second; }; const int mitt = bor(f.id);
	int bd = UENDELIG; p.gjor = Gjor::Sov; p.igjen = hvil; p.rute = f.ty * B + f.tx; if (VelgSykeseng(f, p) && Sett(f, p)) return;
	const auto se = [&](int id)
	{
		const Ting& t = ting.at(id); if (bd < (t.slag == Slag::Baal ? 200000 : id == mitt ? 0 : mitt >= 0 ? 100000 : 10000)) return; // kan uansett ikke bli bedre
		const int r = t.slag == Slag::Baal ? Leie(t, f) : Naa(t); if (r < 0) return;
		int n = 0, venter = 0; for (const Folk& a : folk) if (a.id != f.id) { if (a.plan.gjor == Gjor::Sov && a.plan.maal == id) ++n; else if (a.plan.gjor != Gjor::Sov && bor(a.id) == id) ++venter; }
		const int senger = t.slag == Slag::Hus ? husbygg::Senger(Huset(id)) : 0; if (t.slag == Slag::Hus && n >= senger) return;
		if (!f.unna.empty() && t.slag == Slag::Hus && id != mitt) for (const Folk& a : folk) if (a.plan.gjor == Gjor::Sov && a.plan.maal == id && f.unna.count(a.id)) return;
		const int d = Til(r) + (t.slag == Slag::Baal ? 200000 : id == mitt ? 0 : mitt >= 0 || n + venter >= senger ? 100000 : 10000); if (d < bd || (d == bd && id < p.maal)) { bd = d; p.maal = id; p.rute = r; }
	};
	if (mitt >= 0) se(mitt);
	for (int id : Alle(Slag::Hus)) if (id != mitt) se(id);
	for (int id : Alle(Slag::Baal)) se(id);
	Sett(f, p);
}

void Bygd::Velg(Folk& f)
{
	f.neste = tikk + 5; Vandre(f); Plan p;
	if (f.tilTomt >= 0 && (!f.antall || !ting.count(f.tilTomt) || (!Bygges(ting.at(f.tilTomt)) && !Onsker(ting.at(f.tilTomt), f.vare)))) f.tilTomt = -1;
	if (VelgVann(f)) return; // tørsten går foran alt
	if (VelgOrdre(f)) return;
	if (Leggetid(f))
	{
		if (!Natt() && f.sult < tall::SULT_SPISER && VelgMat(f)) return; // en vakt spiser før den legger seg
		VelgSeng(f, false); return;
	}
	if (f.sult < tall::SULT_SPISER && Selvhjulpen(f) && VelgMat(f)) return;
	bool lager = false, naar = false; for (int id : Alle(Slag::Lager)) { lager = true; naar |= KanNaa(ting.at(id)); }
	// er noen andre alt i gang med veien ut, kan hen gjøre det som går an her inne mens hen venter
	bool venter = false; if (lager && !naar && Ut(f)) { venter = f.plan.gjor == Gjor::Ingenting && f.grunn == Grunn::Innestengt && !f.barn; if (!venter) return; }
	if (VelgBehov(f)) return;
	if (Sengeliggende(f)) { if (f.antall) { LeggNed(f); Vandre(f); } VelgSeng(f, true); if (f.plan.gjor == Gjor::Sov) f.plan.igjen = SYKESENG; return; }
	if (VelgSamling(f) || VelgRunde(f)) return;
	if (f.barn && !f.antall && !Arbeidstid(f)) { if (!VelgSkole(f)) f.grunn = Grunn::Leker; return; }
	if (f.antall)
	{
		if (f.tilTomt >= 0)
		{
			const Ting& t = ting.at(f.tilTomt); const int r = Naa(t);
			if (r >= 0 && !Unngaas(f, t.id)) { p.gjor = Gjor::Lever; p.jobb = Jobb::Bygg; p.maal = t.id; p.rute = r; if (Sett(f, p)) return; }
			f.tilTomt = -1;
		}
		if (TilHytta(f) || (!f.barn && f.jobb != Jobb::Hogg && f.jobb != Jobb::Gruve && VelgVei(f))) return; // de to skal hjem med det de har hentet
		int v = -1; if (f.jobb >= Jobb::Hogg && f.jobb <= Jobb::Dyrk) Gir(f.jobb, v);
		if (v == f.vare && (!f.barn || Arbeidstid(f)) && VelgJobb(f, f.jobb, true)) return;
		int bd = UENDELIG;
		for (int id : Alle(Slag::Lager))
		{
			const Ting& t = ting.at(id); if (t.varer[f.vare] >= Rommer(t) || Unngaas(f, id)) continue;
			const int r = Naa(t); if (r >= 0 && Til(r) < bd) { bd = Til(r); p.gjor = Gjor::Lever; p.jobb = f.jobb; p.maal = id; p.rute = r; }
		}
		if (bd < UENDELIG && Sett(f, p)) return;
		LeggNed(f); Vandre(f); // ingen steder å gjøre av det: legg det pent på bakken
	}
	// treet spilleren pekte på, hogges også når lageret er fullt, og da blir veden liggende. Ellers kan et fullt lager stenge veien til vannet for alltid
	if (const Ting* t = f.gaaDit && f.jobb == Jobb::Hogg && !f.antall ? Paa(f.ox, f.oy) : nullptr; t && t->slag == Slag::Tre && !Tatt(t->id, f) && !Unngaas(f, t->id)) if (const int r = Naa(*t); r >= 0)
	{
		p.gjor = Gjor::Arbeid; p.jobb = f.jobb; p.maal = t->id; p.rute = r; p.igjen = t->arbeid ? std::min(t->arbeid, tall::ARBEID_TRE) : tall::ARBEID_TRE; p.antall = Gir(f.jobb, p.vare); if (Sett(f, p)) return;
	}
	if (f.gaaDit && f.jobb != Jobb::Utforsk)
	{
		f.gaaDit = false; const int r = f.oy * B + f.ox;
		if (f.jobb != Jobb::Hogg && Avstand(r) < UENDELIG) { p.gjor = Gjor::Gaa; p.rute = r; if (Sett(f, p)) return; }
	}
	Grunn g = Grunn::TrengerOppgave;
	if (f.jobb != Jobb::Ingen) { if (VelgJobb(f, f.jobb, false)) return; g = f.grunn; }
	// ingenting å gjøre i egen jobb: hjelp til med å rydde det som ligger på bakken
	if (f.jobb != Jobb::Baer && VelgBaer(f, true)) return;
	if (Selvhjulpen(f) && Folkene(selvstyre::Omraade::Venner) && Krolyst(f) && VelgKro(f)) return; // om kvelden, se Kro.cpp
	if (FinnPaa(f)) return; // eller med noe annet bygda mangler, se Paafunn.cpp
	f.grunn = venter ? Grunn::Innestengt : g;
}

// ------------------------------------------------ gjøre det
void Bygd::Dropp(int x, int y, int v, int n)
{
	if (n <= 0) return;
	for (int d = 0; d <= 2; ++d) for (int b = -d; b <= d; ++b) for (int a = -d; a <= d; ++a)
	{
		const Ting* t = Paa(x + a, y + b); if (t && t->slag == Slag::Haug) { ting[t->id].varer[v] += n; return; }
	}
	const int r = NaermesteFri(x, y, true);
	if (r < 0) { for (auto& [id, t] : ting) if (t.slag == Slag::Haug || t.slag == Slag::Lager) { t.varer[v] += n; return; } brukt[v] += n; return; }
	Ting h; h.slag = Slag::Haug; h.x = r % B; h.y = r / B; h.varer[v] = n; SettInn(h);
}

void Bygd::LeggNed(Folk& f) { if (f.antall) Dropp(f.tx, f.ty, f.vare, f.antall); f.antall = 0; f.vare = -1; f.tilTomt = -1; }

void Bygd::Avbryt(Folk& f, bool unngaa)
{
	if (f.plan.gjor == Gjor::Arbeid && f.plan.begynt && f.plan.igjen > 0 && f.plan.jobb != Jobb::Bygg && f.plan.jobb != Jobb::Vakt) // det som er gjort, står igjen
	{
		const auto q = ting.find(f.plan.maal); const Slag hos = q == ting.end() ? Slag::Tre : q->second.slag;
		if (f.plan.jobb == Jobb::Sank || (hos == Slag::Gruvehus && f.plan.antall)) f.kurv = f.plan.igjen; else if (hos == Slag::Smie) { q->second.arbeid = f.plan.igjen; q->second.mengde = f.plan.antall; } else if (f.plan.sted >= 0 || f.plan.jobb == Jobb::Utforsk) {} else if (f.plan.maal < 0 || hos == Slag::Brygge) f.kast = f.plan.igjen; else if (const auto i = ting.find(f.plan.maal); i != ting.end() && (i->second.slag == Slag::Tre || i->second.slag == Slag::Berg || i->second.slag == Slag::Aaker)) i->second.arbeid = f.plan.igjen;
	}
	if (unngaa && f.plan.maal >= 0) f.unngaa[f.plan.maal] = tikk + 60;
	if (f.plan.gjor == Gjor::Hent) f.tilTomt = -1;
	f.plan = Plan(); f.bane.clear(); f.neste = tikk; f.fritid = Fritid::Staa; f.friTid = 10; f.med = -1;
}

void Bygd::Utfor(Folk& f)
{
	Plan& p = f.plan; Ting* t = nullptr;
	if (p.maal >= 0) { auto i = ting.find(p.maal); if (i == ting.end()) { Avbryt(f, false); return; } t = &i->second; }
	switch (p.gjor)
	{
	case Gjor::Dekk: Dekk(f); return;
	case Gjor::Skole: VaerMed(f); return;
	case Gjor::Gaa: if (f.ordre == behov::Ordre::Gaa) { if (!p.begynt) { p.begynt = true; p.igjen = 150; } if (--p.igjen > 0) return; Ferdig(f, behov::Ordre::Gaa); } Avbryt(f, false); f.friTid = 100; f.grunn = Grunn::TrengerOppgave; return; // blir stående litt der man ble sendt
	case Gjor::Sov: if (p.igjen == SYKESENG && Sovetid(f) && t && t->slag != Slag::Legehytte) { Avbryt(f, false); return; } // om kvelden velger den syke seng sammen med de andre, så ingen tar familiens plass
		if (Sovetid(f) && f.ordre != behov::Ordre::Sov) p.igjen = 0; // har noen hvilt inn i natten, våkner de som alle andre
		if (p.igjen == SYKESENG) { if (!Sengeliggende(f) || (tikk >= f.behovVent && behov::Haster(f.behov, 0, ~(1u << int(behov::Slag::Sovn)), true) != behov::Slag::Antall)) Avbryt(f, false); return; }
		if (p.igjen ? f.behov.tall[int(behov::Slag::Sovn)] >= behov::Prosent(f.ordre == behov::Ordre::Sov ? 95 : p.igjen == 2 ? behov::VAAKNER : 40) : Oppe(f) && (folk.size() < 25 || (tikk + f.id) % 10 == 0) /* i en stor bygd ikke alle på en gang, for hver av dem skal finne noe å gjøre */) { Ferdig(f, behov::Ordre::Sov); Avbryt(f, false); } return;
	case Gjor::Spis:
		if (!p.begynt && p.vare < 0) { if (!SpisVilt(f)) { Avbryt(f, false); return; } p.begynt = true; }
		if (!p.begynt) { if (!t || t->varer[p.vare] < 1) { Avbryt(f, false); return; } --t->varer[p.vare]; ++brukt[p.vare]; p.begynt = true; p.maal = -1; if (t->slag == Slag::Haug && !t->sum()) TaBort(t->id); }
		p.igjen -= 100; if (p.igjen <= 0) { if (GirBort(f)) return; f.sult = std::min(tall::METT, f.sult + (p.vare < 0 ? p.antall : tall::MAALTID)); ++f.doegn.maaltider; behov::Spiste(f.behov); Ferdig(f, behov::Ordre::Spis); Avbryt(f, false); }
		return;
	case Gjor::Hent:
	{
		const int n = std::min({p.antall, t->varer[p.vare], Baerer(f) - f.antall}); if (n <= 0 || (f.antall && f.vare != p.vare)) { Avbryt(f, false); return; }
		t->varer[p.vare] -= n; f.vare = p.vare; f.antall += n; const int tomt = f.tilTomt;
#if GARD_FEIL == 2
		if (n > 3) --f.antall;
#endif
		if (t->slag == Slag::Haug && !t->sum()) TaBort(t->id);
		Avbryt(f, false); f.tilTomt = tomt; return;
	}
	case Gjor::Lever:
	{
		int n = f.antall;
		if (f.tilTomt == t->id && Tallene(t->slag, 1)) { f.antall -= TilOppgradering(t->id, f.vare, n); n = 0; }
		else if (t->slag == Slag::Tomt || t->slag == Slag::Hus) { const auto k = Trengs(*t); n = std::min(n, (f.vare == VED ? k.ved : f.vare == STEIN ? k.stein : 0) - t->varer[f.vare]); }
		else if (const Arbeidsplass* a = Plassen(t->slag)) 
		{
			if (!a->Gir(f.vare)) n = std::clamp(Onsker(*t, f.vare) - t->varer[f.vare], 0, n);
			else
			{
				if (t->slag == Slag::Gruvehus && f.vare == STEIN) { const int bort = std::clamp(t->varer[STEIN] + n - tall::GRUVE_STEIN, 0, n); brukt[STEIN] += bort; f.antall -= bort; n -= bort; } // på berghalden
				n = std::min(n, Rommer(*t) - Fylt(*t));
			}
		}
		else n = std::min(n, Rommer(*t) - t->varer[f.vare]);
		// den rotete slipper det av og til ved døra, og da må noen bære det inn
		if (n > 0 && t->slag == Slag::Lager && f.person.saertrekk == person::Saer::Rotete && !person::PaaPlass(f.person, Kast())) { LeggNed(f); Avbryt(f, false); return; }
		if (n > 0) { t->varer[f.vare] += n; f.antall -= n; }
		if (!f.antall) f.vare = -1;
		int mur = -1; if (f.antall && t->slag == Slag::Tomt && ErMur(t->blir)) { Vandre(f); mur = NesteMur(f, t->x, t->y); } f.tilTomt = -1; Avbryt(f, false); f.tilTomt = mur; return;
	}
	case Gjor::Arbeid: break;
	default: Avbryt(f, false); return;
	}
	// arbeid: tingen kan ha endret seg siden planen ble lagt
	if (t && ((p.jobb == Jobb::Hogg && t->slag != Slag::Tre) || (p.jobb == Jobb::Gruve && t->slag != Slag::Berg && t->slag != Slag::Gruvehus) || (p.jobb == Jobb::Smi && t->slag != Slag::Smie) || (p.jobb == Jobb::Vakt && t->slag != Slag::Vakttaarn) || (p.jobb == Jobb::Lege && t->slag != Slag::Legehytte) || (p.jobb == Jobb::Fiske && t->slag != Slag::Brygge) || (p.jobb == Jobb::Bygg && !Bygges(*t)) || ((p.jobb == Jobb::Sank || p.jobb == Jobb::Skog) && t->slag != Slag::Tre) || ((p.jobb == Jobb::Sank || (p.jobb == Jobb::Dyrk && !p.antall)) && Tid() == Aarstid::Vinter))) { Avbryt(f, false); return; }
	if (p.jobb == Jobb::Smi && !p.begynt) { if (t->mengde == p.antall && t->arbeid > 0) t->arbeid = t->mengde = 0; else p.igjen = p.antall; } // tar opp igjen det som lå halvferdig på ambolten
	if (!p.begynt) { p.begynt = true; SeRundt(f); }
	int fart = f.fart; if (f.sult < tall::SULT_SVAK || f.kulde) fart /= 2;
	if (const int v = Villfart(f); v < 100) fart = std::max(1, fart * v / 100);
	fart = std::max(1, fart * behov::Fart(f.behov) / 100 * sykdom::Fart(f.syk) / 100 * styre::Arbeid(styret, f.id, Dag()) / 100 * (p.jobb == f.jobb ? 100 : tall::HJELP_FART) / 100);
	if (!verksted.ting.empty()) fart = fart * smie::Fart(verksted, f.id, Faget(p.jobb)) / 100;
	if (const int mer = Fartsbonus(f, t)) fart = fart * (100 + mer) / 100;
	p.igjen -= fart; if (tikk % person::OVE_TIKK == f.id % person::OVE_TIKK) Ov(f, p.jobb);
	if (!verksted.ting.empty() && tikk % person::OVE_TIKK == f.id % person::OVE_TIKK) if (const smie::Redskap* r = smie::Med(verksted, f.id, Faget(p.jobb))) { const int id = r->id; if (!Sparer(f, p.jobb == Jobb::Hogg ? kunnen::Slag::SparOks : p.jobb == Jobb::Gruve ? kunnen::Slag::SparHakke : kunnen::Slag::Ingen) && smie::Bruk(verksted, f.id, Faget(p.jobb), Kast())) Verkstedet({smie::Hendelse::Brakk, f.id, -1, id}); }
	if (Legger(f)) { Veiarbeid(f, fart); return; }
	if (p.jobb == Jobb::Vakt) { if (p.igjen <= 0 || !Natt()) Avbryt(f, false); return; }
	if (p.jobb == Jobb::Lege) { Stell(f, *t); return; }
	if (t && Plassen(t->slag) && p.jobb != Jobb::Bygg && p.jobb != Jobb::Fiske) { Haandverk(f, *t, fart); return; }
	if (p.jobb == Jobb::Bygg)
	{
		if (Boligarbeid(*t)) fart = std::max(1, fart * husbygg::Fart(Byggere(t->id, nullptr)) / 100);
		if (Trinnet(t->id).bygger) { ByggOpp(t->id, fart); if (p.igjen <= 0 && f.plan.gjor == Gjor::Arbeid) Avbryt(f, false); return; }
		if (t->slag == Slag::Hus)
		{
			husbygg::Hus& h = hus.at(t->id); const bool rep = h.bygger == husbygg::Del::Reparasjon;
			if (husbygg::Bygg(h, fart, Dag())) { Spar(f, *t); Brukt(*t); const int id = t->id; if (!rep) MeldHus(Hendelse::Utbygd, *t); Slepp(id); return; }
			if (p.igjen <= 0) Avbryt(f, false);
			return;
		}
		if (ErMur(t->slag) || t->slag == Slag::Brygge) { ArbeidMur(f, *t, fart); return; }
		const bool klar = t->arbeid == 1; t->arbeid -= fart; // et hus som venter på at noen skal gå ut, ses på nå og da. Det er dyrt på et stort kart, og mange kan stå og vente
		if (t->arbeid <= 0 && ((klar && (tikk + f.id) % 20) || !Ferdig(f, *t))) t->arbeid = 1;
		else if (t->arbeid <= 0) { Spar(f, *t); Brukt(*t); t->slag = t->blir; if (t->slag != Slag::Brygge) t->mengde = 0; Byttet(*t, Slag::Tomt); Avbryt(f, false); }
		if (f.plan.gjor == Gjor::Arbeid && f.plan.igjen <= 0) Avbryt(f, false);
		return;
	}
	if (p.igjen > 0) return;
	if (t && t->slag == Slag::Sted) { const int nr = t->mengde; Avbryt(f, false); Undersok(f, nr); return; }
	if (p.sted >= 0 && p.jobb == Jobb::Utforsk) { const int r = p.sted; Avbryt(f, false); PlukkVilt(f, r); return; }
	if (p.sted >= 0) { const int r = p.sted; Avbryt(f, false); if (KanPlante(r) && Tid() != Aarstid::Vinter && !Stenger(Slag::Plante, r % B, r / B, 1, 1)) { Plant(r); if (Sparer(f, kunnen::Slag::FlereSpirer)) for (const int q : {r - 1, r + 1, r - B, r + B}) if (q >= 0 && q < B * H && std::abs(q % B - r % B) < 2 && KanPlante(q) && !Stenger(Slag::Plante, q % B, q / B, 1, 1)) { Plant(q); break; } } return; }
	const int tx = t ? t->x : f.x, ty = t ? t->y : f.y; const int v = p.vare; int n = p.antall; if (p.jobb == Jobb::Sank) f.kurv = 0; else if (p.jobb == Jobb::Fiske) f.kast = 0; else if (t) t->arbeid = 0;
	if (p.jobb == Jobb::Hogg || p.jobb == Jobb::Skog) { t->slag = Slag::Spire; t->mengde = 0; Byttet(*t, Slag::Tre); }
	else if (p.jobb == Jobb::Gruve) { n = std::min(n, t->mengde); t->mengde -= n; if (t->mengde <= 0) TaBort(t->id); }
	else if (p.jobb == Jobb::Dyrk)
	{
		if (n) { t->saadd = 0; t->mengde = STUBB; t->vaat = 0; }
		else if (!t->saadd) { t->avling = Saavalg(*t); t->saadd = 1; t->mengde = 0; }
		else t->vaat = avling::SLAG[t->avling].vann / DOGN;
	}
	if (n > 0) Faa(f, tx, ty, v, Mer(f, p.jobb == Jobb::Hogg ? kunnen::Slag::MerVed : p.jobb == Jobb::Gruve ? kunnen::Slag::MerMalm : p.jobb == Jobb::Fiske ? kunnen::Slag::MerFisk : p.jobb == Jobb::Dyrk ? kunnen::Slag::StorreHost : p.jobb == Jobb::Sank ? kunnen::Slag::MerBaer : kunnen::Slag::Ingen, n));
	Avbryt(f, false);
}

void Bygd::Faa(Folk& f, int x, int y, int v, int n)
{
	laget[v] += n; const int m = (!f.antall || f.vare == v) ? std::min(n, Baerer(f) - f.antall) : 0;
	if (m > 0) { f.vare = v; f.antall += m; }
	Dropp(x, y, v, n - m);
}

// ------------------------------------------------ på egen hånd
bool Bygd::Skritt(Folk& f, int rett, int skraa)
{
	const int r = f.bane.back(), x = r % B, y = r / B; if (!Fri(x, y) || !Fri(x, f.y) || !Fri(f.x, y)) return false;
	if (VedGeysir(x, y) != villfare::Geysir::Rolig && VedGeysir(f.x, f.y) == villfare::Geysir::Rolig && !Uvoren(f)) { f.tx = f.x; f.ty = f.y; f.stegAlt = f.steg = 8; return true; } // venter til geysiren er rolig
	const int g = std::max(1, (f.barn ? 100 : person::Gangfart(f.person, person::Fag(int(f.jobb))) * (100 + Bonus(f, f.jobb == Jobb::Baer ? kunnen::Slag::BaerFort : f.jobb == Jobb::Utforsk ? kunnen::Slag::ReisFort : f.jobb == Jobb::Vakt ? kunnen::Slag::PatruljeFort : kunnen::Slag::Ingen)) / 100) * Villfart(f) / 100), n = 100 * ((x != f.x && y != f.y) ? skraa : rett) - Veispart(f.y * B + f.x, r, int(f.bane.size()));
	f.bane.pop_back(); f.tx = x; f.ty = y; f.stegAlt = f.steg = (n + (tikk * 37 + f.id) % g) / g; return true; // rundes av opp og ned, så det blir riktig i snitt
}

// En soveplass ved bålet: hver for seg, og med plass til en som ligger
int Bygd::Leie(const Ting& b, const Folk& f) const
{
	int best = -1, bd = UENDELIG; if (Langt(b.x - 5, b.y - 4, b.x + 5, b.y + 4)) { std::vector<int> maal; for (int y = b.y - 4; y <= b.y + 4; ++y) for (int x = b.x - 5; x <= b.x + 5; ++x) if (Fri(x, y) && !fjern.count(y * B + x)) maal.push_back(y * B + x); Fjern(maal, true); }
	for (int y = b.y - 4; y <= b.y + 4; ++y) for (int x = b.x - 5; x <= b.x + 5; ++x)
	{
		if (!Fri(x, y) || oppslag[y * B + x] || Avstand(y * B + x) >= UENDELIG || (y == b.y && std::abs(x - b.x) < 3)) continue;
		bool tatt = false; for (const Folk& a : folk) if (a.id != f.id && a.plan.gjor == Gjor::Sov && a.plan.rute >= 0 && a.plan.rute / B == y && std::abs(a.plan.rute % B - x) < 3) tatt = true;
		const int dx = x - b.x, dy = y - b.y, d = 1000 * (dx * dx + 2 * dy * dy) + Avstand(y * B + x); if (!tatt && d < bd) { bd = d; best = y * B + x; }
	}
	return best >= 0 ? best : Naa(b);
}

// Uten arbeid finner folk på noe selv. Det er aldri en plan, så de slipper alt straks det finnes noe å gjøre
void Bygd::HaFri(Folk& f)
{
	if (!f.bane.empty()) { if (!(f.barn ? Skritt(f, 4, 5) : Skritt(f, 6, 7))) { f.bane.clear(); f.friTid = 5; } return; }
	const auto ledig = [](const Folk& a) { return a.plan.gjor == Gjor::Ingenting; };
	if (f.fritid == Fritid::Rusle && f.med >= 0)
	{
		// framme hos den man ville prate med
		Folk* m = Finn(f.med); f.med = -1;
		if (m && ledig(*m) && m->steg == 0 && m->bane.empty() && m->fritid != Fritid::Prat && std::abs(m->x - f.x) <= 2 && m->y == f.y) { f.fritid = m->fritid = Fritid::Prat; f.friTid = m->friTid = 70 + Slump(80); f.med = m->id; m->med = f.id; if (Samtale(f, *m)) f.friTid = m->friTid = 30; }
	}
	if (f.fritid == Fritid::Prat) { const Folk* m = Finn(f.med); if (!m || !ledig(*m) || m->fritid != Fritid::Prat || m->med != f.id) f.friTid = 0; }
	if (--f.friTid > 0) return;
	const bool selskap = f.barn || Folkene(selvstyre::Omraade::Venner);
	if (Samlingen(f)) { f.fritid = Fritid::Staa; f.med = -1; f.friTid = 12; return; } // praten er over, men ikke samlingen
	f.fritid = Fritid::Staa; f.med = -1; f.friTid = 15 + Slump(25); Vandre(f); while (iKoe && ferdig < 110) Utover(); int valg = Slump(100), maal = -1;
	if (f.barn) valg = valg < 10 ? 0 : valg < 35 ? 30 : valg < 85 ? 60 : 90; // barn sitter lite og løper mye
	const auto tatt = [&](int r) { for (const Folk& a : folk) if (a.id != f.id && (a.ty * B + a.tx == r || (!a.bane.empty() && a.bane.front() == r))) return true; return false; };
	const auto kan = [&](int x, int y, int langt) { return Fri(x, y) && !oppslag[y * B + x] && avst[y * B + x] < langt && !tatt(y * B + x); };
	if (valg < 28)
	{
		int n = 0; for (int id : Alle(Slag::Baal)) if (const Ting& t = ting.at(id); true) for (int y = t.y - 1; y <= t.y + 1; ++y) for (int x = t.x - 2; x <= t.x + 2; ++x) if (std::abs(x - t.x) + std::abs(y - t.y) > 1 && kan(x, y, 110) && Slump(++n) == 0) maal = y * B + x;
		if (maal >= 0) { f.fritid = Fritid::Sitt; f.friTid = 120 + Slump(150); }
	}
	else if (selskap && valg < (f.barn ? 56 : 28 + 28 * person::Pratelyst(f.person) / 100))
	{
		Folk* m = nullptr; int bd = 110;
		for (Folk& a : folk) if (a.id != f.id && ledig(a) && a.fritid != Fritid::Prat && a.med < 0 && (behov::Lyst(f.person, a.id) != behov::NEI || person::KanForsones(f.person, a.id, Dag())) && !f.unna.count(a.id) && avst[a.ty * B + a.tx] < 110 && avst[a.ty * B + a.tx] - behov::Lyst(f.person, a.id) < bd) for (int x : {a.tx - 1, a.tx + 1, a.tx - 2, a.tx + 2}) if (kan(x, a.ty, 110)) { bd = avst[a.ty * B + a.tx] - behov::Lyst(f.person, a.id); m = &a; maal = a.ty * B + x; break; }
		if (m) { f.fritid = Fritid::Rusle; f.friTid = 20; f.med = m->id; m->bane.clear(); m->friTid = std::max(m->friTid, avst[maal] / 5 * 7 + 25); }
	}
	else if (valg < 84)
	{
		if (!f.barn && valg >= 62) maal = Egentid(f, valg < 72); // se på en flinkere, eller stelle hjemme
		for (int i = 0; i < 10 && maal < 0; ++i) { const int x = f.ox - 5 + Slump(11), y = f.oy - 4 + Slump(9); if (kan(x, y, 100)) maal = y * B + x; }
		if (maal >= 0 && f.fritid == Fritid::Staa) { f.fritid = Fritid::Rusle; f.friTid = f.barn ? 3 + Slump(12) : 15 + Slump(40); }
	}
	else { f.fritid = Fritid::Egen; f.friTid = 35 + Slump(30); }
	if (maal >= 0) Bane(f, maal);
}

// Når en ny årstid begynner. Vinteren tar det som ikke rakk å bli modent
void Bygd::NyAarstid()
{
	if (Tid() == Aarstid::Vaar) Meld(Hendelse::Vaar);
	if (Tid() != Aarstid::Vinter) return;
	for (int id : Alle(Slag::Aaker)) if (Ting& t = ting.at(id); t.mengde < Moden(t)) { t.mengde = t.saadd ? VISNET : t.mengde == STUBB || t.mengde == VISNET ? t.mengde : 0; t.saadd = t.vaat = t.arbeid = 0; }
	Meld(Hendelse::Vinter);
}

// Etter natten: hvem frøs, og hvor mange netter på rad er det nå?
void Bygd::Kulde()
{
	for (Slag s : {Slag::Hus, Slag::Baal}) for (int id : Alle(s)) ting.at(id).varme = 0;
	for (Folk& f : folk)
	{
		f.kulde = f.frost >= tall::KALD_NATT ? f.kulde + 1 : 0; f.frost = 0;
		if (f.kulde == 1) Meld(Hendelse::Kaldt, &f);
	}
}

// Verktøyet går til den man bor med, så til et voksent barn, og ellers tilbake til smien
void Bygd::Verktoyarv(const Folk& borte)
{
	const Folk* arv = Finn(borte.partner); if (!arv) for (const Folk& a : folk) if (!a.barn && (a.mor == borte.id || a.far == borte.id)) { arv = &a; break; }
	for (const smie::Hendelse& h : smie::Borte(verksted, borte.id, arv ? arv->id : -1, arv ? arv->navn : "")) Verkstedet(h, borte.navn);
}

// Barna blir hvis de har en forelder igjen her, ellers drar de sammen med den siste
void Bygd::Dra(int id)
{
	std::vector<int> hvem{id}; for (const Folk& f : folk) if (f.barn && (f.mor == id || f.far == id) && !Finn(f.mor == id ? f.far : f.mor) && !Borte(f.mor == id ? f.far : f.mor)) hvem.push_back(f.id);
	for (int n : hvem) Arves(*Finn(n), hvem, false);
	for (int n : hvem)
	{
		Folk* f = Finn(n); Meld(Hendelse::Dro, f); LeggNed(*f); Villbort(n); if (f->mor >= 0 || f->far >= 0) dratt[n] = {f->mor, f->far}; const Folk borte = *f; folk.erase(folk.begin() + (f - folk.data())); hevn::Borte(hevner, n); minner::Borte(minnebok, n); tegn::Borte(tegnbok, n); tvist::Borte(tvister, n); krigsfolk::Borte(krigsfolk, n);
		Verktoyarv(borte);
		for (Folk* p : AlleFolk())
		{
			Folk& a = *p; person::Dro(a.person, n, borte.navn, a.partner == n ? person::Baand::Partner : borte.mor == a.id || borte.far == a.id ? person::Baand::Barn : a.mor == n || a.far == n || familie::Sosken(a.mor, a.far, borte.mor, borte.far) ? person::Baand::Familie : person::Baand::Ingen, Dag());
			if (a.partner == n) a.partner = -1;
			a.kjent.erase(n); a.naer.erase(n); a.pratet.erase(n); a.unna.erase(n);
		}
	}
}

// Alle blir en dag eldre, og barna leker der foreldrene våkner. Den som er gammel nok, er voksen fra i dag
void Bygd::Oppvekst()
{
	for (Folk& f : folk)
	{
		++f.alder; if (f.alder >= familie::ALDER_GAMMEL) f.gammel = true;
		if (!f.barn) continue;
		const Folk* v = Finn(f.mor); if (!v) v = Finn(f.far); if (!v) v = Finn(f.verge); if (v) { f.ox = v->x; f.oy = v->y; }
		if (f.alder == familie::NESTEN_VOKSEN) { f.skoledag.vil = skole::Vil::Selv; f.skoledag.onske = Jobb::Ingen; FerdigPaaSkolen(f); }
		familie::Person p; p.barn = true; p.alder = f.alder; if (!familie::BlirVoksen(p)) continue;
		f.figur = familie::VoksenFigur(Liste(), f.kvinne, Kast()); f.barn = false; Oppvokst(f); person::Husk(f.person, person::Minne::Voksen, Dag()); Meld(Hendelse::Voksen, &f);
	}
}

// De som har sovet under samme tak, blir litt bedre kjent
void Bygd::Naboer()
{
	const size_t n = folk.size(); if (!n) return;
	const size_t start = size_t(Slump(int(n))); // så det ikke alltid er de samme som finner hverandre først
	if (!Folkene(selvstyre::Omraade::Venner)) return;
	for (size_t i = 0; i < n; ++i) for (size_t j = i + 1; j < n; ++j)
	{
		Folk &a = folk[(start + i) % n], &b = folk[(start + j) % n]; if (a.plan.gjor != Gjor::Sov || b.plan.gjor != Gjor::Sov || a.plan.maal != b.plan.maal) continue;
		const auto t = ting.find(a.plan.maal); if (t != ting.end() && t->second.slag == Slag::Hus) { Kjenner(a, b, familie::KJENT_TAK, false); Samtale(a, b); }
	}
}

// Blir det født barn i dag? I en stor bygd kan det bli flere, i hver sin familie. venter er antall par som ikke har fått barn det siste året
bool Bygd::Fodsel(int senger, int& venter)
{
	std::vector<std::pair<int, int>> par; for (const Folk& f : folk) if (f.partner > f.id) par.push_back({f.id, f.partner});
	for (auto [a, b] : par) { bool nylig = false; for (const Folk& k : folk) nylig |= k.alder < familie::BARN_MELLOMROM && (k.mor == a || k.mor == b || k.far == a || k.far == b); venter += !nylig; }
	if (par.empty()) return false;
	const size_t start = size_t(Slump(int(par.size()))); const int mat = Mat(); const bool vinter = Tid() == Aarstid::Vinter; auto alle = Liste(); int igjen = familie::FodslerMorgen(int(folk.size())); bool noen = false;
	for (size_t i = 0; i < par.size(); ++i)
	{
		const auto [a, b] = par[(start + i) % par.size()]; const int ledig = senger - int(folk.size()) - Ute(); if (!familie::KanFaaBarn(alle, a, b, ledig, mat, vinter)) continue;
		if (!familie::FaarBarn(alle, a, b, ledig, mat, vinter, Kast())) continue;
		const familie::Person p = familie::NyttBarn(alle, a, b, Kast()); const Folk m = *Finn(p.mor), q = *Finn(p.far); const int J = int(Jobb::Antall);
		const int r = NaermesteUte(m.x, m.y, true); if (r < 0) return noen;
		Folk k = Folk(); k.id = nesteId++; k.navn = p.navn; k.figur = p.figur; k.kvinne = p.kvinne; k.barn = true; k.mor = p.mor; k.far = p.far; k.grunn = Grunn::Leker; k.x = k.tx = k.ox = r % B; k.y = k.ty = k.oy = r / B;
		const std::vector<int> e = familie::ArvEvner({m.evne, m.evne + J}, {q.evne, q.evne + J}, Kast()); std::copy(e.begin(), e.end(), k.evne); k.plass = familie::ArvPlass(m.plass, q.plass, Kast());
		if (Deler) Arv(k, Kast(), true); else k.person = person::NyttBarn(m.person, q.person, k.navn, katalog::Bland(uint32_t(k.id), 7));
		k.behov = behov::Start(uint32_t(k.id)); person::Husk(k.person, person::Minne::Fodt, Dag()); for (int n : {k.mor, k.far}) if (Folk* v = Finn(n)) person::Husk(v->person, person::Minne::Barn, Dag(), k.navn);
		folk.push_back(k); Meld(Hendelse::Fodt, &k); noen = true; if (--igjen <= 0) break; alle = Liste(); // så det nye barnet teller med for neste par
	}
	return noen;
}

// Om morgenen kan det bli født et barn, eller komme en ny hvis det er en ledig seng og nok mat. Ingen reiser om vinteren
void Bygd::NyMorgen()
{
	Kulde(); if (Tid() != Tid(Dag() - 1)) NyAarstid(); Faremorgen(); Husmorgen();
	for (int id : Alle(Slag::Fakkel)) ting.at(id).varme = 0;
	const Doegnet natt = Natten(); SmieMorgen(); NyttDoegn(); steder.Morgen(Dag()); Oppvekst(); bool dod = LivOgDod(natt); dod |= Feberen(dod, natt); dod |= Saarene(dod, natt); dod |= Villmorgen(dod); Uvennskap(dod, natt); Aandsmorgen(natt); Trinnmorgen(); Eiemorgen(); Meningsmorgen(); Markedsmorgen(); Tvistmorgen(natt); Samlingsmorgen(); Ryktemorgen(); Naboer(); Reisemorgen(); Vaarfolk(); Styremorgen();
	const int senger = Sengene(); const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal).back());
	int venter = 0; if (Fodsel(senger, venter)) return;
	if (Tid() == Aarstid::Vinter || Dag() - sistKom < tall::NY_DAGER) return;
	if (!baal || int(folk.size()) + Ute() + familie::Holdes(venter, int(folk.size())) >= senger /* noen senger holdes av til par som ikke har fått barn det siste året */ || Mat() < tall::NY_MAT * int(folk.size())) return;
	const int r = NaermesteUte(baal->x, baal->y + 1, true); if (Deler) { if (r >= 0) { if (FlytterHit()) { sistKom = Dag(); return; } const int id = Innflytter(r % B, r / B); sistKom = Dag(); Meld(Hendelse::Kom, Finn(id)); } return; }
	const familie::Voksen* ny = familie::NyInnflytter(Liste(), Kast());
	if (ny && r >= 0) { const int id = NyFolk(ny->navn, r % B, r / B); sistKom = Dag(); Meld(Hendelse::Kom, Finn(id)); }
}

// En vinternatt: bålet og husene der noen ligger, brenner én ved om gangen fra lageret. Uten ved fryser de som ligger der
void Bygd::Varm()
{
	std::map<int, bool> varmt; // stedene der noen ligger nå
	for (Folk& f : folk)
	{
		if (f.plan.gjor != Gjor::Sov || f.steg || !f.bane.empty()) continue;
		const auto i = ting.find(f.plan.maal); if (i == ting.end()) { { ++f.frost; ++f.doegn.kald; } continue; } // ligger ute for seg selv
		Ting& t = i->second; auto [sted, ny] = varmt.try_emplace(t.id, false);
		if (ny)
		{
			if (t.varme <= 0) for (int id : Alle(Slag::Lager)) if (Ting& l = ting.at(id); l.varer[VED] > 0)
			{
				const int n = Vinterved(t.slag == Slag::Hus ? husbygg::VedPerNatt(Huset(t.id)) : tall::VED_BAAL); // så mange skal vare hele natten
				--l.varer[VED]; ++brukt[VED]; t.varme = (DOGN - NATT + n - 1) / n; break;
			}
			if (t.varme > 0) { --t.varme; sted->second = true; }
		}
		if (!sted->second) { ++f.frost; ++f.doegn.kald; }
	}
}

void Bygd::Tikk()
{
	++tikk; std::vector<int> borte;
	for (int id : Alle(Slag::Aaker)) { Ting& t = ting.at(id); if (tikk % DOGN == 0 && t.vaat) --t.vaat; if (t.saadd && t.vaat && Tid() != Aarstid::Vinter && t.mengde < Moden(t)) ++t.mengde; }
	for (int id : Alle(Slag::Spire)) if (++ting.at(id).mengde > DOGN) borte.push_back(id);
	if (Tid() != Aarstid::Vinter) { std::vector<int> store; for (int id : Alle(Slag::Plante)) if (++ting.at(id).mengde >= tall::TRE_VOKSER) store.push_back(id); for (int id : store) { Ting& t = ting.at(id); t.slag = Slag::Tre; t.mengde = 0; Byttet(t, Slag::Plante); } }
	for (int id : borte) TaBort(id);
	if (tikk % DOGN == 0) { Skolekveld(); stier.Rydd([&](int x, int y) { return !Sporbart(x + HjorneX(), y + HjorneY()); }); stier.Morgen(Tid() == Aarstid::Vinter); NyMorgen(); Veimorgen(); Utland(); Skolemorgen(); }
	if (tikk % DOGN == NATT) Skumring(); Laanetikk(); Faretikk(); Avskjedstikk();
	Byvegger();
	SeHverandre(); if (tikk % DOGN == MINNETID) Minnemorgen();
	if (tikk % (DOGN / rasjon::TRYGT) == 0) Matvakt();
	if (tikk % 20 == 0 && !utland.byer.empty()) SeByer();
	if (Vokser()) { const bool nytt = Voks(), leter = !steder.ko.empty(); Stedene(nytt); if (!nytt && !leter) GjorKlart(); }
	Villmarken();
	if (Natt() && Tid() == Aarstid::Vinter) Varm();
	if (strid.flokk) Strid();
	Bystyre();
	for (Folk& f : folk)
	{
		if (strid.flokk && IStriden(f.x, f.y)) continue; // slåss, gjemmer seg eller venter til det er over
		Lev(f);
		f.sult = std::max(0, f.sult - ((Natt() ? tall::SULT_NATT : tall::SULT_DAG) * (f.kulde ? tall::KULDE_SULT : 1) * (f.barn ? familie::BARN_PORSJON : 100) * person::Matlyst(f.person) / 100 + (tikk * 37 + f.id) % 100) / 100);
		if (f.sult) f.sultet = std::max(0, f.sultet - 1); else { ++f.doegn.sulten; if (++f.sultet == 1) Meld(Hendelse::Sulten, &f); }
		f.doegn.lavest = std::min(f.doegn.lavest, f.sult);
		if (!Fri(f.tx, f.ty)) { int r = NaermesteUte(f.tx, f.ty); if (r < 0) r = NaermesteFri(f.tx, f.ty, false); if (r < 0) continue; f.x = f.tx = r % B; f.y = f.ty = r / B; f.steg = 0; Avbryt(f, false); }
		if (f.steg > 0) { if (--f.steg == 0) { f.x = f.tx; f.y = f.ty; if (Sporbart(f.x, f.y)) stier.Gikk(f.x - HjorneX(), f.y - HjorneY()); else if (harVei && dekke[size_t(f.y) * B + f.x]) veivekst.trafikk.Gikk(f.x - HjorneX(), f.y - HjorneY()); } else continue; }
		if (Vokser()) Se(f);
		if (Leggetid(f) && (Natt() || f.plan.gjor != Gjor::Spis) && f.ordre == behov::Ordre::Ingen && f.plan.gjor != Gjor::Sov && f.plan.gjor != Gjor::Ingenting && !f.plan.begynt) Avbryt(f, false);
		const auto opptatt = [&] { return f.plan.gjor == Gjor::Arbeid || f.plan.gjor == Gjor::Skole; };
		if (f.barn && f.skoledag.gjor >= skole::Gjor::Hjelper && (f.plan.gjor == Gjor::Arbeid || f.plan.gjor == Gjor::Hent || f.plan.gjor == Gjor::Lever)) ++f.skoledag.tid;
		if ((opptatt() || (f.plan.gjor == Gjor::Sov && !f.plan.igjen && Sovetid(f))) && !Natt() && f.sult < tall::SULT_SPISER && (tikk + f.id) % 5 == 0 && f.ordre == behov::Ordre::Ingen && SpiserFoerst(f)) Avbryt(f, false);
		if ((f.plan.gjor == Gjor::Dekk || (f.plan.gjor == Gjor::Sov && (f.plan.igjen == 1 || f.plan.igjen == SYKESENG))) && !Natt() && f.sult < (f.plan.gjor == Gjor::Sov && f.plan.igjen == SYKESENG ? tall::SULT_SPISER : tall::SULT_SPISER / 2) && (tikk + f.id) % 5 == 0 && f.ordre == behov::Ordre::Ingen && SpiserFoerst(f)) Avbryt(f, false); // mat går foran en hvil. Den som ligger syk hele dagen, spiser like tidlig som de andre
		if (opptatt() && (tikk + f.id) % 10 == 0 && MaaPause(f)) Avbryt(f, false);
		if (f.plan.gjor == Gjor::Ingenting && (tikk >= f.neste || !f.bane.empty())) Velg(f);
		if (f.plan.gjor == Gjor::Ingenting) { HaFri(f); continue; }
		if (f.bane.empty()) { Utfor(f); continue; }
		if (Skritt(f, 4, 5)) continue;
		// veien er stengt: finn en ny, eller gi opp dette målet en stund
		if (!Bane(f, f.plan.rute)) Avbryt(f, true); else if (!f.bane.empty()) Skritt(f, 4, 5);
	}
	if (tikk % person::OVE_TIKK == 0) NyeFordeler();
	if (ulver.ute && !strid.flokk) Ulvetikk(); // ulvene holder seg unna så lenge det er slag
}

// ------------------------------------------------ det spilleren gjør
Jobb Bygd::JobbPaa(int x, int y) const
{
	if (x < 0 || y < 0 || x >= B || y >= H) return Jobb::Ingen;
	if (!Kjent(x, y)) return Jobb::Utforsk;
	const Ting* t = Paa(x, y); if (vann[y * B + x] && !(t && t->slag == Slag::Tomt && ErBrygge(*t))) return Fiskevann(x, y) ? Jobb::Fiske : Jobb::Ingen;
	if (!t) return Jobb::Ingen;
	switch (t->slag)
	{
	case Slag::Tre: case Slag::Spire: return Jobb::Hogg;
	case Slag::Berg: return Jobb::Gruve;
	case Slag::Aaker: return Jobb::Dyrk;
	case Slag::Tomt: return Jobb::Bygg;
	case Slag::Sted: return Jobb::Utforsk;
	case Slag::Mur: case Slag::Port: return Bygges(*t) ? Jobb::Bygg : Jobb::Ingen;
	case Slag::Hus: return Bygges(*t) ? Jobb::Bygg : Jobb::Ingen;
	case Slag::Lager: case Slag::Haug: return Jobb::Baer;
	case Slag::Skole: return Jobb::Laerer;
	default: { const Arbeidsplass* a = Plassen(t->slag); return a ? a->jobb : Jobb::Ingen; }
	}
}

bool Bygd::GiOppgave(int id, int x, int y)
{
	Folk* f = Finn(id); if (f && Ung(*f) && x >= 0 && y >= 0 && x < B && y < H) return JobbPaa(x, y) != Jobb::Ingen && VelgDag(id, skole::Vil::Arbeid, JobbPaa(x, y));
	if (!f || f->barn || x < 0 || y < 0 || x >= B || y >= H) return false;
	const Ting* h = Paa(x, y); const Arbeidsplass* a = h ? Plassen(h->slag) : nullptr; if (a && f->hytte != h->id && int(Arbeidere(h->id).size()) >= Folkeplass(h->id)) return false;
	const bool skolen = h && h->slag == Slag::Skole; if (skolen && Laereren(h->id) && Laereren(h->id) != f) return false; f->skoledag.meldte = false;
	const bool ny = f->hytte != (a || skolen ? h->id : -1); f->ordre = behov::Ordre::Ingen; f->hytte = a || skolen ? h->id : -1; f->jobb = JobbPaa(x, y); f->ox = x; f->oy = y; f->gaaDit = f->jobb == Jobb::Ingen || f->jobb == Jobb::Utforsk || (h && h->slag == Slag::Tre); f->unngaa.clear(); f->tilTomt = -1;
	if (f->jobb == Jobb::Ingen && !Fri(x, y)) { const int r = NaermesteFri(x, y, false); if (r >= 0) { f->ox = r % B; f->oy = r / B; } }
	if (f->plan.gjor != Gjor::Sov && !(f->plan.gjor == Gjor::Spis && f->plan.begynt)) Avbryt(*f, false);
	if (ny) f->kurv = 0; // en halvfull kurv eller et halvt hakk blir igjen der man var
	return true;
}

bool Bygd::GiJobb(int id, Jobb j)
{
	Folk* f = Finn(id); if (!f || !Gyldig(j)) return false;
	if (f->barn) return j != Jobb::Ingen ? VelgDag(id, skole::Vil::Arbeid, j) : Ung(*f) && VelgDag(id, skole::Vil::Selv);
	const bool ny = f->jobb != j; f->ordre = behov::Ordre::Ingen; if (ny) f->hytte = -1; f->skoledag.meldte = false;
	f->jobb = j; f->ox = f->x; f->oy = f->y; f->gaaDit = false; f->unngaa.clear(); f->tilTomt = -1;
	if ((j == Jobb::Gruve || j == Jobb::Vakt) && f->hytte < 0 && !Alle(Plassen(j)->slag).empty()) { Vandre(*f); f->hytte = FinnHytte(*f); } // helst i en gruve eller et tårn, ellers ute
	if (f->plan.gjor != Gjor::Sov && !(f->plan.gjor == Gjor::Spis && f->plan.begynt)) Avbryt(*f, false);
	if (ny) f->kurv = 0; // en halvfull kurv eller et halvt hakk blir igjen der man var
	if (j == Jobb::Ingen) f->grunn = Grunn::TrengerOppgave;
	return true;
}

Byggfeil Bygd::Hindring(Slag s, int x, int y) const { int b, h; Storrelse(s, b, h); const Byggfeil f = Hindret(s, x, y, b, h); return f == Byggfeil::Ingen && !KanNaas(s, x, y) ? Byggfeil::IngenVei : f; }
Byggfeil Bygd::Hindret(Slag s, int x, int y, int b, int h) const
{
	if (strid.flokk) return Byggfeil::Angrep;
	if (s == Slag::Port) return HindringPort(x, y, h > b);
	if (s == Slag::Brygge) return Bryggeside(x, y) ? Byggfeil::Ingen : Byggfeil::IngenStrand;
	for (int j = y; j < y + h; ++j) for (int i = x; i < x + b; ++i) if ((!Fri(i, j) && !(Paa(i, j) && Paa(i, j)->slag == Slag::Plante)) || vad[j * B + i] /* ellers stenges veien over elven */ || (Paa(i, j) && Paa(i, j)->slag != Slag::Spire && Paa(i, j)->slag != Slag::Plante)) return Byggfeil::Opptatt;
	if (!Vegger(s) && s != Slag::Lager && s != Slag::Aaker && s != Slag::Fakkel) return Byggfeil::Opptatt;
	if (Grav(x, y, b, h)) return Byggfeil::Grav;
	if (harVei) for (int j = y; j < y + h; ++j) for (int i = x; i < x + b; ++i) if (Veifast(i, j)) return Byggfeil::Vei;
	if (s == Slag::Gruvehus) { bool berg = false; for (int j = y - tall::GRUVE_SIRKEL; j <= y + h + tall::GRUVE_SIRKEL; ++j) for (int i = x - tall::GRUVE_SIRKEL; i <= x + b + tall::GRUVE_SIRKEL; ++i) if (Kjent(i, j) && Rekker(s, x, y, i, j)) if (const Ting* t = Paa(i, j)) berg |= t->slag == Slag::Berg; if (!berg) return Byggfeil::IngenBerg; }
	for (int by = Byen(x, y, b, h); by >= 0; by = Byen(x, y, b, h, by + 1)) if (utland.byer[size_t(by)].lever) return Byggfeil::Opptatt; // der bor det noen andre
	return Stenger(s, x, y, b, h) ? Byggfeil::Stenger : Byggfeil::Ingen;
}

// En glenne inne i tett skog er åpen mark, men ingen kommer dit før trærne foran er hogd. Uten bål spørres det ikke
bool Bygd::KanNaas(Slag s, int x, int y) const
{
	const auto start = VedBaalet(sperret); if (start.empty()) return true;
	Ting t; t.slag = s; t.x = x; t.y = y; if (s == Slag::Brygge) t.mengde = Bryggeside(x, y); Storrelse(s, t.b, t.h); bool ut = false; Rundt(t, B, H, [&](int r) { ut = ut || (!sperret[r] && VedVei(start, r)); }); return ut;
}

int Bygd::Bygg(Slag s, int x, int y)
{
	if (!KanBygge(s, x, y)) return -1;
	int b, h; Storrelse(s, b, h);
	for (int j = y; j < y + h; ++j) for (int i = x; i < x + b; ++i) if (oppslag[j * B + i]) TaBort(oppslag[j * B + i]);
	Ting t; t.slag = s; t.x = x; t.y = y; t.b = b; t.h = h; if (s == Slag::Brygge) t.mengde = Bryggeside(x, y); if (s != Slag::Aaker) { t.slag = Slag::Tomt; t.blir = s; t.arbeid = Arbeid(s); }
	else for (const auto& [i, j] : {std::pair{x - 1, y}, {x + 1, y}, {x, y - 1}, {x, y + 1}}) if (const Ting* n = Paa(i, j); n && n->slag == Slag::Aaker) { t.onske = n->onske; break; } // et jorde som blir større, får det samme
	return SettInn(t);
}

bool Bygd::Fjern(int id)
{
	auto i = ting.find(id); if (i == ting.end() || (i->second.slag != Slag::Tomt && i->second.slag != Slag::Aaker && i->second.slag != Slag::Fakkel)) return false;
	const Ting t = i->second; for (Folk& f : folk) if (f.plan.maal == id || f.tilTomt == id) { Avbryt(f, false); f.tilTomt = -1; } // de som er på vei dit, snur med en gang
	TaBort(id);
	for (int v = 0; v < VARER; ++v) Dropp(t.x, t.y, v, t.varer[v]);
	return true;
}

// ------------------------------------------------ tekst til spilleren
const char* Bygd::Tekst(Jobb j) { static const char* T[] = {"Free", "Chop", "Mine", "Fish", "Farm", "Build", "Haul", "Gather", "Forest", "Explore", "Forge", "Guard", "Heal"}; return j == Jobb::Laerer ? "Teach" : T[int(j)]; }
const char* Bygd::Tekst(Byggfeil b) { static const char* T[] = {"", "No room here", "This would block the way", "No one can walk there yet", "Not while we are under attack", "A mine must be close to rocks", "Someone is buried here", "There is a road here", "A dock starts at the shore and needs open water"}; return T[int(b)]; }
const char* Bygd::Tekst(Grunn g)
{
	static const char* T[] = {"", "What should I do?", "No trees I can reach", "No rocks I can reach", "Clear a path to water", "No field I can reach", "Waiting for it to grow", "Nothing to build", "We need more wood", "We need more stone", "Storage is full", "No storage I can reach", "Nothing to carry", "Others are on it", "Too cold to grow", "Playing", "I can't get out", "I need a hut with room", "The hut is full, waiting for a courier", "Too few trees here", "Nothing to gather in winter", "Letting the forest grow", "Nothing new I can reach", "Too far to be back by dark", "Too late to head out", "Saving wood for winter nights", "I need a school to teach in", "No children to teach", "School is out for today", "The mine is empty", "We need iron", "We need coal", "Nothing to forge", "I need a smithy with room", "Resting before the night watch", "Nobody needs care right now"};
	return T[int(g)];
}
std::string Bygd::Gjoremaal(const Folk& f) const
{
	if (strid.flokk) { for (const auto& k : strid.slag.folk) if (!k.angriper && k.id == f.id) return k.stand == herjing::Stand::Nede ? "Badly hurt" : herjing::Tekst(k.gjor); if (IStriden(f.x, f.y)) return "Waiting for the fighting to end"; }
	switch (f.plan.gjor)
	{
	case Gjor::Ingenting: if (const auto* s = Samlingen(f)) return samling::Gjoremaal(s->slag); return f.grunn == Grunn::TrengerOppgave || f.grunn == Grunn::Ingen ? Tekst(f.fritid) : Tekst(f.grunn);
	case Gjor::Sov: if (const auto i = ting.find(f.plan.maal); i != ting.end() && i->second.slag == Slag::Legehytte) return f.bane.empty() && !f.steg ? f.stelt ? "Resting after care" : "Waiting for care" : "Going to the healer";
		return f.bane.empty() && !f.steg ? (Natt() ? "Sleeping" : f.plan.igjen == SYKESENG ? sykdom::Trinnet(f.syk) != sykdom::Trinn::Frisk ? "Sick in bed" : "Resting in bed" : f.plan.igjen ? "Taking a nap" : Sovetid(f) ? "Sleeping" : "Sleeping in") : "Going to bed";
	case Gjor::Spis: return f.plan.begynt ? "Eating" : "Getting food";
	case Gjor::Dekk:
	{
		if (f.plan.behov != int(behov::Slag::Prat) && f.plan.hvor == int(behov::Sted::Vertshus)) return f.plan.begynt ? "At the inn" : "Walking to the inn";
		if (f.plan.behov == int(behov::Slag::Prat)) { const Folk* m = nullptr; for (const Folk& a : folk) if (a.id == f.plan.hvor) m = &a; const std::string n = m ? m->navn : "someone"; if (stotte::Samler(stotten, f.id)) return f.plan.begynt ? "Asking " + n + " for a mark" : "Going door to door, to " + n; return f.plan.begynt ? "Talking with " + n : "Going to see " + n; }
		return f.plan.begynt ? behov::Gjor(behov::Slag(f.plan.behov)) : f.plan.behov == int(behov::Slag::Do) ? "Looking for a quiet spot" : f.plan.behov == int(behov::Slag::Vask) ? "Going to wash" : "Going to take a break";
	}
	case Gjor::Skole: return f.plan.begynt ? (f.barn ? "In class" : "Teaching") : "Walking to school";
	case Gjor::Gaa: return f.plan.jobb == Jobb::Utforsk ? villmark.kropper.count(f.id) && villfare::Torsten(villmark.Kroppen(f.id)) != villfare::Trinn::Frisk ? "Looking for water" : "Heading home" : "On my way";
	case Gjor::Hent: return f.tilTomt >= 0 ? "Fetching materials" : "Picking up";
	case Gjor::Lever: { if (f.tilTomt >= 0) return "Bringing materials"; const auto i = ting.find(f.plan.maal); return i != ting.end() && Plassen(i->second.slag) ? "Carrying to the hut" : "Carrying to storage"; }
	default: break;
	}
	if (f.plan.jobb == Jobb::Dyrk) { if (f.plan.antall) return "Harvesting"; auto i = ting.find(f.plan.maal); return i != ting.end() && i->second.saadd ? "Watering" : "Sowing"; }
	if (f.plan.jobb == Jobb::Utforsk && f.plan.sted >= 0) return "Gathering fruit";
	if (f.plan.jobb == Jobb::Utforsk) return f.plan.maal >= 0 ? f.plan.begynt ? "Looking for treasure" : "Going to a rare place" : "Exploring";
	if (Legger(f)) return f.vare == VED ? "Building a bridge" : veier.bestilt.count(Veisted(f.plan.sted)) && veier.bestilt.at(Veisted(f.plan.sted)).slag == veinett::Slag::Grus ? "Laying gravel" : "Laying a road";
	if (f.plan.jobb == Jobb::Smi) return "Forging";
	if (f.plan.jobb == Jobb::Vakt) return "Keeping watch";
	if (f.plan.jobb == Jobb::Lege) { for (const Folk& a : folk) if (a.id == f.plan.hvor) return "Caring for " + a.navn; return "Healing"; }
	if (const auto i = ting.find(f.plan.maal); i != ting.end() && i->second.slag == Slag::Gruvehus) return f.plan.antall ? "Mining" : "Digging deeper";
	if (f.plan.jobb == Jobb::Sank) return "Gathering";
	if (f.plan.jobb == Jobb::Skog) return f.plan.sted >= 0 ? "Planting" : "Chopping";
	if (const auto i = ting.find(f.plan.maal); f.plan.jobb == Jobb::Bygg && i != ting.end() && ErMur(i->second.slag) && Murarbeid(i->second)) return Rives(i->first) ? "Taking down the wall" : "Mending the wall";
	if (const auto i = ting.find(f.plan.maal); f.plan.jobb == Jobb::Bygg && i != ting.end() && i->second.slag == Slag::Brygge) return "Taking down the dock";
	return f.plan.jobb == Jobb::Hogg ? "Chopping" : f.plan.jobb == Jobb::Gruve ? "Mining" : f.plan.jobb == Jobb::Fiske ? "Fishing" : "Building";
}

// ------------------------------------------------ lagring
// Nye felter tas med fra versjonen de kom i, så gamle lagringer fortsatt kan leses. Versjon 3: årstider, sult og kulde.
// Versjon 4: familier og mål. Versjon 5: biomer og vadesteder, som ett tall per rute.
// Versjon 6: avbrutte fiskekast. Versjon 7: hvor lange dagen, dagslyset og årstiden var, så klokka kan regnes om når tallene endres
// Versjon 8: bær, arbeidsplasser og plantede trær. Versjon 9: landet som vokser, der bare feltene som er laget, er med, og jobben Utforsk
// Versjon 10: utseende, personlighet, hjemsted og yrke. Versjon 11: hvor hard vinteren er
// Versjon 12: behov, ordre, og hvem man er nær, har pratet med og skal holde seg unna
// Versjon 13: liv og død med graver, og matrasjoner. Versjon 14: foreldrene til dem som har dratt. Versjon 15: husene, som kan bygges ut og må repareres. Versjon 16: de andre byene, de som er ute og reiser, en kontrollsum, og navngitte deler. Nye systemer får en del i Deler.cpp, og ikke et nytt nummer her
// Tallet går opp én gang for hver utgave av spillet, også når bare delene er nye. Da sier en eldre utgave at lagringen er laget av en nyere, og ikke at den er ødelagt. Versjon 17: 0.9
static const int VERSJON = 17, LIV_FRA = 13, DRATT_FRA = 14, HUS_FRA = 15, BYER_FRA = 16;
// Skriver tall uten å gå veien om en strøm. Det er mange ganger raskere, og en stor bygd har over en million tall
struct Skriver
{
	std::string s;
	template <class T> Skriver& operator<<(T v) { char t[24]; s.append(t, std::to_chars(t, t + 24, v).ptr); return *this; }
	Skriver& operator<<(char c) { s += c; return *this; }
	Skriver& operator<<(const char* c) { s += c; return *this; }
	Skriver& operator<<(const std::string& c) { s += c; return *this; }
};
static uint64_t Kontrollsum(std::string_view s) { uint64_t h = 1469598103934665603ull; for (const char c : s) { h ^= uint8_t(c); h *= 1099511628211ull; } return h; } // for å oppdage at en fil er skadet
static int Varer(int versjon) { return versjon >= 8 ? int(BAER) + 1 : int(BAER); } // så mange varer fantes da. De som kom senere, ligger i en egen del
template <class A> static void Alt(A& a, Ting& t, int versjon) { int s = int(t.slag), b = int(t.blir); a(t.id); a(s); a(t.x); a(t.y); a(t.b); a(t.h); for (int v = 0; v < Varer(versjon); ++v) a(t.varer[v]); a(t.mengde); a(t.arbeid); a(t.saadd); a(t.vaat); a(b); if (versjon >= 3) a(t.varme); t.slag = Slag(s); t.blir = Slag(b); }
template <class A> static void Alt(A& a, Folk& f, int versjon)
{
	int fr = int(f.fritid), j = int(f.jobb), g = f.gaaDit, gr = int(f.grunn), pg = int(f.plan.gjor), pj = int(f.plan.jobb), be = f.plan.begynt;
	for (int* p : {&f.id, &f.x, &f.y, &f.tx, &f.ty, &f.steg, &f.stegAlt, &j, &f.ox, &f.oy, &g, &f.vare, &f.antall, &f.tilTomt, &f.sult, &f.plass, &f.neste, &gr, &pg, &pj, &f.plan.maal, &f.plan.rute, &f.plan.vare, &f.plan.antall, &f.plan.igjen, &be, &fr, &f.friTid, &f.med}) a(*p);
	for (int k = 0; k < (versjon >= 9 ? 10 /* de nyere jobbene ligger i en egen del */ : versjon == 8 ? 9 : 7); ++k) a(f.evne[k]);
	if (versjon >= 3) for (int* p : {&f.sultet, &f.frost, &f.kulde}) a(*p);
	if (versjon >= 4) { int kv = f.kvinne, ga = f.gammel, ba = f.barn; a(f.figur); for (int* p : {&kv, &ga, &ba, &f.alder, &f.partner, &f.mor, &f.far}) a(*p); f.kvinne = kv != 0; f.gammel = ga != 0; f.barn = ba != 0; }
	if (versjon >= 6) a(f.kast);
	if (versjon >= 8) for (int* p : {&f.hytte, &f.kurv, &f.plan.sted}) a(*p);
	if (versjon >= 12) { int o = int(f.ordre), se = f.selskap; for (int* p : {&f.plan.behov, &f.plan.hvor, &f.behovVent, &o, &f.ordreMaal, &f.ordreFrist, &se, &f.hjemmefra, &f.doegn.maaltider, &f.doegn.sulten, &f.doegn.kald, &f.doegn.lavest}) a(*p); for (int k = 1; k < behov::SLAG; ++k) a(f.behov.tall[k]); f.ordre = behov::Ordre(o); f.selskap = se != 0; }
	f.fritid = Fritid(fr); f.jobb = Jobb(j); f.gaaDit = g != 0; f.grunn = Grunn(gr); f.plan.gjor = Gjor(pg); f.plan.jobb = Jobb(pj); f.plan.begynt = be != 0;
}

std::string Bygd::Lagre() const
{
	Skriver o; auto a = [&](auto& v) { o << v << ' '; };
	o << "GARD" << VERSJON << ' ' << B << ' ' << H << ' ' << DOGN << ' ' << NATT << ' ' << AARSDAGER << ' ' << tikk << ' ' << nesteId << ' ' << rng << ' ' << nullDag << ' ' << sistKom << ' ' << maalnr << ' ' << ramme << ' ' << landfro << ' ' << settBiom << ' ' << int(vanskelighet) << ' ';
	for (int v = 0; v < Varer(VERSJON); ++v) o << laget[v] << ' ' << brukt[v] << ' ';
	// ett tall per rute, skrevet som hvor mange like det er på rad
	const auto rute = [&](size_t r) { return biom[r] + 16 * vann[r] + 32 * vad[r] + 64 * kjent[r]; }; int forrige = -1, like = 0;
	const auto ta = [&](int v) { if (v == forrige) { ++like; return; } if (like) o << like << ' ' << forrige << ' '; forrige = v; like = 1; }; const auto slutt = [&] { ta(-1); forrige = -1; like = 0; };
	if (!ramme) { for (size_t r = 0; r < biom.size(); ++r) ta(rute(r)); slutt(); }
	else
	{
		o << int(std::count(laget_.begin(), laget_.end(), uint8_t(1))) << ' ';
		for (int f = 0; f < ramme * rammeH; ++f) if (laget_[f]) { o << f << ' '; for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) ta(rute(size_t(f / ramme * FELTH + y) * B + f % ramme * FELTB + x)); slutt(); }
	}
	o << ting.size() << ' '; for (auto [id, t] : ting) Alt(a, t, VERSJON);
	{ std::ostringstream p; p << hus.size() << ' '; for (const auto& [id, h] : hus) { p << id << ' '; husbygg::Skriv(p, h); } o << p.str(); }
	o << folk.size() << ' ';
	const auto folket = [&](const std::vector<Folk>& alle) { for (Folk f : alle) { o << f.navn << ' '; Alt(a, f, VERSJON); o << f.bane.size() << ' '; for (int r : f.bane) o << r << ' '; o << f.unngaa.size() << ' '; for (auto [k, v] : f.unngaa) o << k << ' ' << v << ' '; o << f.kjent.size() << ' '; for (auto& [k, v] : f.kjent) o << k << ' ' << v.first << ' ' << v.second << ' '; o << f.hjem << ' ' << int(f.yrke) << ' '; std::ostringstream p; utseende::Skriv(p, f.utseende); person::Skriv(p, f.person); p << ' ' << f.naer.size(); for (auto& [k, v] : f.naer) p << ' ' << k << ' ' << v; for (const auto* l : {&f.pratet, &f.unna}) { p << ' ' << l->size(); for (int n : *l) p << ' ' << n; } o << p.str() << ' '; } };
	folket(folk);
	{ std::ostringstream p; p << "BYER "; nabo::Skriv(p, utland); p << ' '; dagbok.Skriv(p); teller.Skriv(p); o << p.str() << ' '; }
	o << ferder.size() << ' '; for (const Ferd& f : ferder) { o << f.flokk << ' ' << f.folk.size() << ' '; folket(f.folk); }
	{ std::ostringstream l; SkrivLiv(l); o << "LIV " << l.str(); } // også de som er ute
	if (ramme) { std::ostringstream p; p << "LANGT "; steder.Skriv(p); for (const int k : funnet) p << k << ' '; o << p.str(); }
	o << Deler::Skriv(*this); // nye systemer legges til i Deler.cpp
	const uint64_t sum = Kontrollsum(o.s); o << "SUM " << sum << " KNAUS SLUTT"; return std::move(o.s);
}

// Før kunne trær og berg stå helt inntil hverandre. Berg side ved side blir ett, med all steinen fra begge, og trær og spirer tett på et berg blir borte.
// Det spilleren har bygd eller lagret, røres ikke. Kalles før Oppdater()
void Bygd::Luft()
{
	std::map<int, Ting*> berg; std::vector<int> bort;
	for (auto& [id, t] : ting) if (t.slag == Slag::Berg)
	{
		Ting* til = nullptr; for (const int r : {t.y * B + t.x - B, t.y * B + t.x + B, t.x ? t.y * B + t.x - 1 : -1, t.x + 1 < B ? t.y * B + t.x + 1 : -1}) if (const auto i = berg.find(r); i != berg.end() && (!til || i->second->mengde < til->mengde)) til = i->second;
		if (til) { til->mengde += t.mengde; bort.push_back(id); } else berg[t.y * B + t.x] = &t;
	}
	for (auto& [id, t] : ting) if (t.slag == Slag::Tre || t.slag == Slag::Spire || t.slag == Slag::Plante)
	{
		bool ved = false; for (int b = -1; b <= 2; ++b) for (int a = -1; a <= 1; ++a) ved |= ForNaer(a, b) && t.x >= a && t.x - a < B && berg.count((t.y - b) * B + t.x - a);
		if (ved) bort.push_back(id);
	}
	for (const int id : bort) ting.erase(id);
}

bool Bygd::TreVedVann(int x, int y) const { return VedVann(BiomPaa(x, y), [&](int a, int b) { const int u = x + a, v = y + b; return u >= 0 && v >= 0 && u < B && v < H && (vann[size_t(v) * B + u] || vad[size_t(v) * B + u]); }); }

// Før kunne trær stå helt ut i vannkanten. Kalles før Oppdater(), som Luft()
int Bygd::Nyttfra() const
{
	int langt = 0; for (int f = 0; f < ramme * rammeH; ++f) if (laget_[size_t(f)]) langt = std::max({langt, std::abs(f % ramme - ramme / 2), std::abs(f / ramme - rammeH / 2)});
	for (const auto& [nr, p] : steder.poster) langt = std::max({langt, std::abs(p.sted.x) / FELTB, std::abs(p.sted.y) / FELTH}); return std::min(langt + 6, int(STOR));
}
void Bygd::SettLandfra(const std::array<int, ALLE_BIOMER>& felt) { if (felt == startkart->landfra) return; Kart land = *startkart; land.landfra = felt; startkart = std::make_shared<const Kart>(std::move(land)); }
// Biomene som kom etter de elleve første, har hvert sitt sted i lagringen: hvor langt ute det tidligst ligger, og boken om dyr og planter der. Ørkenen er alene i delen ORKEN, og resten ligger i NYLAND, som tåler at det kommer flere
void Bygd::SkrivBiom(std::ostream& o, int b) const { o << startkart->landfra[size_t(b)] << ' ' << int(steder.bok[b]) << ' ' << steder.tegnet[b]; }
bool Bygd::LesBiom(std::istream& i, int b)
{
	auto felt = startkart->landfra; int& her = felt[size_t(b)]; i >> her >> steder.bok[b] >> steder.tegnet[b]; if (!i || !ramme || her < 0 || her > STOR || steder.bok[b] >= 1u << steder::SIDER) return false;
	SettLandfra(felt); return true;
}
void Bygd::SkrivNyland(std::ostream& o) const { constexpr int fra = int(Biom::Orken) + 1; o << ALLE_BIOMER - fra; for (int b = fra; b < ALLE_BIOMER; ++b) { o << ' '; SkrivBiom(o, b); } }
bool Bygd::LesNyland(std::istream& i) { constexpr int fra = int(Biom::Orken) + 1; int n = 0; if (!(i >> n) || n < 0 || n > ALLE_BIOMER - fra) return false; for (int b = fra; b < fra + n; ++b) if (!LesBiom(i, b)) return false; return true; }
void Bygd::Bredd() { std::erase_if(ting, [&](const auto& p) { const Ting& t = p.second; return (t.slag == Slag::Tre || t.slag == Slag::Spire || t.slag == Slag::Plante) && TreVedVann(t.x, t.y); }); }

// Før lå bergene jevnt strødd. I hver celle på 13 x 10 ruter står bergene rundt det midterste igjen, og får all steinen fra de andre.
// Ingen berg flyttes, så ingen blir stengt inne. Berg inntil vann går til et annet når det finnes. Kalles før Oppdater(), som Luft()
void Bygd::Samle()
{
	const auto vaat = [&](const Ting& t) { return VedVann(Biom::Skog, [&](int a, int b) { const int u = t.x + a, v = t.y + b; return u >= 0 && v >= 0 && u < B && v < H && (vann[size_t(v) * B + u] || vad[size_t(v) * B + u]); }); };
	std::map<std::pair<int, int>, std::vector<Ting*>> celler; for (auto& [id, t] : ting) if (t.slag == Slag::Berg && !Enkeltberg(BiomPaa(t.x, t.y))) celler[{t.y / 10, (t.x + t.y / 10 % 2 * 6) / 13}].push_back(&t);
	for (auto& [c, alle] : celler)
	{
		std::vector<Ting*> kan; for (Ting* t : alle) if (!vaat(*t)) kan.push_back(t);
		if (kan.empty()) kan = alle;
		int sx = 0, sy = 0; const int n = int(kan.size()); for (const Ting* t : kan) { sx += t->x; sy += t->y; }
		const auto langt = [](int dx, int dy) { return 4 * dx * dx + 9 * dy * dy; }; const Ting* midt = *std::min_element(kan.begin(), kan.end(), [&](const Ting* a, const Ting* b) { return langt(a->x - sx / n, a->y - sy / n) < langt(b->x - sx / n, b->y - sy / n); });
		std::vector<Ting*> staar; for (Ting* t : kan) if (langt(t->x - midt->x, t->y - midt->y) <= 40) staar.push_back(t);
		size_t k = 0; for (Ting* t : alle) if (std::find(staar.begin(), staar.end(), t) == staar.end()) { staar[k++ % staar.size()]->mengde += t->mengde; t->mengde = 0; }
	}
	std::erase_if(ting, [](const auto& p) { return p.second.slag == Slag::Berg && p.second.mengde <= 0; });
}

bool Bygd::Last(const std::string& s)
{
	std::istringstream i(s); auto a = [&](auto& v) { i >> v; }; Bygd n; std::string m; size_t k = 0;
	i >> m >> n.B >> n.H; int versjon = 0; if (m.size() > 4 && m.size() < 8 && m.compare(0, 4, "GARD") == 0) std::from_chars(m.data() + 4, m.data() + m.size(), versjon);
	const int MAKS = versjon >= 9 ? 4096 : 512; const bool stor = versjon >= 9 && n.B == n.H && n.B >= 8192 && n.B <= 32768 && Flis<int>::Skift(size_t(n.B) * n.H); if (versjon < 2 || versjon > VERSJON || !i || n.B < 1 || n.H < 1 || (!stor && (n.B > MAKS || n.H > MAKS))) return false;
	int dogn = 1800, natt = 1400, aarsdager = 3; if (versjon >= 7) i >> dogn >> natt >> aarsdager; // slik var dagen til og med versjon 6
	i >> n.tikk >> n.nesteId >> n.rng; if (!i || n.tikk < 0 || dogn < 2 || natt < 1 || natt >= dogn || aarsdager < 1 || aarsdager > 1000) return false;
	// samme dag og samme tid på dagen som før, også når dagen har fått en annen lengde
	const int lagret = n.tikk, tid = lagret % dogn; const auto om = [](int v, int til, int fra) { return int(std::clamp<int64_t>(int64_t(v) * til / fra, INT32_MIN / 2, INT32_MAX / 2)); };
	if (lagret / dogn >= INT32_MAX / 2 / DOGN) return false;
	n.tikk = lagret / dogn * DOGN + (tid < natt ? om(tid, NATT, natt) : NATT + om(tid - natt, DOGN - NATT, dogn - natt));
	// gamle bygder kjente ingen vinter: året begynner om våren den dagen de lastes
	if (versjon >= 3) i >> n.nullDag >> n.sistKom; else n.nullDag = n.Dag() - 1;
	if (versjon >= 4) i >> n.maalnr;
	if (versjon >= 9) { i >> n.ramme >> n.landfro >> n.settBiom; if (!i || n.ramme < 0 || (!n.ramme && stor) || (n.ramme && (n.ramme < 3 || n.ramme % 2 == 0 || (stor && n.ramme != n.B / FELTB - 1 + n.B / FELTB % 2) || (!stor && (n.ramme * FELTB != n.B || n.ramme * FELTH != n.H))))) return false; }
	if (versjon >= 11) { int v = -1; i >> v; if (!i || v < 0 || v >= int(Vanskelighet::Antall)) return false; n.vanskelighet = Vanskelighet(v); } // eldre bygder har vanlig vinter
	if (n.maalnr < 0 || n.nullDag < 0 || n.nullDag >= n.Dag()) return false;
	// samme år og årstid når årstidene har fått en annen lengde
	const int gaatt = n.Dag() - 1 - n.nullDag, flytt = om(gaatt, AARSDAGER, aarsdager) - gaatt; if (n.Dag() + flytt >= INT32_MAX / 2 / DOGN) return false;
	n.tikk += flytt * DOGN; n.sistKom += flytt; const auto klokke = [&](int v) { return om(v - lagret, 1, 1) + n.tikk; };
	for (int v = 0; v < Varer(versjon); ++v) i >> n.laget[v] >> n.brukt[v];
	const auto inne = [&](int r) { return r >= 0 && r < n.B * n.H; }; const auto vare = [](int v) { return v >= -1 && v < VARER; };
	for (auto* v : {&n.vann, &n.biom, &n.vad}) v->assign(size_t(n.B) * n.H, 0); // gamle bygder ligger i ren skog
	n.kjent.assign(n.vann.size(), n.ramme ? 0 : 1);
	if (versjon >= 9)
	{
		n.Ramme(n.ramme);
		int v = 0, like = 0; const auto les = [&](size_t r) { if (!like) { i >> like >> v; if (!i || like < 1 || v < 0 || v >= 128 || v % 16 >= ALLE_BIOMER) return false; } --like; n.biom[r] = uint8_t(v % 16); n.vann[r] = uint8_t(v >> 4 & 1); n.vad[r] = uint8_t(v >> 5 & 1); n.kjent[r] = uint8_t(v >> 6); n.ukjente -= v >> 6; return true; };
		if (!n.ramme) { for (size_t r = 0; r < n.vann.size(); ++r) if (!les(r)) return false; }
		else
		{
			int antall = 0; i >> antall; if (!i || antall < 1 || antall > n.ramme * n.rammeH) return false;
			while (antall--)
			{
				int f = -1; i >> f; if (!i || f < 0 || f >= n.ramme * n.rammeH || n.laget_[f]) return false;
				n.laget_[f] = 1; n.felt_.push_back(f); const int y0 = f / n.ramme * FELTH;
				for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) if (!les(size_t(y0 + y) * n.B + f % n.ramme * FELTB + x)) return false;
				if (like) return false;
			}
			n.startkart = std::make_shared<const Kart>(LagKart(n.landfro));
		}
		if (like) return false;
	}
	else for (uint8_t& w : n.vann) { int q = 0; i >> q; w = uint8_t(q); }
	if (versjon >= 5 && versjon < 9) for (size_t r = 0; r < n.biom.size(); ++r) { int q = -1; i >> q; if (q < 0 || q >= 2 * BIOMER) return false; n.biom[r] = uint8_t(q % BIOMER); n.vad[r] = uint8_t(q / BIOMER); }
	i >> k; if (!i || k > 3000000) return false;
	while (k--) { Ting t; Alt(a, t, versjon); if (!i || t.x < 0 || t.y < 0 || t.b < 1 || t.h < 1 || t.x >= n.B || t.y >= n.H || t.b > n.B - t.x || t.h > n.H - t.y || int(t.slag) < 0 || int(t.slag) >= int(Slag::Antall) || int(t.blir) < 0 || int(t.blir) >= int(Slag::Antall) || t.blir == Slag::Sted || (ErMur(t.slag) && (t.mengde < 0 || t.mengde >= tall::MUR_HEL || t.b * t.h != (t.slag == Slag::Port ? 2 : 1))) || (ErBrygge(t) && (t.mengde < NORD || t.mengde > SOR || t.b != 3 || t.h != 3))) return false;
		if (t.slag == Slag::Spire || t.slag == Slag::Plante) t.mengde = om(t.mengde, DOGN, dogn); else if (t.slag == Slag::Aaker && versjon < 7) t.mengde = om(t.mengde, Moden(), 2400);
		t.varme = om(t.varme, DOGN - NATT, dogn - natt); n.ting[t.id] = t; }
	const auto bolig = [](const Ting& t) { return t.slag == Slag::Hus || (t.slag == Slag::Tomt && t.blir == Slag::Hus); };
	if (versjon >= HUS_FRA)
	{
		i >> k; if (!i || k > n.ting.size()) return false;
		while (k--)
		{
			int id = 0; husbygg::Hus h; i >> id; const auto t = n.ting.find(id); if (!i || !husbygg::Les(i, h) || t == n.ting.end() || !bolig(t->second) || n.hus.count(id)) return false;
			if (t->second.slag == Slag::Tomt && !(h == husbygg::Gammelt())) return false;
			if (const auto r = husbygg::Plass(h, h.bygger, 0, 0); t->second.b <= r.b) return false;
			h.nytt += flytt; n.hus[id] = h;
		}
		for (const auto& [id, t] : n.ting) if (t.slag == Slag::Hus && !n.hus.count(id)) return false;
		for (auto& [id, t] : n.ting) if (t.slag == Slag::Tomt && t.blir == Slag::Hus && !n.hus.count(id)) t.arbeid = std::min(t.arbeid, husbygg::ARBEID_HUS); // i 0.7 tok det lengre tid
	}
	else for (const auto& [id, t] : n.ting) if (bolig(t)) n.hus[id] = husbygg::Gammelt(); // fire senger, som da de ble bygd. En tomt koster det den kostet
	const auto folket = [&](std::vector<Folk>& til) -> bool
	{
	size_t k = 0; i >> k; if (!i || k > 1000) return false;
	while (k--)
	{
		Folk f; i >> f.navn; Alt(a, f, versjon); size_t q = 0; i >> q; if (!i || q > 100000) return false;
		while (q--) { int r = 0; i >> r; if (!inne(r)) return false; f.bane.push_back(r); }
		i >> q; if (!i || q > 100000) return false;
		while (q--) { int x = 0, y = 0; i >> x >> y; f.unngaa[x] = klokke(y); }
		if (versjon >= 4) { i >> q; if (!i || q > 1000) return false; while (q--) { int x = 0, y = 0, z = 0; i >> x >> y >> z; f.kjent[x] = {y, z}; } } else Utseende(f);
		if (versjon >= 10) { int y = 0; i >> f.hjem >> y; if (!i || f.hjem < Folk::UKJENT || f.hjem >= ALLE_BIOMER || y < 0 || y >= person::FAG || !utseende::Les(i, f.utseende) || !person::Les(i, f.person)) return false; f.yrke = person::Fag(y); f.evne[int(Jobb::Smi)] = 100 + f.person.ferdighet[int(person::Fag::Smi)] / 100; f.evne[int(Jobb::Vakt)] = 100 + f.person.ferdighet[int(person::Fag::Vakt)] / 100; }
		if (versjon >= 12)
		{
			i >> q; if (!i || q > 1000) return false; while (q--) { int x = 0, y = 0; i >> x >> y; f.naer[x] = y; }
			for (auto* l : {&f.pratet, &f.unna}) { i >> q; if (!i || q > 1000) return false; while (q--) { int x = 0; i >> x; l->insert(x); } }
			for (int b = 1; b < behov::SLAG; ++b) if (f.behov.tall[b] < 0 || f.behov.tall[b] > behov::FULLT) return false;
			if (f.ordre < behov::Ordre::Ingen || f.ordre >= behov::Ordre::Antall || f.plan.behov < -1 || f.plan.behov >= behov::SLAG || (f.plan.gjor == Gjor::Dekk && f.plan.behov < 1) || (f.ordre == behov::Ordre::Gaa && !inne(f.ordreMaal))) return false;
			f.behovVent = klokke(f.behovVent); f.ordreFrist = klokke(f.ordreFrist);
		}
		else f.behov = behov::Start(uint32_t(f.id));
		if (f.x < 0 || f.y < 0 || f.x >= n.B || f.y >= n.H || f.tx < 0 || f.ty < 0 || f.tx >= n.B || f.ty >= n.H || f.ox < 0 || f.oy < 0 || f.ox >= n.B || f.oy >= n.H || !vare(f.vare) || f.antall < 0 || (f.antall && f.vare < 0) || !vare(f.plan.vare) || !Gyldig(f.jobb) || !Gyldig(f.plan.jobb) || int(f.fritid) < 0 || f.fritid > Fritid::Stell || int(f.plan.gjor) < 0 || f.plan.gjor > Gjor::Skole || int(f.grunn) < 0 || f.grunn > Grunn::Uvaer || f.kurv < 0 || f.plan.sted < -1 || f.plan.sted >= n.B * n.H || f.alder < 0 || f.kast < 0 || f.sultet < 0 || f.frost < 0 || f.kulde < 0 || (f.barn && f.jobb != Jobb::Ingen && !Kan(f, f.jobb))) return false;
		f.neste = klokke(f.neste); if (versjon < 7) { f.sult = om(f.sult, 2, 1); f.sultet = om(f.sultet, tall::SULT_DRAR, 1800); f.frost = om(f.frost, tall::KALD_NATT, 200); } // like mett, og like nær å gi opp
		til.push_back(f);
	}
	return true;
	};
	if (!folket(n.folk)) return false;
	if (versjon >= BYER_FRA)
	{
		if (!(i >> m) || m != "BYER" || !nabo::Les(i, n.utland) || !n.dagbok.Les(i) || !n.teller.Les(i)) return false;
		for (const auto& l : n.dagbok.linjer) if (l.by >= int(n.utland.byer.size())) return false;
		if ((n.utland.byer.size() > 0 && !n.startkart) || !(i >> k) || k > 1000) return false;
		while (k--) { Ferd f; i >> f.flokk; if (!folket(f.folk) || std::none_of(n.utland.flokker.begin(), n.utland.flokker.end(), [&](const nabo::Flokk& q) { return q.id == f.flokk && q.fra == nabo::VI; })) return false; n.ferder.push_back(std::move(f)); }
	}
	if (versjon >= LIV_FRA && (!(i >> m) || m != "LIV" || !n.LesLiv(i, versjon >= DRATT_FRA))) return false;
	for (Folk* f : n.AlleFolk()) f->saaNoen = n.tikk; // ingen er alene, når delen DRAP ikke sier noe annet
	i >> m; n.steder.fro = n.landfro;
	if (m == "LANGT") { if (!n.ramme || !n.steder.Les(i)) return false; for (int& q : n.funnet) { i >> q; if (!i || q < 0) return false; } i >> m; } // sjeldne steder. Verdener fra før de kom, får dem i nytt land
	if (n.ramme) { std::array<int, ALLE_BIOMER> felt{}; std::fill(felt.begin() + int(Biom::Orken), felt.end(), n.Nyttfra()); n.SettLandfra(felt); } // landet som alt er laget, og stedene folk har hørt om, skal ikke få et nytt biom inntil seg. Delene ORKEN og NYLAND overstyrer dette
	for (Folk* f : n.AlleFolk()) f->fart = 0; // til delen VANER er lest. Mangler den, er lagringen fra før farten kom fra ferdighetene
	for (const auto& [id, h] : n.hus) n.stelt.insert(id); // til delen HUSVALG er lest. Mangler den, er lagringen fra før byens trinn syntes på husene, og de skal se ut som de gjorde
	if (m == "DEL" && !Deler::Les(n, i, m)) return false;
	for (const auto& [id, t] : n.ting) if (t.slag == Slag::Sted && !n.steder.poster.count(t.mengde)) return false;
	if (versjon >= BYER_FRA) { const auto her = i.tellg(); uint64_t sum = 0; if (m != "SUM" || her < 4 || !(i >> sum) || sum != Kontrollsum(std::string_view(s).substr(0, size_t(her) - 3))) return false; i >> m; }
	const int ryddig = m == "KNAUS" ? 3 : m == "BREDD" ? 2 : m == "LUFT"; if (ryddig) i >> m; if (!i || m != "SLUTT") return false; // LUFT kom da trær og berg fikk luft rundt seg, BREDD da trærne gikk bort fra vannet, og KNAUS da bergene ble samlet
	for (const Folk& f : n.folk) if (f.partner != -1) { const Folk* q = n.Finn(f.partner); if (!q) q = n.Borte(f.partner); if (!q || q == &f || q->partner != f.id || f.barn || q->barn) return false; }
	if (ryddig < 1) n.Luft();
	if (ryddig < 2) n.Bredd();
	if (ryddig < 3) n.Samle();
	n.Kjennetegn(); for (Folk* f : n.AlleFolk()) if (!f->fart) { Husker(*f); Vis(*f); f->fart = 100; } // øvelsen sto bare i evne
	if (versjon < 12) for (Folk& f : n.folk) for (const auto& [id, kj] : f.kjent) if (Folk* q = n.Finn(id); q && kj.first > 0) person::FraKjent(f.person, f.id, f.navn, q->person, q->id, q->navn, kj.first); // de som kjente hverandre, gjør det fortsatt
	n.Oppdater(); if (versjon < BYER_FRA && n.ramme) n.NyeNaboer(); n.RyddByer(); n.Byvegger(); n.Rotfeste(); n.endretNr = endretNr + (long long)(endret.size()) + 1; *this = std::move(n); return true;
}
}
