#include "Klang.h"

#include "Bygd.h"
#include "Herjing.h"
#include "Kart.h"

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
	/** En tone som glir gjennom tre høyder, med overtoner. lys er hvor skarp den er. Til horn og ulehyl. */
	void Rop(float start, float lengde, float fra, float midt, float til, float lys, float styrke, float skjelv)
	{
		double fase = 0.0; const size_t s = size_t(start * float(TAKT)), antall = size_t(lengde * float(TAKT));
		for (size_t n = 0; n < antall && s + n < d.size(); ++n)
		{
			const float t = float(n) / float(TAKT), del = float(n) / float(antall); const float hz = del < 0.35f ? fra + (midt - fra) * std::sin(del / 0.35f * RUNDTF * 0.25f) : midt + (til - midt) * (del - 0.35f) * (del - 0.35f) / 0.4225f;
			fase += double(hz * (1.0f + skjelv * std::sin(t * RUNDTF * 5.4f))) / TAKT; const float f = float(fase - std::floor(fase)) * RUNDTF; float x = 0.0f, a = 1.0f;
			for (int k = 1; k < 8; ++k) { x += a * std::sin(f * float(k)); a *= lys; }
			d[s + n] += x * styrke * std::min(1.0f, t / 0.05f) * std::min(1.0f, (1.0f - del) * lengde / 0.18f);
		}
	}
	/** Strupen til et dyr: en hes tone gjennom et gap som åpner og lukker seg. gap er de to klangene i starten og på det mest åpne. skjelv er hvor fort og hvor mye styrken dirrer. */
	struct Gap { float a, b, a2, b2; }; struct Skjelv { float hz, mye; };
	void Strupe(float start, float lengde, float fra, float midt, float til, Gap gap, Skjelv skjelv, float hes, float styrke)
	{
		float lav[2] = {}, baand[2] = {}, myk = 0.0f; double fase = 0.0; const size_t s = size_t(start * float(TAKT)), antall = size_t(lengde * float(TAKT));
		for (size_t n = 0; n < antall && s + n < d.size(); ++n)
		{
			const float t = float(n) / float(TAKT), del = float(n) / float(antall), apen = std::sin(del * RUNDTF * 0.5f); const float hz = del < 0.4f ? fra + (midt - fra) * std::sin(del / 0.4f * RUNDTF * 0.25f) : midt + (til - midt) * (del - 0.4f) / 0.6f;
			fase += double(hz * (1.0f + 0.02f * std::sin(t * RUNDTF * skjelv.hz))) / TAKT; fase -= std::floor(fase); myk += (float(1.0 - 2.0 * fase) - myk) * 0.45f; const float kilde = myk * (1.0f - hes) + r.Stoy() * hes; float ut = 0.0f;
			for (int k = 0; k < 2; ++k) { const float f = 2.0f * std::sin(RUNDTF * 0.5f * std::min(6500.0f, k ? gap.b + (gap.b2 - gap.b) * apen : gap.a + (gap.a2 - gap.a) * apen) / float(TAKT)); lav[k] += f * baand[k]; baand[k] += f * (kilde - lav[k] - 0.22f * baand[k]); ut += baand[k] * 0.22f * (k ? 0.75f : 1.0f); }
			d[s + n] += (ut + 0.10f * myk) * styrke * (1.0f - skjelv.mye * (0.5f + 0.5f * std::sin(t * RUNDTF * skjelv.hz))) * std::min(1.0f, t / 0.015f) * std::min(1.0f, (1.0f - del) * lengde / std::min(0.12f, lengde * 0.4f));
		}
	}
	/** Kaster lyden tilbake noen ganger, som i en gruve eller mellom fjell. */
	void Ekko(float etter, float styrke) { const size_t n = size_t(etter * float(TAKT)); float myk = 0.0f; for (size_t i = n; i < d.size(); ++i) { myk += (d[i - n] - myk) * 0.35f; d[i] += myk * styrke; } }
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
	case Effekt::Hogg: case Effekt::Hakke: case Effekt::Hamre: case Effekt::Plask: case Effekt::Grav: case Effekt::Fottrinn: case Effekt::Skje: case Effekt::Vask: case Effekt::Ambolt: case Effekt::Gruvehakke: case Effekt::Klinge: case Effekt::Stoet: case Effekt::Hone: case Effekt::Hov: case Effekt::Krus: case Effekt::SkrittStein: case Effekt::SkrittPlanke: return 5;
	case Effekt::Spis: case Effekt::Slipp: case Effekt::Kurv: case Effekt::Ramme: case Effekt::Morter: case Effekt::Brostein: case Effekt::Gnag: return 4;
	case Effekt::Knak: case Effekt::Trefall: case Effekt::Planting: case Effekt::Blasebelg: case Effekt::Boette: case Effekt::Ulvehyl: case Effekt::Knurr: case Effekt::Klynk: case Effekt::Torden: case Effekt::Lam: case Effekt::Geit: case Effekt::Hund: case Effekt::Katt: case Effekt::Rotte: case Effekt::Gaas: case Effekt::Snork: case Effekt::Gjesp: case Effekt::Vinsj: case Effekt::Vogn: case Effekt::Murbrudd: case Effekt::Skaal: case Effekt::Benk: return 3;
	case Effekt::And: case Effekt::Frosk: case Effekt::Vinger: case Effekt::Rev: return 3;
	case Effekt::Sau: case Effekt::Kvitter: case Effekt::Skvulp: return 4;
	case Effekt::Ku: case Effekt::Hest: case Effekt::Lynnedslag: case Effekt::Doer: case Effekt::Jubel: case Effekt::Spedbarn: case Effekt::Handel: return 2;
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
	case Effekt::Feil: { Lerret l(0.34f, fro); l.Klokke(0, 208, 0.055f, 0.9f, 1.15f); l.Klokke(0, 416, 0.03f, 0.3f); l.Klokke(0.12f, 165, 0.075f, 1.0f, 1.15f); l.Klokke(0.12f, 330, 0.04f, 0.3f); return l.Ferdig(0.52f); }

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
		return l.Ferdig(0.50f); }

	case Effekt::Plukk: // femtoneskalaen fra d, så trinnene passer til begge melodiene
	{ constexpr int skala[5] = {74, 76, 79, 81, 83}; const int m = skala[utgave % 5] + 12 * (utgave / 5); Lerret l(0.30f, fro); l.Streng(0, m, 0.8f, 0.08f); l.Klokke(0, Hz(m) * 0.5f, 0.03f, 0.4f, 1.3f); return l.Ferdig(0.30f); }
	case Effekt::Spis: // en bit av noe sprøtt
	{ Lerret l(0.20f, fro); for (int i = 0; i < 5; ++i) l.Sus(v.Mellom(0, 0.09f), 0.03f, v.Mellom(1100, 2900) * p, 900, 0.5f, v.Mellom(0.4f, 1.0f), 0.001f, 0.010f); l.Klokke(0, 190 * p, 0.025f, 0.35f); return l.Ferdig(0.24f); }
	case Effekt::Fottrinn: // gress og løv under skoen
	{ Lerret l(0.14f, fro); l.Sus(0, 0.12f, 850 * p, 1500, 0.9f, 0.8f, 0.012f, 0.024f); l.Klokke(0, 88 * p, 0.020f, 0.08f, 1.3f); return l.Ferdig(0.18f); }

	case Effekt::Maal: { Lerret l(1.30f, fro); const int n[4] = {67, 71, 74, 79}; for (int i = 0; i < 4; ++i) l.Streng(0.085f * float(i), n[i], 0.7f, 0.30f); l.Streng(0.34f, 83, 0.35f, 0.35f); return l.Ferdig(0.46f); }
	case Effekt::Ferdig: // tre slag til, og så et lite fanfareløp
	{ Lerret l(1.80f, fro); for (int i = 0; i < 2; ++i) { l.Klokke(0.13f * float(i), 338, 0.035f, 0.7f, 1.4f, 0.006f); l.Klokke(0.13f * float(i), 742, 0.024f, 0.4f); }
		const int n[5] = {62, 67, 71, 74, 79}; for (int i = 0; i < 5; ++i) l.Streng(0.28f + 0.09f * float(i), n[i], 0.6f, 0.40f); l.Streng(0.82f, 67, 0.45f, 0.5f); l.Streng(0.82f, 83, 0.55f, 0.5f);
		return l.Ferdig(0.52f); }
	case Effekt::NyDag: { Lerret l(2.40f, fro); const int n[6] = {67, 74, 71, 76, 74, 79}; for (int i = 0; i < 6; ++i) l.Streng(0.17f * float(i), n[i], 0.45f + 0.05f * float(i), 0.55f); l.Streng(0, 55, 0.5f, 0.9f); return l.Ferdig(0.44f); }
	case Effekt::Kveld: { Lerret l(2.60f, fro); const int n[4] = {76, 71, 67, 64}; for (int i = 0; i < 4; ++i) l.Streng(0.30f * float(i), n[i], 0.6f, 0.70f); l.Streng(0.90f, 52, 0.5f, 0.9f); return l.Ferdig(0.38f); }
	case Effekt::Velkommen: { Lerret l(1.70f, fro); const int n[5] = {74, 74, 79, 78, 83}; const float t[5] = {0, 0.12f, 0.24f, 0.42f, 0.54f}; for (int i = 0; i < 5; ++i) l.Streng(t[i], n[i], 0.6f, 0.32f); l.Streng(0.24f, 67, 0.5f, 0.5f); l.Streng(0.54f, 59, 0.45f, 0.6f); return l.Ferdig(0.46f); }

	case Effekt::Kurv: // bær plukkes av en kvist og faller i kurven
	{ Lerret l(0.42f, fro); l.Sus(0, 0.16f, 2600 * p, 4200, 0.8f, 0.7f, 0.03f, 0.05f); for (int i = 0; i < 4; ++i) { const float t = 0.12f + 0.055f * float(i) + v.Mellom(0, 0.03f); l.Klokke(t, v.Mellom(260, 420), 0.014f, v.Mellom(0.25f, 0.5f), 1.3f); l.Sus(t, 0.02f, 1500, 900, 0.6f, 0.2f, 0.001f, 0.006f); } return l.Ferdig(0.26f); }
	case Effekt::Planting: // et stikk i jorden, og to klapp rundt planten
	{ Lerret l(0.75f, fro); l.Sus(0, 0.14f, 800 * p, 1800, 0.9f, 1.4f, 0.010f, 0.04f); for (float t : {0.34f, 0.52f}) { l.Klokke(t, 118 * p, 0.030f, 0.5f, 1.4f); l.Sus(t, 0.07f, 900, 500, 0.8f, 0.9f, 0.002f, 0.02f); } return l.Ferdig(0.34f); }
	case Effekt::Gruvehakke: // hakka langt nede, med ekko fra veggene
	{ Lerret l(1.10f, fro); l.Sus(0, 0.04f, 4200, 2000, 0.9f, 0.8f, 0.0004f, 0.007f); l.Klokke(0, 1480 * p, 0.060f, 0.42f); l.Klokke(0, 2570 * p, 0.035f, 0.24f); l.Klokke(0, 170 * p, 0.045f, 0.7f, 1.6f); l.Ekko(0.137f, 0.62f);
		for (int i = 0; i < 3; ++i) l.Klokke(v.Mellom(0.4f, 0.8f), v.Mellom(1200, 2100), 0.03f, 0.08f, 0.7f, 0.02f, 0.002f);
		return l.Ferdig(0.40f); }
	case Effekt::Ambolt: // hammer på glødende jern: ringer lenge, og spretter én gang
	{ Lerret l(1.00f, fro); for (int i = 0; i < 2; ++i) { const float t = i ? 0.15f : 0.0f, h = i ? 0.28f : 1.0f; l.Sus(t, 0.03f, 6000, 3500, 0.9f, 0.5f * h, 0.0003f, 0.005f); l.Klokke(t, 1046 * p, 0.17f, 0.45f * h); l.Klokke(t, 2790 * p, 0.12f, 0.30f * h); l.Klokke(t, 4230 * p, 0.06f, 0.14f * h); l.Klokke(t, 310 * p, 0.025f, 0.5f * h, 1.4f); } return l.Ferdig(0.36f); }
	case Effekt::Blasebelg: // luft inn i essa, og gløden som svarer
	{ Lerret l(1.10f, fro); l.Sus(0, 0.70f, 420 * p, 950, 0.9f, 1.0f, 0.22f, 0.7f); l.Sus(0.25f, 0.80f, 180, 110, 0.9f, 1.0f, 0.2f, 0.5f); for (int i = 0; i < 6; ++i) l.Sus(v.Mellom(0.3f, 0.95f), 0.02f, v.Mellom(1800, 4000), 1500, 0.5f, v.Mellom(0.1f, 0.35f), 0.0006f, 0.005f); return l.Ferdig(0.28f); }

	case Effekt::Horn: // to lange støt: alle inn
	{ Lerret l(2.70f, fro); l.Rop(0, 0.95f, 150, 196, 194, 0.66f, 0.5f, 0.004f); l.Rop(1.05f, 1.35f, 196, 294, 288, 0.68f, 0.55f, 0.006f); l.Ekko(0.21f, 0.28f); return l.Ferdig(0.42f); }
	case Effekt::Klinge: // jern mot jern
	{ Lerret l(0.45f, fro); l.Sus(0, 0.05f, 7000, 3500, 0.9f, 0.9f, 0.0004f, 0.010f); l.Klokke(0, 1720 * p, 0.065f, 0.40f); l.Klokke(0, 2930 * p, 0.050f, 0.34f); l.Klokke(0, 5110 * p, 0.030f, 0.16f); l.Sus(0.02f, 0.14f, 3600, 5600, 0.25f, 0.30f, 0.02f, 0.05f); return l.Ferdig(0.62f); }
	case Effekt::Stoet: // et dempet støt mot skjold eller kropp
	{ Lerret l(0.26f, fro); l.Klokke(0, 128 * p, 0.045f, 0.9f, 1.8f, 0.010f); l.Klokke(0, 296 * p, 0.022f, 0.35f, 1.3f); l.Sus(0, 0.07f, 1300, 600, 0.9f, 2.2f, 0.001f, 0.014f); return l.Ferdig(0.62f); }
	case Effekt::Ramme: // noe tungt mot en port
	{ Lerret l(0.65f, fro); l.Klokke(0, 74 * p, 0.11f, 1.0f, 1.8f, 0.02f); l.Klokke(0, 183 * p, 0.05f, 0.6f, 1.4f); l.Sus(0, 0.08f, 1700, 700, 0.9f, 2.4f, 0.001f, 0.02f); for (int i = 0; i < 4; ++i) l.Sus(v.Mellom(0.05f, 0.35f), 0.03f, v.Mellom(900, 2300), 800, 0.4f, v.Mellom(0.2f, 0.5f), 0.001f, 0.007f); return l.Ferdig(0.55f); }
	case Effekt::Gjennom: // porten gir etter
	{ Lerret l(1.50f, fro); l.Klokke(0, 62, 0.20f, 1.0f, 2.0f, 0.03f); l.Sus(0, 0.35f, 2200, 400, 0.9f, 1.6f, 0.001f, 0.08f); for (int i = 0; i < 16; ++i) { const float t = v.Mellom(0.02f, 1.0f); l.Sus(t, 0.04f, v.Mellom(900, 3000), 700, 0.5f, 0.8f * (1.1f - t), 0.0008f, 0.010f); l.Klokke(t, v.Mellom(160, 480), 0.022f, 0.45f * (1.1f - t), 1.4f); } return l.Ferdig(0.66f); }
	case Effekt::Falt: // et kort fall. Ingen skrik
	{ Lerret l(0.70f, fro); l.Sus(0, 0.16f, 900, 450, 0.9f, 0.6f, 0.02f, 0.06f); l.Klokke(0.14f, 92, 0.07f, 1.0f, 1.6f, 0.015f); l.Klokke(0.27f, 118, 0.04f, 0.45f, 1.4f); l.Sus(0.14f, 0.30f, 1500, 700, 0.9f, 2.0f, 0.004f, 0.06f); return l.Ferdig(0.55f); }
	case Effekt::Trygt: // angriperne drar: hornet igjen, lyst og rolig
	{ Lerret l(2.60f, fro); l.Rop(0, 0.55f, 196, 220, 220, 0.50f, 0.40f, 0.004f); l.Rop(0.55f, 0.55f, 247, 262, 262, 0.50f, 0.42f, 0.004f); l.Rop(1.10f, 1.20f, 294, 330, 330, 0.50f, 0.46f, 0.005f); l.Ekko(0.23f, 0.30f); return l.Ferdig(0.27f); }

	case Effekt::Tent: // ilden tar tak
	{ Lerret l(1.40f, fro); l.Sus(0, 1.25f, 260, 1500, 0.9f, 1.4f, 0.30f, 0.45f); l.Sus(0.10f, 1.1f, 130, 90, 0.9f, 1.2f, 0.2f, 0.5f); for (int i = 0; i < 18; ++i) l.Sus(v.Mellom(0.15f, 1.2f), 0.02f, v.Mellom(1400, 4600), 1300, 0.5f, v.Mellom(0.2f, 0.9f), 0.0005f, 0.005f); return l.Ferdig(0.50f); }
	case Effekt::Boette: // et bøttekast som freser i ilden
	{ Lerret l(1.10f, fro); l.Sus(0, 0.22f, 700 * p, 2200, 0.9f, 1.0f, 0.03f, 0.06f); l.Sus(0.12f, 0.95f, 4200, 2300, 0.9f, 0.75f, 0.03f, 0.24f); for (int i = 0; i < 4; ++i) l.Klokke(v.Mellom(0.05f, 0.3f), v.Mellom(500, 1100), 0.02f, 0.2f, 0.6f, 0.02f, 0.003f); return l.Ferdig(0.28f); }
	case Effekt::Raser: // taket faller inn
	{ Lerret l(2.20f, fro); l.Klokke(0.30f, 54, 0.26f, 1.0f, 1.8f, 0.04f); l.Klokke(0.52f, 71, 0.16f, 0.7f, 1.6f, 0.03f); l.Sus(0.28f, 1.7f, 1500, 260, 1.0f, 1.8f, 0.02f, 0.38f); for (int i = 0; i < 24; ++i) { const float t = v.Mellom(0.0f, 1.5f); l.Sus(t, 0.05f, v.Mellom(700, 2800), 600, 0.5f, v.Mellom(0.3f, 0.9f), 0.001f, 0.010f); l.Klokke(t, v.Mellom(140, 420), 0.025f, v.Mellom(0.1f, 0.4f), 1.4f); } return l.Ferdig(0.58f); }

	case Effekt::Sorgklokke: // én dyp klokke, tre slag, langt imellom
	{ Lerret l(6.50f, fro); for (int i = 0; i < 3; ++i) { const float t = 1.7f * float(i), h = 1.0f - 0.18f * float(i); l.Klokke(t, 196, 1.10f, 0.55f * h, 1.0f, 0.01f, 0.004f); l.Klokke(t, 98, 1.40f, 0.35f * h, 1.0f, 0.01f, 0.01f); l.Klokke(t, 233, 0.75f, 0.22f * h, 1.0f, 0.01f, 0.003f); l.Klokke(t, 392, 0.60f, 0.20f * h, 1.0f, 0.01f, 0.003f); l.Klokke(t, 541, 0.30f, 0.12f * h); } return l.Ferdig(0.42f); }
	case Effekt::Farvel: // noen er død: to stille strenger som synker
	{ Lerret l(2.60f, fro); l.Streng(0, 71, 0.55f, 0.80f); l.Streng(0.45f, 67, 0.55f, 0.90f); l.Streng(0.95f, 64, 0.60f, 1.10f); l.Streng(0.95f, 52, 0.40f, 1.10f); return l.Ferdig(0.30f); }
	case Effekt::Smidd: // tre lette slag, jernet i vannet, og et klart kling når det legges fra seg
	{ Lerret l(2.30f, fro); for (int i = 0; i < 3; ++i) { const float t = 0.17f * float(i), s = 0.6f + 0.2f * float(i); l.Klokke(t, 1180, 0.10f, 0.40f * s); l.Klokke(t, 2790, 0.06f, 0.22f * s); l.Sus(t, 0.03f, 5200, 2600, 0.8f, 0.5f * s, 0.0004f, 0.007f); } l.Sus(0.62f, 0.85f, 5200, 2200, 0.9f, 1.5f, 0.02f, 0.26f); l.Sus(0.66f, 0.70f, 700, 420, 0.5f, 0.5f, 0.06f, 0.25f); l.Klokke(1.42f, Hz(86), 0.36f, 0.42f); l.Klokke(1.42f, Hz(86) * 2.7f, 0.14f, 0.16f); return l.Ferdig(0.32f); }
	case Effekt::Brakk: // skaftet knekker, og jernet faller i bakken
	{ Lerret l(1.10f, fro); l.Sus(0, 0.05f, 3600, 1100, 0.8f, 1.2f, 0.0004f, 0.010f); l.Klokke(0, 330, 0.030f, 0.8f, 1.6f); l.Klokke(0.03f, 210, 0.030f, 0.5f, 1.4f); l.Klokke(0.36f, 840, 0.070f, 0.45f); l.Klokke(0.36f, 2170, 0.040f, 0.25f); l.Klokke(0.36f, 120, 0.040f, 0.6f, 1.5f); l.Klokke(0.52f, 910, 0.045f, 0.24f); l.Klokke(0.61f, 890, 0.030f, 0.14f); return l.Ferdig(0.40f); }

	case Effekt::Knurr: // dypt og hest, og et snapp til slutt
	{ Lerret l(1.50f, fro); l.Strupe(0, 1.15f, 72 * p, 98 * p, 84 * p, {380, 950, 620, 1450}, {24, 0.72f}, 0.30f, 0.80f); l.Strupe(0.05f, 1.05f, 109 * p, 140 * p, 120 * p, {520, 1300, 780, 1800}, {29, 0.70f}, 0.45f, 0.35f); l.Sus(1.18f, 0.05f, 2600, 1200, 0.8f, 0.9f, 0.0006f, 0.012f); l.Klokke(1.18f, 300 * p, 0.018f, 0.5f, 1.4f); return l.Ferdig(0.60f); }
	case Effekt::Klynk: // to korte klynk, og poter som forsvinner
	{ Lerret l(1.50f, fro); l.Strupe(0, 0.17f, 620 * p, 980 * p, 540 * p, {900, 2100, 1300, 2500}, {13, 0.15f}, 0.10f, 0.8f); l.Strupe(0.24f, 0.24f, 560 * p, 860 * p, 430 * p, {900, 2000, 1200, 2400}, {13, 0.15f}, 0.10f, 0.6f); for (int i = 0; i < 7; ++i) { const float t = 0.55f + 0.115f * float(i) + v.Mellom(0, 0.02f), s = 0.40f * std::exp(-0.30f * float(i)); l.Klokke(t, 118 * p, 0.022f, s, 1.5f); l.Sus(t, 0.05f, 1500, 700, 0.9f, 0.8f * s, 0.002f, 0.014f); } return l.Ferdig(0.24f); }
	case Effekt::Varsko: // jern som slås fort, langt fra hornet i et angrep: dette er ulver, ikke krig
	{ Lerret l(2.20f, fro); for (int i = 0; i < 8; ++i) { const float t = 0.115f * float(i) + (i >= 4 ? 0.22f : 0.0f), s = i % 4 ? 0.75f : 1.0f; l.Klokke(t, 690, 0.16f, 0.50f * s); l.Klokke(t, 1540, 0.10f, 0.30f * s); l.Klokke(t, 2610, 0.05f, 0.16f * s); l.Sus(t, 0.03f, 3800, 1900, 0.9f, 0.5f * s, 0.0004f, 0.008f); } l.Ekko(0.24f, 0.22f); return l.Ferdig(0.36f); }
	case Effekt::Ulvehyl:
	{ Lerret l(3.00f, fro); l.Rop(0, 2.3f, 290 * p, 480 * p, 350 * p, 0.24f, 0.5f, 0.006f); l.Rop(0.75f, 1.9f, 370 * p, 565 * p, 430 * p, 0.20f, 0.22f, 0.008f); l.Ekko(0.29f, 0.35f); return l.Ferdig(0.27f); }

	// Tegnene fra ånden. Den samme lille melodien (e, h, a) i alle tre, så man kjenner igjen hvem det er: som fuglesang, som en harpe langt nede i søvnen og som et horn inne i ilden
	case Effekt::TegnFugl: // vinger som slår forbi, og en fugl som synger melodien
	{ Lerret l(3.20f, fro); for (int i = 0; i < 6; ++i) l.Sus(0.11f * float(i) + v.Mellom(0, 0.012f), 0.10f, 1300 * p, 600, 0.9f, 0.60f - 0.07f * float(i), 0.018f, 0.030f);
		const int sang[] = {88, 95, 93}; for (int i = 0; i < 3; ++i) { const float t = 0.75f + 0.30f * float(i), h = Hz(sang[i]); l.Klokke(t, h, i == 2 ? 0.22f : 0.10f, 0.34f, 0.90f, 0.030f, 0.012f); l.Klokke(t, h * 2.0f, 0.05f, 0.05f, 0.90f, 0.030f, 0.012f); } l.Ekko(0.31f, 0.38f); return l.Ferdig(0.26f); }
	case Effekt::TegnDrom: // et langt pust, og harpen som langt borte. Tonene flyter inn i hverandre
	{ Lerret l(7.60f, fro); l.Sus(0, 4.2f, 260, 520, 0.8f, 0.34f, 1.30f, 1.70f); const int drom[] = {64, 71, 69}; for (int i = 0; i < 3; ++i) { const float t = 0.50f + 0.62f * float(i), h = Hz(drom[i]); l.Klokke(t, h, 1.15f, 0.34f, 1.0f, 0.01f, 0.14f); l.Klokke(t, h * 1.004f, 1.15f, 0.26f, 1.0f, 0.01f, 0.20f); l.Klokke(t + 0.08f, h * 2.0f, 0.70f, 0.10f, 1.0f, 0.01f, 0.10f); } l.Klokke(0.50f, Hz(52), 1.60f, 0.26f, 1.0f, 0.01f, 0.30f); l.Ekko(0.43f, 0.42f); return l.Ferdig(0.26f); }
	case Effekt::TegnIld: // ilden drar pusten, blusser opp, og melodien brenner dypt inne i den
	{ Lerret l(4.60f, fro); l.Sus(0, 0.75f, 180, 900, 0.9f, 0.9f, 0.55f, 0.90f); l.Sus(0.70f, 2.8f, 900, 240, 0.9f, 1.5f, 0.06f, 0.75f); l.Klokke(0.70f, 55, 0.35f, 0.55f, 1.7f, 0.05f, 0.010f);
		for (int i = 0; i < 26; ++i) { const float x = v.Null1(); l.Sus(0.72f + 2.9f * x * x, 0.02f, v.Mellom(1400, 4400), 1300, 0.5f, v.Mellom(0.15f, 0.75f), 0.0005f, 0.005f); }
		const int horn[] = {52, 59, 57}; for (int i = 0; i < 3; ++i) { const float h = Hz(horn[i]); l.Rop(0.85f + 0.62f * float(i), i == 2 ? 1.75f : 0.80f, h * 0.985f, h, h, 0.46f, 0.20f, 0.004f); } l.Ekko(0.29f, 0.30f); return l.Ferdig(0.36f); }
	case Effekt::Tolket: // en tanke faller på plass: to lette strenger opp
	{ Lerret l(2.80f, fro); l.Streng(0, 76, 0.42f, 0.35f); l.Streng(0.16f, 83, 0.46f, 0.55f); l.Ekko(0.23f, 0.25f); return l.Ferdig(0.18f); }

	// Alliansene, muren og legehytta. Hornet i Allianse er det samme som i Trygt: vårt først, og så ett langt borte som svarer
	case Effekt::Allianse:
	{ Lerret l(4.40f, fro); l.Rop(0, 0.50f, 196, 220, 220, 0.48f, 0.40f, 0.004f); l.Rop(0.50f, 0.85f, 294, 330, 330, 0.48f, 0.44f, 0.005f); l.Rop(1.55f, 0.50f, 247, 262, 262, 0.26f, 0.20f, 0.005f); l.Rop(2.05f, 1.05f, 370, 392, 392, 0.26f, 0.22f, 0.006f);
		const int klang[] = {55, 62, 67, 71}; for (int i = 0; i < 4; ++i) l.Streng(2.20f + 0.07f * float(i), klang[i], 0.55f, 0.80f); l.Ekko(0.27f, 0.32f); return l.Ferdig(0.27f); }
	case Effekt::Brutt: // en streng som ryker, og en dyp tone som blir liggende
	{ Lerret l(3.00f, fro); l.Streng(0, 67, 0.55f, 0.40f); l.Streng(0.22f, 66, 0.55f, 0.35f); l.Sus(0.55f, 0.05f, 5200, 1800, 0.8f, 1.1f, 0.0004f, 0.010f); l.Klokke(0.55f, Hz(62), 0.16f, 0.60f, 1.35f, 0.050f); l.Klokke(0.55f, Hz(38), 0.95f, 0.80f, 1.04f, 0.10f, 0.004f); l.Klokke(0.57f, Hz(39), 0.80f, 0.34f, 1.0f, 0.01f, 0.004f); l.Ekko(0.25f, 0.24f); return l.Ferdig(0.36f); }
	case Effekt::Sendebud: // tre bank på en tung dør, og to toner som spør
	{ Lerret l(2.20f, fro); for (int i = 0; i < 3; ++i) { const float t = 0.21f * float(i), s = i == 2 ? 1.0f : 0.8f; l.Klokke(t, 148, 0.045f, s, 1.5f); l.Klokke(t, 372, 0.022f, 0.45f * s, 1.2f); l.Sus(t, 0.04f, 1500, 800, 0.9f, 0.7f * s, 0.0006f, 0.010f); } l.Streng(0.80f, 67, 0.42f, 0.35f); l.Streng(1.02f, 74, 0.46f, 0.55f); l.Ekko(0.19f, 0.16f); return l.Ferdig(0.36f); }
	case Effekt::PortOpp: // bommen løftes av, og to tunge fløyer knirker opp
	{ Lerret l(2.10f, fro); l.Klokke(0, 176, 0.050f, 0.9f, 1.4f); l.Sus(0, 0.26f, 700, 1200, 0.7f, 0.6f, 0.05f, 0.14f); l.Klokke(0.24f, 122, 0.055f, 0.8f, 1.5f); l.Strupe(0.45f, 0.95f, 95, 165, 205, {420, 1150, 640, 1600}, {21, 0.80f}, 0.20f, 0.55f); l.Strupe(0.62f, 0.80f, 128, 190, 238, {520, 1300, 760, 1750}, {17, 0.75f}, 0.18f, 0.32f); l.Sus(0.45f, 1.0f, 190, 260, 0.9f, 0.55f, 0.25f, 0.8f); l.Klokke(1.52f, 84, 0.090f, 0.7f, 1.4f); return l.Ferdig(0.34f); }
	case Effekt::PortIgjen: // de knirker igjen, slår sammen, og bommen faller på plass
	{ Lerret l(2.00f, fro); l.Strupe(0, 0.72f, 210, 185, 100, {640, 1600, 420, 1150}, {22, 0.80f}, 0.20f, 0.42f); l.Sus(0, 0.75f, 260, 170, 0.9f, 0.55f, 0.20f, 0.8f); l.Klokke(0.76f, 72, 0.13f, 1.0f, 1.7f, 0.02f); l.Klokke(0.76f, 168, 0.050f, 0.6f, 1.4f); l.Sus(0.76f, 0.12f, 1300, 500, 0.9f, 1.4f, 0.001f, 0.030f); l.Klokke(1.18f, 138, 0.050f, 0.9f, 1.5f); l.Klokke(1.31f, 116, 0.060f, 1.0f, 1.5f); l.Sus(1.31f, 0.06f, 1800, 900, 0.9f, 0.8f, 0.0008f, 0.014f); l.Ekko(0.17f, 0.12f); return l.Ferdig(0.42f); }
	case Effekt::Murbrudd: // stokker som knekker én etter én, og så velter stykket
	{ Lerret l(2.10f, fro); for (int i = 0; i < 4; ++i) { const float t = 0.13f * float(i) + v.Mellom(0, 0.05f); l.Sus(t, 0.05f, v.Mellom(2200, 3600), 900, 0.7f, 1.0f, 0.0005f, 0.011f); l.Klokke(t, v.Mellom(250, 420) * p, 0.030f, 0.65f, 1.5f); }
		l.Klokke(0.62f, 52 * p, 0.24f, 1.0f, 2.0f, 0.035f); l.Klokke(0.66f, 97 * p, 0.10f, 0.7f, 1.6f, 0.02f); l.Sus(0.62f, 0.50f, 1500, 260, 0.9f, 1.7f, 0.003f, 0.12f); for (int i = 0; i < 9; ++i) { const float t = v.Mellom(0.72f, 1.55f), s = 1.75f - t; l.Klokke(t, v.Mellom(110, 260), 0.040f, 0.50f * s, 1.4f); l.Sus(t, 0.04f, v.Mellom(900, 2000), 600, 0.6f, 0.6f * s, 0.001f, 0.012f); } return l.Ferdig(0.60f); }
	case Effekt::Morter: // støteren går rundt i en steinskål
	{ Lerret l(1.30f, fro); for (int i = 0; i < 3; ++i) { const float t = 0.36f * float(i) + v.Mellom(0, 0.03f); l.Klokke(t, 640 * p, 0.030f, 0.45f, 1.1f); l.Klokke(t, 1490 * p, 0.018f, 0.20f); l.Sus(t + 0.02f, 0.28f, 1700 * p, 2700 * p, 0.45f, 0.50f, 0.07f, 0.16f); } return l.Ferdig(0.32f); }
	case Effekt::Frisk: // et dypt pust, og tre toner som reiser seg
	{ Lerret l(2.80f, fro); l.Sus(0, 0.70f, 700, 1150, 0.7f, 0.30f, 0.28f, 0.60f); const int opp[] = {60, 64, 67, 72}; for (int i = 0; i < 4; ++i) l.Streng(0.45f + 0.17f * float(i), opp[i], i == 3 ? 0.55f : 0.42f, i == 3 ? 0.60f : 0.38f); l.Ekko(0.23f, 0.22f); return l.Ferdig(0.27f); }

	case Effekt::Skaal: // to krus av leire og tre møtes, ett til kommer etter, og litt skvulper over
	{ Lerret l(0.75f, fro); const float t[3] = {0, 0.045f, 0.19f + v.Mellom(0, 0.05f)}, s[3] = {1.0f, 0.7f, 0.55f}; for (int i = 0; i < 3; ++i) { const float hz = v.Mellom(0.94f, 1.08f) * (i == 1 ? 1.19f : 1.0f); l.Klokke(t[i], 690 * hz, 0.040f, 0.55f * s[i], 1.1f); l.Klokke(t[i], 1610 * hz, 0.028f, 0.26f * s[i]); l.Klokke(t[i], 265 * hz, 0.030f, 0.45f * s[i], 1.3f); l.Sus(t[i], 0.02f, 3000, 1800, 0.8f, 0.35f * s[i], 0.0005f, 0.006f); }
		l.Sus(0.07f, 0.22f, 1300 * p, 2300 * p, 0.6f, 0.16f, 0.03f, 0.08f); return l.Ferdig(0.30f); }
	case Effekt::Krus: // et krus settes på et trebord
	{ Lerret l(0.32f, fro); l.Klokke(0, 172 * p, 0.034f, 0.8f, 1.4f); l.Klokke(0, 415 * p, 0.022f, 0.45f, 1.2f); l.Klokke(0.004f, 905 * p, 0.016f, 0.16f); l.Sus(0, 0.03f, 1500, 800, 0.9f, 0.5f, 0.0008f, 0.009f); if (utgave % 2) { l.Klokke(0.075f, 181 * p, 0.024f, 0.35f, 1.3f); l.Klokke(0.075f, 432 * p, 0.018f, 0.20f); } return l.Ferdig(0.24f); }
	case Effekt::Benk: // benken skraper mot gulvet i små rykk, og noen setter seg
	{ Lerret l(0.95f, fro); float t = 0.0f; for (int i = 0; i < 9; ++i) { const float s = 0.45f + 0.55f * std::sin(3.1416f * float(i + 1) / 10.0f); l.Sus(t, 0.05f, 620 * p, 480 * p, 0.5f, 0.55f * s, 0.004f, 0.020f); l.Klokke(t, v.Mellom(205, 235) * p, 0.018f, 0.30f * s, 1.2f); t += v.Mellom(0.030f, 0.046f); }
		l.Klokke(t + 0.10f, 118 * p, 0.050f, 0.75f, 1.5f); l.Sus(t + 0.10f, 0.08f, 700, 350, 0.9f, 0.5f, 0.002f, 0.022f); return l.Ferdig(0.24f); }

	case Effekt::SkrittStein: // hælen mot en flat stein, og litt sand under sålen
	{ Lerret l(0.14f, fro); l.Klokke(0, 1020 * p, 0.007f, 0.30f, 1.2f); l.Klokke(0, 215 * p, 0.014f, 0.60f, 1.4f); l.Sus(0, 0.03f, 2300 * p, 1500, 0.8f, 0.55f, 0.0008f, 0.008f); l.Sus(0.018f, 0.09f, 3300 * p, 2500, 0.6f, 0.20f, 0.014f, 0.022f); return l.Ferdig(0.18f); }
	case Effekt::SkrittPlanke: // et hult dunk, for det er tomt under
	{ Lerret l(0.24f, fro); l.Klokke(0, 128 * p, 0.042f, 0.85f, 1.35f); l.Klokke(0, 272 * p, 0.026f, 0.42f, 1.2f); l.Klokke(0.002f, 610 * p, 0.010f, 0.14f); l.Sus(0, 0.03f, 1100 * p, 500, 0.9f, 0.45f, 0.001f, 0.010f); return l.Ferdig(0.18f); }
	case Effekt::Brostein: // steinen legges ned i sanden, og får to bank
	{ Lerret l(0.85f, fro); l.Sus(0, 0.16f, 1900 * p, 1100, 0.7f, 0.55f, 0.006f, 0.050f); l.Klokke(0.02f, 92 * p, 0.045f, 0.80f, 1.5f); for (int i = 0; i < 2; ++i) { const float t = 0.34f + 0.21f * float(i) + v.Mellom(0, 0.02f); l.Klokke(t, 172 * p, 0.026f, 0.85f, 1.5f); l.Klokke(t, 1340 * p, 0.012f, 0.24f); l.Sus(t, 0.03f, 2100, 1100, 0.8f, 0.55f, 0.0006f, 0.009f); } return l.Ferdig(0.32f); }

	case Effekt::Gnag: // små tenner mot tørt tre, i to eller tre rykk, og noe korn som drysser
	{ Lerret l(1.30f, fro); float t = 0.0f; for (int i = 0; i < 2 + utgave % 2; ++i) { const int n = 4 + int(v.Mellom(0, 4)); for (int k = 0; k < n; ++k) { const float s = v.Mellom(0.5f, 1.0f); l.Sus(t, 0.028f, 1900 * p, 1300, 0.45f, 0.9f * s, 0.0015f, 0.007f); l.Klokke(t, v.Mellom(520, 640) * p, 0.007f, 0.22f * s, 1.2f); t += v.Mellom(0.050f, 0.072f); } t += v.Mellom(0.12f, 0.22f); }
		for (int i = 0; i < 5; ++i) l.Sus(t + v.Mellom(0, 0.18f), 0.02f, v.Mellom(2400, 3600), 2000, 0.6f, v.Mellom(0.1f, 0.3f), 0.001f, 0.005f); return l.Ferdig(0.16f); }
	case Effekt::Avmarsj: // trommen går i gangtakt og blir borte på veien, med en lav lur under
	{ Lerret l(4.60f, fro); for (int i = 0; i < 7; ++i) { const float t = 0.58f * float(i), h = 1.0f - 0.12f * float(i); l.Klokke(t, i % 2 ? 78.0f : 92.0f, 0.16f, 0.95f * h, 1.7f, 0.03f); l.Klokke(t, 210, 0.04f, 0.30f * h, 1.4f); l.Sus(t, 0.06f, 900, 380, 0.8f, 0.7f * h, 0.001f, 0.02f); } l.Rop(0.30f, 1.50f, 131, 147, 147, 0.36f, 0.24f, 0.004f); l.Rop(1.90f, 1.90f, 147, 196, 192, 0.36f, 0.22f, 0.005f); l.Ekko(0.27f, 0.30f); return l.Ferdig(0.34f); }
	case Effekt::Leder: // to støt med en stav i gulvet, og en rolig melodi oppover
	{ Lerret l(3.20f, fro); for (int i = 0; i < 2; ++i) { const float t = 0.34f * float(i); l.Klokke(t, 118, 0.060f, 0.90f, 1.4f); l.Klokke(t, 262, 0.030f, 0.40f, 1.2f); l.Sus(t, 0.05f, 1200, 600, 0.9f, 0.50f, 0.001f, 0.012f); } const int n[] = {55, 62, 67, 71, 74}; for (int i = 0; i < 5; ++i) l.Streng(0.80f + 0.19f * float(i), n[i], i == 4 ? 0.62f : 0.48f, 0.65f); l.Rop(1.55f, 1.25f, 196, 196, 196, 0.24f, 0.13f, 0.004f); l.Ekko(0.23f, 0.22f); return l.Ferdig(0.27f); }
	case Effekt::Styreform: // tre støt med staven, og to samklanger der den andre er et nytt sted
	{ Lerret l(4.20f, fro); for (int i = 0; i < 3; ++i) { const float t = 0.42f * float(i); l.Klokke(t, 104, 0.075f, 0.95f, 1.4f); l.Klokke(t, 236, 0.035f, 0.42f, 1.2f); l.Sus(t, 0.05f, 1100, 550, 0.9f, 0.50f, 0.001f, 0.013f); } const int en[] = {50, 57, 62, 66}, to[] = {55, 62, 67, 71}; for (int i = 0; i < 4; ++i) { l.Streng(1.40f + 0.03f * float(i), en[i], 0.44f, 0.70f); l.Streng(2.25f + 0.05f * float(i), to[i], 0.52f, 0.95f); } l.Klokke(2.25f, 98, 0.80f, 0.36f, 1.0f, 0.01f, 0.004f); l.Ekko(0.25f, 0.24f); return l.Ferdig(0.27f); }
	case Effekt::Stemt: // steiner som legges i en bolle, én etter én, og et bank når de er talt
	{ Lerret l(2.10f, fro); for (int i = 0; i < 6; ++i) { const float t = 0.17f * float(i) + v.Mellom(0, 0.06f); l.Klokke(t, v.Mellom(560, 760), 0.040f, 0.50f, 1.15f); l.Klokke(t, v.Mellom(1300, 1700), 0.016f, 0.24f); l.Sus(t, 0.02f, 2600, 1500, 0.7f, 0.30f, 0.0006f, 0.006f); } l.Klokke(1.35f, 152, 0.060f, 0.95f, 1.5f); l.Klokke(1.35f, 390, 0.026f, 0.42f, 1.2f); l.Sus(1.35f, 0.04f, 1500, 800, 0.9f, 0.60f, 0.0006f, 0.010f); l.Ekko(0.19f, 0.14f); return l.Ferdig(0.50f); }
	case Effekt::Protest: // mange som tramper sakte i takt på jord, dempet
	{ Lerret l(3.60f, fro); for (int i = 0; i < 5; ++i) { const float t = 0.62f * float(i), s = 1.0f - 0.10f * float(i); for (int k = 0; k < 7; ++k) { const float u = t + v.Mellom(0, 0.075f); l.Klokke(u, v.Mellom(78, 116), 0.045f, 0.42f * s, 1.5f); l.Sus(u, 0.07f, 620, 300, 0.9f, 0.40f * s, 0.003f, 0.022f); } } l.Ekko(0.21f, 0.12f); return l.Ferdig(0.36f); }
	case Effekt::Oppror: // trommene går fortere og fortere, folk slår på gryter og planker, og en mørk tone ligger under
	{ Lerret l(4.20f, fro); float t = 0.0f; for (int i = 0; i < 13; ++i) { const float s = 0.55f + 0.035f * float(i); l.Klokke(t, i % 3 ? 84.0f : 68.0f, 0.120f, 0.95f * s, 1.7f, 0.03f); l.Sus(t, 0.06f, 900, 380, 0.8f, 0.70f * s, 0.001f, 0.020f); if (i > 2) { const float u = t + v.Mellom(0.06f, 0.14f); l.Klokke(u, v.Mellom(620, 980), 0.050f, 0.24f * s); l.Klokke(u, v.Mellom(1700, 2500), 0.026f, 0.12f * s); } if (i % 2) l.Klokke(t + 0.10f, v.Mellom(190, 280), 0.030f, 0.45f * s, 1.4f); t += std::max(0.17f, 0.42f - 0.024f * float(i)); } l.Rop(0.40f, 3.30f, 98, 104, 98, 0.42f, 0.22f, 0.006f); l.Ekko(0.23f, 0.16f); return l.Ferdig(0.30f); }
	case Effekt::Krigstale: // én slår staven i bakken, flere blir med, og en mørk streng som ikke faller til ro
	{ Lerret l(3.60f, fro); const float t[] = {0, 0.62f, 1.24f, 1.55f, 1.86f}; for (int i = 0; i < 5; ++i) for (int k = 0; k <= i; ++k) { const float u = t[i] + (k ? v.Mellom(0.004f, 0.035f) : 0.0f), s = k ? 0.42f : 0.85f; l.Klokke(u, v.Mellom(96, 124), 0.060f, s, 1.4f); l.Klokke(u, v.Mellom(230, 300), 0.028f, 0.42f * s, 1.2f); l.Sus(u, 0.05f, 1000, 480, 0.9f, 0.50f * s, 0.001f, 0.013f); } l.Streng(0.62f, 38, 0.42f, 1.10f); l.Streng(1.86f, 45, 0.46f, 1.20f); l.Streng(1.90f, 46, 0.30f, 1.20f); l.Ekko(0.24f, 0.18f); return l.Ferdig(0.30f); }
	case Effekt::Fjernkamp: // dempede trommer og en lur bak åsene. Ingen lyse lyder når så langt
	{ Lerret l(4.40f, fro); for (int i = 0; i < 9; ++i) { const float t = 0.38f * float(i) + v.Mellom(0, 0.05f), s = 0.5f + 0.5f * std::sin(3.1416f * float(i + 1) / 10.0f); l.Klokke(t, i % 3 ? 74.0f : 60.0f, 0.170f, 0.80f * s, 1.5f, 0.05f, 0.012f); l.Sus(t, 0.16f, 300, 160, 0.8f, 0.45f * s, 0.020f, 0.050f); } l.Rop(0.50f, 1.30f, 131, 175, 172, 0.24f, 0.20f, 0.004f); l.Rop(2.10f, 1.50f, 131, 165, 156, 0.24f, 0.16f, 0.005f); l.Ekko(0.31f, 0.42f); return l.Ferdig(0.26f); }
	case Effekt::Skvulp: // en liten bølge som slår mot treet, og vann som renner tilbake mellom stolpene
	{ Lerret l(1.30f, fro); l.Sus(0, 0.55f, 420 * p, 900 * p, 0.8f, 0.80f, 0.12f, 0.20f); l.Klokke(0.17f, 118 * p, 0.045f, 0.32f, 1.3f, 0.02f, 0.004f); for (int i = 0; i < 3; ++i) l.Klokke(0.22f + 0.17f * float(i) + v.Mellom(0, 0.08f), v.Mellom(330, 620) * p, 0.034f, v.Mellom(0.20f, 0.42f), 0.62f, 0.03f, 0.004f); l.Sus(0.48f, 0.70f, 1300 * p, 600 * p, 0.8f, 0.30f, 0.12f, 0.22f); return l.Ferdig(0.13f); }
	case Effekt::Baatklokke: // skipsklokka, to og to slag. Mørkere enn bjella til de reisende, og lysere enn sorgklokken
	{ Lerret l(3.40f, fro); for (int i = 0; i < 4; ++i) { const float t = 0.24f * float(i) + (i > 1 ? 0.52f : 0.0f), s = i % 2 ? 1.0f : 0.75f; l.Klokke(t, Hz(74), 0.62f, 0.55f * s, 1.0f, 0.01f, 0.002f); l.Klokke(t, Hz(74) * 2.02f, 0.34f, 0.26f * s, 1.0f, 0.01f, 0.001f); l.Klokke(t, Hz(74) * 2.76f, 0.17f, 0.16f * s); l.Klokke(t, Hz(74) * 0.5f, 0.45f, 0.18f * s, 1.0f, 0.01f, 0.004f); } l.Sus(1.30f, 1.60f, 380, 700, 0.9f, 0.35f, 0.50f, 0.60f); return l.Ferdig(0.23f); }
	case Effekt::Fortoyd: // skroget dunker mot brygga, tauet strammes, og vannet slår opp mellom
	{ Lerret l(2.40f, fro); l.Klokke(0, 74, 0.110f, 1.0f, 1.5f, 0.02f); l.Klokke(0, 163, 0.050f, 0.55f, 1.3f); l.Sus(0.04f, 0.70f, 500, 1300, 0.9f, 0.90f, 0.10f, 0.22f); l.Klokke(0.46f, 82, 0.080f, 0.50f, 1.4f); l.Strupe(0.62f, 0.55f, 118, 172, 146, {460, 1250, 700, 1650}, {23, 0.75f}, 0.20f, 0.34f); l.Strupe(1.32f, 0.46f, 128, 178, 150, {460, 1250, 700, 1650}, {23, 0.75f}, 0.20f, 0.24f); for (int i = 0; i < 3; ++i) l.Klokke(0.75f + 0.31f * float(i), v.Mellom(340, 600), 0.034f, 0.24f, 0.62f, 0.03f, 0.004f); return l.Ferdig(0.36f); }
	case Effekt::Seil: // tauet kastes om bord, seilet slår ut og fylles, og ett slag på skipsklokka
	{ Lerret l(3.40f, fro); l.Klokke(0, 130, 0.045f, 0.60f, 1.5f); l.Sus(0, 0.18f, 1500, 700, 0.8f, 0.55f, 0.004f, 0.05f); for (int i = 0; i < 3; ++i) l.Sus(0.42f + 0.21f * float(i), 0.17f, 520, 1100, 0.9f, 1.10f - 0.20f * float(i), 0.012f, 0.045f); l.Sus(1.02f, 1.90f, 300, 620, 0.9f, 0.60f, 0.40f, 0.70f); l.Klokke(1.25f, Hz(74), 0.62f, 0.34f, 1.0f, 0.01f, 0.002f); l.Klokke(1.25f, Hz(74) * 2.02f, 0.34f, 0.15f); return l.Ferdig(0.26f); }
	case Effekt::Avslag: // de to tonene til løperen som spurte, men nedover, og skritt som går sin vei
	{ Lerret l(3.00f, fro); l.Streng(0, 74, 0.44f, 0.40f); l.Streng(0.26f, 67, 0.46f, 0.60f); l.Streng(0.58f, 62, 0.40f, 0.80f); for (int i = 0; i < 6; ++i) { const float t = 0.95f + 0.31f * float(i), s = 0.75f - 0.11f * float(i); l.Klokke(t, i % 2 ? 104.0f : 116.0f, 0.032f, 0.60f * s, 1.5f); l.Sus(t, 0.05f, 900, 450, 0.8f, 0.60f * s, 0.002f, 0.014f); } l.Ekko(0.19f, 0.16f); return l.Ferdig(0.27f); }
	case Effekt::Stillehjem: // trommen fra avmarsjen kommer nærmere og stanser, og luren legger seg
	{ Lerret l(5.00f, fro); for (int i = 0; i < 5; ++i) { const float t = 0.66f * float(i), h = 0.45f + 0.10f * float(i); l.Klokke(t, i % 2 ? 78.0f : 92.0f, 0.16f, 0.85f * h, 1.7f, 0.03f); l.Klokke(t, 210, 0.04f, 0.22f * h, 1.4f); l.Sus(t, 0.06f, 900, 380, 0.8f, 0.50f * h, 0.001f, 0.02f); } l.Rop(1.60f, 1.10f, 196, 196, 175, 0.34f, 0.20f, 0.004f); l.Rop(2.75f, 1.70f, 165, 147, 146, 0.32f, 0.22f, 0.004f); l.Ekko(0.27f, 0.24f); return l.Ferdig(0.28f); }
	case Effekt::Hjelpere: // en myk lur som stiger, to ganger, og skritt av en flokk som kommer. Lys der hornet er mørkt, så den ikke høres som et angrep
	{ Lerret l(3.60f, fro); l.Rop(0, 0.55f, 292, 294, 294, 0.34f, 0.40f, 0.004f); l.Rop(0.55f, 0.95f, 385, 392, 391, 0.34f, 0.46f, 0.005f); l.Rop(1.62f, 0.40f, 392, 392, 392, 0.32f, 0.32f, 0.004f); l.Rop(2.02f, 1.05f, 486, 494, 492, 0.30f, 0.36f, 0.005f);
		for (int i = 0; i < 7; ++i) { const float t = 0.20f + 0.44f * float(i), s = 0.35f + 0.08f * float(i); for (int k = 0; k < 3; ++k) { const float u = t + v.Mellom(0, 0.05f); l.Klokke(u, v.Mellom(95, 125), 0.030f, 0.40f * s, 1.5f); l.Sus(u, 0.05f, 900, 450, 0.8f, 0.45f * s, 0.002f, 0.014f); } } l.Ekko(0.23f, 0.22f); return l.Ferdig(0.30f); }

	case Effekt::Torden: // langt borte: ruller i flere tak
	{ Lerret l(5.20f, fro); float t = 0.0f; for (int i = 0; i < 6; ++i) { const float h = v.Mellom(0.4f, 1.0f) * (1.0f - 0.11f * float(i)); l.Sus(t, 2.2f, v.Mellom(130, 260) * p, 60, 0.9f, h, 0.10f, 0.50f); l.Sus(t, 1.2f, 420, 160, 0.9f, h * 0.45f, 0.06f, 0.25f); t += v.Mellom(0.25f, 0.75f); } return l.Ferdig(0.50f); }
	case Effekt::Lynnedslag: // rett ved: et smell som revner, og så hele himmelen
	{ Lerret l(5.60f, fro); l.Sus(0, 0.10f, 6500, 2500, 0.9f, 2.2f, 0.0005f, 0.03f); for (int i = 0; i < 9; ++i) l.Sus(v.Mellom(0.01f, 0.32f), 0.10f, v.Mellom(1500, 5000), 700, 0.7f, v.Mellom(0.6f, 1.6f), 0.0008f, 0.025f);
		l.Sus(0.05f, 2.4f, 700, 90, 0.9f, 2.6f, 0.02f, 0.45f); for (int i = 0; i < 5; ++i) l.Sus(0.5f + 0.55f * float(i), 1.9f, v.Mellom(140, 280), 60, 0.9f, 1.5f - 0.22f * float(i), 0.12f, 0.45f);
		return l.Ferdig(0.78f); }

	case Effekt::Hone: // småprat, og av og til et ordentlig kakl
	{ Lerret l(1.10f, fro); const int n = 2 + utgave % 3; float t = 0.0f; for (int i = 0; i < n; ++i) { l.Strupe(t, 0.075f, 430 * p, 560 * p, 400 * p, {700, 1700, 1100, 2300}, {30, 0.1f}, 0.12f, 0.7f); t += v.Mellom(0.13f, 0.20f); } if (utgave % 2) l.Strupe(t, 0.30f, 470 * p, 760 * p, 560 * p, {800, 1900, 1400, 2700}, {26, 0.2f}, 0.14f, 1.0f); return l.Ferdig(0.26f); }
	case Effekt::Hane:
	{ Lerret l(2.10f, fro); l.Strupe(0, 0.17f, 520, 640, 600, {900, 1900, 1300, 2400}, {24, 0.1f}, 0.10f, 0.7f); l.Strupe(0.21f, 0.14f, 700, 760, 740, {900, 2000, 1400, 2600}, {24, 0.1f}, 0.10f, 0.7f); l.Strupe(0.39f, 0.32f, 780, 960, 900, {1000, 2100, 1500, 2800}, {24, 0.1f}, 0.10f, 1.0f); l.Strupe(0.75f, 0.95f, 860, 820, 430, {1000, 2100, 1300, 2500}, {21, 0.25f}, 0.12f, 0.9f); l.Ekko(0.19f, 0.20f); return l.Ferdig(0.28f); }
	case Effekt::Sau:
	{ Lerret l(1.05f, fro); l.Strupe(0, v.Mellom(0.65f, 0.95f), 250 * p, 290 * p, 235 * p, {450, 1300, 780, 1750}, {8.5f, 0.55f}, 0.16f, 1.0f); return l.Ferdig(0.32f); }
	case Effekt::Lam:
	{ Lerret l(0.62f, fro); l.Strupe(0, v.Mellom(0.38f, 0.52f), 470 * p, 560 * p, 440 * p, {600, 1700, 1050, 2300}, {10.0f, 0.45f}, 0.12f, 1.0f); return l.Ferdig(0.26f); }
	case Effekt::Geit:
	{ Lerret l(0.90f, fro); l.Strupe(0, v.Mellom(0.55f, 0.75f), 360 * p, 400 * p, 330 * p, {500, 1600, 900, 2200}, {13.5f, 0.70f}, 0.20f, 1.0f); return l.Ferdig(0.30f); }
	case Effekt::Ku:
	{ Lerret l(1.80f, fro); l.Strupe(0, 1.60f, 118 * p, 172 * p, 128 * p, {240, 620, 520, 980}, {5.0f, 0.08f}, 0.08f, 1.0f); return l.Ferdig(0.38f); }
	case Effekt::Hest: // vrinsk som ramler nedover, og et pust til slutt
	{ Lerret l(2.10f, fro); l.Strupe(0, 1.25f, 760 * p, 980 * p, 420 * p, {900, 2000, 1500, 2700}, {11.0f, 0.60f}, 0.20f, 1.0f); l.Sus(1.35f, 0.60f, 500, 300, 0.9f, 1.3f, 0.03f, 0.20f); for (int i = 0; i < 9; ++i) l.Sus(1.36f + 0.045f * float(i), 0.04f, 420, 260, 0.8f, 0.9f - 0.08f * float(i), 0.004f, 0.02f); return l.Ferdig(0.27f); }
	case Effekt::Hov:
	{ Lerret l(0.16f, fro); l.Klokke(0, 165 * p, 0.022f, 0.9f, 1.6f, 0.006f); l.Klokke(0, 540 * p, 0.010f, 0.35f); l.Sus(0, 0.09f, 1200 * p, 700, 0.9f, 1.4f, 0.001f, 0.016f); return l.Ferdig(0.28f); }
	case Effekt::Hund:
	{ Lerret l(0.75f, fro); for (int i = 0; i < 1 + utgave % 2 + (utgave > 1); ++i) l.Strupe(0.24f * float(i), 0.15f, 330 * p, 520 * p, 260 * p, {500, 1200, 950, 1800}, {40, 0.15f}, 0.34f, 1.0f); return l.Ferdig(0.42f); }
	case Effekt::Katt:
	{ Lerret l(0.85f, fro); l.Strupe(0, v.Mellom(0.50f, 0.75f), 480 * p, 720 * p, 420 * p, {380, 2300, 1100, 1700}, {6.0f, 0.06f}, 0.05f, 1.0f); return l.Ferdig(0.20f); }
	case Effekt::Rotte:
	{ Lerret l(0.45f, fro); float t = 0.0f; for (int i = 0; i < 2 + utgave; ++i) { l.Rop(t, 0.055f, 2600 * p, 3500 * p, 2900 * p, 0.15f, v.Mellom(0.6f, 1.0f), 0.0f); t += v.Mellom(0.07f, 0.12f); } return l.Ferdig(0.14f); }
	case Effekt::Gaas:
	{ Lerret l(1.00f, fro); for (int i = 0; i < 1 + utgave; ++i) l.Strupe(0.30f * float(i), 0.24f, 340 * p, 470 * p, 360 * p, {800, 1700, 1250, 2500}, {32, 0.30f}, 0.18f, 1.0f); return l.Ferdig(0.38f); }
	case Effekt::Orn: // to høye, tynne skrik som faller
	{ Lerret l(2.20f, fro); for (int i = 0; i < 2; ++i) l.Rop(0.75f * float(i), 0.62f, 2350, 2700, 1850, 0.28f, i ? 0.35f : 0.5f, 0.010f); l.Ekko(0.31f, 0.30f); return l.Ferdig(0.11f); }
	case Effekt::Bjorn:
	{ Lerret l(1.90f, fro); l.Strupe(0, 1.70f, 62, 92, 56, {260, 640, 480, 950}, {23, 0.45f}, 0.45f, 1.0f); l.Sus(0, 1.6f, 260, 140, 0.8f, 0.5f, 0.2f, 0.7f); return l.Ferdig(0.48f); }

	case Effekt::And: // noen snadder, det første sterkest
	{ Lerret l(0.95f, fro); for (int i = 0; i < 2 + utgave; ++i) l.Strupe(0.21f * float(i), v.Mellom(0.14f, 0.18f), 285 * p, 330 * p, 235 * p, {850, 1900, 1300, 2600}, {42, 0.35f}, 0.22f, 1.0f - 0.18f * float(i)); return l.Ferdig(0.28f); }
	case Effekt::Frosk: // et kvekk i to deler, det andre lysere
	{ Lerret l(0.60f, fro); l.Strupe(0, 0.13f, 165 * p, 185 * p, 170 * p, {520, 1250, 700, 1500}, {52, 0.75f}, 0.15f, 0.7f); l.Strupe(0.17f, v.Mellom(0.18f, 0.26f), 190 * p, 255 * p, 200 * p, {600, 1400, 950, 2100}, {58, 0.75f}, 0.15f, 1.0f); return l.Ferdig(0.20f); }
	case Effekt::Kvitter: // korte, lyse toner som glir hver sin vei
	{ Lerret l(1.00f, fro); float t = 0.0f; for (int i = 0; i < 3 + utgave; ++i) { const float h = v.Mellom(2900, 4100) * p, g = v.Mellom(0.82f, 1.22f); l.Rop(t, v.Mellom(0.06f, 0.10f), h, h * g, h * g * 0.94f, 0.12f, v.Mellom(0.6f, 1.0f), 0.0f); t += v.Mellom(0.09f, 0.15f); } return l.Ferdig(0.11f); }
	case Effekt::Vinger: // en liten flokk letter: raske, myke slag som blir borte
	{ Lerret l(0.90f, fro); float t = 0.0f; for (int i = 0; i < 11; ++i) { l.Sus(t, 0.06f, 650 * p, 1500 * p, 0.9f, (1.0f - 0.08f * float(i)) * v.Mellom(0.7f, 1.0f), 0.010f, 0.020f); t += v.Mellom(0.055f, 0.075f); } return l.Ferdig(0.16f); }
	case Effekt::Rev: // hese, korte bjeff
	{ Lerret l(1.10f, fro); for (int i = 0; i < 2 + utgave % 2; ++i) l.Strupe(0.30f * float(i), v.Mellom(0.14f, 0.18f), 430 * p, 640 * p, 370 * p, {750, 1650, 1150, 2500}, {35, 0.25f}, 0.38f, 1.0f - 0.15f * float(i)); return l.Ferdig(0.24f); }

	case Effekt::Snork: // inn med litt raspe, og et langt pust ut
	{ Lerret l(2.60f, fro); l.Strupe(0, 0.95f, 62 * p, 78 * p, 66 * p, {320, 900, 480, 1200}, {24 * p, 0.65f}, 0.45f, 1.0f); l.Sus(1.15f, 1.15f, 900 * p, 420, 1.0f, 0.30f, 0.25f, 0.55f); return l.Ferdig(0.16f); }
	case Effekt::Gjesp:
	{ const float h = utgave == 0 ? 150.0f : utgave == 1 ? 235.0f : 190.0f; Lerret l(1.50f, fro); l.Sus(0, 0.45f, 700, 1500, 1.0f, 0.28f, 0.15f, 0.5f); l.Strupe(0.30f, 1.05f, h, h * 1.35f, h * 0.72f, {420, 1100, 820, 1350}, {5.0f, 0.05f}, 0.22f, 0.8f); return l.Ferdig(0.24f); }
	case Effekt::Skje: // treskje i en bolle
	{ Lerret l(0.40f, fro); l.Klokke(0, 620 * p, 0.030f, 0.8f, 1.2f); l.Klokke(0.002f, 1480 * p, 0.014f, 0.35f); if (utgave % 2) { l.Klokke(0.13f, 560 * p, 0.034f, 0.6f, 1.2f); l.Klokke(0.13f, 1330 * p, 0.012f, 0.25f); } l.Sus(0.20f, 0.12f, 1500, 2600, 0.5f, 0.35f, 0.04f, 0.06f); return l.Ferdig(0.20f); }
	case Effekt::Vask: // hender i vann, og dråper som faller tilbake
	{ Lerret l(0.95f, fro); l.Sus(0, 0.38f, 800 * p, 2300 * p, 0.8f, 0.55f, 0.08f, 0.16f); l.Sus(0.22f, 0.40f, 2000 * p, 900 * p, 0.8f, 0.40f, 0.05f, 0.14f); for (int i = 0; i < 6; ++i) { const float h = v.Mellom(700, 1700); l.Klokke(v.Mellom(0.10f, 0.75f), h * 1.5f, 0.022f, v.Mellom(0.15f, 0.40f), 0.65f, 0.018f, 0.003f); } return l.Ferdig(0.24f); }
	case Effekt::Doer: // en lett tredør: hengslene klager, og klinken faller på
	{ Lerret l(0.80f, fro); l.Strupe(0, 0.42f, 330 * p, 470 * p, 380 * p, {900, 2100, 1300, 2500}, {31, 0.75f}, 0.15f, 0.35f); l.Klokke(0.48f, 135 * p, 0.045f, 1.0f, 1.6f); l.Sus(0.48f, 0.12f, 1100, 500, 0.9f, 1.0f, 0.001f, 0.022f); l.Klokke(0.57f, 980 * p, 0.014f, 0.35f); return l.Ferdig(0.30f); }
	case Effekt::Vinsj: // tauet strammes, og trommelen knirker rundt
	{ Lerret l(1.50f, fro); for (int i = 0; i < 4; ++i) { const float t = 0.33f * float(i); l.Strupe(t, 0.24f, 210 * p, 290 * p, 240 * p, {700, 1700, 1000, 2100}, {38, 0.8f}, 0.22f, 0.5f); l.Klokke(t + 0.25f, 260 * p, 0.018f, 0.6f, 1.4f); } return l.Ferdig(0.22f); }
	case Effekt::Uhell: // to flaue toner nedover
	{ Lerret l(0.90f, fro); l.Rop(0, 0.24f, 330, 330, 290, 0.35f, 0.7f, 0.0f); l.Rop(0.28f, 0.50f, 262, 255, 196, 0.35f, 0.8f, 0.02f); return l.Ferdig(0.17f); }
	case Effekt::Venner: { Lerret l(1.60f, fro); const int n[3] = {67, 71, 74}; for (int i = 0; i < 3; ++i) l.Streng(0.13f * float(i), n[i], 0.7f, 0.40f); l.Streng(0.42f, 79, 0.6f, 0.55f); l.Streng(0.42f, 71, 0.4f, 0.55f); return l.Ferdig(0.34f); }
	case Effekt::Uvenner: { Lerret l(1.40f, fro); l.Streng(0, 62, 0.8f, 0.35f); l.Streng(0.02f, 63, 0.6f, 0.30f); l.Streng(0.26f, 56, 0.9f, 0.50f); return l.Ferdig(0.34f); }

	case Effekt::Klokker: // tre små klokker som ringer i hver sin takt
	{ Lerret l(5.60f, fro); const int n[3] = {79, 74, 71}; const float takt[3] = {0.52f, 0.61f, 0.73f}; for (int k = 0; k < 3; ++k) for (int i = 0; float(i) * takt[k] < 3.4f; ++i) { const float t = 0.10f * float(k) + float(i) * takt[k], h = Hz(n[k]), s = v.Mellom(0.75f, 1.0f); l.Klokke(t, h, 0.70f, 0.55f * s, 1.0f, 0.01f, 0.002f); l.Klokke(t, h * 2.0f, 0.42f, 0.30f * s); l.Klokke(t, h * 2.76f, 0.24f, 0.20f * s); l.Klokke(t, h * 5.4f, 0.06f, 0.10f * s); } return l.Ferdig(0.34f); }
	case Effekt::Jubel: // mange stemmer oppover, og klapping som tar seg opp og dør ut
	{ Lerret l(3.00f, fro); for (int i = 0; i < 11; ++i) { const float h = i % 4 == 0 ? v.Mellom(330, 430) : i % 2 ? v.Mellom(200, 290) : v.Mellom(120, 180); l.Strupe(v.Mellom(0, 0.35f), v.Mellom(0.7f, 1.3f), h, h * v.Mellom(1.35f, 1.7f), h * 1.1f, {480, 1100, 780, 1500}, {5.5f, 0.10f}, 0.18f, v.Mellom(0.5f, 1.0f)); }
		for (int i = 0; i < 70; ++i) { const float t = 0.3f + 2.4f * v.Null1() * v.Mellom(0.6f, 1.0f); l.Sus(t, 0.05f, v.Mellom(1100, 2200), 900, 0.7f, v.Mellom(0.35f, 0.9f) * (1.0f - t / 3.0f), 0.0006f, 0.010f); } return l.Ferdig(0.42f); }
	case Effekt::Frieri: { Lerret l(2.60f, fro); const int n[6] = {62, 67, 71, 74, 79, 83}; for (int i = 0; i < 6; ++i) l.Streng(0.15f * float(i) + (i == 5 ? 0.12f : 0.0f), n[i], i == 5 ? 0.9f : 0.6f, 0.55f); l.Streng(1.02f, 67, 0.4f, 0.8f); return l.Ferdig(0.34f); }
	case Effekt::Spedbarn: // en liten gråt i tre pust
	{ Lerret l(2.30f, fro); for (int i = 0; i < 3; ++i) l.Strupe(0.72f * float(i), v.Mellom(0.48f, 0.60f), 390 * p, 510 * p, 400 * p, {800, 1500, 1100, 2700}, {9.0f, 0.18f}, 0.08f, 1.0f - 0.15f * float(i)); return l.Ferdig(0.20f); }
	case Effekt::Handel: // en sekk settes ned, en kasse skyves over, og et håndslag
	{ Lerret l(1.50f, fro); l.Klokke(0, 105 * p, 0.060f, 1.0f, 1.5f); l.Sus(0, 0.22f, 900, 400, 0.9f, 0.8f, 0.002f, 0.05f); l.Sus(0.32f, 0.32f, 650 * p, 900 * p, 0.6f, 0.45f, 0.06f, 0.20f); l.Klokke(0.64f, 210 * p, 0.030f, 0.7f, 1.4f); l.Sus(0.86f, 0.06f, 1500, 800, 0.8f, 1.1f, 0.0006f, 0.014f); l.Streng(0.92f, 74, 0.30f, 0.22f); l.Streng(1.00f, 79, 0.32f, 0.26f); return l.Ferdig(0.38f); }
	case Effekt::Vogn: // hjul over stein, og en aksling som piper
	{ Lerret l(1.70f, fro); l.Sus(0, 1.55f, 240 * p, 200 * p, 0.9f, 0.50f, 0.25f, 1.4f); for (int i = 0; i < 7; ++i) { const float t = 0.10f + 0.20f * float(i) + v.Mellom(-0.03f, 0.03f), s = v.Mellom(0.3f, 0.8f); l.Klokke(t, v.Mellom(120, 190), 0.028f, s, 1.4f); l.Sus(t, 0.05f, 1100, 600, 0.9f, 0.6f * s, 0.001f, 0.012f); } l.Strupe(0.35f, 0.32f, 560 * p, 640 * p, 590 * p, {1100, 2200, 1300, 2500}, {27, 0.5f}, 0.10f, 0.16f); l.Strupe(1.05f, 0.30f, 540 * p, 620 * p, 580 * p, {1100, 2200, 1300, 2500}, {27, 0.5f}, 0.10f, 0.13f); return l.Ferdig(0.26f); }
	case Effekt::Reisende: // en håndbjelle, to ganger
	{ Lerret l(1.90f, fro); for (int i = 0; i < 5; ++i) { const float t = i < 3 ? 0.13f * float(i) : 0.62f + 0.13f * float(i - 3), s = i == 2 || i == 4 ? 1.0f : 0.7f; l.Klokke(t, Hz(86), 0.26f, 0.6f * s, 1.0f, 0.01f, 0.001f); l.Klokke(t, Hz(86) * 2.42f, 0.10f, 0.25f * s); l.Klokke(t, Hz(86) * 0.5f, 0.12f, 0.20f * s); } return l.Ferdig(0.24f); }
	default: return {};
	}
}


