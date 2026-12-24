#include "Steder.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>

namespace gard::steder
{
static uint32_t Hakk(uint32_t fro, int x, int y, uint32_t lag) { uint32_t h = fro * 374761393u + uint32_t(x) * 668265263u + uint32_t(y) * 2246822519u + lag * 3266489917u; h = (h ^ (h >> 15)) * 2654435761u; h = (h ^ (h >> 13)) * 3266489917u; return h ^ (h >> 16); }
static int Ned(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }

struct Data { const char* navn; const char* om; const char* funnet; int b, h, langt; }; // langt: så mye lenger unna enn vanlig land det synes
static const Data DATA[SLAG] = {
	{"Wild bee tree", "An old tree full of bees. The honey never goes bad.", "an old tree full of bees", 1, 1, 0},
	{"Shipwreck", "A broken ship on the sand, with things from far away.", "a shipwreck", 4, 2, 12},
	{"Frozen ship", "A whole ship, stuck in the ice for longer than anyone can remember.", "a ship frozen in the ice", 4, 3, 24},
	{"Giant bones", "The bones of an animal bigger than any house.", "the bones of a giant animal", 5, 3, 18},
	{"Hot spring", "Warm water between black stones. Tired people feel well again here.", "a hot spring", 3, 2, 18},
	{"Crystal hollow", "Crystals that glow in the dark, all by themselves.", "a hollow full of crystals", 3, 2, 8},
	{"Driftwood", "The storm left planks and barrels on the beach.", "driftwood on the beach", 1, 1, 0}};
void Storrelse(Slag s, int& b, int& h) { b = DATA[int(s)].b; h = DATA[int(s)].h; }
int Synes(Slag s) { return DATA[int(s)].langt; }
const char* Navn(Slag s) { return DATA[int(s)].navn; } const char* Om(Slag s) { return DATA[int(s)].om; } const char* Funnet(Slag s) { return DATA[int(s)].funnet; }
const char* Navn(Sjelden s) { static const char* const N[SJELDNE] = {"Honey", "Shells", "Old tools", "Bone", "Crystal"}; return N[int(s)]; }
const char* Tegning(Biom b, int side)
{
	static const char* const N[ALLE_BIOMER][SIDER] = {
		{"Red squirrel", "Bilberry", "Black woodpecker", "Chanterelle", "Red fox"},
		{"Skylark", "Clover", "Brown hare", "Cornflower", "Bumblebee"},
		{"Mountain goat", "Rock ptarmigan", "Juniper", "Golden eagle", "Alpine lichen"},
		{"Crane", "Cloudberry", "Marsh frog", "Cotton grass", "Dragonfly"},
		{"Roe deer", "Acorn", "Tawny owl", "Wild garlic", "Badger"},
		{"Herring gull", "Sea kale", "Shore crab", "Harbour seal", "Mussel"},
		{"Musk ox", "Snowy owl", "Reindeer moss", "Arctic fox", "Dwarf willow"},
		{"Honey bee", "Cherry blossom", "Swallowtail", "Water lily", "Nightingale"},
		{"Desert lizard", "Barrel cactus", "Vulture", "Desert sage", "Scorpion"},
		{"Ash beetle", "Fireweed", "Raven", "Sulphur moss", "Salamander"},
		{"Giant fern", "Glowing mushroom", "Wood grouse", "Tree frog", "Moon moth"},
		{"Fennec fox", "Date palm", "Camel spider", "Saguaro", "Sand viper"},
		{"Scarlet macaw", "Banana plant", "Poison dart frog", "Tree orchid", "Leafcutter ant"},
		{"Trumpeter swan", "Golden algae", "Bison", "Monkeyflower", "Spring snail"},
		{"Flamingo", "Glasswort", "Brine shrimp", "Avocet", "Salt crystal"}};
	return side >= 0 && side < SIDER ? N[int(b)][side] : "";
}

// ------------------------------------------------ hvor stedene ligger
static int Passer(Biom b) // stedet som hører til biomet, eller -1. I biomene nær start finnes det ingen
{
	switch (b) { case Biom::Blomst: return int(Slag::Bier); case Biom::Kyst: return int(Slag::Vrak); case Biom::Tundra: return int(Slag::Skute); case Biom::Kloft: return int(Slag::Knokler); case Biom::Aske: return int(Slag::Kilde); case Biom::Kjempe: return int(Slag::Krystaller); default: return -1; }
}

bool Mulig(int cx, int cy) { const auto ut = [](int c) { const int a = c * CELLE, b = a + CELLE - 1; return a > 0 ? a : b < 0 ? -b : 0; }; return std::max(ut(cx), ut(cy)) > 1 + NAERMEST; }

std::optional<Sted> Proov(const Kart& start, int cx, int cy, int forsok)
{
	if (!Mulig(cx, cy) || forsok < 0 || forsok >= FORSOK) return {};
	if (int(Hakk(start.fro, cx, cy, 303) % 100) < TOMME) return {}; // skal det være noe å oppdage, må det også være langt mellom
	const uint32_t h = Hakk(start.fro, cx, cy, 300); const int felt = int((h % (CELLE * CELLE) + uint32_t(forsok) * (2 * (h >> 8) % 8 + 3)) % (CELLE * CELLE)), fx = cx * CELLE + felt % CELLE, fy = cy * CELLE + felt / CELLE; // tallet det hoppes med er oddetall, så feltene er ulike
	const Felt f = LagFelt(start, fx, fy); std::vector<uint8_t> stengt = f.vann; for (const auto& p : f.berg) stengt[size_t(p.y) * FELTB + p.x] = 1;
	int antall[ALLE_BIOMER] = {}; for (const uint8_t b : f.biom) ++antall[b];
	int best = -1; for (int i = 0; i < ALLE_BIOMER; ++i) if (Passer(Biom(i)) >= 0 && antall[i] >= 250 && (best < 0 || antall[i] > antall[best])) best = i;
	if (best < 0) return {};
	// bare der man kan gå fra en sti, om man hogger
	std::vector<uint8_t> naa(size_t(FELTB) * FELTH, 0); std::vector<int> ko; for (int r = 0; r < FELTB * FELTH; ++r) if (f.sti[r]) { naa[r] = 1; ko.push_back(r); }
	const auto til = [&](int r) { if (!naa[r] && !stengt[r]) { naa[r] = 1; ko.push_back(r); } };
	for (size_t i = 0; i < ko.size(); ++i) { const int r = ko[i], x = r % FELTB, y = r / FELTB; if (x) til(r - 1); if (x + 1 < FELTB) til(r + 1); if (y) til(r - FELTB); if (y + 1 < FELTH) til(r + FELTB); }
	const Slag s = Slag(Passer(Biom(best))); int b, d; Storrelse(s, b, d); std::vector<int> steder;
	for (int y = 2; y + d + 2 <= FELTH; ++y) for (int x = 2; x + b + 2 <= FELTB; ++x)
	{
		bool god = true, sjo = false; for (int v = y; v < y + d && god; ++v) for (int u = x; u < x + b && god; ++u) { const size_t r = size_t(v) * FELTB + u; god = f.biom[r] == best && !f.vann[r] && !f.vad[r] && !f.sti[r]; }
		if (!god || !naa[size_t(y + d) * FELTB + x]) continue; // man skal kunne stå rett foran
		if (s == Slag::Vrak) { for (int v = y - 2; v < y + d + 2; ++v) for (int u = x - 2; u < x + b + 2; ++u) sjo |= f.vann[size_t(v) * FELTB + u] != 0; if (!sjo) continue; }
		steder.push_back(y * FELTB + x);
	}
	if (steder.empty()) return {};
	const int r = steder[Hakk(start.fro, fx, fy, 301) % steder.size()]; return Sted{s, (fx + 1) * FELTB + r % FELTB, (fy + 1) * FELTH + r / FELTB, Biom(best)};
}

std::optional<Sted> StedI(const Kart& start, int cx, int cy) { for (int i = 0; i < FORSOK; ++i) if (auto s = Proov(start, cx, cy, i)) return s; return {}; }

static Celle Cellen(int x, int y) { return {Ned(Ned(x, FELTB) - 1, CELLE), Ned(Ned(y, FELTH) - 1, CELLE)}; }

// ------------------------------------------------ det bygda vet
void Verden::Vekk(int x, int y)
{
	const Celle a = Cellen(x - VEKKER, y - VEKKER), b = Cellen(x + VEKKER, y + VEKKER);
	for (int cy = a.second; cy <= b.second; ++cy) for (int cx = a.first; cx <= b.first; ++cx) if (const Celle c{cx, cy}; Mulig(cx, cy) && !celler.count(c) && std::find(ko.begin(), ko.end(), c) == ko.end()) ko.push_back(c);
}

bool Verden::Steg(const Kart& start, int dag)
{
	if (ko.empty() && !leter.empty()) // det gamle kartet: den nærmeste cellen med et sted ingen vet om
	{
		const auto i = celler.find(leter[0]); if (i == celler.end()) { ko.push_back(leter[0]); return true; }
		const int nr = i->second; leter.erase(leter.begin()); if (!nr || poster.at(nr).Kjent()) return true;
		poster.at(nr).rykte = dag; leter.clear(); nyheter.push_back({Nyhet::Rykte, nr, poster.at(nr).sted.biom}); return true;
	}
	if (ko.empty()) return false;
	const Celle c = ko[0]; const auto s = Proov(start, c.first, c.second, forsok); if (!s && ++forsok < FORSOK) return true;
	forsok = 0; ko.erase(ko.begin()); int nr = 0; if (s) { nr = neste++; poster[nr].sted = *s; } celler[c] = nr; return true;
}

void Verden::Se(int x, int y, int syn, int dag, int hvem)
{
	for (auto& [nr, p] : poster) if (p.sett < 0)
	{
		int b, h; Storrelse(p.sted.slag, b, h); const int dx = std::max({0, p.sted.x - x, x - p.sted.x - b + 1}), dy = std::max({0, p.sted.y - y, y - p.sted.y - h + 1}), n = syn + Synes(p.sted.slag); if (dx > n || dy > n || dx * dx + dy * dy > n * n) continue;
		p.sett = dag; nyheter.push_back({Nyhet::Sett, nr, p.sted.biom, 0, hvem});
	}
}

int Verden::Paa(int x, int y) const { for (const auto& [nr, p] : poster) { int b, h; Storrelse(p.sted.slag, b, h); if (x >= p.sted.x && y >= p.sted.y && x < p.sted.x + b && y < p.sted.y + h) return nr; } return 0; }

bool Verden::Nytt(int nr, int dag, int hvem) const
{
	const auto i = poster.find(nr); if (i == poster.end()) return false;
	const Post& p = i->second; if (p.undersokt < 0) return true;
	if (p.sted.slag == Slag::Bier) return dag - p.undersokt >= HONNING_IGJEN;
	if (p.sted.slag != Slag::Kilde) return false;
	const auto j = p.hvilt.find(hvem); return j == p.hvilt.end() || dag - j->second >= HVILE;
}

void Verden::Finnes(int nr, bool finnes) { if (finnes) return; poster.erase(nr); for (auto& [c, n] : celler) if (n == nr) n = 0; std::erase_if(nyheter, [&](const Nyhet& n) { return n.sted == nr; }); }

void Verden::Let(int x, int y) // cellene rundt, nærmest først
{
	if (!leter.empty()) return;
	const Celle c = Cellen(x, y); for (int b = -KARTLETER; b <= KARTLETER; ++b) for (int a = -KARTLETER; a <= KARTLETER; ++a) if (Mulig(c.first + a, c.second + b)) if (const auto i = celler.find({c.first + a, c.second + b}); i == celler.end() || (i->second && !poster.at(i->second).Kjent())) leter.push_back({c.first + a, c.second + b});
	const auto langt = [&](const Celle& a) { const int u = (a.first * CELLE + CELLE / 2 + 1) * FELTB - x, v = (a.second * CELLE + CELLE / 2 + 1) * FELTH - y; return u * u + v * v; }; std::stable_sort(leter.begin(), leter.end(), [&](const Celle& a, const Celle& b) { return langt(a) < langt(b); });
}

Funn Verden::Undersok(int nr, int dag, int hvem)
{
	Funn f; const auto i = poster.find(nr); if (i == poster.end() || !Nytt(nr, dag, hvem)) return f;
	Post& p = i->second; if (p.sett < 0) p.sett = dag;
	const uint32_t h = Hakk(fro, p.sted.x, p.sted.y, 302); const int mer = int(h >> 8 & 3); 
	switch (p.sted.slag)
	{
	case Slag::Bier: f.sjeldne[Honning] = 3 + mer; break;
	case Slag::Vrak: f.ved = 12 + 2 * mer; f.sjeldne[Skjell] = 2 + mer; f.sjeldne[Verktoy] = 1; break;
	case Slag::Skute: f.kart = true; f.ved = 6; f.sjeldne[Verktoy] = 2 + mer; break;
	case Slag::Knokler: f.sjeldne[Bein] = 6 + 2 * mer; break;
	case Slag::Kilde: f.frisk = true; p.hvilt[hvem] = dag; break;
	case Slag::Krystaller: f.sjeldne[Krystall] = 4 + mer; f.stein = 4; break;
	case Slag::Drivgods: f.ved = 4 + 2 * mer; f.sjeldne[Skjell] = int(h & 1); break;
	}
	f.noe = true; p.undersokt = dag; nyheter.push_back({Nyhet::Undersokt, nr, p.sted.biom, 0, hvem});
	if (f.kart) Let(p.sted.x, p.sted.y);
	return f;
}

// ------------------------------------------------ boken om dyr og planter
bool Verden::Trygg(Biom b) const { return bok[int(b)] == (1u << SIDER) - 1; }
void Verden::Tegn(Biom b, int dag, uint32_t kast, int hvem)
{
	const int i = int(b); if (Trygg(b) || (bok[i] && tegnet[i] == dag)) return; // høyst én side om dagen
	int side = int(kast % SIDER); while (bok[i] >> side & 1) side = (side + 1) % SIDER;
	bok[i] |= 1u << side; tegnet[i] = dag; nyheter.push_back({Nyhet::Tegnet, 0, b, side, hvem}); if (Trygg(b)) nyheter.push_back({Nyhet::FullBok, 0, b, side, hvem});
}

// ------------------------------------------------ drivgods
void Verden::Uvaer(const std::vector<Kart::Punkt>& strand, int dag, uint32_t kast)
{
	if (strand.empty()) return;
	const auto& q = strand[(kast >> 4) % strand.size()]; if (Paa(q.x, q.y)) return;
	const int nr = neste++; Post& p = poster[nr]; p.sted = {Slag::Drivgods, q.x, q.y, Biom::Kyst}; p.rykte = dag; p.borte = dag + DRIVER; nyheter.push_back({Nyhet::Drivgods, nr, Biom::Kyst});
}
void Verden::Morgen(int dag) { for (auto i = poster.begin(); i != poster.end();) i = i->second.borte >= 0 && (dag >= i->second.borte || i->second.undersokt >= 0) ? poster.erase(i) : std::next(i); }

// ------------------------------------------------ lagring
constexpr int UTGAVE = 1;
static void Skriv(std::ostream& o, const std::vector<Celle>& v) { o << v.size() << ' '; for (const auto& [x, y] : v) o << x << ' ' << y << ' '; }
static bool Les(std::istream& i, std::vector<Celle>& v) { size_t n = 0; i >> n; if (!i || n > 100000) return false; v.clear(); while (n--) { Celle c; i >> c.first >> c.second; if (!i || !Mulig(c.first, c.second)) return false; v.push_back(c); } return true; }

void Verden::Skriv(std::ostream& o) const
{
	o << "STEDER " << UTGAVE << ' ' << fro << ' ' << neste << ' ' << poster.size() << ' ';
	for (const auto& [nr, p] : poster) { o << nr << ' ' << int(p.sted.slag) << ' ' << p.sted.x << ' ' << p.sted.y << ' ' << int(p.sted.biom) << ' ' << p.sett << ' ' << p.rykte << ' ' << p.undersokt << ' ' << p.borte << ' ' << p.hvilt.size() << ' '; for (const auto& [a, b] : p.hvilt) o << a << ' ' << b << ' '; }
	o << celler.size() << ' '; for (const auto& [c, nr] : celler) o << c.first << ' ' << c.second << ' ' << nr << ' ';
	steder::Skriv(o, ko); o << forsok << ' '; steder::Skriv(o, leter); for (int b = 0; b < BOKBIOMER; ++b) o << bok[b] << ' ' << tegnet[b] << ' '; o << "FERDIG ";
}

bool Verden::Les(std::istream& i)
{
	Verden v; std::string m; int utgave = 0; size_t n = 0; i >> m >> utgave >> v.fro >> v.neste >> n; if (!i || m != "STEDER" || utgave != UTGAVE || v.neste < 1 || n > 1000000) return false;
	while (n--)
	{
		int nr = 0, slag = 0, biom = 0; size_t k = 0; Post p; i >> nr >> slag >> p.sted.x >> p.sted.y >> biom >> p.sett >> p.rykte >> p.undersokt >> p.borte >> k; if (!i || nr < 1 || nr >= v.neste || slag < 0 || slag >= SLAG || biom < 0 || biom >= ALLE_BIOMER || k > 100000) return false;
		p.sted.slag = Slag(slag); p.sted.biom = Biom(biom); while (k--) { int a = 0, b = 0; i >> a >> b; p.hvilt[a] = b; } v.poster[nr] = p;
	}
	i >> n; if (!i || n > 10000000) return false;
	while (n--) { Celle c; int nr = 0; i >> c.first >> c.second >> nr; if (!i || (nr && !v.poster.count(nr))) return false; v.celler[c] = nr; }
	if (!steder::Les(i, v.ko)) return false;
	i >> v.forsok; if (!i || v.forsok < 0 || v.forsok >= FORSOK || !steder::Les(i, v.leter)) return false;
	for (int b = 0; b < BOKBIOMER; ++b) { i >> v.bok[b] >> v.tegnet[b]; if (!i || v.bok[b] >= 1u << SIDER) return false; }
	i >> m; if (!i || m != "FERDIG") return false;
	v.nyheter = std::move(nyheter); *this = std::move(v); return true;
}
}
