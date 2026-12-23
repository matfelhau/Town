#include "Klang.h"

#include "Bygd.h"

#include <algorithm>
#include <cmath>

namespace klang
{
namespace
{
constexpr double RUNDT = 6.283185307179586;
constexpr float RUNDTF = 6.2831853f;

float Hz(int midi) { return 440.0f * std::pow(2.0f, float(midi - 69) / 12.0f); }
float Klem(float x, float a, float b) { return std::min(b, std::max(a, x)); }

/** Et lerret for én kort lyd. Lagene legges oppå hverandre. */
struct Lerret
{
	std::vector<float> d; Tilfeldig r;
	Lerret(float sekunder, uint32_t fro) : d(size_t(sekunder * float(TAKT)), 0.0f), r(fro * 2654435761u + 77u) {}

	/** En tone som dør ut. glid er tonen helt i starten i forhold til hz, og gir slaget i en tromme eller tre som treffes. */
	void Klokke(float start, float hz, float fall, float styrke, float glid = 1.0f, float glidtid = 0.012f, float inn = 0.0008f)
	{
		double fase = 0.0; const size_t s = size_t(start * float(TAKT));
		for (size_t n = s; n < d.size(); ++n)
		{
			const float t = float(n - s) / float(TAKT), e = std::exp(-t / fall);
			if (e < 0.0005f) break;
			fase += double(hz * (1.0f + (glid - 1.0f) * std::exp(-t / glidtid))) / TAKT;
			d[n] += float(std::sin(fase * RUNDT)) * e * styrke * std::min(1.0f, t / inn);
		}
	}
	/** Støy gjennom et filter som glir fra ett sted til et annet. bred: 0,1 er en tydelig tone, 1 er et mykt sus. */
	void Sus(float start, float lengde, float fra, float til, float bred, float styrke, float inn, float fall)
	{
		float lav = 0.0f, baand = 0.0f; const size_t s = size_t(start * float(TAKT)), antall = size_t(lengde * float(TAKT));
		for (size_t n = 0; n < antall && s + n < d.size(); ++n)
		{
			const float t = float(n) / float(TAKT), del = float(n) / float(antall);
			const float f = 2.0f * std::sin(RUNDTF * 0.5f * std::min(7000.0f, fra * std::pow(til / fra, del)) / float(TAKT));
			lav += f * baand; const float hoy = r.Stoy() - lav - bred * baand; baand += f * hoy;
			const float slutt = std::min(1.0f, (1.0f - del) * 12.0f);
			d[s + n] += baand * bred * styrke * std::min(1.0f, t / inn) * std::exp(-t / fall) * slutt;
		}
	}
	/** Strengen til en liten harpe, det samme instrumentet som i musikken. */
	void Streng(float start, int midi, float styrke, float fall = 0.35f)
	{
		const float h = Hz(midi);
		Klokke(start, h, fall, styrke, 1.0f, 0.01f, 0.002f); Klokke(start, h * 2.0f, fall * 0.5f, styrke * 0.32f, 1.0f, 0.01f, 0.002f); Klokke(start, h * 3.0f, fall * 0.25f, styrke * 0.14f, 1.0f, 0.01f, 0.002f);
	}
	std::vector<float> Ferdig(float topp)
	{
		// Hver lyd får en kjent topp, så styrken settes ett sted. Slutten tones ut, så det aldri knepper
		float hoyest = 0.0001f; for (const float v : d) hoyest = std::max(hoyest, std::abs(v));
		const size_t kant = std::min<size_t>(d.size(), size_t(TAKT) / 200);
		for (size_t n = 0; n < d.size(); ++n) { d[n] *= topp / hoyest; if (n + kant >= d.size()) d[n] *= float(d.size() - 1 - n) / float(kant); }
		return d;
	}
};
}

// ------------------------------------------------ korte lyder
int Utgaver(Effekt e)
{
	switch (e)
	{
	case Effekt::Hogg: case Effekt::Hakke: case Effekt::Hamre: case Effekt::Plask: case Effekt::Grav: case Effekt::Fottrinn: return 5;
	case Effekt::Spis: case Effekt::Slipp: return 4;
	case Effekt::Knak: case Effekt::Trefall: return 3;
	case Effekt::Plukk: return PLUKKTRINN;
	default: return 1;
	}
}

std::vector<float> Lydeffekt(Effekt e, int utgave)
{
	Tilfeldig v(uint32_t(int(e) * 101 + utgave * 7919 + 13)); for (int i = 0; i < 4; ++i) v.Null1();
	const uint32_t fro = uint32_t(int(e) * 31 + utgave + 1);
	const float p = Utgaver(e) > 1 ? v.Mellom(0.92f, 1.09f) : 1.0f; // litt lysere eller mørkere hver gang
	switch (e)
	{
	case Effekt::Klikk: { Lerret l(0.09f, fro); l.Klokke(0, 1150, 0.012f, 1.0f, 1.3f); l.Klokke(0, 2300, 0.006f, 0.35f); l.Klokke(0, 420, 0.018f, 0.5f); return l.Ferdig(0.30f); }
	case Effekt::Loft: { Lerret l(0.16f, fro); l.Sus(0, 0.12f, 900, 2600, 0.7f, 0.6f, 0.03f, 0.06f); l.Klokke(0.01f, 392, 0.045f, 0.6f, 0.75f, 0.03f, 0.004f); return l.Ferdig(0.26f); }
	case Effekt::Slipp: { Lerret l(0.20f, fro); l.Klokke(0, 150 * p, 0.045f, 1.0f, 1.7f); l.Sus(0, 0.10f, 1300 * p, 500, 0.8f, 0.6f, 0.002f, 0.025f); return l.Ferdig(0.38f); }
	case Effekt::Kort: { Lerret l(0.45f, fro); l.Klokke(0, 170, 0.05f, 0.8f, 1.6f); l.Sus(0, 0.08f, 2400, 900, 0.8f, 0.5f, 0.001f, 0.02f); l.Streng(0.05f, 74, 0.45f, 0.13f); l.Streng(0.11f, 79, 0.5f, 0.16f); return l.Ferdig(0.42f); }
	case Effekt::Feil: { Lerret l(0.34f, fro); l.Klokke(0, 208, 0.055f, 0.9f, 1.15f); l.Klokke(0, 416, 0.03f, 0.3f); l.Klokke(0.12f, 165, 0.075f, 1.0f, 1.15f); l.Klokke(0.12f, 330, 0.04f, 0.3f); return l.Ferdig(0.40f); }

	case Effekt::Hogg: // øks i tre: kort klask, hul stamme og flis som ryker
	{ Lerret l(0.34f, fro); l.Sus(0, 0.05f, 3800 * p, 1500, 0.9f, 1.3f, 0.0005f, 0.010f); l.Klokke(0, 205 * p, 0.050f, 0.9f, 1.8f, 0.008f); l.Klokke(0, 512 * p, 0.032f, 0.55f, 1.2f); l.Klokke(0, 893 * p, 0.018f, 0.32f);
		for (int i = 0; i < 4; ++i) l.Sus(v.Mellom(0.04f, 0.15f), 0.02f, v.Mellom(1800, 4200), 1500, 0.5f, v.Mellom(0.10f, 0.28f), 0.001f, 0.006f);
		return l.Ferdig(0.55f); }
	case Effekt::Hakke: // jern mot stein: et klart pling som ikke går opp i noen skala, og grus etterpå
	{ Lerret l(0.42f, fro); l.Sus(0, 0.04f, 5200, 2600, 0.9f, 1.0f, 0.0004f, 0.007f); l.Klokke(0, 1890 * p, 0.055f, 0.42f); l.Klokke(0, 3110 * p, 0.035f, 0.26f); l.Klokke(0, 4470 * p, 0.022f, 0.15f); l.Klokke(0, 240 * p, 0.030f, 0.6f, 1.6f);
		for (int i = 0; i < 6; ++i) l.Sus(v.Mellom(0.05f, 0.27f), 0.025f, v.Mellom(1400, 3400), 1100, 0.45f, v.Mellom(0.08f, 0.24f), 0.001f, 0.007f);
		return l.Ferdig(0.42f); }
	case Effekt::Hamre: // hammer på planke: tørrere og lysere enn øksa
	{ Lerret l(0.24f, fro); l.Sus(0, 0.03f, 4600, 2500, 0.9f, 0.7f, 0.0004f, 0.005f); l.Klokke(0, 338 * p, 0.034f, 0.9f, 1.4f, 0.006f); l.Klokke(0, 742 * p, 0.024f, 0.55f); l.Klokke(0, 1376 * p, 0.012f, 0.35f); return l.Ferdig(0.42f); }
	case Effekt::Plask: // noe lite i vannet, med bobler som stiger
	{ Lerret l(0.60f, fro); l.Sus(0, 0.32f, 900 * p, 2600, 0.8f, 0.55f, 0.008f, 0.07f); l.Klokke(0.01f, 300 * p, 0.045f, 0.7f, 0.55f, 0.03f, 0.004f);
		for (int i = 0; i < 5; ++i) { const float h = v.Mellom(520, 1250); l.Klokke(0.06f + 0.075f * float(i) + v.Mellom(0, 0.04f), h, 0.022f, v.Mellom(0.12f, 0.34f), 0.6f, 0.02f, 0.003f); }
		return l.Ferdig(0.40f); }
	case Effekt::Grav: // spade i jord: et dempet støt og løs jord
	{ Lerret l(0.42f, fro); l.Sus(0, 0.16f, 700 * p, 1700, 0.9f, 1.6f, 0.012f, 0.045f); l.Klokke(0, 105 * p, 0.035f, 0.22f, 1.6f);
		for (int i = 0; i < 9; ++i) l.Sus(v.Mellom(0.13f, 0.31f), 0.03f, v.Mellom(700, 2100), 600, 0.6f, v.Mellom(0.10f, 0.26f), 0.002f, 0.009f);
		return l.Ferdig(0.36f); }

	case Effekt::Knak: // fibrene gir etter, tettere og tettere til treet slipper
	{ Lerret l(1.25f, fro); float t = 0.0f, mellom = 0.15f; while (t < 0.95f) { const float s = 0.35f + 0.65f * t; l.Sus(t, 0.03f, v.Mellom(1400, 2800), 900, 0.5f, s, 0.0006f, 0.006f); l.Klokke(t, v.Mellom(230, 420) * p, 0.018f, s * 0.6f, 1.5f); t += mellom * v.Mellom(0.6f, 1.3f); mellom = std::max(0.022f, mellom * 0.86f); }
		l.Sus(0.35f, 0.88f, 700, 3000, 0.9f, 0.55f, 0.55f, 1.5f);
		return l.Ferdig(0.46f); }
	case Effekt::Trefall: // tungt støt og løv som legger seg
	{ Lerret l(1.20f, fro); l.Klokke(0, 58 * p, 0.16f, 1.0f, 1.9f, 0.03f); l.Klokke(0, 121 * p, 0.07f, 0.6f, 1.5f); l.Sus(0, 0.20f, 900, 250, 0.9f, 1.1f, 0.002f, 0.05f); l.Sus(0.01f, 1.1f, 3400, 1500, 1.0f, 1.3f, 0.02f, 0.30f);
		for (int i = 0; i < 8; ++i) l.Sus(v.Mellom(0.06f, 0.5f), 0.02f, v.Mellom(1700, 3600), 1400, 0.4f, v.Mellom(0.12f, 0.4f), 0.001f, 0.006f);
		return l.Ferdig(0.68f); }

	case Effekt::Plukk: // femtoneskalaen fra d, så trinnene passer til begge melodiene
	{ constexpr int skala[5] = {74, 76, 79, 81, 83}; const int m = skala[utgave % 5] + 12 * (utgave / 5); Lerret l(0.30f, fro); l.Streng(0, m, 0.8f, 0.08f); l.Klokke(0, Hz(m) * 0.5f, 0.03f, 0.4f, 1.3f); return l.Ferdig(0.30f); }
	case Effekt::Spis: // en bit av noe sprøtt
	{ Lerret l(0.20f, fro); for (int i = 0; i < 5; ++i) l.Sus(v.Mellom(0, 0.09f), 0.03f, v.Mellom(1100, 2900) * p, 900, 0.5f, v.Mellom(0.4f, 1.0f), 0.001f, 0.010f); l.Klokke(0, 190 * p, 0.025f, 0.35f); return l.Ferdig(0.24f); }
	case Effekt::Fottrinn: // gress og løv under skoen
	{ Lerret l(0.14f, fro); l.Sus(0, 0.12f, 850 * p, 1500, 0.9f, 0.8f, 0.012f, 0.024f); l.Klokke(0, 88 * p, 0.020f, 0.08f, 1.3f); return l.Ferdig(0.16f); }

	case Effekt::Maal: { Lerret l(1.30f, fro); const int n[4] = {67, 71, 74, 79}; for (int i = 0; i < 4; ++i) l.Streng(0.085f * float(i), n[i], 0.7f, 0.30f); l.Streng(0.34f, 83, 0.35f, 0.35f); return l.Ferdig(0.46f); }
	case Effekt::Ferdig: // tre slag til, og så et lite fanfareløp
	{ Lerret l(1.80f, fro); for (int i = 0; i < 2; ++i) { l.Klokke(0.13f * float(i), 338, 0.035f, 0.7f, 1.4f, 0.006f); l.Klokke(0.13f * float(i), 742, 0.024f, 0.4f); }
		const int n[5] = {62, 67, 71, 74, 79}; for (int i = 0; i < 5; ++i) l.Streng(0.28f + 0.09f * float(i), n[i], 0.6f, 0.40f); l.Streng(0.82f, 67, 0.45f, 0.5f); l.Streng(0.82f, 83, 0.55f, 0.5f);
		return l.Ferdig(0.52f); }
	case Effekt::NyDag: { Lerret l(2.40f, fro); const int n[6] = {67, 74, 71, 76, 74, 79}; for (int i = 0; i < 6; ++i) l.Streng(0.17f * float(i), n[i], 0.45f + 0.05f * float(i), 0.55f); l.Streng(0, 55, 0.5f, 0.9f); return l.Ferdig(0.44f); }
	case Effekt::Kveld: { Lerret l(2.60f, fro); const int n[4] = {76, 71, 67, 64}; for (int i = 0; i < 4; ++i) l.Streng(0.30f * float(i), n[i], 0.6f, 0.70f); l.Streng(0.90f, 52, 0.5f, 0.9f); return l.Ferdig(0.38f); }
	case Effekt::Velkommen: { Lerret l(1.70f, fro); const int n[5] = {74, 74, 79, 78, 83}; const float t[5] = {0, 0.12f, 0.24f, 0.42f, 0.54f}; for (int i = 0; i < 5; ++i) l.Streng(t[i], n[i], 0.6f, 0.32f); l.Streng(0.24f, 67, 0.5f, 0.5f); l.Streng(0.54f, 59, 0.45f, 0.6f); return l.Ferdig(0.46f); }
	default: return {};
	}
}

// ------------------------------------------------ musikken
// Begge melodiene går i tretakt, og er skrevet for dette spillet. Tallene er åttedeler, 0 er å la forrige tone klinge.
namespace
{
struct Akkord { int bass, a, b, c; };
constexpr Akkord G{43, 59, 62, 67}, Em{40, 59, 64, 67}, C{36, 60, 64, 67}, D{38, 57, 62, 66}, Bm{47, 59, 62, 66}, Am{45, 57, 60, 64}, B7{47, 57, 63, 66};
constexpr int DAGTAKTER = 32, NATTAKTER = 16, STEG = 6;

constexpr int Dagmelodi[24][STEG] = {
	{71, 0, 0, 72, 74, 0}, {76, 0, 0, 74, 71, 0}, {72, 0, 0, 74, 76, 0}, {74, 0, 0, 0, 69, 0}, {71, 0, 0, 72, 74, 0}, {79, 0, 0, 78, 76, 0}, {74, 0, 72, 0, 69, 0}, {67, 0, 0, 0, 0, 0},
	{71, 0, 0, 72, 74, 0}, {76, 0, 0, 74, 71, 0}, {72, 0, 0, 74, 76, 0}, {74, 0, 76, 0, 78, 0}, {79, 0, 0, 78, 76, 0}, {76, 0, 74, 0, 71, 0}, {72, 0, 71, 0, 69, 0}, {67, 0, 0, 0, 0, 0},
	{76, 0, 0, 78, 79, 0}, {78, 0, 0, 74, 71, 0}, {76, 0, 0, 74, 72, 0}, {74, 0, 0, 0, 71, 0}, {72, 0, 0, 71, 69, 0}, {71, 0, 0, 69, 67, 0}, {64, 0, 67, 0, 72, 0}, {69, 0, 0, 0, 0, 0}};
constexpr Akkord Dagakkord[24] = {G, Em, C, D, G, Em, D, G, G, Em, C, D, G, Em, D, G, Em, Bm, C, G, Am, Em, C, D};
constexpr int Dagform[4] = {0, 8, 16, 8}; // A, A med ny slutt, B, og A igjen

constexpr int Nattmelodi[NATTAKTER][STEG] = {
	{71, 0, 0, 0, 67, 0}, {64, 0, 0, 0, 67, 0}, {71, 0, 0, 69, 67, 0}, {66, 0, 0, 0, 0, 0}, {71, 0, 0, 0, 76, 0}, {72, 0, 0, 0, 67, 0}, {69, 0, 0, 72, 71, 0}, {66, 0, 0, 0, 0, 0},
	{72, 0, 0, 71, 69, 0}, {71, 0, 0, 0, 67, 0}, {67, 0, 0, 69, 71, 0}, {74, 0, 0, 0, 0, 0}, {72, 0, 71, 0, 69, 0}, {67, 0, 0, 0, 64, 0}, {66, 0, 0, 0, 63, 0}, {64, 0, 0, 0, 0, 0}};
constexpr Akkord Nattakkord[NATTAKTER] = {Em, C, G, D, Em, C, Am, B7, Am, Em, C, G, Am, Em, B7, Em};
constexpr int Steglengde[2] = {TAKT * 60 / (92 * 2), TAKT * 60 / (66 * 2)}; // 92 slag i minuttet om dagen, 66 om natten
constexpr int EKKO = 14700; // en tredjedels sekund
}

Lydbilde::Lydbilde(uint32_t fro) : r(fro * 747796405u + 3u), ekkoV(EKKO, 0.0f), ekkoH(EKKO, 0.0f)
{
	pause = TAKT * 2; ugleVent = TAKT * 6;
	for (int i = 0; i < 3; ++i) fuglVent[i] = int(float(TAKT) * r.Mellom(0.5f, 5.0f));
}

void Lydbilde::Sett(const Omgivelser& o, float nyNatur, float nyMusikk, bool nattmusikk)
{
	maal = o; maalNatur = Klem(nyNatur, 0.0f, 1.0f); maalMusikk = Klem(nyMusikk, 0.0f, 1.0f); maalNatt = nattmusikk;
}

// klang: 0 er harpestreng, 1 er fløyte, 2 er spilledåse, 3 er bass
void Lydbilde::Slaa(int midi, float styrke, float sekunder, int klang, float side)
{
	Tone* valgt = &toner[0];
	for (Tone& t : toner) if (t.styrke < valgt->styrke) valgt = &t; // den svakeste gir plass
	*valgt = Tone(); valgt->skritt = double(Hz(midi)) / TAKT; valgt->styrke = styrke; valgt->klang = klang; valgt->side = side;
	valgt->lengde = sekunder * float(TAKT); valgt->fall = klang == 1 ? 1.0f : std::exp(-1.0f / valgt->lengde); valgt->inn = klang == 1 ? 2600.0f : klang == 3 ? 260.0f : 70.0f;
}

void Lydbilde::Steget()
{
	const int takt = steg / STEG, s = steg % STEG; const float roing = r.Mellom(0.88f, 1.0f); // ikke helt likt hver gang, som et menneske
	if (natt)
	{
		const Akkord& a = Nattakkord[takt]; const int m = Nattmelodi[takt][s];
		if (m) Slaa(m + 12, 0.20f * roing, 0.75f, 2, 0.12f);
		if (s == 0) Slaa(a.bass + 12, 0.17f, 1.0f, 3, 0.0f);
		if (s == 2) Slaa(a.a, 0.075f * roing, 0.8f, 0, -0.35f);
		if (s == 3 && takt >= 8) Slaa(a.b, 0.06f * roing, 0.8f, 0, 0.3f);
		if (s == 4) Slaa(a.c, 0.07f * roing, 0.8f, 0, -0.2f);
	}
	else
	{
		const int del = takt / 8, plass = Dagform[del] + takt % 8; const Akkord& a = Dagakkord[plass]; const int m = Dagmelodi[plass][s];
		if (m)
		{
			int lengde = 1; while (s + lengde < STEG && !Dagmelodi[plass][s + lengde]) ++lengde;
			const float sek = float(lengde * Steglengde[0]) / float(TAKT);
			if (del != 2) Slaa(m, 0.20f * roing, 0.42f, 0, 0.1f);
			if (del >= 1) Slaa(del == 2 ? m : m + 12, del == 2 ? 0.115f : 0.040f, sek * 0.94f, 1, del == 2 ? 0.15f : 0.4f); // fløyta svarer, og leder den midterste delen
		}
		if (s == 0) Slaa(a.bass + (a.bass < 40 ? 12 : 0), 0.21f, 0.55f, 3, 0.0f);
		if (s == 2 || s == 4) { Slaa(a.a, 0.065f * roing, 0.28f, 0, -0.35f); Slaa(a.b, 0.060f * roing, 0.28f, 0, -0.25f); if (s == 4) Slaa(a.c, 0.055f, 0.28f, 0, -0.3f); }
		if (del >= 2 && s % 2 == 1) Slaa(s == 3 ? a.c : a.b, 0.032f * roing, 0.22f, 0, 0.45f);
	}
	++steg;
	if (steg >= STEG * (natt ? NATTAKTER : DAGTAKTER)) { steg = 0; pause = int(float(TAKT) * (natt ? r.Mellom(6.0f, 10.0f) : r.Mellom(18.0f, 32.0f))); } // la skogen høres litt
}

void Lydbilde::Musikken(float& v, float& h)
{
	// Skifter døgnet, tones melodien ut, og den andre begynner etter et pust
	if (natt != maalNatt) { toning -= 1.0f / (2.5f * float(TAKT)); if (toning <= 0.0f || pause > 0) { natt = maalNatt; toning = 1.0f; steg = 0; prove = 0; pause = TAKT * 3 / 2; for (Tone& t : toner) t.styrke = 0.0f; } }
	else toning = std::min(1.0f, toning + 1.0f / float(TAKT));
	if (pause > 0) { --pause; prove = 0; }
	else { if (prove == 0) Steget(); prove = (prove + 1) % Steglengde[natt ? 1 : 0]; }

	float sv = 0.0f, sh = 0.0f;
	for (Tone& t : toner)
	{
		if (t.styrke < 0.0004f) { t.styrke = 0.0f; continue; }
		t.alder += 1.0f; t.fase += t.skritt; if (t.fase >= 1.0) t.fase -= 1.0;
		const float f = float(t.fase) * RUNDTF; float x = 0.0f, e = std::min(1.0f, t.alder / t.inn);
		if (t.klang == 1)
		{
			// fløyte: myk inn, litt vibrato og luft, og ut igjen når tonen er over
			const float ut1 = (t.lengde - t.alder) / 3200.0f; if (ut1 <= 0.0f) { t.styrke = 0.0f; continue; }
			t.fase += t.skritt * 0.0035 * std::sin(double(t.alder) / TAKT * 5.2 * RUNDT) * std::min(1.0, double(t.alder) / 14000.0);
			e *= std::min(1.0f, ut1); x = std::sin(f) + 0.22f * std::sin(2.0f * f) + 0.07f * std::sin(3.0f * f) + 0.035f * r.Stoy();
		}
		else
		{
			t.styrke *= t.fall; const float lys = std::exp(-t.alder / (t.klang == 2 ? 2600.0f : 5200.0f));
			if (t.klang == 0) x = std::sin(f) + lys * (0.42f * std::sin(2.0f * f) + 0.24f * std::sin(3.0f * f) + 0.10f * std::sin(5.0f * f));
			else if (t.klang == 2) x = 0.85f * std::sin(f) + lys * 0.30f * std::sin(4.0f * f) + 0.12f * std::sin(2.0f * f);
			else x = std::sin(f) + 0.28f * lys * std::sin(2.0f * f);
		}
		x *= t.styrke * e; sv += x * (1.0f - std::max(0.0f, t.side)); sh += x * (1.0f + std::min(0.0f, t.side));
	}
	// et mykt ekko som krysser sidene, som mellom trærne
	const float ev = ekkoV[size_t(ekkoplass)], eh = ekkoH[size_t(ekkoplass)];
	ekkoMykV += (ev - ekkoMykV) * 0.22f; ekkoMykH += (eh - ekkoMykH) * 0.22f;
	ekkoV[size_t(ekkoplass)] = sv * 0.26f + ekkoMykH * 0.40f; ekkoH[size_t(ekkoplass)] = sh * 0.26f + ekkoMykV * 0.40f; ekkoplass = (ekkoplass + 1) % EKKO;
	v = (sv + ekkoMykV) * toning; h = (sh + ekkoMykH) * toning;
}

// ------------------------------------------------ naturen
void Lydbilde::Naturen(float& v, float& h)
{
	v = h = 0.0f; const float dag = 1.0f - naa.natt;
	// vind i løvet: mykt sus i to lag, og kast som kommer og går
	if (--kastIgjen <= 0) { kastMaal = r.Mellom(0.15f, 1.0f); kastIgjen = int(float(TAKT) * r.Mellom(2.0f, 6.0f)); }
	kast += (kastMaal - kast) * (1.0f / (1.8f * float(TAKT)));
	const float aapen = 0.025f + 0.055f * kast, sus = (0.25f + 0.75f * naa.skog) * (0.35f + 0.65f * kast) * (1.0f - 0.35f * naa.natt);
	vindV += (r.Stoy() - vindV) * aapen; vindH += (r.Stoy() - vindH) * aapen; vindV2 += (vindV - vindV2) * 0.006f; vindH2 += (vindH - vindH2) * 0.006f; // tar bort rumlingen
	v += (vindV - vindV2) * sus * 0.42f; h += (vindH - vindH2) * sus * 0.42f;

	// bekken: jevnt rislende, med bobler
	if (naa.vann > 0.002f)
	{
		bekkV += (r.Stoy() - bekkV) * 0.16f; bekkH += (r.Stoy() - bekkH) * 0.16f; bekkBunn += ((bekkV + bekkH) * 0.5f - bekkBunn) * 0.045f;
		v += (bekkV - bekkBunn) * naa.vann * 0.115f; h += (bekkH - bekkBunn) * naa.vann * 0.115f;
		if (boble < 0.01f && r.Null1() < 14.0f / float(TAKT)) { boble = r.Mellom(0.3f, 1.0f); bobleHz = r.Mellom(420.0f, 1150.0f); bobleSide = r.Mellom(-0.7f, 0.7f); bobleFase = 0.0; }
		if (boble >= 0.01f) { bobleFase += double(bobleHz) / TAKT; bobleHz *= 1.00009f; boble *= 0.9988f; const float b = float(std::sin(bobleFase * RUNDT)) * boble * naa.vann * 0.050f; v += b * (1.0f - bobleSide); h += b * (1.0f + bobleSide); }
	}
	// bålet: dyp glo, og knitring i små smell
	if (naa.baal > 0.002f)
	{
		glo += (r.Stoy() - glo) * 0.018f; glo2 += (glo - glo2) * 0.004f; const float g = (glo - glo2) * naa.baal * 0.55f; v += g; h += g;
		if (r.Null1() < 9.0f / float(TAKT))
			for (Knitter& k : knitter) if (k.styrke < 0.002f) { const float x = r.Null1(); k.styrke = 0.10f + 0.9f * x * x * x; k.fall = std::exp(-1.0f / (r.Mellom(0.0008f, 0.005f) * float(TAKT))); k.side = r.Mellom(-0.4f, 0.4f); k.a = r.Mellom(0.12f, 0.5f); break; }
		for (Knitter& k : knitter) if (k.styrke >= 0.002f) { k.styrke *= k.fall; k.b1 += (r.Stoy() - k.b1) * k.a; k.b2 += (k.b1 - k.b2) * 0.05f; const float x = (k.b1 - k.b2) * k.styrke * naa.baal * 0.42f; v += x * (1.0f - k.side); h += x * (1.0f + k.side); }
	}
	// fugler: hver har sin egen strofe, og de synger der det er skog
	for (int i = 0; i < 3; ++i)
	{
		Fugl& f = fugler[i];
		if (f.antall == 0)
		{
			if (--fuglVent[i] > 0) continue;
			fuglVent[i] = int(float(TAKT) * r.Mellom(3.0f, 11.0f));
			if (dag < 0.5f) continue;
			f = Fugl(); f.slag = int(r.Null1() * 4.0f); f.side = r.Mellom(-0.85f, 0.85f); f.avstand = r.Mellom(0.25f, 1.0f);
			f.antall = f.slag == 0 ? 4 + int(r.Null1() * 5.0f) : f.slag == 1 ? 2 : f.slag == 2 ? 9 + int(r.Null1() * 7.0f) : 3;
			f.hz = f.slag == 0 ? r.Mellom(3300.0f, 4200.0f) : f.slag == 1 ? r.Mellom(2500.0f, 3000.0f) : f.slag == 2 ? r.Mellom(4300.0f, 5200.0f) : r.Mellom(1900.0f, 2500.0f);
			f.lengde = f.slag == 1 ? 0.26f : f.slag == 2 ? 0.045f : f.slag == 3 ? 0.17f : 0.09f; f.pause = f.slag == 2 ? 0.022f : f.slag == 0 ? 0.075f : 0.10f;
		}
		f.t += 1.0f / float(TAKT);
		if (f.t < f.lengde)
		{
			const float d = f.t / f.lengde; float hz = f.hz;
			if (f.slag == 0) hz *= f.stavelse % 2 ? 0.80f + 0.05f * d : 1.0f - 0.10f * d;            // meis: to toner fram og tilbake
			else if (f.slag == 1) hz *= f.stavelse ? 0.84f : 1.0f;                                    // to lange fløyt, det siste lavere
			else if (f.slag == 2) hz *= 1.12f - 0.24f * d - 0.012f * float(f.stavelse);               // trille som synker
			else hz *= 1.0f + 0.22f * std::sin(d * 3.1f + float(f.stavelse)) + 0.10f * float(f.stavelse); // trost: myke buer oppover
			f.fase += double(hz) / TAKT; const float e = std::sin(d * RUNDTF * 0.5f);
			const float x = float(std::sin(f.fase * RUNDT)) * e * e * 0.050f * f.avstand * dag * (0.25f + 0.75f * naa.skog); v += x * (1.0f - f.side); h += x * (1.0f + f.side);
		}
		else if (f.t > f.lengde + f.pause) { f.t = 0.0f; if (++f.stavelse >= f.antall) f.antall = 0; }
	}
	if (naa.natt <= 0.01f) { ugleTid = -1.0f; return; }
	// gresshopper: to stykker på hver sin side, litt ute av takt
	for (int i = 0; i < 2; ++i)
	{
		const double runde = i ? 1.31 : 1.07; sirissTid[i] += 1.0 / TAKT; if (sirissTid[i] >= runde) sirissTid[i] -= runde;
		const float t = float(sirissTid[i]); if (t > 0.42f) continue;
		sirissFase[i] += (i ? 4350.0 : 3900.0) / TAKT; const float puls = std::max(0.0f, std::sin(t * RUNDTF * (i ? 21.0f : 17.0f))), e = std::sin(t / 0.42f * RUNDTF * 0.5f);
		const float x = float(std::sin(sirissFase[i] * RUNDT)) * puls * puls * e * 0.017f * naa.natt; v += x * (i ? 0.35f : 1.0f); h += x * (i ? 1.0f : 0.35f);
	}
	// en ugle langt borte
	if (ugleTid < 0.0f) { if (--ugleVent <= 0) { ugleTid = 0.0f; ugleFase = 0.0; ugleVent = int(float(TAKT) * r.Mellom(14.0f, 26.0f)); } }
	else
	{
		ugleTid += 1.0f / float(TAKT); constexpr float naar[4] = {0.0f, 0.95f, 1.22f, 1.50f}, varer[4] = {0.42f, 0.17f, 0.17f, 0.62f};
		for (int i = 0; i < 4; ++i) if (ugleTid >= naar[i] && ugleTid < naar[i] + varer[i])
		{ const float d = (ugleTid - naar[i]) / varer[i]; ugleFase += double(372.0f + 16.0f * std::sin(d * 3.14f)) / TAKT; const float x = float(std::sin(ugleFase * RUNDT)) * std::sin(d * RUNDTF * 0.5f) * 0.060f * naa.natt * naa.skog; v += x * 0.45f; h += x; }
		if (ugleTid > 2.4f) ugleTid = -1.0f;
	}
}

void Lydbilde::Fyll(float* ut, int antall)
{
	const float sakte = 1.0f / (0.9f * float(TAKT)), fort = 1.0f / (0.35f * float(TAKT));
	for (int n = 0; n < antall; ++n)
	{
		naa.skog += (maal.skog - naa.skog) * sakte; naa.vann += (maal.vann - naa.vann) * sakte; naa.baal += (maal.baal - naa.baal) * sakte; naa.natt += (maal.natt - naa.natt) * sakte;
		natur += (maalNatur - natur) * fort; musikk += (maalMusikk - musikk) * fort;
		float nv, nh, mv = 0.0f, mh = 0.0f; Naturen(nv, nh); if (maalMusikk > 0.0f || musikk > 0.001f) Musikken(mv, mh); // uten musikk venter melodien der den var
		const float v = nv * natur + mv * musikk, h = nh * natur + mh * musikk;
		ut[n * 2] = v / (1.0f + 0.35f * std::abs(v)); ut[n * 2 + 1] = h / (1.0f + 0.35f * std::abs(h)); // runder av toppene
	}
}

// ------------------------------------------------ hva som skjer i bygda
void Lytter::Se(const gard::Bygd& b, double kx, double ky)
{
	const auto naer = [](double avstand, double nok, double langt) { return Klem(float((langt - avstand) / (langt - nok)), 0.0f, 1.0f); };
	const double tid = 1e9; double baal = tid; int traerNaer = 0;
	for (const int id : b.Alle(gard::Slag::Baal)) { const auto& t = b.ting.at(id); baal = std::min(baal, std::hypot(t.x + t.b * 0.5 - kx, t.y + t.h * 0.5 - ky)); }
	for (int y = int(ky) - 12; y <= int(ky) + 12; ++y) for (int x = int(kx) - 12; x <= int(kx) + 12; ++x) if (std::hypot(x + 0.5 - kx, y + 0.5 - ky) < 11.0) if (const auto* t = b.Paa(x, y); t && t->slag == gard::Slag::Tre) ++traerNaer;
	double vann = 1e9;
	if (!b.vann.empty()) for (int y = std::max(0, int(ky) - 14); y <= std::min(b.H - 1, int(ky) + 14); ++y) for (int x = std::max(0, int(kx) - 14); x <= std::min(b.B - 1, int(kx) + 14); ++x)
		if (b.vann[size_t(y * b.B + x)]) vann = std::min(vann, std::hypot(x + 0.5 - kx, y + 0.5 - ky));
	rundt.baal = naer(baal, 1.0, 13.0); rundt.baal *= rundt.baal; rundt.vann = naer(vann, 1.0, 14.0); rundt.vann *= rundt.vann;
	rundt.skog = Klem(float(traerNaer) / 90.0f, 0.0f, 1.0f);
}

void Lytter::Folg(const gard::Bygd& b, double kx, double ky, double dt, double klokke, std::vector<Hendelse>& hendelser)
{
	using namespace gard;
	replikker.clear(); tid += dt; const bool ny = sistTikk < 0 || b.tikk < sistTikk; // ny skog eller lastet bygd: se deg rundt først, uten å lage lyd
	if (ny) { folk.clear(); varNatt = b.Natt(); nesteSe = 0.0; }
	const bool skritt = b.tikk != sistTikk; sistTikk = b.tikk;
	if (tid >= nesteSe || ny) { Se(b, kx, ky); nesteSe = tid + 0.25; }
	rundt.natt = Klem(float(b.tikk % DOGN - NATT + 120) / 120.0f, 0.0f, 1.0f); // mørkner litt før natten, og lysner straks dagen gryr
	if (!skritt) return; // pause: ingenting nytt har hendt

	const auto naer = [&](double x, double y) { return Klem(float(1.0 - std::hypot(x + 0.5 - kx, y + 0.5 - ky) / 20.0), 0.0f, 1.0f); };
	const long long tur = static_cast<long long>(klokke / TUR); const bool nettopp = klokke - double(tur) * TUR < 0.6; // den som begynner midt i sin tur, venter til neste
	for (const Folk& f : b.folk)
	{
		auto [i, nyFolk] = folk.try_emplace(f.id); Sett& s = i->second;
		if (nyFolk) { s.x = f.x; s.y = f.y; if (!ny) hendelser.push_back({Effekt::Velkommen, 0.9f}); }
		const float n = naer(f.x, f.y);
		if (f.x != s.x || f.y != s.y) { s.x = f.x; s.y = f.y; if (n > 0.45f) hendelser.push_back({Effekt::Fottrinn, (n - 0.45f) * 1.5f}); } // bare de som er nær
		const bool spiser = f.plan.gjor == Gjor::Spis && f.plan.begynt;
		if (spiser && (!s.spiser || tid >= s.neste)) { s.neste = tid + 0.42 + 0.03 * (f.id % 5); if (n > 0.0f) hendelser.push_back({Effekt::Spis, n}); }
		s.spiser = spiser;
		const bool prater = f.plan.gjor == Gjor::Ingenting && f.fritid == Fritid::Prat && f.steg == 0 && f.bane.empty() && (tur + (f.id < f.med ? 1 : 0)) % 2 == 0;
		if (prater && nettopp && s.tur != tur) { s.tur = tur; if (n > 0.35f) replikker.push_back({f.id, StemmeTil(f), Sliten(f), std::min(1.0f, (n - 0.35f) * 1.8f), uint32_t(f.id) * 7919u + uint32_t(tur)}); }
	}
	// Rundt bålet kan mange prate samtidig. Da høres bare de to nærmeste
	std::sort(replikker.begin(), replikker.end(), [](const Replikk& p, const Replikk& q) { return p.styrke != q.styrke ? p.styrke > q.styrke : p.folk < q.folk; });
	if (replikker.size() > 2) replikker.erase(replikker.begin() + 2, replikker.end());
	b.Endret(sett, [&](const Endring& e) { if (e.fra == int(Slag::Tre) && e.til == int(Slag::Spire) && !ny) if (const float n = naer(e.x, e.y); n > 0.0f) hendelser.push_back({Effekt::Knak, n}); });
	if (b.Natt() && !varNatt) hendelser.push_back({Effekt::Kveld, 0.8f});
	varNatt = b.Natt();
}
}
