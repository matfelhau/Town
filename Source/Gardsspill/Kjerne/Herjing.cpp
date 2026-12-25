#include "Herjing.h"
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>
#include <queue>

namespace gard::herjing
{
static int Slump(uint32_t& s, int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(std::max(1, n))); }
static int Fra(int ax, int ay, int bx, int by) { return std::max(std::abs(ax - bx), std::abs(ay - by)); }
template <class T> static int Fra(const Kar& k, const T& t) { return std::max({t.x - k.x, k.x - (t.x + t.b - 1), t.y - k.y, k.y - (t.y + t.h - 1), 0}); }
static bool Slaass(const Kar& k) { return k.stand == Stand::Oppe && k.inne < 0; }
static bool Voksen(const Kar& k) { return k.rolle == Rolle::Vakt || k.rolle == Rolle::Voksen; }
static void Meld(Slag& s, Hendelse::Slag h, int hvem, int x, int y) { s.hendelser.push_back({h, hvem, x, y}); }

Kar* Slag::Finn(int id, bool angriper) { for (Kar& k : folk) if (k.id == id && k.angriper == angriper) return &k; return nullptr; }

Slag NyttSlag(int B, int H, uint32_t fro) { Slag s; s.B = B; s.H = H; s.rng = fro; s.flate.assign(size_t(B) * H, Flate::Fri); s.mur.assign(size_t(B) * H, 0); return s; }
void Mur(Slag& s, int x, int y, bool port, int liv) { if (!s.Inne(x, y)) return; const size_t r = size_t(y) * s.B + x; s.flate[r] = port ? Flate::Port : Flate::Mur; s.mur[r] = std::max(1, liv); }

static void Plasser(Slag& s) { s.tatt.assign(s.flate.size(), 0); for (const Kar& k : s.folk) if (Slaass(k) && s.Inne(k.x, k.y)) ++s.tatt[size_t(k.y) * s.B + k.x]; }
static void Alarm(Slag& s) { if (s.alarm) return; s.alarm = true; for (Kar& k : s.folk) if (!k.angriper) { k.vent = Slump(s.rng, 20); k.bane.clear(); } Meld(s, Hendelse::Alarm, -1, 0, 0); }

void Start(Slag& s, bool varslet)
{
	const auto steng = [&](int x, int y, int b, int h) { for (int j = y; j < y + h; ++j) for (int i = x; i < x + b; ++i) if (s.Inne(i, j)) s.flate[size_t(j) * s.B + i] = Flate::Stengt; };
	for (const Hus& h : s.hus) steng(h.x, h.y, h.b, h.h);
	for (const Lager& l : s.lager) steng(l.x, l.y, l.b, l.h);
	int nr = 0; for (Kar& k : s.folk) { k.sistX = k.x; k.sistY = k.y; if (!k.angriper) continue; k.vent = Slump(s.rng, 15); k.vil = nr % 5 == 1 ? 1 : nr % 5 == 0 || nr % 5 == 3 ? 0 : 2; ++nr; } // en femdel tenner på, to femdeler slåss og resten bærer
	s.varslet = varslet; Plasser(s); if (varslet) Alarm(s);
}

// ------------------------------------------------ veien
// Korteste vei til en rute der god er sann. Angripere kan gå gjennom muren, men det tar tid å rive den, så de går heller rundt når de kan. Tom når det ikke finnes noen
template <class F> static bool Vei(const Slag& s, Kar& k, F god)
{
	static thread_local std::vector<int> fra, kost; const int N = int(s.flate.size()); fra.assign(size_t(N), -1); kost.assign(size_t(N), 1 << 29); k.bane.clear();
	using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> koe; const int start = k.y * s.B + k.x; koe.push({0, start}); kost[size_t(start)] = 0;
	while (!koe.empty())
	{
		const auto [d, r] = koe.top(); koe.pop(); if (d > kost[size_t(r)]) continue; const int x = r % s.B, y = r / s.B;
		if (s.flate[size_t(r)] != Flate::Mur && god(x, y) && (r == start || !s.tatt[size_t(r)])) { for (int q = r; q != start; q = fra[size_t(q)]) k.bane.push_back(q); return true; }
		for (int j = -1; j < 2; ++j) for (int i = -1; i < 2; ++i)
		{
			if ((!i && !j) || !s.Inne(x + i, y + j)) continue;
			const int q = (y + j) * s.B + x + i; const Flate f = s.flate[size_t(q)];
			const auto apen = [&](int a, int b) { const Flate g = s.flate[size_t(b) * s.B + a]; return g == Flate::Fri || (g == Flate::Port && !k.angriper); };
			if (f == Flate::Stengt || (f == Flate::Mur && !k.angriper) || (i && j && (!apen(x + i, y) || !apen(x, y + j) || !apen(x + i, y + j)))) continue; // ikke på skrå forbi et hjørne eller inn i en mur
			const int c = d + (i && j ? 14 : 10) + (apen(x + i, y + j) ? 0 : 60 + s.mur[size_t(q)] / 2) + (s.tatt[size_t(q)] ? 25 : 0);
			if (c < kost[size_t(q)]) { kost[size_t(q)] = c; fra[size_t(q)] = r; koe.push({c, q}); }
		}
	}
	return false;
}