// ------------------------------------------------ hva som skjer i bygda
void Lytter::Se(const gard::Bygd& b, double kx, double ky)
{
	const auto naer = [](double avstand, double nok, double langt) { return Klem(float((langt - avstand) / (langt - nok)), 0.0f, 1.0f); };
	double baal = 1e9; int traerNaer = 0;
	for (const int id : b.Alle(gard::Slag::Baal)) { const auto& t = b.ting.at(id); baal = std::min(baal, std::hypot(t.x + t.b * 0.5 - kx, t.y + t.h * 0.5 - ky)); }
	for (int y = int(ky) - 12; y <= int(ky) + 12; ++y) for (int x = int(kx) - 12; x <= int(kx) + 12; ++x) if (std::hypot(x + 0.5 - kx, y + 0.5 - ky) < 11.0) if (const auto* t = b.Paa(x, y); t && t->slag == gard::Slag::Tre) ++traerNaer;
	// hvor stor del av landet rundt som er av hvert slag. Land ingen har sett, teller ikke
	float sum = 0.0f; for (float& x : rundt.biom) x = 0.0f;
	for (int y = int(ky) - 12; y <= int(ky) + 12; y += 3) for (int x = int(kx) - 15; x <= int(kx) + 15; x += 3) if (b.Kjent(x, y)) { rundt.biom[size_t(b.BiomPaa(x, y))] += 1.0f; sum += 1.0f; }
	if (sum > 0.0f) for (float& x : rundt.biom) x /= sum;
	rundt.vinter = b.Tid() == gard::Aarstid::Vinter ? 1.0f : 0.0f;
	rundt.baal = naer(baal, 1.0, 13.0); rundt.baal *= rundt.baal; rundt.land = SeOmland(b, kx, ky); rundt.vann = std::max({rundt.land.hav, rundt.land.elv, rundt.land.stryk * 0.5f});
	rundt.skog = Klem(float(traerNaer) / 90.0f, 0.0f, 1.0f);
}

