// Veier og oppslag i en stor verden. Alt her koster etter hvor langt noen må lete, ikke etter hvor mye land som er utforsket.
// - Leten fra en person går ett steg ut om gangen og stopper når svaret er funnet. Svaret er nøyaktig det samme som om hele kartet var gått over.
// - Områdene sier med en gang om et sted kan nås i det hele tatt, så ingen leter over hele verden etter noe som er stengt inne.
// - Tingene ligger også ordnet etter slag. Trær og berg er det titusenvis av, så de finnes fra ruten de står på i stedet.
#include "Bygd.h"

#include <algorithm>
#include <cstdlib>

namespace gard
{
static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
static const int UENDELIG = 1 << 29;

// ------------------------------------------------ tingene på kartet
void Bygd::Logg(const Ting& t, int fra, int til) { if (endret.size() >= 4000) { endret.erase(endret.begin(), endret.begin() + 2000); endretNr += 2000; } endret.push_back({t.id, fra, til, t.x, t.y}); }

void Bygd::Oppdater()
{
	// der det ikke er laget land, er alt stengt og tomt fra før
	const size_t n = size_t(B) * H; if (sperret.size() != n) { sperret.assign(n, 1); oppslag.assign(n, 0); dekket.assign(n, 0); avst.assign(n, UENDELIG); rort.clear(); }
	HverRute([&](int r) { sperret[r] = vann[r] || !kjent[r]; oppslag[r] = 0; dekket[r] = 0; });
	for (auto& l : etter) l.clear();
	for (const int r : rort) avst[r] = UENDELIG;
	rort.clear(); for (auto& k : koe) k.clear(); iKoe = 0; vandretFra = -1; omrFeil = true;
	for (auto& [id, t] : ting)
	{
		Merk(t);
		for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x)
		{
			const int r = y * B + x; oppslag[r] = id; if (dekket[r] < 255) ++dekket[r];
			if (Hindrer(t.slag)) sperret[r] = 1;
		}
	}
}

void Bygd::Merk(const Ting& t) { if (t.slag == Slag::Tre || t.slag == Slag::Berg) return; auto& l = etter[int(t.slag)]; if (l.empty() || l.back() < t.id) l.push_back(t.id); else l.insert(std::lower_bound(l.begin(), l.end(), t.id), t.id); }
void Bygd::Glem(int id) { for (auto& l : etter) if (const auto i = std::lower_bound(l.begin(), l.end(), id); i != l.end() && *i == id) l.erase(i); }

// Endrer bare rutene under tingen. Ligger noe annet der også, regnes hele kartet på nytt
int Bygd::SettInn(Ting t)
{
	t.id = nesteId++; ting[t.id] = t; vandretFra = -1; Merk(t); Logg(t, -1, int(t.slag)); bool stengt = false;
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) { const int r = y * B + x; oppslag[r] = t.id; if (dekket[r] < 255) ++dekket[r]; if (Hindrer(t.slag)) { stengt |= !sperret[r]; sperret[r] = 1; } }
	if (stengt) Stengt(t);
	return t.id;
}

void Bygd::TaBort(int id)
{
	const auto i = ting.find(id); if (i == ting.end()) return;
	const Ting t = i->second; ting.erase(i); hus.erase(id); gruver.erase(id); vandretFra = -1; Glem(id); Logg(t, int(t.slag), -1);
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) { const int r = y * B + x; if (dekket[r] != 1) { Oppdater(); return; } oppslag[r] = dekket[r] = 0; if (sperret[r] && !vann[r] && kjent[r]) { sperret[r] = 0; Aapnet(r); } }
}

void Bygd::Byttet(const Ting& t, Slag fra)
{
	if (t.slag == Slag::Hus && !hus.count(t.id)) hus[t.id] = husbygg::Nytt(Kast());
	vandretFra = -1; Glem(t.id); Merk(t); Logg(t, int(fra), int(t.slag)); bool stengt = false;
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x)
	{
		const int r = y * B + x; if (dekket[r] != 1) { Oppdater(); return; }
		const uint8_t ny = vann[r] || !kjent[r] || Hindrer(t.slag); if (ny == (sperret[r] != 0)) continue;
		sperret[r] = ny; if (ny) stengt = true; else Aapnet(r);
	}
	if (stengt) Stengt(t);
}