// En voksen fra bygda som står ved siden av og kan ta imot for den som ikke kan verge seg
static Kar* Verge(Slag& s, const Kar& k, int r) { for (Kar& m : s.folk) if (!m.angriper && Slaass(m) && Voksen(m) && Fra(k.x, k.y, m.x, m.y) <= r) return &m; return nullptr; }

// Ett skritt langs banen. Er det mur i veien, rives den. Gir false når det ikke går
static bool Skritt(Slag& s, Kar& k)
{
	if (k.bane.empty()) return false;
	const int r = k.bane.back(), x = r % s.B, y = r / s.B; const Flate f = s.flate[size_t(r)];
	if (f == Flate::Stengt || Fra(k.x, k.y, x, y) > 1) { k.bane.clear(); return false; }
	if (f == Flate::Mur || (f == Flate::Port && k.angriper))
	{
		if (!k.angriper) { k.bane.clear(); return false; }
		k.gjor = Gjor::River; if ((s.mur[size_t(r)] -= k.styrke / 50 + 1) <= 0) { s.flate[size_t(r)] = Flate::Fri; s.mur[size_t(r)] = 0; Meld(s, Hendelse::Gjennom, k.id, x, y); Alarm(s); }
		return true;
	}
	if (s.tatt[size_t(r)] && ++k.tid < 12) { k.vent = 1; return true; } // venter litt på den som står i veien, og går så forbi
	k.tid = 0; --s.tatt[size_t(k.y) * s.B + k.x]; k.sistX = k.x; k.sistY = k.y; k.x = x; k.y = y; ++s.tatt[size_t(r)]; k.bane.pop_back();
	k.vent = GANG * (k.liv < 50 || k.Baerer() > BAERER / 2 ? 2 : 1) - 1;
	if (!Voksen(k) && !Verge(s, k, 2)) k.vent += k.rolle == Rolle::Barn ? GANG / 2 * (100 - s.ovd + 49) / 100 : GANG / 2; // barn og gamle er tregere når ingen hjelper dem
	return true;
}
template <class F> static bool Gaa(Slag& s, Kar& k, F god, Gjor g = Gjor::Gaar) { k.gjor = g; if ((k.bane.empty() || s.tikk % 25 == k.id % 25) && !Vei(s, k, god)) { k.vent = 10; return false; } if (k.bane.empty()) return false; return Skritt(s, k); }
static bool Kant(const Slag& s, int x, int y) { return !x || !y || x == s.B - 1 || y == s.H - 1; }