void Lytter::Folg(const gard::Bygd& b, double kx, double ky, double dt, double klokke, std::vector<Hendelse>& hendelser)
{
	using namespace gard;
	replikker.clear(); tid += dt; const bool ny = sistTikk < 0 || b.tikk < sistTikk; // ny skog eller lastet bygd: se deg rundt først, uten å lage lyd
	if (ny) { folk.clear(); varNatt = b.Natt(); nesteSe = 0.0; krig = Krigslyd(); }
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
		if (f.x != s.x || f.y != s.y) { s.x = f.x; s.y = f.y; if (n > 0.45f) { const Underlag u = underlag ? underlag(f.x, f.y) : Underlag::Mark; hendelser.push_back({u == Underlag::Stein ? Effekt::SkrittStein : u == Underlag::Planke ? Effekt::SkrittPlanke : Effekt::Fottrinn, (n - 0.45f) * 1.5f}); } } // bare de som er nær
		const bool spiser = f.plan.gjor == Gjor::Spis && f.plan.begynt;
		if (spiser && (!s.spiser || tid >= s.neste)) { s.neste = tid + 0.42 + 0.03 * (f.id % 5); if (n > 0.0f) hendelser.push_back({Effekt::Spis, n}); }
		s.spiser = spiser;
		// søvnen: hver tredje snorker, og aldri to i munnen på hverandre
		if (f.plan.gjor == Gjor::Sov && f.steg == 0 && f.bane.empty() && f.id % 3 == 0)
		{
			if (s.pust <= 0.0) s.pust = tid + 2.0 + 0.7 * (f.id % 7);
			if (tid >= s.pust && tid >= nesteSnork && n > 0.3f) { hendelser.push_back({Effekt::Snork, (n - 0.2f) * (f.barn ? 0.4f : 0.8f)}); s.pust = tid + 5.0 + 0.4 * (f.id % 5); nesteSnork = tid + 1.9; }
		}
		else s.pust = 0.0;
		// arbeidet i hyttene. Slagene i de andre jobbene spilles av skjermen, sammen med flisene
		if (f.plan.gjor == Gjor::Arbeid && f.plan.begynt && (f.plan.jobb == Jobb::Sank || f.plan.jobb == Jobb::Skog) && tid >= s.arbeid)
		{
			const Effekt lyd = f.plan.jobb == Jobb::Sank ? Effekt::Kurv : f.plan.maal >= 0 ? Effekt::Hogg : Effekt::Planting;
			s.arbeid = tid + (lyd == Effekt::Hogg ? 0.59 : 1.15) + 0.05 * (f.id % 4); if (n > 0.0f) hendelser.push_back({lyd, n * 0.6f});
		}
		const bool prater = f.plan.gjor == Gjor::Ingenting && f.fritid == Fritid::Prat && f.steg == 0 && f.bane.empty() && (tur + (f.id < f.med ? 1 : 0)) % 2 == 0;
		if (prater && nettopp && s.tur != tur) { s.tur = tur; if (n > 0.35f) replikker.push_back({f.id, StemmeTil(f), Sliten(f), std::min(1.0f, (n - 0.35f) * 1.8f), uint32_t(f.id) * 7919u + uint32_t(tur), forhold ? Klem(forhold(f.id, f.med), -1.0f, 1.0f) : 0.0f}); }
	}
	// folk som har samlet seg: klokken slår én gang ved graven, og på markedet bytter varer eier nå og da. Den som drar i krig, får stille musikk, og trommen når følget går
	float hvor[int(samling::Slag::Antall)] = {}; if (!b.samlinger.liste.empty()) for (const Folk& f : b.folk) if (const auto* s = b.Samlingen(f)) { float& h = hvor[int(s->slag)]; h = std::max(h, std::max(0.01f, naer(s->x, s->y))); }
	const float farvel = hvor[int(samling::Slag::Begravelse)], handel = hvor[int(samling::Slag::Marked)], hjem = hvor[int(samling::Slag::Hjemkomst)];
	if (farvel > 0.0f && !ringt && !ny) hendelser.push_back({Effekt::Sorgklokke, 0.25f + 0.35f * farvel}); // høres svakt også langt unna
	ringt = farvel > 0.0f || (ringt && samling::Naa(samling::Slag::Begravelse, b.Klokke())); avskjed = std::max(farvel, hvor[int(samling::Slag::Avreise)]);
	krig.Folg(b); // tapte de, eller falt noen, jubler ingen
	if (hjem > 0.0f && !jublet && !ny) hendelser.push_back(krig.Stille(b) ? Hendelse{Effekt::Stillehjem, 0.30f + 0.45f * hjem} : Hendelse{Effekt::Jubel, 0.10f + 0.35f * hjem});
	if (hjem > avskjed && krig.Stille(b)) avskjed = hjem; // stille musikk også da
	jublet = hjem > 0.0f || (jublet && samling::Naa(samling::Slag::Hjemkomst, b.Klokke()));
	const bool venter = gard::avskjed::Venter(b.avskjeder); if (ventet && !venter && !ny && !b.strid.flokk) hendelser.push_back({Effekt::Avmarsj, 0.30f + 0.50f * rundt.baal}); // blir det kamp hjemme, er det alarmen som høres
	ventet = venter;
	if (handel > 0.05f && tid >= nesteBytte) { hendelser.push_back({Effekt::Handel, handel * 0.6f}); nesteBytte = tid + 2.5 + 0.7 * double(b.tikk % 5); }
	// Rundt bålet kan mange prate samtidig. Da høres bare de to nærmeste
	std::sort(replikker.begin(), replikker.end(), [](const Replikk& p, const Replikk& q) { return p.styrke != q.styrke ? p.styrke > q.styrke : p.folk < q.folk; });
	if (replikker.size() > 2) replikker.erase(replikker.begin() + 2, replikker.end());
	b.Endret(sett, [&](const Endring& e) { if (e.fra == int(Slag::Tre) && e.til == int(Slag::Spire) && !ny) if (const float n = naer(e.x, e.y); n > 0.0f) hendelser.push_back({Effekt::Knak, n}); });
	if (b.Natt() && !varNatt) hendelser.push_back({Effekt::Kveld, 0.8f});
	varNatt = b.Natt();
}

