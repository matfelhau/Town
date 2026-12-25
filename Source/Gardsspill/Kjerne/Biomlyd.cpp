#include "Biomlyd.h"

#include <algorithm>
#include <cmath>

namespace klang
{
namespace
{
constexpr float T = 44100.0f, RUNDT = 6.2831853f;
constexpr int GLI = 32; // som i Landskap.cpp
constexpr float GEYSIR_LENGST = 14.0f; // sekunder. Rumlingen og utbruddet varer elleve i vanlig fart
// Hvor sterkt hvert lag er. Alt skal ligge under arbeidet i bygda
constexpr float STYRKE_DYNE = 0.022f, STYRKE_SIKADE = 0.0105f, STYRKE_FUGL = 0.020f, STYRKE_FROSK = 0.012f, STYRKE_DRYPP = 0.016f, STYRKE_BOBLE = 0.040f, STYRKE_PUST = 0.020f, STYRKE_GEYSIR = 0.060f, STYRKE_PLYST = 0.010f, STYRKE_KNITTER = 0.014f;
}

int Biomlyd::Sekunder(float a, float b) { return int(T * Mellom(a, b)); }
void Biomlyd::Start(Tone& t, float hz, float styrke, float gli) { t.skritt = hz / T; t.styrke = styrke; t.gli = gli; t.inn = 0.0f; t.fase = 0.0f; }
float Biomlyd::Spill(Tone& t, float inn, float fall)
{
	if (t.styrke < 0.002f) return 0.0f;
	t.inn = std::min(1.0f, t.inn + inn); t.skritt *= t.gli; t.fase += t.skritt; if (t.fase >= 1.0f) t.fase -= 1.0f; const float x = std::sin(t.fase * RUNDT) * t.styrke * t.inn; t.styrke *= fall; return x;
}

void Biomlyd::Sett(const Fjernland& o, float natt, float vinter, float uvaer)
{
	const float dag = 1.0f - natt, ro = 1.0f - std::min(1.0f, uvaer * 1.25f), liv = 1.0f - 0.5f * vinter;
	maal[DYNE] = o.orken * ro; maal[SIKADE] = o.regnskog * (0.35f + 0.65f * dag) * ro * liv; maal[FUGL] = o.regnskog * dag * dag * ro * liv; maal[FROSK] = o.regnskog * natt * natt * liv;
	maal[DRYPP] = o.regnskog; maal[BOBLER] = o.kilder; maal[GEYSIR] = o.geysir; geyMaalSide = o.geysirSide; maal[SALT] = o.salt; maalSide = o.kildeSide;
}

void Biomlyd::Neste(float& v, float& h)
{
	if (teller-- <= 0)
	{
		teller = GLI - 1; constexpr float sakte = GLI / (1.6f * T);
		geyTid = maal[GEYSIR] > 0.0f ? geyTid + GLI / T : 0.0f; const float gey = maal[GEYSIR] * std::min(1.0f, std::max(0.0f, (GEYSIR_LENGST - geyTid) / 2.0f)); // står spillet stille midt i et utbrudd, dør lyden ut
		for (int i = 0; i < LAGENE; ++i) { naa[i] += i == GEYSIR ? (gey - naa[i]) * 3.0f * sakte : (maal[i] - naa[i]) * sakte; if (naa[i] < 0.0005f && maal[i] <= 0.0f) naa[i] = 0.0f; }
		side += (maalSide - side) * sakte; geySide += (geyMaalSide - geySide) * sakte;
	}
	const auto legg = [&](float x, float hvor) { v += x * (1.0f - hvor); h += x * (1.0f + hvor); };
	const auto lyder = [&](Lag l) { return naa[l] > 0.004f; };
	// ørkenen: når sanden raser nedover en sanddyne, synger den, en dyp tone som kommer og går av og til
	if (lyder(DYNE))
	{
		if (dyneTid <= 0.0f) { if (--dyneVent <= 0) { dyneVent = Sekunder(16.0f, 38.0f); dyneTid = 1.0f; } }
		else { dyneTid -= 1.0f / (7.0f * T); const float d = std::sin(std::max(0.0f, dyneTid) * RUNDT * 0.5f); dyneFase += (78.0f + 9.0f * d) / T; if (dyneFase >= 1.0f) dyneFase -= 1.0f; const float w = dyneFase * RUNDT; legg((std::sin(w) + 0.45f * std::sin(2.0f * w) + 0.2f * std::sin(3.0f * w)) * d * d * naa[DYNE] * STYRKE_DYNE, 0.25f); }
	}
	// regnskogen om dagen: sikader som skjelver og svinger, og en fugl med lange, bøyde fløyt
	if (lyder(SIKADE))
	{
		sikPuls += 41.0f / T; if (sikPuls >= 1.0f) sikPuls -= 1.0f; sikKor += 0.11f / T; if (sikKor >= 1.0f) sikKor -= 1.0f;
		const float k = RUNDT * 4300.0f / T; sikLav += k * sikBaand; sikBaand += k * (Stoy() - sikLav - 0.16f * sikBaand);
		const float skjelv = 0.55f + 0.45f * std::sin(sikPuls * RUNDT), kor = std::sin(sikKor * RUNDT); legg(sikBaand * skjelv * (0.65f + 0.35f * kor) * naa[SIKADE] * STYRKE_SIKADE, 0.5f * kor);
	}
	if (lyder(FUGL))
	{
		if (--fugl.vent <= 0)
		{
			if (fugl.igjen <= 0) { fugl.igjen = 2 + int(Null1() * 4.0f); fugl.grunn = Mellom(780.0f, 1500.0f); fugl.side = Mellom(-0.8f, 0.8f); }
			--fugl.igjen; const bool opp = fugl.igjen % 2 == 0; Start(fugl, fugl.grunn * (opp ? 0.8f : 1.25f), Mellom(0.6f, 1.0f), opp ? 1.0000200f : 0.9999780f); fugl.vent = fugl.igjen > 0 ? Sekunder(0.42f, 0.60f) : Sekunder(4.0f, 13.0f);
		}
		legg(Spill(fugl, 1.0f / 2600.0f, 0.99988f) * naa[FUGL] * STYRKE_FUGL, fugl.side);
	}
	// om natten: to trefrosker som svarer hverandre
	if (lyder(FROSK)) for (int i = 0; i < 2; ++i)
	{
		Tone& f = frosk[i]; if (--f.vent <= 0) { if (f.igjen <= 0) { f.igjen = 5 + int(Null1() * 9.0f); f.side = i ? 0.65f : -0.55f; } --f.igjen; Start(f, (i ? 2350.0f : 1980.0f) * Mellom(0.99f, 1.01f), Mellom(0.7f, 1.0f), 1.0000300f); f.vent = f.igjen > 0 ? Sekunder(0.24f, 0.30f) : Sekunder(1.5f, 6.0f); }
		legg(Spill(f, 1.0f / 300.0f, 0.99930f) * naa[FROSK] * STYRKE_FROSK, f.side);
	}
	// det drypper alltid fra bladene
	if (lyder(DRYPP))
	{
		if (--drypp.vent <= 0) { drypp.vent = Sekunder(0.12f, 1.5f); drypp.side = Mellom(-0.9f, 0.9f); const float x = Null1(); Start(drypp, Mellom(900.0f, 2100.0f), 0.2f + 0.8f * x * x, 1.00012f); }
		legg(Spill(drypp, 1.0f / 60.0f, 0.99840f) * naa[DRYPP] * STYRKE_DRYPP, drypp.side);
	}
	// kildelandet: vann som koker, og damp som siver
	if (lyder(BOBLER))
	{
		const float g = naa[BOBLER], hvor = side * 0.7f; float x = 0.0f;
		for (Tone& b : boble) { if (--b.vent <= 0) { b.vent = Sekunder(0.05f, 0.42f); const float y = Null1(); Start(b, Mellom(130.0f, 420.0f), 0.25f + 0.75f * y * y, 1.00022f); } x += Spill(b, 1.0f / 220.0f, 0.99890f); }
		legg(x * g * STYRKE_BOBLE, hvor); pust += (Stoy() - pust) * 0.30f; pustBunn += (pust - pustBunn) * 0.10f;
		legg((pust - pustBunn) * g * STYRKE_PUST, hvor);
	}
	// den nærmeste geysiren: en dyp rumling som varsler, og så et brus. Følger klokka i bygda, så det som høres, er det som synes
	if (lyder(GEYSIR)) { const float trykk = std::min(1.0f, naa[GEYSIR]); geyLav += (Stoy() - geyLav) * (0.05f + 0.20f * trykk); geyBunn += (geyLav - geyBunn) * 0.012f; legg((geyLav - geyBunn) * trykk * STYRKE_GEYSIR, geySide * 0.7f); }
	// saltsletta: nesten stille. Et tynt plystr i krystallene når vinden tar tak, og salt som sprekker i varmen
	if (lyder(SALT))
	{
		const float g = naa[SALT]; if (--plystVent <= 0) { plystVent = Sekunder(2.5f, 7.0f); plystTil = Null1() < 0.55f ? Mellom(0.3f, 1.0f) : 0.0f; plystMaal = Mellom(1150.0f, 1900.0f); if (plystHz <= 0.0f) plystHz = plystMaal; }
		plystStyrke += (plystTil - plystStyrke) / (1.3f * T); plystHz += (plystMaal - plystHz) / (2.2f * T); const float k = RUNDT * plystHz / T; plystLav += k * plystBaand; plystBaand += k * (Stoy() - plystLav - 0.05f * plystBaand); legg(plystBaand * plystStyrke * g * STYRKE_PLYST, 0.3f);
		if (--knitter.vent <= 0) { if (knitter.igjen <= 0) { knitter.igjen = 1 + int(Null1() * 6.0f); knitter.side = Mellom(-0.9f, 0.9f); } --knitter.igjen; Start(knitter, Mellom(2600.0f, 5200.0f), Mellom(0.3f, 1.0f), 1.0f); knitter.vent = knitter.igjen > 0 ? Sekunder(0.03f, 0.14f) : Sekunder(1.6f, 7.0f); }
		legg(Spill(knitter, 1.0f / 12.0f, 0.9900f) * g * STYRKE_KNITTER, knitter.side);
	}
}
}