// ------------------------------------------------ slag og sår
static void Mist(Slag& s, Kar& k) { if (!k.Baerer()) return; Haug h; h.x = k.x; h.y = k.y; std::copy_n(k.gods, SLAG, h.gods); std::fill_n(k.gods, SLAG, 0); s.hauger.push_back(h); }
static int VoksneIgjen(const Slag& s) { int n = 0; for (const Kar& k : s.folk) n += !k.angriper && k.id < GJEST && Voksen(k) && k.stand != Stand::Dod; return n; }
static void Doer(Slag& s, Kar& k)
{
	if (!k.angriper && k.id < GJEST && VoksneIgjen(s) <= s.minst) { k.stand = Stand::Reddet; k.gjor = Gjor::Staar; k.liv = 1; Meld(s, Hendelse::Reddet, k.id, k.x, k.y); return; } // bygda dør ikke ut
	k.stand = Stand::Dod; k.liv = 0; Meld(s, Hendelse::Dod, k.id, k.x, k.y);
}
static void Falle(Slag& s, Kar& k)
{
	Mist(s, k); k.liv = 0; k.bane.clear(); k.stand = Stand::Nede; k.nede = 0; k.gjor = Gjor::Staar; --s.tatt[size_t(k.y) * s.B + k.x]; if (k.angriper) ++s.faller;
	if (!Voksen(k)) for (Kar& m : s.folk) // de som ser det, blir rasende. Noen av dem som er med på det, vil ikke være med lenger
	{
		if (!m.angriper) m.mot = std::min(100, m.mot + 20);
		else if (m.grusom < NOK && Slaass(m) && m.id != k.av) { m.nekter = true; m.bane.clear(); }
	}
	if (Slump(s.rng, 100) < 25) Doer(s, k); else Meld(s, Hendelse::Falt, k.id, k.x, k.y);
}
static bool Tor(const Slag& s, const Kar& k) { return k.rolle == Rolle::Vakt || k.mot >= (s.varslet ? TOR_VARSLET : TOR); }
static bool Vern(const Slag& s, const Kar& k) { if (!k.angriper) for (int j = -2; j < 3; ++j) for (int i = -2; i < 3; ++i) if (s.Inne(k.x + i, k.y + j) && s.mur[size_t(k.y + j) * s.B + k.x + i] > 0) return true; return false; } // står i ly av muren
static bool Uvillig(const Slag& s, const Kar& k) { return !k.angriper && s.ordre == Ordre::Kjemp && !Tor(s, k); } // slåss bare fordi hen er blitt bedt om det
static void Hogg(Slag& s, Kar& k, Kar& m)
{
	k.gjor = Gjor::Slaass; k.bane.clear(); k.vent = 9 + Slump(s.rng, 6);
	const auto kraft = [&](const Kar& a) { return a.styrke * (Uvillig(s, a) ? UVILLIG : 100) / 100 * (Vern(s, a) ? VERN : 100) / 100 * (a.rolle == Rolle::Vakt ? 2 : 1) * (a.liv < 50 ? 2 : 3) / 3 + 1; }; // en vakt teller som to, som i Nabo
	const int mot = Voksen(m) ? kraft(m) : kraft(k); // den som ikke kan slåss, prøver bare å komme unna
	if (Slump(s.rng, kraft(k) + mot) < kraft(k) && (m.liv -= (15 + Slump(s.rng, 25)) * (!Voksen(m) ? 4 : Uvillig(s, m) ? 3 : 2) / 2) <= 0) { m.av = k.id; Falle(s, m); }
}
// Nærmeste på den andre siden som kan slåss, innen r ruter
static Kar* Mot(Slag& s, const Kar& k, int r, bool baerer = false)
{
	Kar* best = nullptr; int d = r + 1;
	for (Kar& m : s.folk) if (m.angriper != k.angriper && Slaass(m) && Voksen(m) && (!baerer || m.Baerer()) && (m.angriper || m.gjor == Gjor::Slaass || m.gjor == Gjor::Slukker || m.gjor == Gjor::Hjelper || m.gjor == Gjor::Berger || m.gjor == Gjor::Gaar)) if (const int q = Fra(k.x, k.y, m.x, m.y); q < d) { d = q; best = &m; }
	return best;
}