// ------------------------------------------------ et angrep
void Slaglytter::Folg(const gard::herjing::Slag& s, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser, bool ute)
{
	using namespace gard::herjing;
	tid += dt; const bool ny = sistTikk < 0 || s.tikk < sistTikk; if (ny) { folk.clear(); hus.clear(); alarm = snur = ferdig = false; mur = -1; nesteMur = 0.0; }
	const bool skritt = s.tikk != sistTikk || ny; sistTikk = s.tikk;
	// hjemme når varslene fram overalt. Er slaget i en annen by, må kameraet være der
	const float her = ute ? Klem(float(1.0 - std::hypot(kx - std::clamp(kx, 0.0, double(s.B)), ky - std::clamp(ky, 0.0, double(s.H))) / 12.0), 0.0f, 1.0f) : 1.0f; const auto farlig = [&] { return her > 0.3f && !s.ferdig && !s.snur && (s.alarm || kjent); }; fare = farlig();
	const auto naer = [&](double x, double y) { return Klem(float(1.15 - std::hypot(x + 0.5 - kx, y + 0.5 - ky) / 24.0), 0.0f, 1.0f); };
	float ild = 0.0f; for (const Hus& h : s.hus) if (h.brenner) ild += naer(h.x + h.b * 0.5, h.y + h.h * 0.5) * (0.35f + 0.65f * std::min(1.0f, float(h.brann) / float(NEDBRENT / 2)));
	brann = std::min(1.0f, ild); if (!skritt) return;
	const auto si = [&](Effekt e, float styrke) { if (styrke > 0.02f) hendelser.push_back({e, styrke}); };
	if (s.alarm && !alarm) { si(Effekt::Horn, 0.9f * her); kjent = true; } alarm = s.alarm;
	for (const Hus& h : s.hus)
	{
		Bygg& g = hus[h.id]; const float n = naer(h.x + h.b * 0.5, h.y + h.h * 0.5);
		if (!ny) { if (h.brenner && !g.brenner) si(Effekt::Tent, n); if (h.nede && !g.nede) si(Effekt::Raser, std::max(0.35f * her, n)); else if (!h.brenner && g.brenner) si(Effekt::Boette, n); }
		g.brenner = h.brenner; g.nede = h.nede;
	}
	for (const Kar& k : s.folk)
	{
		Mann& m = folk[{k.id, k.angriper}]; const float n = naer(k.x, k.y); const bool oppe = k.stand == Stand::Oppe;
		if (!ny && !oppe && m.oppe && k.stand != Stand::Ute) si(Effekt::Falt, n * 0.8f);
		else if (!ny && k.liv < m.liv) { si(Effekt::Stoet, n * 0.8f); kjent = true; }
		if (oppe && n > 0.0f && tid >= m.neste) // det folk holder på med, i hver sin takt
		{
			const double takt = 0.05 * (k.id % 7);
			if (k.gjor == Gjor::Slaass) { si(Effekt::Klinge, n * 0.75f); m.neste = tid + 0.75 + takt; kjent = true; }
			else if (k.gjor == Gjor::River) { si(Effekt::Ramme, n * 0.8f); m.neste = tid + 1.10 + takt; kjent = true; }
			else if (k.gjor == Gjor::Slukker) { si(Effekt::Boette, n * 0.6f); m.neste = tid + 1.70 + takt; }
		}
		m.liv = k.liv; m.oppe = oppe;
	}
	if (tid >= nesteMur) { int na = 0; for (const Flate f : s.flate) na += f == Flate::Mur || f == Flate::Port; if (mur >= 0 && na < mur) si(Effekt::Gjennom, 0.9f * her); mur = na; nesteMur = tid + 0.25; }
	if (kjent && !ny && !ute && (s.snur || s.ferdig) && !snur && !ferdig) si(Effekt::Trygt, 0.8f); // hvordan det gikk der ute, vet ingen hjemme før de er tilbake
	snur = s.snur; ferdig = s.ferdig; if (ferdig) kjent = false; fare = farlig();
}

