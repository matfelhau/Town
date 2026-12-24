#include "Seilas.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>

namespace gard::seilas
{
static uint32_t Hakk(uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 374761393u + b * 668265263u + c * 2246822519u; h = (h ^ (h >> 15)) * 2654435761u; h = (h ^ (h >> 13)) * 3266489917u; return h ^ (h >> 16); }
static int Ned(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
static int Langt(int dx, int dy) { dx = std::abs(dx); dy = std::abs(dy); return std::max(dx, dy) + std::min(dx, dy) / 2; }

const char* Tekst(Nei n)
{
	static const char* const T[] = {"", "The boat needs repairs first", "The boat is already out", "Not enough people for the boat", "Too many people for the boat", "Someone is already at sea", "Not enough food and water", "Nobody sails out in a storm", "Too far away", "We have already been there"};
	return T[int(n)];
}
const char* Navn(Skatt s) { static const char* const N[SKATTER] = {"Pearls", "Spices", "Seabird eggs", "Old bell"}; return N[int(s)]; }
Skatt Oyskatt(uint32_t fro, int x, int y) { const uint32_t h = Hakk(fro, uint32_t(x), uint32_t(y)) % 100; return h < 35 ? Perler : h < 60 ? Krydder : h < 90 ? Egg : Klokke; }

int Flaate::NyBaat(const std::string& navn) { Baat b; b.nr = neste++; b.navn = navn; std::replace(b.navn.begin(), b.navn.end(), ' ', '_'); if (b.navn.empty()) b.navn = "Boat"; baater[b.nr] = b; return b.nr; }
void Flaate::Lapp(int baat, int hvor) { if (const auto i = baater.find(baat); i != baater.end() && !i->second.ute) i->second.stand = std::min(100, i->second.stand + std::max(0, hvor)); }
bool Flaate::Sjosyk(int id) const { const auto i = menn.find(id); return Hakk(fro, uint32_t(id), 77) % 4 == 0 && (i == menn.end() || i->second.turer < SJOBEIN); }
int Flaate::Paa(int id) const { for (const auto& [nr, t] : turer) for (const Deltaker& d : t.folk) if (d.id == id) return nr; return 0; }

// Rutene i sjøkartet mellom havnen og målet
template <class F> static void Langs(int hx, int hy, int x, int y, F f)
{
	const int n = std::max(1, Langt(x - hx, y - hy) / (FARVANN / 2)); std::pair<int, int> sist{1 << 30, 0};
	for (int i = 0; i <= n; ++i) { const std::pair<int, int> r{Ned(hx + int((long long)(x - hx) * i / n), FARVANN), Ned(hy + int((long long)(y - hy) * i / n), FARVANN)}; if (r != sist) f(r); sist = r; }
}
static int Farvann(const Flaate& f, int hx, int hy, int x, int y) // hvor godt kjent veien er, 0 til 100
{
	int sum = 0, n = 0; Langs(hx, hy, x, y, [&](const std::pair<int, int>& r) { const auto i = f.sjokart.find(r); sum += i == f.sjokart.end() ? 0 : i->second; ++n; }); return sum * 100 / (n * KJENT);
}
int Flaate::Dager(int hx, int hy, int x, int y) const { const int fart = DAGSTUR + DAGSTUR * Farvann(*this, hx, hy, x, y) / 200; return std::max(1, (Langt(x - hx, y - hy) + fart - 1) / fart); }
int Flaate::Tar(Maal m, int hx, int hy, int x, int y) const { (void)m; return 2 * Dager(hx, hy, x, y) + 1; } // en dag på fiskefeltet eller øya
void Flaate::Seil(const Tur& t) { Langs(t.hx, t.hy, t.x, t.y, [&](const std::pair<int, int>& r) { int& n = sjokart[r]; n = std::min(KJENT, n + 1); }); }

Nei Flaate::Kan(int baat, Maal m, int hx, int hy, int x, int y, const std::vector<Deltaker>& folk, int mat, int vann, Vaer v) const
{
	const auto i = baater.find(baat); if (i == baater.end() || i->second.stand < SKAL_UT) return i != baater.end() && i->second.ute ? Nei::Ute : Nei::Baaten;
	if (i->second.ute) return Nei::Ute;
	if (folk.size() < size_t(MINST)) return Nei::ForFaa;
	if (folk.size() > size_t(MEST)) return Nei::ForMange;
	for (size_t a = 0; a < folk.size(); ++a) { if (Paa(folk[a].id)) return Nei::Opptatt; for (size_t b = 0; b < a; ++b) if (folk[a].id == folk[b].id) return Nei::Opptatt; }
	if (m == Maal::Oy && besokt.count({x, y})) return Nei::Besokt;
	if (std::max(std::abs(x - hx), std::abs(y - hy)) > LENGST * DAGSTUR * 2 || Dager(hx, hy, x, y) > LENGST) return Nei::ForLangt;
	if (std::min(mat, vann) < Trengs(int(folk.size()), Tar(m, hx, hy, x, y))) return Nei::ForLite;
	return v == Vaer::Storm ? Nei::Storm : Nei::Ok;
}

int Flaate::LaUt(int baat, Maal m, int hx, int hy, int x, int y, const std::vector<Deltaker>& folk, int mat, int vann, int dag, Vaer v)
{
	if (Kan(baat, m, hx, hy, x, y, folk, mat, vann, v) != Nei::Ok) return -1;
	Tur t; t.nr = neste++; t.baat = baat; t.maal = m; t.hx = hx; t.hy = hy; t.x = x; t.y = y; t.folk = folk; t.mat = mat; t.vann = vann; t.ut = dag; t.igjen = Dager(hx, hy, x, y); t.ventet = dag + Tar(m, hx, hy, x, y);
	baater[baat].ute = true; nyheter.push_back({Nyhet::Dro, t.nr}); for (const Deltaker& d : folk) if (Sjosyk(d.id)) nyheter.push_back({Nyhet::Syk, t.nr, d.id});
	turer[t.nr] = t; return t.nr;
}

std::vector<Hjemkomst> Flaate::Morgen(int dag, Vaer v, uint32_t kast, const std::set<int>& vern)
{
	std::vector<Hjemkomst> ut;
	for (auto i = turer.begin(); i != turer.end();)
	{
		Tur& t = i->second; Baat& b = baater.at(t.baat); if (dag <= t.ut) { ++i; continue; }
		const auto slump = [&](uint32_t lag, int n) { return int(Hakk(kast, uint32_t(t.nr), lag) % uint32_t(n)); };
		const int folk = int(t.folk.size()), kjent = Farvann(*this, t.hx, t.hy, t.x, t.y); int friske = 0, vante = 0; for (const Deltaker& d : t.folk) { friske += !Sjosyk(d.id); const auto m = menn.find(d.id); vante += m == menn.end() ? 0 : std::min(SJOBEIN, m->second.turer); }
		const bool foerVarslet = t.varslet; // bare det som var varslet i går, kan gå helt galt i dag
		// vind og vann tærer på båten. Vante folk og kjent farvann hjelper
		int skade = 1 + slump(1, 3) + (v == Vaer::Storm ? 16 + slump(2, 18) : v == Vaer::Vind ? 2 + slump(3, 4) : 0); skade -= skade * (kjent / 4 + vante * 25 / (folk * SJOBEIN)) / 100;
		b.stand = std::max(0, b.stand - skade); const int spiser = std::min({folk * PORSJON, t.mat, t.vann}); t.mat -= std::min(t.mat, folk * PORSJON); t.vann -= std::min(t.vann, folk * PORSJON);
		if (v == Vaer::Storm) nyheter.push_back({Nyhet::Uvaer, t.nr});
		if (!t.varslet && (b.stand < LEKK || spiser < folk * PORSJON)) { t.varslet = true; nyheter.push_back({Nyhet::Lekk, t.nr}); if (!t.hjem) { t.hjem = true; t.igjen = std::max(1, Dager(t.hx, t.hy, t.x, t.y) - t.igjen); nyheter.push_back({Nyhet::Snur, t.nr}); } }

		if (!b.stand && foerVarslet) // båten går ned. De fleste når land, og går hjem uten båt og last
		{
			Hjemkomst h; h.baat = false; std::vector<int> kan; for (const Deltaker& d : t.folk) if (!vern.count(d.id)) kan.push_back(d.id);
			if (!kan.empty() && folk > 1 && slump(4, 100) < 40) { h.druknet = kan[size_t(slump(5, int(kan.size())))]; nyheter.push_back({Nyhet::Druknet, t.nr, h.druknet}); }
			for (const Deltaker& d : t.folk) if (d.id != h.druknet) { ++menn[d.id].turer; if (slump(10 + uint32_t(d.id), 2)) h.skadd.push_back(d.id); }
			nyheter.push_back({Nyhet::Forlis, t.nr}); t.fisk = t.mat = t.vann = 0; std::fill(t.skatt, t.skatt + SKATTER, 0); h.tur = t; baater.erase(t.baat); ut.push_back(std::move(h)); i = turer.erase(i); continue;
		}

		if (v != Vaer::Storm || (t.hjem && slump(11, 2))) --t.igjen; // i uvær ligger de for det meste stille
		if (t.igjen <= 0 && !t.hjem) // framme
		{
			if (t.maal == Maal::Oy)
			{
				if (besokt.insert({t.x, t.y}).second) { const Skatt s = Oyskatt(fro, t.x, t.y); t.skatt[s] += s == Klokke ? 1 : 2 + slump(6, 3); nyheter.push_back({Nyhet::Oy, t.nr, -1, int(s)}); }
			}
			else
			{
				int fisk = 7 * friske + slump(7, 5) * friske; // den som er sjøsyk, får ikke gjort noe
				if (slump(8, 100) < 15) { int mot = 0; for (const Deltaker& d : t.folk) mot += d.mot; mot /= folk; const int hva = mot >= 65 ? 2 : mot >= 35 ? 1 : 0; nyheter.push_back({Nyhet::Hval, t.nr, -1, hva}); if (hva == 1) fisk += fisk / 2; /* hvalen viser hvor fisken er */ else if (hva == 2) { fisk += slump(9, 2) ? 25 : 0; b.stand = std::max(1, b.stand - 12); } }
				t.fisk = std::min(LAST, t.fisk + fisk);
			}
			t.hjem = true; t.igjen = Dager(t.hx, t.hy, t.x, t.y) + 1; // og en dag her
		}
		else if (t.igjen <= 0)
		{
			Seil(t); for (const Deltaker& d : t.folk) ++menn[d.id].turer; ++b.turer; b.ute = false; b.stand = std::max(1, b.stand);
			nyheter.push_back({Nyhet::Hjem, t.nr}); Hjemkomst h; h.tur = t; ut.push_back(std::move(h)); i = turer.erase(i); continue;
		}
		if (dag > t.ventet && !t.sent) { t.sent = true; nyheter.push_back({Nyhet::Sent, t.nr}); } // noen setter et lys på bryggen
		++i;
	}
	return ut;
}

// ------------------------------------------------ lagring
constexpr int UTGAVE = 1;
void Flaate::Skriv(std::ostream& o) const
{
	o << "FLAATE " << UTGAVE << ' ' << fro << ' ' << neste << ' ' << baater.size() << ' '; for (const auto& [nr, b] : baater) o << nr << ' ' << b.navn << ' ' << b.stand << ' ' << b.turer << ' ' << b.ute << ' ';
	o << menn.size() << ' '; for (const auto& [id, m] : menn) o << id << ' ' << m.turer << ' ';
	o << turer.size() << ' ';
	for (const auto& [nr, t] : turer) { o << nr << ' ' << t.baat << ' ' << int(t.maal) << ' ' << t.hx << ' ' << t.hy << ' ' << t.x << ' ' << t.y << ' ' << t.mat << ' ' << t.vann << ' ' << t.fisk << ' ' << t.ut << ' ' << t.ventet << ' ' << t.igjen << ' ' << t.hjem << ' ' << t.varslet << ' ' << t.sent << ' '; for (int s : t.skatt) o << s << ' '; o << t.folk.size() << ' '; for (const Deltaker& d : t.folk) o << d.id << ' ' << d.mot << ' '; }
	o << sjokart.size() << ' '; for (const auto& [r, n] : sjokart) o << r.first << ' ' << r.second << ' ' << n << ' ';
	o << besokt.size() << ' '; for (const auto& [x, y] : besokt) o << x << ' ' << y << ' '; o << "FERDIG ";
}

bool Flaate::Les(std::istream& i)
{
	Flaate f; std::string m; int utgave = 0; size_t n = 0; const auto antall = [&](size_t maks) { i >> n; return i && n <= maks; };
	i >> m >> utgave >> f.fro >> f.neste; if (!i || m != "FLAATE" || utgave != UTGAVE || f.neste < 1 || !antall(10000)) return false;
	while (n--) { Baat b; i >> b.nr >> b.navn >> b.stand >> b.turer >> b.ute; if (!i || b.nr < 1 || b.nr >= f.neste || b.stand < 0 || b.stand > 100 || b.turer < 0) return false; f.baater[b.nr] = b; }
	if (!antall(100000)) return false;
	while (n--) { int id = 0; Mann a; i >> id >> a.turer; if (!i || a.turer < 0) return false; f.menn[id] = a; }
	if (!antall(10000)) return false;
	while (n--)
	{
		Tur t; int maal = 0; size_t k = 0; i >> t.nr >> t.baat >> maal >> t.hx >> t.hy >> t.x >> t.y >> t.mat >> t.vann >> t.fisk >> t.ut >> t.ventet >> t.igjen >> t.hjem >> t.varslet >> t.sent; for (int& s : t.skatt) { i >> s; if (s < 0) return false; }
		i >> k; if (!i || maal < 0 || maal > int(Maal::Oy) || t.nr < 1 || t.nr >= f.neste || t.mat < 0 || t.vann < 0 || t.fisk < 0 || k < size_t(MINST) || k > size_t(MEST)) return false;
		const auto b = f.baater.find(t.baat); if (b == f.baater.end() || !b->second.ute) return false;
		t.maal = Maal(maal); while (k--) { Deltaker d; i >> d.id >> d.mot; t.folk.push_back(d); } f.turer[t.nr] = t;
	}
	if (!antall(1000000)) return false;
	while (n--) { std::pair<int, int> r; int k = 0; i >> r.first >> r.second >> k; if (!i || k < 1 || k > KJENT) return false; f.sjokart[r] = k; }
	if (!antall(1000000)) return false;
	while (n--) { std::pair<int, int> r; i >> r.first >> r.second; f.besokt.insert(r); }
	i >> m; if (!i || m != "FERDIG") return false;
	f.nyheter = std::move(nyheter); *this = std::move(f); return true;
}
}