// ------------------------------------------------ de som angriper
static int Ta(Slag& s, Kar& k, Lager& l) // mest mat først, for det er det de sulter etter. Vare 0 er det mest ettertraktede
{
	int plass = BAERER - k.Baerer(), n = 0; for (int g = 0; g < SLAG && plass > 0; ++g) { const int t = std::min(plass, l.gods[g]); l.gods[g] -= t; k.gods[g] += t; plass -= t; n += t; }
	if (n) Meld(s, Hendelse::Plyndret, k.id, k.x, k.y);
	return n;
}
static void Drar(Slag& s, Kar& k)
{
	if (Kant(s, k.x, k.y)) { k.stand = Stand::Ute; --s.tatt[size_t(k.y) * s.B + k.x]; return; }
	if (!Gaa(s, k, [&](int x, int y) { return Kant(s, x, y); }, Gjor::Drar) && k.bane.empty()) k.vent = 5;
}
static void Krever(Slag& s, Kar& k)
{
	if (std::any_of(s.folk.begin(), s.folk.end(), [](const Kar& q) { return q.angriper && q.vil == FIKK; })) { Drar(s, k); return; }
	if (Kar* m = s.ordre == Ordre::GiOpp ? nullptr : Mot(s, k, 12)) { k.tid = 0; Kar& f = *m; if (Gaa(s, k, [&](int x, int y) { return Fra(x, y, f.x, f.y) <= 1; })) return; }
	if (s.lager.empty() || Fra(k, s.lager[0]) <= 2) { k.gjor = Gjor::Staar; if (++k.tid >= KRAV) k.vil = FIKK; return; }
	Gaa(s, k, [&](int x, int y) { Kar q; q.x = x; q.y = y; return Fra(q, s.lager[0]) <= 2; });
}
static void Angriper(Slag& s, Kar& k)
{
	Kar* m = Mot(s, k, 1); if (m && !k.nekter && (!s.snur || Slump(s.rng, 3) == 0)) { Hogg(s, k, *m); return; }
	if (s.snur || k.nekter || k.Baerer() >= BAERER || k.liv < 30) { Drar(s, k); return; }
	if (!s.skaan && s.ordre != Ordre::GiOpp && k.grusom) // barn og gamle som står i veien. En voksen ved siden av tar imot for dem
		for (Kar& u : s.folk) if (!u.angriper && !Voksen(u) && Slaass(u) && Fra(k.x, k.y, u.x, u.y) <= 1 && Slump(s.rng, 150) < k.grusom) { Kar* v = Verge(s, u, 1); Hogg(s, k, v ? *v : u); return; }
	if (k.vil >= KREVER) { Krever(s, k); return; }
	if (k.vil == 0 && s.ordre != Ordre::GiOpp && (m = Mot(s, k, 12))) { Kar& f = *m; if (Gaa(s, k, [&](int x, int y) { return Fra(x, y, f.x, f.y) <= 1; })) return; }
	if (k.vil == 0 && s.ordre != Ordre::GiOpp && !s.skaan) // ingen å slåss med: de bryter seg inn der noen gjemmer seg
	{
		Hus* h = nullptr; int d = 1 << 29; for (Hus& q : s.hus) if (!q.nede && !q.brenner && !q.brutt && std::any_of(s.folk.begin(), s.folk.end(), [&](const Kar& f) { return f.inne == q.id; })) if (const int e = Fra(k, q); e < d) { d = e; h = &q; }
		if (h && k.mot2 != h->id) { k.mot2 = h->id; k.tid = 0; k.bane.clear(); }
		if (h && Fra(k, *h) <= 1) { k.gjor = Gjor::Bryter; if (++k.tid >= BRYTE) { k.tid = 0; k.mot2 = -1; h->brutt = true; Meld(s, Hendelse::Brutt, h->id, h->x, h->y); } return; }
		if (h && Gaa(s, k, [&](int x, int y) { Kar q; q.x = x; q.y = y; return Fra(q, *h) == 1; })) return;
	}
	if (k.vil == 1 && s.ordre != Ordre::GiOpp)
	{
		Hus* h = nullptr; int d = 1 << 29; for (Hus& q : s.hus) if (!q.nede && !q.brenner) { const int e = Fra(k, q) + (q.id == k.mot2 ? -6 : 0); if (e < d) { d = e; h = &q; } }
		if (h && k.mot2 != h->id) { k.mot2 = h->id; k.tid = 0; k.bane.clear(); }
		if (h && Fra(k, *h) <= 1) { k.gjor = Gjor::Tenner; if (++k.tid >= TENNE) { k.tid = 0; h->brenner = true; h->brann = std::max(h->brann, 60); k.mot2 = -1; Meld(s, Hendelse::Tent, h->id, h->x, h->y); Alarm(s); if (Slump(s.rng, 2)) k.vil = 2; } return; }
		if (h && Gaa(s, k, [&](int x, int y) { Kar q; q.x = x; q.y = y; return Fra(q, *h) == 1; })) return;
	}
	Lager* l = nullptr; int d = 1 << 29; for (Lager& q : s.lager) { int n = 0; for (int g : q.gods) n += g; if (n) if (const int e = Fra(k, q); e < d) { d = e; l = &q; } }
	if (l && Fra(k, *l) <= 1) { k.gjor = Gjor::Plyndrer; if (++k.tid >= 25) { k.tid = 0; Ta(s, k, *l); } return; }
	if (l && Gaa(s, k, [&](int x, int y) { Kar q; q.x = x; q.y = y; return Fra(q, *l) == 1; })) return;
	Drar(s, k); // ingenting igjen å ta
}