// ------------------------------------------------ dyrene
void Flokk::Folg(const std::vector<Dyr>& dyr, double kx, double ky, double dt, bool natt, std::vector<Lytter::Hendelse>& hendelser)
{
	tid += dt; const bool morgen = begynt && varNatt && !natt; varNatt = natt; begynt = true;
	std::map<int, double> na; // de som ikke er her lenger, glemmes
	for (const Dyr& d : dyr)
	{
		// sekunder mellom hver gang, midt på dagen
		const float vanlig = d.lyd == Effekt::Hone ? 9.0f : d.lyd == Effekt::Sau || d.lyd == Effekt::Lam || d.lyd == Effekt::Geit ? 17.0f : d.lyd == Effekt::Rotte ? 7.0f : d.lyd == Effekt::Gaas ? 20.0f : d.lyd == Effekt::And ? 24.0f : d.lyd == Effekt::Frosk ? 9.0f : d.lyd == Effekt::Kvitter ? 10.0f : 32.0f;
		const bool hane = d.lyd == Effekt::Hane, nattdyr = d.lyd == Effekt::Rotte || d.lyd == Effekt::Frosk || d.lyd == Effekt::Katt;
		const auto ny = [&] { return tid + double(vanlig * r.Mellom(0.4f, 1.8f)) * (d.uro ? 0.12 : natt && !nattdyr ? 5.0 : 1.0); };
		const auto i = neste.find(d.id); double& n = na[d.id]; n = i == neste.end() ? tid + double(vanlig * r.Null1()) * (d.uro ? 0.12 : 1.0) : i->second; if (d.uro) n = std::min(n, tid + 2.5);
		const float naer = Klem(float(1.0 - std::hypot(d.x + 0.5 - kx, d.y + 0.5 - ky) / 22.0), 0.0f, 1.0f);
		if (hane) { if (morgen) hendelser.push_back({d.lyd, std::max(0.35f, naer)}); continue; }
		if (tid < n) continue;
		if (tid < stille - (d.uro ? 0.7 : 0.0)) { n = stille + double(r.Mellom(0.2f, 2.0f)) * (d.uro ? 0.3 : 1.0); continue; } // noen andre sa nettopp noe
		n = ny(); if (naer > 0.05f) { hendelser.push_back({d.lyd, naer * (d.uro ? 1.0f : 0.7f)}); stille = tid + 1.1; }
	}
	neste.swap(na);
}