std::vector<int> Bygd::Varesteder() const { const auto &a = Alle(Slag::Lager), &b = Alle(Slag::Haug); std::vector<int> u(a.size() + b.size()); std::merge(a.begin(), a.end(), b.begin(), b.end(), u.begin()); return u; }

// ------------------------------------------------ områder: ruter man kan gå mellom har samme tall
int Bygd::Omraade(int r) const
{
	if (sperret[r]) return -1;
	if (omrFeil)
	{
		omrFeil = false; if (omr.size() != size_t(B) * H) omr.assign(size_t(B) * H, -1); else HverRute([&](int r) { omr[r] = -1; }); omrFar.clear(); std::vector<int> ko;
		HverRute([&](int s)
		{
			if (sperret[s] || omr[s] >= 0) return;
			const int nr = int(omrFar.size()); omrFar.push_back(nr); omr[s] = nr; ko.assign(1, s);
			while (!ko.empty())
			{
				const int q = ko.back(), x = q % B, y = q / B; ko.pop_back();
				const auto til = [&](int k) { if (!sperret[k] && omr[k] < 0) { omr[k] = nr; ko.push_back(k); } };
				if (x > 0) til(q - 1);
				if (x + 1 < B) til(q + 1);
				if (y > 0) til(q - B);
				if (y + 1 < H) til(q + B);
			}
		});
	}
	int n = omr[r]; while (omrFar[n] != n) n = omrFar[n] = omrFar[omrFar[n]];
	return n;
}

// En rute er blitt fri, for eksempel der et tre sto: naboene hører nå sammen
void Bygd::Aapnet(int r)
{
	if (omrFeil) return;
	const int nr = int(omrFar.size()), x = r % B, y = r / B; omrFar.push_back(nr); omr[r] = nr;
	for (int i = 0; i < 4; ++i) { const int a = x + DX[i], b = y + DY[i]; if (a < 0 || b < 0 || a >= B || b >= H) continue; const int n = Omraade(b * B + a); if (n >= 0) omrFar[n] = Omraade(r); }
}

// Noe stenger rutene under seg. Kan man fortsatt gå rundt det, er områdene som før. Ellers må de regnes ut på nytt neste gang noen spør
void Bygd::Stengt(const Ting& t)
{
	if (omrFeil) return;
	std::vector<bool> ring; const auto legg = [&](int x, int y) { ring.push_back(Fri(x, y)); };
	for (int x = t.x - 1; x <= t.x + t.b; ++x) legg(x, t.y - 1);
	for (int y = t.y; y < t.y + t.h; ++y) legg(t.x + t.b, y);
	for (int x = t.x + t.b; x >= t.x - 1; --x) legg(x, t.y + t.h);
	for (int y = t.y + t.h - 1; y >= t.y; --y) legg(t.x - 1, y);
	int biter = 0; for (size_t i = 0; i < ring.size(); ++i) biter += ring[i] && !ring[(i + 1) % ring.size()];
	if (biter > 1) omrFeil = true; else for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) omr[y * B + x] = -1;
}

// ------------------------------------------------ avstander
// Alle skritt koster 5 eller 7, så rutene kan ligge i åtte bunker etter avstand i stedet for i en sortert kø
void Bygd::Vandre(const Folk& f)
{
	const int s = f.ty * B + f.tx; if (s == vandretFra) return; // ingenting er flyttet siden sist
	for (const int r : rort) avst[r] = UENDELIG;
	rort.clear(); for (auto& k : koe) k.clear();
	avst[s] = 0; vandretFra = s; rort.push_back(s); koe[0].push_back(s); iKoe = 1; ferdig = -1;
}