// ------------------------------------------------ de som bor der
static bool Gjemme(Slag& s, Kar& k) // eget hus først, så det nærmeste som ikke brenner. Finnes det ikke, løper de fra fienden og ut av bygda
{
	if (k.inne >= 0) { for (const Hus& h : s.hus) if (h.id == k.inne && !h.brenner && !h.nede && !h.brutt) { k.gjor = Gjor::Gjemt; return true; } k.inne = -1; k.bane.clear(); ++s.tatt[size_t(k.y) * s.B + k.x]; if (!Voksen(k)) { k.vent = 10 + Slump(s.rng, 30); k.gjor = Gjor::Flykter; return true; } } // det brenner, eller noen bryter seg inn, så de må ut. Barn og gamle trenger tid
	const Hus* best = nullptr; int d = 1 << 29; for (const Hus& h : s.hus) if (!h.brenner && !h.nede && !h.brutt) { const int e = Fra(k, h) - (h.id == k.hjem ? 8 : 0); if (e < d) { d = e; best = &h; } }
	if (!best) { if (Kant(s, k.x, k.y)) { k.stand = Stand::Ute; --s.tatt[size_t(k.y) * s.B + k.x]; return true; } return Gaa(s, k, [&](int x, int y) { return Kant(s, x, y); }, Gjor::Flykter); }
	if (Fra(k, *best) <= 1) { k.inne = best->id; k.gjor = Gjor::Gjemt; --s.tatt[size_t(k.y) * s.B + k.x]; k.bane.clear(); return true; }
	return Gaa(s, k, [&](int x, int y) { Kar q; q.x = x; q.y = y; return Fra(q, *best) == 1; }, Gjor::Flykter);
}
static bool Berge(Slag& s, Kar& k) // barn og gamle som er ute, de fra samme hus først. Én voksen til hver
{
	Kar* b = nullptr; int d = 25; for (Kar& q : s.folk) if (!q.angriper && !Voksen(q) && Slaass(q))
	{
		const int e = Fra(k.x, k.y, q.x, q.y) - (q.hjem >= 0 && q.hjem == k.hjem ? 15 : 0) - (q.id == k.mot2 ? 3 : 0); if (e >= d) continue;
		bool tatt = false; for (const Kar& m : s.folk) tatt |= &m != &k && !m.angriper && Slaass(m) && m.gjor == Gjor::Berger && m.mot2 == q.id;
		if (!tatt) { d = e; b = &q; }
	}
	if (!b) return false;
	if (k.mot2 != b->id) k.bane.clear();
	k.mot2 = b->id; k.gjor = Gjor::Berger; if (Fra(k.x, k.y, b->x, b->y) <= 1) { k.bane.clear(); return true; }
	Kar& q = *b; return Gaa(s, k, [&](int x, int y) { return Fra(x, y, q.x, q.y) <= 1; }, Gjor::Berger);
}
static bool Slukke(Slag& s, Kar& k)
{
	Hus* h = nullptr; int d = 1 << 29; for (Hus& q : s.hus) if (q.brenner) { const int e = Fra(k, q) + q.brann / 60; if (e < d) { d = e; h = &q; } } if (!h) return false;
	if (Fra(k, *h) <= 1) { k.gjor = Gjor::Slukker; if (s.tikk % 2 == 0) h->brann -= std::max(1, s.slukk * 3 / 100); return true; }
	return Gaa(s, k, [&](int x, int y) { Kar q; q.x = x; q.y = y; return Fra(q, *h) == 1; });
}
static bool Hjelpe(Slag& s, Kar& k) // sine egne først, og fienden når det er rolig. Fanger må også forbindes
{
	Kar* m = nullptr; int d = 1 << 29; for (Kar& q : s.folk) if (q.stand == Stand::Nede && (!q.angriper || s.snur)) { const int e = Fra(k.x, k.y, q.x, q.y) + (q.angriper ? 30 : 0) - (Voksen(q) ? 0 : 10); if (e < d) { d = e; m = &q; } } if (!m) return false;
	if (Fra(k.x, k.y, m->x, m->y) <= 1) { k.gjor = Gjor::Hjelper; if (++k.tid >= HJELP) { k.tid = 0; m->stand = Stand::Reddet; m->liv = 10; Meld(s, Hendelse::Reddet, m->id, m->x, m->y); } return true; }
	Kar& q = *m; return Gaa(s, k, [&](int x, int y) { return Fra(x, y, q.x, q.y) <= 1; });
}
static void Beboer(Slag& s, Kar& k)
{
	if (!s.alarm) { k.gjor = Gjor::Staar; return; }
	bool noen = false; for (const Kar& m : s.folk) noen |= m.angriper && m.stand == Stand::Oppe; // alt er rolig når de er borte
	if (!Voksen(k)) { if (noen) Gjemme(s, k); else if (k.inne >= 0) Gjemme(s, k); else k.gjor = Gjor::Staar; return; }
	const bool slaass = !k.nekter && s.ordre != Ordre::Gjem && s.ordre != Ordre::GiOpp && (s.ordre == Ordre::Kjemp ? k.mot >= 15 || k.rolle == Rolle::Vakt : Tor(s, k)) && k.liv >= 30;
	Kar* m = Mot(s, k, 1); if (!m && slaass) if (Kar* q = Mot(s, k, 2); q && q->gjor == Gjor::River) m = q; // spyd over muren
	if (k.inne >= 0 && noen && !slaass) { bool trygt = false; for (const Hus& h : s.hus) trygt |= h.id == k.inne && !h.brenner && !h.brutt; if (trygt) { bool naer = false; for (const Kar& q : s.folk) naer |= q.angriper && Slaass(q) && Fra(k.x, k.y, q.x, q.y) < 8; bool ild = false; for (const Hus& h : s.hus) ild |= h.brenner; if (naer || !ild || k.mot < 25 || s.ordre == Ordre::Gjem || s.ordre == Ordre::GiOpp) { k.gjor = Gjor::Gjemt; return; } } }
	if (k.inne >= 0) { k.inne = -1; ++s.tatt[size_t(k.y) * s.B + k.x]; }
	if (m && !k.nekter && s.ordre != Ordre::GiOpp && (slaass || k.mot >= 20 || k.liv >= 80)) { Hogg(s, k, *m); return; } // den som blir tatt igjen, verger seg
	if (noen && slaass && !(s.ordre == Ordre::Slukk && k.rolle != Rolle::Vakt)) // først den som stikker av med maten, så den nærmeste
	{
		Kar* t = Mot(s, k, 10, true); if (!t) t = Mot(s, k, s.snur ? 4 : 14);
		if (!t && !s.snur) { int d = 1 << 29; for (Kar& q : s.folk) if (q.angriper && Slaass(q) && (q.gjor == Gjor::River || q.gjor == Gjor::Bryter || q.gjor == Gjor::Tenner || q.gjor == Gjor::Plyndrer)) if (const int e = Fra(k.x, k.y, q.x, q.y); e < d) { d = e; t = &q; } }
		if (!t && !s.snur) // de samler seg ved lageret og venter, i stedet for å løpe ut en og en
		{
			if (s.lager.empty() || Fra(k, s.lager[0]) <= 4) { k.gjor = Gjor::Staar; return; }
			if (Gaa(s, k, [&](int x, int y) { Kar q; q.x = x; q.y = y; return Fra(q, s.lager[0]) <= 4; })) return;
		}
		if (t) { Kar& f = *t; const int rekk = f.gjor == Gjor::River ? 2 : 1; if (Gaa(s, k, [&](int x, int y) { return Fra(x, y, f.x, f.y) <= rekk; })) { if (k.gjor == Gjor::Gaar) k.gjor = Gjor::Slaass; return; } }
	}
	if (noen && Berge(s, k)) return; // barna først, også for dem som ellers ville gjemt seg
	Kar* naer = noen ? Mot(s, k, 5) : nullptr;
	if (!naer || k.mot >= 40 || s.ordre == Ordre::Slukk)
	{
		if (s.ordre != Ordre::Gjem || !noen) if (s.ordre != Ordre::GiOpp || !noen) if (k.mot >= 25 || !noen || s.ordre == Ordre::Slukk) { if (Hjelpe(s, k) || Slukke(s, k)) return; }
	}
	if (noen) Gjemme(s, k); else k.gjor = Gjor::Staar;
}