// ------------------------------------------------ behovene
void Hverdag::Folg(const std::vector<En>& alle, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser)
{
	tid += dt; std::map<int, Sett> na;
	const auto si = [&](Effekt e, double x, double y, float styrke) { const float n = Klem(float(1.0 - std::hypot(x + 0.5 - kx, y + 0.5 - ky) / 18.0), 0.0f, 1.0f); if (n > 0.05f) hendelser.push_back({e, n * styrke}); };
	const auto slutt = [&](const Sett& s) { if (s.gjor == Gjor::Do) si(Effekt::Doer, s.x, s.y, 0.7f); else if (s.gjor == Gjor::Bronn) si(Effekt::Vask, s.x, s.y, 0.8f); }; // ut av døra, eller vannet opp av brønnen
	for (const En& e : alle)
	{
		const auto i = folk.find(e.id); const bool ny = i == folk.end() || i->second.gjor != e.gjor; if (ny && i != folk.end()) slutt(i->second);
		Sett s = ny ? Sett{e.gjor, e.x, e.y, tid} : i->second; s.x = e.x; s.y = e.y;
		if (e.gjor == Gjor::Do) { if (ny) si(Effekt::Doer, e.x, e.y, 0.7f); } // og resten er privat
		else if (tid >= s.neste)
		{
			if (e.gjor == Gjor::Spiser) { si(Effekt::Skje, e.x, e.y, 0.7f); s.neste = tid + double(r.Mellom(0.9f, 1.7f)); }
			else if (e.gjor == Gjor::Vasker) { si(Effekt::Vask, e.x, e.y, 0.7f); s.neste = tid + double(r.Mellom(0.9f, 1.4f)); }
			else { si(Effekt::Vinsj, e.x, e.y, 0.7f); s.neste = tid + 1.6; }
		}
		na[e.id] = s;
	}
	for (const auto& [id, s] : folk) if (!na.count(id)) slutt(s);
	folk.swap(na);
}
}