// Går én avstand lenger ut. Etterpå er alle avstander til og med ferdig endelige, og siste er rutene som ble det nå
void Bygd::Utover() const
{
	const int d = ++ferdig; auto& na = koe[d & 7]; iKoe -= int(na.size()); siste.clear();
	for (const int r : na) // de nye havner alltid i en annen bunke
	{
		if (avst[r] != d) continue; // kom hit kortere en annen vei
		siste.push_back(r); const int x = r % B, y = r / B; const bool v = x > 0, h = x + 1 < B, o = y > 0, n = y + 1 < H;
		const auto til = [&](int k, int pris) { if (d + pris < avst[k]) { if (avst[k] == UENDELIG) rort.push_back(k); avst[k] = d + pris; koe[(d + pris) & 7].push_back(k); ++iKoe; } };
		const bool fv = v && !sperret[r - 1], fh = h && !sperret[r + 1], fo = o && !sperret[r - B], fn = n && !sperret[r + B];
		if (fh) til(r + 1, 5);
		if (fv) til(r - 1, 5);
		if (fn) til(r + B, 5);
		if (fo) til(r - B, 5);
		// ikke snik gjennom hjørner
		if (fh && fn && !sperret[r + B + 1]) til(r + B + 1, 7);
		if (fh && fo && !sperret[r - B + 1]) til(r - B + 1, 7);
		if (fv && fn && !sperret[r + B - 1]) til(r + B - 1, 7);
		if (fv && fo && !sperret[r - B - 1]) til(r - B - 1, 7);
	}
	na.clear();
}

bool Bygd::KanNaa(int r) const
{
	if (r == vandretFra) return true;
	if (sperret[r]) return false;
	const int her = Omraade(vandretFra); return her < 0 || her == Omraade(r); // står man på en sperret rute, må det letes
}

int Bygd::Avstand(int r) const { if (!KanNaa(r)) return UENDELIG; while (iKoe && avst[r] > ferdig) Utover(); return avst[r]; }

template <class F> static void Ved(const Ting& t, int B, int H, F prov)
{
	const auto p = [&](int x, int y) { if (x >= 0 && y >= 0 && x < B && y < H) prov(y * B + x); };
	if (t.slag == Slag::Aaker || t.slag == Slag::Haug || t.slag == Slag::Lager) { for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) p(x, y); return; }
	if (t.slag == Slag::Sted) { for (int x = t.x; x < t.x + t.b; ++x) p(x, t.y + t.h); return; } // bare foran, så ingen blir borte bak et skip
	for (int x = t.x; x < t.x + t.b; ++x) { p(x, t.y - 1); p(x, t.y + t.h); }
	for (int y = t.y; y < t.y + t.h; ++y) { p(t.x - 1, y); p(t.x + t.b, y); }
}

bool Bygd::KanNaa(const Ting& t) const { bool kan = false; Ved(t, B, H, [&](int r) { kan = kan || KanNaa(r); }); return kan; }

int Bygd::Naa(const Ting& t) const
{
	if (!KanNaa(t)) return -1;
	for (;; Utover())
	{
		int best = -1, d = UENDELIG; Ved(t, B, H, [&](int r) { if (avst[r] < d) { d = avst[r]; best = r; } });
		if (d <= ferdig || !iKoe) return best;
	}
}

bool Bygd::Bane(Folk& f, int rute)
{
	Vandre(f); f.bane.clear(); if (rute < 0 || Avstand(rute) >= UENDELIG) return false;
	// følg avstandene tilbake til start. Er flere like korte, velges den nærmeste start, og så den første på kartet
	for (int r = rute; avst[r];)
	{
		f.bane.push_back(r); const int x = r % B, y = r / B; int best = -1;
		for (int i = 0; i < 8; ++i)
		{
			const int a = x + DX[i], b = y + DY[i]; if (a < 0 || b < 0 || a >= B || b >= H) continue;
			const int k = b * B + a; if (avst[k] + (i > 3 ? 7 : 5) != avst[r] || (i > 3 && (!Fri(a, y) || !Fri(x, b)))) continue;
			if (best < 0 || avst[k] < avst[best] || (avst[k] == avst[best] && k < best)) best = k;
		}
		r = best;
	}
	return true;
}

int Bygd::NaermesteFri(int x, int y, bool utenTing) const { return Naermest(x, y, [&](int r) { return !sperret[r] && (!utenTing || !oppslag[r]); }); }
}