// ------------------------------------------------ brann
static void Brann(Slag& s)
{
	for (size_t i = 0; i < s.hus.size(); ++i)
	{
		Hus& h = s.hus[i]; if (!h.brenner) continue;
		if (h.brann <= 0) { h.brenner = false; h.brann = 0; Meld(s, Hendelse::Slukket, h.id, h.x, h.y); continue; }
		h.brann += 1 + (s.tikk % 3 == 0) * h.brann / 300 + (s.tikk % 50 == 0); // det siste gjør at brannen aldri kan stå stille mens noen slukker
		 h.verst = std::max(h.verst, h.brann);
		if (h.brann >= NEDBRENT) { h.brenner = false; h.nede = true; h.verst = NEDBRENT; Meld(s, Hendelse::Brent, h.id, h.x, h.y); continue; }
		if (h.brann > 250 && s.tikk % 60 == int(i) % 60) for (Hus& q : s.hus) if (!q.brenner && !q.nede) // gnistene tar hus som står tett
			if (const int d = std::max({q.x - (h.x + h.b), h.x - (q.x + q.b), q.y - (h.y + h.h), h.y - (q.y + q.h)}); d < 3 && Slump(s.rng, 100) < 12 - d * 4) { q.brenner = true; q.brann = std::max(q.brann, 40); Meld(s, Hendelse::Tent, q.id, q.x, q.y); }
	}
}

void Tikk(Slag& s)
{
	if (s.ferdig) return;
	if (s.tatt.size() != s.flate.size()) Plasser(s);
	++s.tikk; int angr = 0, startet = 0; bool ild = false, nede = false;
	for (Kar& k : s.folk)
	{
		startet += k.angriper;
		if (k.stand == Stand::Nede) { nede = true; if (++k.nede >= BLOR) Doer(s, k); }
		if (k.stand != Stand::Oppe) continue;
		angr += k.angriper;
		if (!s.alarm && k.angriper) for (const Kar& m : s.folk) if (!m.angriper && Fra(k.x, k.y, m.x, m.y) < 9) { Alarm(s); break; }
		if (k.vent > 0) { --k.vent; continue; }
		if (k.angriper) Angriper(s, k); else Beboer(s, k);
	}
	Brann(s); for (const Hus& h : s.hus) ild |= h.brenner;
	if (!s.snur && (s.faller * 3 >= startet || s.tikk >= LENGST || !angr)) { s.snur = true; for (Kar& k : s.folk) { k.bane.clear(); k.vent = Slump(s.rng, 15); } Meld(s, Hendelse::Snur, -1, 0, 0); } // en tredel er falt, eller det lysner
	if (angr || ild) return;
	if (nede) for (const Kar& k : s.folk) if (!k.angriper && Voksen(k) && k.stand == Stand::Oppe) return; // noen kan fortsatt hjelpe dem
	for (Kar& k : s.folk) if (k.stand == Stand::Nede) Doer(s, k);
	for (Haug& h : s.hauger) for (Lager& l : s.lager) { for (int g = 0; g < SLAG; ++g) { l.gods[g] += h.gods[g]; h.gods[g] = 0; } break; } // de bærer inn igjen det som ble mistet
	std::erase_if(s.hauger, [](const Haug& h) { return std::all_of(h.gods, h.gods + SLAG, [](int n) { return !n; }); });
	s.ferdig = true; Meld(s, Hendelse::Slutt, -1, 0, 0);
}

Utfall Resultat(const Slag& s)
{
	Utfall u; int n = 0, staar = 0;
	for (const Kar& k : s.folk)
	{
		if (k.stand == Stand::Dod) { (k.angriper ? u.doedeA : u.doedeB).push_back(k.id); u.drap.push_back({k.id, k.av, k.angriper, !Voksen(k)}); }
		else if (k.angriper && k.stand != Stand::Ute) u.fanger.push_back(k.id);
		else if (k.liv < 50) (k.angriper ? u.saaredeA : u.saaredeB).push_back(k.id);
		if (k.angriper && k.stand == Stand::Ute) for (int g = 0; g < SLAG; ++g) { u.stjaalet[g] += k.gods[g]; n += k.gods[g]; }
		staar += !k.angriper && Voksen(k) && k.stand == Stand::Oppe;
	}
	for (const Hus& h : s.hus) if (h.nede) u.brent.push_back(h.id);
	u.vant = n > 0 || !staar; return u;
}

// ------------------------------------------------ lagring
static void Tall(std::ostream& o, const int* t) { for (int g = 0; g < SLAG; ++g) o << t[g] << ' '; }
static void Tall(std::istream& i, int* t) { for (int g = 0; g < SLAG; ++g) i >> t[g]; }
constexpr int UTGAVE = 3;
void Skriv(std::ostream& o, const Slag& s)
{
	o << "HERJING " << UTGAVE << ' ' << s.rng << ' ' << s.B << ' ' << s.H << ' ' << s.tikk << ' ' << s.slukk << ' ' << s.ovd << ' ' << s.minst << ' ' << s.faller << ' ' << int(s.ordre) << ' ' << s.varslet << ' ' << s.skaan << ' ' << s.alarm << ' ' << s.snur << ' ' << s.ferdig << '\n';
	for (size_t r = 0; r < s.flate.size();) { size_t e = r; while (e < s.flate.size() && s.flate[e] == s.flate[r] && s.mur[e] == s.mur[r]) ++e; o << e - r << ' ' << int(s.flate[r]) << ' ' << s.mur[r] << ' '; r = e; }
	o << '\n' << s.folk.size() << '\n';
	for (const Kar& k : s.folk) { o << k.id << ' ' << k.angriper << ' ' << int(k.rolle) << ' ' << k.x << ' ' << k.y << ' ' << k.styrke << ' ' << k.mot << ' ' << k.grusom << ' ' << k.av << ' ' << k.nekter << ' ' << k.hjem << ' ' << k.liv << ' ' << int(k.stand) << ' ' << int(k.gjor) << ' ' << k.vil << ' ' << k.mot2 << ' ' << k.vent << ' ' << k.tid << ' ' << k.nede << ' ' << k.inne << ' ' << k.sistX << ' ' << k.sistY << ' '; Tall(o, k.gods); o << k.bane.size(); for (int r : k.bane) o << ' ' << r; o << '\n'; }
	o << s.hus.size() << '\n'; for (const Hus& h : s.hus) o << h.id << ' ' << h.x << ' ' << h.y << ' ' << h.b << ' ' << h.h << ' ' << h.brann << ' ' << h.verst << ' ' << h.brenner << ' ' << h.nede << ' ' << h.brutt << '\n';
	o << s.lager.size() << '\n'; for (const Lager& l : s.lager) { o << l.id << ' ' << l.x << ' ' << l.y << ' ' << l.b << ' ' << l.h << ' '; Tall(o, l.gods); o << '\n'; }
	o << s.hauger.size() << '\n'; for (const Haug& h : s.hauger) { o << h.x << ' ' << h.y << ' '; Tall(o, h.gods); o << '\n'; }
	o << "SLUTT\n";
}
bool Les(std::istream& i, Slag& ut)
{
	ut = {}; Slag s; std::string t; int u = 0, ordre = 0; i >> t >> u >> s.rng >> s.B >> s.H >> s.tikk >> s.slukk >> s.ovd >> s.minst >> s.faller >> ordre >> s.varslet >> s.skaan >> s.alarm >> s.snur >> s.ferdig;
	if (!i || t != "HERJING" || u != UTGAVE || s.B < 1 || s.H < 1 || s.B > 4096 || s.H > 4096 || ordre < 0 || ordre > int(Ordre::GiOpp)) return false;
	s.ordre = Ordre(ordre); const size_t N = size_t(s.B) * s.H; const auto antall = [&](int hoyst) { int n = -1; i >> n; return i && n >= 0 && n <= hoyst ? n : -1; };
	while (s.flate.size() < N) { size_t n = 0; int f = 0, m = 0; i >> n >> f >> m; if (!i || !n || n > N - s.flate.size() || f < 0 || f > int(Flate::Port) || m < 0) return false; s.flate.insert(s.flate.end(), n, Flate(f)); s.mur.insert(s.mur.end(), n, m); }
	int n = antall(10000); if (n < 0) return false;
	while (n--)
	{
		Kar k; int rolle = 0, stand = 0, gjor = 0; i >> k.id >> k.angriper >> rolle >> k.x >> k.y >> k.styrke >> k.mot >> k.grusom >> k.av >> k.nekter >> k.hjem >> k.liv >> stand >> gjor >> k.vil >> k.mot2 >> k.vent >> k.tid >> k.nede >> k.inne >> k.sistX >> k.sistY; Tall(i, k.gods);
		int m = antall(int(N)); if (m < 0 || !s.Inne(k.x, k.y) || rolle < 0 || rolle > int(Rolle::Barn) || stand < 0 || stand > int(Stand::Ute) || gjor < 0 || gjor > int(Gjor::Drar)) return false;
		while (m--) { int r = -1; i >> r; if (r < 0 || size_t(r) >= N) return false; k.bane.push_back(r); }
		k.rolle = Rolle(rolle); k.stand = Stand(stand); k.gjor = Gjor(gjor); s.folk.push_back(k);
	}
	if ((n = antall(10000)) < 0) return false;
	while (n--) { Hus h; i >> h.id >> h.x >> h.y >> h.b >> h.h >> h.brann >> h.verst >> h.brenner >> h.nede >> h.brutt; s.hus.push_back(h); }
	if ((n = antall(10000)) < 0) return false;
	while (n--) { Lager l; i >> l.id >> l.x >> l.y >> l.b >> l.h; Tall(i, l.gods); s.lager.push_back(l); }
	if ((n = antall(100000)) < 0) return false;
	while (n--) { Haug h; i >> h.x >> h.y; Tall(i, h.gods); s.hauger.push_back(h); }
	i >> t; if (!i || t != "SLUTT") return false;
	Plasser(s); ut = std::move(s); return true;
}

const char* Tekst(Gjor g) { static const char* const t[] = {"Standing ready", "On the way", "Fighting", "Breaking the wall", "Breaking in", "Setting fire", "Plundering", "Putting out fire", "Helping the wounded", "Bringing them to safety", "Hiding", "Running away", "Leaving"}; return t[int(g)]; }
const char* Tekst(Ordre o) { static const char* const t[] = {"Decide for themselves", "Everyone fights", "Save the houses", "Hide", "Give up the food"}; return t[int(o)]; }
}
