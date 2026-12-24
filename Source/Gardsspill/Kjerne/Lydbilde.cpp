// Naturen og musikken som går hele tiden. Se Klang.h
#include "Klang.h"

#include "Kart.h"

#include <algorithm>
#include <cmath>

namespace klang
{
namespace
{
constexpr double RUNDT = 6.283185307179586;
constexpr float RUNDTF = 6.2831853f, T = float(TAKT);
float Hz(int midi) { return 440.0f * std::pow(2.0f, float(midi - 69) / 12.0f); }
float Klem(float x, float a, float b) { return std::min(b, std::max(a, x)); }

// ------------------------------------------------ notene
// Alt er skrevet for dette spillet. Tallene er åttedeler, 0 er å la forrige tone klinge.
struct Akkord { int bass, a, b, c; };
constexpr Akkord G{43, 59, 62, 67}, Em{40, 59, 64, 67}, C{36, 60, 64, 67}, D{38, 57, 62, 66}, Bm{47, 59, 62, 66}, Am{45, 57, 60, 64}, B7{47, 57, 63, 66};
constexpr int MAKS = 8;
struct Takten { int tone[MAKS]; Akkord akkord; };

constexpr Takten DAG[24] = {
	{{71, 0, 0, 72, 74, 0}, G}, {{76, 0, 0, 74, 71, 0}, Em}, {{72, 0, 0, 74, 76, 0}, C}, {{74, 0, 0, 0, 69, 0}, D}, {{71, 0, 0, 72, 74, 0}, G}, {{79, 0, 0, 78, 76, 0}, Em}, {{74, 0, 72, 0, 69, 0}, D}, {{67, 0, 0, 0, 0, 0}, G},
	{{71, 0, 0, 72, 74, 0}, G}, {{76, 0, 0, 74, 71, 0}, Em}, {{72, 0, 0, 74, 76, 0}, C}, {{74, 0, 76, 0, 78, 0}, D}, {{79, 0, 0, 78, 76, 0}, G}, {{76, 0, 74, 0, 71, 0}, Em}, {{72, 0, 71, 0, 69, 0}, D}, {{67, 0, 0, 0, 0, 0}, G},
	{{76, 0, 0, 78, 79, 0}, Em}, {{78, 0, 0, 74, 71, 0}, Bm}, {{76, 0, 0, 74, 72, 0}, C}, {{74, 0, 0, 0, 71, 0}, G}, {{72, 0, 0, 71, 69, 0}, Am}, {{71, 0, 0, 69, 67, 0}, Em}, {{64, 0, 67, 0, 72, 0}, C}, {{69, 0, 0, 0, 0, 0}, D}};
constexpr Takten NATT[16] = {
	{{71, 0, 0, 0, 67, 0}, Em}, {{64, 0, 0, 0, 67, 0}, C}, {{71, 0, 0, 69, 67, 0}, G}, {{66, 0, 0, 0, 0, 0}, D}, {{71, 0, 0, 0, 76, 0}, Em}, {{72, 0, 0, 0, 67, 0}, C}, {{69, 0, 0, 72, 71, 0}, Am}, {{66, 0, 0, 0, 0, 0}, B7},
	{{72, 0, 0, 71, 69, 0}, Am}, {{71, 0, 0, 0, 67, 0}, Em}, {{67, 0, 0, 69, 71, 0}, C}, {{74, 0, 0, 0, 0, 0}, G}, {{72, 0, 71, 0, 69, 0}, Am}, {{67, 0, 0, 0, 64, 0}, Em}, {{66, 0, 0, 0, 63, 0}, B7}, {{64, 0, 0, 0, 0, 0}, Em}};
// Hovedmelodien i spillet. Den begynner med det samme springet som dagens melodi faller ned igjen fra
constexpr Takten FORSIDE[24] = {
	{{0}, G}, {{0}, Em}, {{0}, C}, {{0, 0, 0, 0, 62, 0}, D},
	{{67, 0, 71, 0, 74, 0}, G}, {{76, 0, 0, 0, 74, 0}, Em}, {{72, 0, 76, 0, 79, 0}, C}, {{78, 0, 0, 0, 74, 0}, D}, {{79, 0, 0, 78, 76, 0}, Em}, {{74, 0, 0, 0, 71, 0}, G}, {{72, 0, 71, 0, 69, 0}, D}, {{67, 0, 0, 0, 0, 0}, G},
	{{76, 0, 0, 74, 72, 0}, C}, {{74, 0, 0, 0, 67, 0}, G}, {{72, 0, 0, 71, 69, 0}, Am}, {{71, 0, 0, 0, 0, 0}, Em}, {{76, 0, 0, 78, 79, 0}, C}, {{81, 0, 0, 79, 78, 0}, D}, {{79, 0, 76, 0, 74, 0}, Em}, {{78, 0, 0, 0, 0, 0}, D},
	{{79, 0, 0, 0, 74, 0}, G}, {{76, 0, 0, 0, 72, 0}, C}, {{74, 0, 0, 72, 69, 0}, D}, {{67, 0, 0, 0, 0, 0}, G}};
constexpr Takten SORG[12] = {
	{{64, 0, 0, 0, 67, 0}, Em}, {{72, 0, 0, 0, 71, 0}, C}, {{67, 0, 0, 0, 0, 0}, G}, {{69, 0, 0, 0, 66, 0}, D}, {{67, 0, 0, 0, 64, 0}, Em}, {{60, 0, 0, 0, 64, 0}, C}, {{69, 0, 0, 0, 72, 0}, Am}, {{71, 0, 0, 0, 0, 0}, B7},
	{{76, 0, 0, 0, 74, 0}, Em}, {{72, 0, 0, 0, 67, 0}, C}, {{69, 0, 0, 0, 66, 0}, B7}, {{64, 0, 0, 0, 0, 0}, Em}};
constexpr Takten FARE[8] = {
	{{64, 0, 0, 67, 0, 0, 71, 0}, Em}, {{70, 0, 0, 0, 69, 0, 67, 0}, Em}, {{64, 0, 0, 67, 0, 0, 72, 0}, C}, {{71, 0, 0, 0, 0, 0, 0, 0}, Em}, {{76, 0, 0, 74, 0, 0, 72, 0}, Am}, {{71, 0, 0, 69, 0, 0, 67, 0}, Em}, {{66, 0, 0, 69, 0, 0, 72, 0}, B7}, {{71, 0, 0, 0, 66, 0, 0, 0}, B7}};

// En dans i tre og tre. Hver halvdel spilles to ganger
constexpr Takten FEST[16] = {
	{{74, 71, 67, 71, 74, 79}, G}, {{76, 72, 67, 72, 76, 79}, C}, {{78, 74, 69, 74, 78, 81}, D}, {{79, 0, 74, 71, 0, 67}, G}, {{74, 71, 67, 71, 74, 79}, G}, {{76, 0, 79, 76, 72, 69}, Am}, {{74, 78, 76, 74, 72, 69}, D}, {{67, 0, 71, 67, 0, 0}, G},
	{{79, 0, 83, 81, 79, 76}, Em}, {{78, 0, 74, 71, 0, 74}, Bm}, {{76, 79, 76, 72, 76, 79}, C}, {{78, 76, 74, 69, 0, 0}, D}, {{79, 0, 83, 81, 79, 76}, Em}, {{74, 71, 67, 71, 74, 76}, G}, {{72, 76, 74, 72, 71, 69}, D}, {{67, 0, 67, 67, 0, 0}, G}};

struct Notene { const Takten* takter; int steg /* i takten */, slag /* i minuttet */, deler; int form[6]; /* hvor hver del på åtte takter begynner */ int antall; float pauseMin, pauseMaks, ut; /* sekunder å tone ut på når noe annet skal spilles */ };
constexpr Notene NOTER[int(Stykke::Antall)] = {
	{DAG, 6, 92, 4, {0, 8, 16, 8}, 32, 18.0f, 32.0f, 2.5f},
	{NATT, 6, 66, 2, {0, 8}, 16, 6.0f, 10.0f, 2.5f},
	{FORSIDE, 6, 84, 4, {0, 8, 16, 8}, 32, 0, 0, 1.6f}, // se Takt: formen er 4, 8, 8, 8 og 4 takter
	{SORG, 6, 54, 2, {0, 8}, 12, 5.0f, 8.0f, 3.0f},
	{FARE, 8, 126, 2, {0, 0}, 16, 0, 0, 2.0f},
	{FEST, 6, 168, 4, {0, 0, 8, 8}, 32, 2.0f, 4.0f, 1.8f}};
constexpr int EKKO = TAKT / 3;
constexpr Stykke STARTEN[2] = {Stykke::Forside, Stykke::Fare}; // disse skal høres med en gang

// Hvilken takt i notene som spilles, og hvilken del av stykket det er
const Takten& Takt(Stykke s, int nr, int& del)
{
	const Notene& n = NOTER[int(s)];
	if (s == Stykke::Forside) { del = nr < 4 ? 0 : nr < 12 ? 1 : nr < 20 ? 2 : nr < 28 ? 3 : 4; return n.takter[nr < 20 ? nr : nr < 28 ? nr - 16 : nr - 8]; }
	del = nr / 8; return n.takter[n.form[del] + nr % 8];
}
}

Lydbilde::Lydbilde(uint32_t fro) : land(fro * 2654435761u + 11u), r(fro * 747796405u + 3u), ekkoV(size_t(EKKO), 0.0f), ekkoH(size_t(EKKO), 0.0f)
{
	pause = TAKT * 2; ugleVent = TAKT * 6;
	for (int i = 0; i < 3; ++i) fuglVent[i] = int(T * r.Mellom(0.5f, 5.0f));
}

void Lydbilde::Sett(const Omgivelser& o, float nyNatur, float nyMusikk, Stykke nytt)
{
	maalNatur = Klem(nyNatur, 0.0f, 1.0f); maalMusikk = Klem(nyMusikk, 0.0f, 1.0f); maalStykke = nytt;
	// Hvor mye som høres av hvert lag i hvert biom. Rekkefølgen er som i gard::Biom:
	//                            Skog   Eng    Fjell  Myr    Lauv   Kyst   Tundra Blomst Kløft  Aske   Kjempe Ørken  Regnsk Kilder Salt
	constexpr float vind[] = {    0.00f, 0.10f, 0.30f, 0.05f, 0.00f, 0.20f, 0.35f, 0.05f, 0.30f, 0.20f, 0.00f, 0.45f, 0.00f, 0.15f, 0.35f};
	constexpr float hul[] = {     0.00f, 0.00f, 0.55f, 0.00f, 0.00f, 0.10f, 0.90f, 0.00f, 1.00f, 0.45f, 0.00f, 0.50f, 0.00f, 0.10f, 0.45f};
	constexpr float fugl[] = {    1.00f, 0.75f, 0.30f, 0.55f, 1.15f, 0.25f, 0.06f, 1.10f, 0.15f, 0.00f, 0.80f, 0.08f, 0.55f, 0.12f, 0.04f};
	constexpr float frosk[] = {   0.00f, 0.00f, 0.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.10f, 0.00f, 0.20f, 0.05f, 0.00f};
	constexpr float insekt[] = {  0.10f, 0.70f, 0.00f, 0.45f, 0.15f, 0.00f, 0.00f, 1.00f, 0.45f, 0.00f, 0.05f, 0.20f, 0.60f, 0.05f, 0.00f};
	constexpr float siriss[] = {  1.00f, 1.20f, 0.20f, 0.60f, 1.00f, 0.25f, 0.00f, 1.20f, 0.70f, 0.00f, 0.70f, 0.60f, 1.30f, 0.30f, 0.00f};
	constexpr float ugle[] = {    1.00f, 0.15f, 0.20f, 0.30f, 1.00f, 0.00f, 0.00f, 0.30f, 0.10f, 0.00f, 1.20f, 0.05f, 0.10f, 0.10f, 0.00f};
	float sum = 0.0f; for (const float x : o.biom) sum += x;
	const auto her = [&](const float (&tall)[BIOMPLASS]) { if (sum <= 0.0f) return tall[0]; float x = 0.0f; for (int i = 0; i < BIOMSLAG; ++i) x += tall[i] * o.biom[i]; return x / sum; };
	const auto del = [&](gard::Biom b) { return sum > 0.0f ? o.biom[int(b)] / sum : 0.0f; };
	const float dag = 1.0f - o.natt, sommer = 1.0f - o.vinter, kyst = std::min(1.0f, del(gard::Biom::Kyst) * 1.6f);
	maal[VIND] = (0.25f + 0.75f * o.skog) * (1.0f - 0.35f * o.natt) + her(vind);
	maal[HUL] = std::min(1.0f, her(hul) + 0.30f * o.vinter);
	maal[BEKK] = o.vann * (1.0f - kyst) * (1.0f - 0.65f * o.vinter);
	maal[BOLGER] = kyst * (0.35f + 0.65f * o.vann);
	maal[BAAL] = o.baal; maal[BRANN] = o.brann;
	maal[FUGLER] = (dag < 0.5f ? 0.0f : dag) * (0.25f + 0.75f * o.skog) * her(fugl) * (1.0f - 0.80f * o.vinter) * (1.0f - o.brann);
	maal[MAAKER] = kyst * dag * (1.0f - 0.5f * o.vinter);
	maal[FROSK] = her(frosk) * sommer * (0.30f + 0.70f * o.natt);
	maal[INSEKT] = her(insekt) * sommer * dag;
	maal[RUMLE] = del(gard::Biom::Aske);
	maal[SIRISS] = her(siriss) * sommer * o.natt;
	maal[UGLE] = her(ugle) * o.natt * o.skog * (1.0f - o.brann);
	// uvær: dyrene tier, og vinden tar i
	maal[FOLKELIV] = Klem(o.folkeliv, 0.0f, 1.0f) * (1.0f - 0.75f * o.natt);
	maal[REGN] = Klem(o.regn, 0.0f, 1.0f); maal[STORM] = Klem(o.storm, 0.0f, 1.0f); const float uvaer = std::max(maal[REGN], maal[STORM]);
	for (int i : {FUGLER, INSEKT, SIRISS, UGLE}) maal[i] *= 1.0f - std::min(1.0f, uvaer * 1.25f);
	land.Sett(o.land, o.natt, o.vinter, uvaer); maal[MAAKER] *= 1.0f - 0.6f * uvaer; maal[FROSK] *= 1.0f - maal[STORM]; maal[VIND] += 1.3f * maal[STORM] + 0.2f * maal[REGN]; maal[HUL] = std::min(1.2f, maal[HUL] + 0.55f * maal[STORM]); maal[BOLGER] *= 1.0f + 0.7f * maal[STORM]; maal[BEKK] *= 1.0f + 0.4f * maal[REGN];
}

// ------------------------------------------------ musikken
// klang: 0 er harpestreng, 1 er fløyte, 2 er spilledåse, 3 er bass, 4 er tromme, 5 er fele
void Lydbilde::Slaa(int midi, float styrke, float sekunder, int klang, float side)
{
	Tone* valgt = &toner[0];
	for (Tone& t : toner) if (t.styrke < valgt->styrke) valgt = &t; // den svakeste gir plass
	const bool holdt = klang == 1 || klang == 5;
	*valgt = Tone(); valgt->skritt = double(Hz(midi)) / TAKT; valgt->styrke = styrke; valgt->klang = klang; valgt->side = side;
	valgt->lengde = sekunder * T; valgt->fall = holdt ? 1.0f : std::exp(-1.0f / valgt->lengde); valgt->inn = klang == 1 ? 2600.0f : klang == 5 ? 3400.0f : klang == 3 ? 260.0f : klang == 4 ? 30.0f : 70.0f;
}

void Lydbilde::Steget()
{
	const Notene& noter = NOTER[int(stykke)]; const int s = steg % noter.steg; int del = 0; const Takten& na = Takt(stykke, steg / noter.steg, del); const Akkord& a = na.akkord; const int m = na.tone[s];
	const float roing = r.Mellom(0.88f, 1.0f), steget = 60.0f / float(noter.slag * 2); // ikke helt likt hver gang, som et menneske
	int lengde = 1; while (s + lengde < noter.steg && !na.tone[s + lengde]) ++lengde;
	const float sek = float(lengde) * steget * 0.94f; const int bass = a.bass < 40 ? a.bass + 12 : a.bass;
	switch (stykke)
	{
	case Stykke::Natt:
		if (m) Slaa(m + 12, 0.20f * roing, 0.75f, 2, 0.12f);
		if (s == 0) Slaa(a.bass + 12, 0.17f, 1.0f, 3, 0.0f);
		if (s == 2) Slaa(a.a, 0.075f * roing, 0.8f, 0, -0.35f);
		if (s == 3 && del >= 1) Slaa(a.b, 0.06f * roing, 0.8f, 0, 0.3f);
		if (s == 4) Slaa(a.c, 0.07f * roing, 0.8f, 0, -0.2f);
		break;
	case Stykke::Forside: // brutte akkorder først, så harpe, så fløyte og fele sammen
		if (s == 0) Slaa(bass, 0.20f, 0.9f, 3, 0.0f);
		{ const int rekke[6] = {a.bass + 24 > 66 ? a.bass + 12 : a.bass + 24, a.a, a.b, a.c, a.b, a.a}; Slaa(rekke[s], (del == 0 || del == 4 ? 0.085f : 0.055f) * roing, 0.55f, 0, s % 2 ? 0.35f : -0.35f); }
		if (m && del != 0) Slaa(m, 0.19f * roing, 0.60f, 0, 0.08f);
		if (m && del == 0) Slaa(m, 0.14f, 0.60f, 0, 0.08f);
		if (m && del >= 2 && del <= 3) Slaa(del == 3 ? m + 12 : m, del == 3 ? 0.050f : 0.085f, sek, 1, 0.3f);
		if (m && del == 3) Slaa(m, 0.055f, sek, 5, -0.25f);
		if (s == 0 && del >= 2) { Slaa(a.b, 0.026f, steget * 5.7f, 5, -0.5f); Slaa(a.c, 0.022f, steget * 5.7f, 5, 0.5f); }
		break;
	case Stykke::Sorg: // bare det som trengs: én fløyte, og en harpe som går sakte under
		if (m) Slaa(m, 0.12f, sek, 1, 0.1f);
		if (s == 0) Slaa(bass, 0.15f, 1.5f, 3, 0.0f);
		if (s == 2) Slaa(a.a, 0.070f * roing, 1.1f, 0, -0.3f);
		if (s == 4) Slaa(a.b, 0.060f * roing, 1.1f, 0, 0.3f);
		if (s == 0 && del == 1) Slaa(a.c, 0.030f, steget * 5.7f, 5, -0.3f);
		break;
	case Stykke::Fare: // tre, tre, to: trommene løper, og fela drar oppover
		if (s == 0 || s == 3 || s == 6) { Slaa(36, s == 0 ? 0.40f : 0.28f, 0.11f, 4, 0.0f); Slaa(bass, 0.20f, 0.22f, 3, 0.0f); }
		else Slaa(48, 0.055f * roing, 0.035f, 4, s % 2 ? 0.4f : -0.4f);
		if (s % 2 == 1) Slaa(bass + 12, 0.045f, 0.14f, 0, 0.3f);
		if (m) { Slaa(m, 0.080f, sek, 5, -0.15f); if (del == 1) Slaa(m - 12, 0.060f, sek, 5, 0.3f); }
		break;
	case Stykke::Fest: // fela leder, fløyta blir med andre gang, og folk klapper på toeren
		if (m) { Slaa(m, 0.085f * roing, std::min(sek, steget * 1.7f), 5, -0.2f); if (del % 2) Slaa(m + 12, 0.040f, std::min(sek, steget * 1.5f), 1, 0.35f); else Slaa(m, 0.075f * roing, 0.18f, 0, 0.3f); }
		if (s == 0) { Slaa(bass, 0.22f, 0.24f, 3, 0.0f); Slaa(40, 0.26f, 0.09f, 4, 0.0f); }
		if (s == 3) { Slaa(bass + 7, 0.16f, 0.20f, 3, 0.0f); Slaa(60, 0.10f * roing, 0.030f, 4, 0.25f); }
		if (s == 2 || s == 5) { Slaa(a.a, 0.060f * roing, 0.14f, 0, -0.4f); Slaa(a.b, 0.055f * roing, 0.14f, 0, -0.3f); }
		break;
	default: // dagen
		if (m)
		{
			if (del != 2) Slaa(m, 0.20f * roing, 0.42f, 0, 0.1f);
			if (del >= 1) Slaa(del == 2 ? m : m + 12, del == 2 ? 0.115f : 0.040f, sek, 1, del == 2 ? 0.15f : 0.4f); // fløyta svarer, og leder den midterste delen
		}
		if (s == 0) Slaa(bass, 0.21f, 0.55f, 3, 0.0f);
		if (s == 2 || s == 4) { Slaa(a.a, 0.065f * roing, 0.28f, 0, -0.35f); Slaa(a.b, 0.060f * roing, 0.28f, 0, -0.25f); if (s == 4) Slaa(a.c, 0.055f, 0.28f, 0, -0.3f); }
		if (del >= 2 && s % 2 == 1) Slaa(s == 3 ? a.c : a.b, 0.032f * roing, 0.22f, 0, 0.45f);
	}
	if (++steg >= noter.steg * noter.antall) { steg = 0; pause = int(T * r.Mellom(noter.pauseMin, noter.pauseMaks)); if (stykke == Stykke::Forside) pause = TAKT * 3; } // la skogen høres litt
}

void Lydbilde::Musikken(float& v, float& h)
{
	// Skal noe annet spilles, tones melodien ut, og den neste begynner etter et pust. Fare venter ikke
	if (stykke != maalStykke)
	{
		const bool haster = maalStykke == STARTEN[0] || maalStykke == STARTEN[1]; toning -= 1.0f / ((haster ? 0.6f : NOTER[int(stykke)].ut) * T);
		if (toning <= 0.0f || pause > 0) { stykke = maalStykke; toning = 1.0f; steg = 0; prove = 0; pause = haster ? TAKT / 5 : TAKT * 3 / 2; for (Tone& t : toner) t.styrke = 0.0f; }
	}
	else toning = std::min(1.0f, toning + 1.0f / T);
	if (pause > 0) { --pause; prove = 0; }
	else { if (prove == 0) Steget(); prove = (prove + 1) % (TAKT * 60 / (NOTER[int(stykke)].slag * 2)); }

	float sv = 0.0f, sh = 0.0f;
	for (Tone& t : toner)
	{
		if (t.styrke < 0.0004f) { t.styrke = 0.0f; continue; }
		t.alder += 1.0f; t.fase += t.skritt; if (t.fase >= 1.0) t.fase -= 1.0;
		const float f = float(t.fase) * RUNDTF; float x = 0.0f, e = std::min(1.0f, t.alder / t.inn);
		if (t.klang == 1 || t.klang == 5)
		{
			// fløyte og fele: myk inn, litt vibrato, og ut igjen når tonen er over
			const float ut1 = (t.lengde - t.alder) / 3200.0f; if (ut1 <= 0.0f) { t.styrke = 0.0f; continue; }
			t.fase += t.skritt * 0.0035 * std::sin(double(t.alder) / TAKT * 5.2 * RUNDT) * std::min(1.0, double(t.alder) / 14000.0); e *= std::min(1.0f, ut1);
			if (t.klang == 1) x = std::sin(f) + 0.22f * std::sin(2.0f * f) + 0.07f * std::sin(3.0f * f) + 0.035f * r.Stoy();
			else x = 0.75f * std::sin(f) + 0.50f * std::sin(2.0f * f) + 0.34f * std::sin(3.0f * f) + 0.20f * std::sin(4.0f * f) + 0.13f * std::sin(5.0f * f) + 0.02f * r.Stoy();
		}
		else if (t.klang == 4) { t.styrke *= t.fall; t.fase += t.skritt * 1.6 * std::exp(-double(t.alder) / 700.0); x = std::sin(f) + 0.45f * r.Stoy() * std::exp(-t.alder / 260.0f); }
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
	v = h = 0.0f; land.Neste(v, h); const auto legg = [&](float x, float side) { v += x * (1.0f - side); h += x * (1.0f + side); };
	// vind i løvet: mykt sus i to lag, og kast som kommer og går
	if (--kastIgjen <= 0) { kastMaal = r.Mellom(0.15f, 1.0f); kastIgjen = int(T * r.Mellom(2.0f, 6.0f)); hulMaal = r.Mellom(300.0f, 620.0f); }
	kast += (kastMaal - kast) * (1.0f / (1.8f * T));
	const float aapen = 0.025f + 0.055f * kast, sus = naa[VIND] * (0.35f + 0.65f * kast), sv = r.Stoy(), sh = r.Stoy();
	vindV += (sv - vindV) * aapen; vindH += (sh - vindH) * aapen; vindV2 += (vindV - vindV2) * 0.006f; vindH2 += (vindH - vindH2) * 0.006f; // tar bort rumlingen
	v += (vindV - vindV2) * sus * 0.42f; h += (vindH - vindH2) * sus * 0.42f;
	// vind som uler rundt nakne steiner og over åpent land
	if (naa[HUL] > 0.002f)
	{
		hulHz += (hulMaal - hulHz) * (1.0f / (2.2f * T)); const float g = naa[HUL] * kast * kast * 0.055f;
		for (int i = 0; i < 2; ++i) { const float k = RUNDTF * hulHz * (i ? 1.34f : 1.0f) / T; hulLav[i] += k * hulBaand[i]; hulBaand[i] += k * ((i ? sh : sv) - hulLav[i] - 0.05f * hulBaand[i]); legg(hulBaand[i] * g, i ? 0.4f : -0.4f); }
	}
	// bekken: jevnt rislende, med bobler
	if (naa[BEKK] > 0.002f)
	{
		bekkV += (r.Stoy() - bekkV) * 0.16f; bekkH += (r.Stoy() - bekkH) * 0.16f; bekkBunn += ((bekkV + bekkH) * 0.5f - bekkBunn) * 0.045f;
		v += (bekkV - bekkBunn) * naa[BEKK] * 0.115f * (1.0f - 0.6f * land.ElvSide()); h += (bekkH - bekkBunn) * naa[BEKK] * 0.115f * (1.0f + 0.6f * land.ElvSide());
		if (boble < 0.01f && r.Null1() < 14.0f / T) { boble = r.Mellom(0.3f, 1.0f); bobleHz = r.Mellom(420.0f, 1150.0f); bobleSide = r.Mellom(-0.7f, 0.7f); bobleFase = 0.0; }
		if (boble >= 0.01f) { bobleFase += double(bobleHz) / TAKT; bobleFase -= std::floor(bobleFase); bobleHz *= 1.00009f; boble *= 0.9988f; legg(std::sin(float(bobleFase) * RUNDTF) * boble * naa[BEKK] * 0.050f, bobleSide); }
	}
	// sjøen: bølger som bygger seg opp, bryter og trekker seg tilbake
	if (naa[BOLGER] > 0.002f)
	{
		bolgeTid += 1.0 / TAKT; if (bolgeTid >= 7.4) bolgeTid -= 7.4; const float t = float(bolgeTid) / 7.4f; const auto bolge = [](float x) { x -= std::floor(x); return x < 0.38f ? (x / 0.38f) * (x / 0.38f) : std::exp(-(x - 0.38f) * 4.6f); };
		const float a = bolge(t), b = bolge(t + 0.43f) * 0.7f, f = 0.02f + 0.13f * std::max(a, b);
		bolgeV += (sv - bolgeV) * f; bolgeH += (sh - bolgeH) * f; bolgeMyk += ((bolgeV + bolgeH) * 0.5f - bolgeMyk) * 0.008f;
		v += (bolgeV - bolgeMyk) * (0.10f + a + 0.4f * b) * naa[BOLGER] * 0.20f * (1.0f - 0.5f * land.HavSide()); h += (bolgeH - bolgeMyk) * (0.10f + 0.4f * a + b) * naa[BOLGER] * 0.20f * (1.0f + 0.5f * land.HavSide());
	}
	// bålet: dyp glo, og knitring i små smell. Et hus som brenner, er det samme, bare mye større
	const float varme = std::max(naa[BAAL], naa[BRANN]);
	if (varme > 0.002f)
	{
		glo += (r.Stoy() - glo) * 0.018f; glo2 += (glo - glo2) * 0.004f; const float g = (glo - glo2) * (naa[BAAL] * 0.55f + naa[BRANN] * 1.5f); v += g; h += g;
		if (r.Null1() < (9.0f + 34.0f * naa[BRANN]) / T)
			for (Knitter& k : knitter) if (k.styrke < 0.002f) { const float x = r.Null1(); k.styrke = 0.10f + 0.9f * x * x * x; k.fall = std::exp(-1.0f / (r.Mellom(0.0008f, 0.005f) * T)); k.side = r.Mellom(-0.4f, 0.4f); k.a = r.Mellom(0.12f, 0.5f); break; }
		for (Knitter& k : knitter) if (k.styrke >= 0.002f) { k.styrke *= k.fall; k.b1 += (r.Stoy() - k.b1) * k.a; k.b2 += (k.b1 - k.b2) * 0.05f; legg((k.b1 - k.b2) * k.styrke * varme * 0.42f, k.side); }
		if (naa[BRANN] > 0.002f) { ild += (sv - ild) * 0.075f; ild2 += (ild - ild2) * 0.012f; legg((ild - ild2) * naa[BRANN] * 0.34f * (0.75f + 0.25f * std::sin(float(bolgeTid) + kast * 9.0f)), 0.0f); }
	}
	// en annen by like ved: et sorl av stemmer uten ord, og noen som hamrer et sted
	if (naa[FOLKELIV] > 0.002f)
	{
		const float g = naa[FOLKELIV]; int nr = 0;
		for (Sorl& s : sorl)
		{
			if (--s.igjen <= 0) { s.igjen = int(T * r.Mellom(0.10f, 0.26f)); const bool sier = r.Null1() < 0.62f; s.maal = sier ? r.Mellom(0.4f, 1.0f) : 0.0f; if (!sier) s.igjen *= 3; s.maalHz = (nr % 2 ? 205.0f : 122.0f) * (1.0f + 0.07f * float(nr)) * r.Mellom(0.86f, 1.20f); s.a = r.Mellom(350.0f, 760.0f); s.b = r.Mellom(900.0f, 1900.0f); }
			s.styrke += (s.maal - s.styrke) * 0.0009f; s.hz += (s.maalHz - s.hz) * 0.0006f; s.fase += s.hz / T; if (s.fase >= 1.0f) s.fase -= 1.0f; const float inn = 1.0f - 2.0f * s.fase; float x = 0.0f;
			for (int k = 0; k < 2; ++k) { const float f = RUNDTF * (k ? s.b : s.a) / T; s.lav[k] += f * s.baand[k]; s.baand[k] += f * (inn - s.lav[k] - 0.25f * s.baand[k]); x += s.baand[k] * (k ? 0.10f : 0.20f); }
			legg(x * s.styrke * g * 0.130f, -0.8f + 0.4f * float(nr++));
		}
		if (--dunkVent <= 0) { if (dunkIgjen <= 0) { dunkIgjen = 3 + int(r.Null1() * 5.0f); dunkHz = r.Mellom(240.0f, 420.0f); dunkSide = r.Mellom(-0.7f, 0.7f); dunkVent = int(T * r.Mellom(1.5f, 5.0f)); } else { --dunkIgjen; dunk = 1.0f; dunkFase = 0.0f; dunkVent = int(T * r.Mellom(0.36f, 0.42f)); } }
		if (dunk > 0.001f) { dunkFase += dunkHz / T; if (dunkFase >= 1.0f) dunkFase -= 1.0f; dunk *= 0.9991f; legg((std::sin(dunkFase * RUNDTF) + 0.3f * r.Stoy() * dunk) * dunk * g * 0.050f, dunkSide); }
	}
	// regn: et tett sus, og dråper som treffer blader og tak
	if (naa[REGN] > 0.002f)
	{
		const float g = naa[REGN], tett = 0.22f + 0.30f * g; regnV += (r.Stoy() - regnV) * tett; regnH += (r.Stoy() - regnH) * tett; regnBunn += ((regnV + regnH) * 0.5f - regnBunn) * 0.06f; const float s = g * (0.35f + 0.65f * g) * 0.085f;
		v += (regnV - regnBunn) * s; h += (regnH - regnBunn) * s;
		if (r.Null1() < (12.0f + 60.0f * g) / T) for (Draape& d : draaper) if (d.styrke < 0.003f) { const float x = r.Null1(); d.styrke = 0.15f + 0.85f * x * x; d.skritt = r.Mellom(900.0f, 3400.0f) / T; d.fase = 0.0f; d.side = r.Mellom(-0.9f, 0.9f); break; }
		for (Draape& d : draaper) if (d.styrke >= 0.003f) { d.fase += d.skritt; if (d.fase >= 1.0f) d.fase -= 1.0f; d.styrke *= 0.9945f; legg(std::sin(d.fase * RUNDTF) * d.styrke * (0.35f + 0.65f * g) * 0.030f, d.side); }
	}
	// stormen: dype vindkast som presser på
	if (naa[STORM] > 0.002f)
	{
		const float k = RUNDTF * (110.0f + 170.0f * kast) / T, g = naa[STORM] * (0.25f + 0.75f * kast) * 0.10f;
		for (int i = 0; i < 2; ++i) { stormLav[i] += k * stormBaand[i]; stormBaand[i] += k * ((i ? sh : sv) - stormLav[i] - 0.55f * stormBaand[i]); legg(stormBaand[i] * g, i ? 0.5f : -0.5f); }
	}
	// asken: noe tungt som rører seg langt nede
	if (naa[RUMLE] > 0.002f) { rumle += (r.Stoy() - rumle) * 0.012f; rumle2 += (rumle - rumle2) * 0.0035f; const float x = (rumle - rumle2) * naa[RUMLE] * (0.4f + 0.6f * kast) * 1.5f; v += x; h += x; }

	// fugler: hver har sin egen strofe. Måker ved sjøen
	for (int i = 0; i < 3; ++i)
	{
		Fugl& f = fugler[i];
		if (f.antall == 0)
		{
			if (--fuglVent[i] > 0) continue;
			fuglVent[i] = int(T * r.Mellom(3.0f, 11.0f)); const float sum = naa[FUGLER] + naa[MAAKER]; if (sum < 0.02f || r.Null1() > sum * 2.5f) continue; // der det er få, går det lenge mellom hver
			f = Fugl(); f.slag = r.Null1() * sum < naa[MAAKER] ? 4 : int(r.Null1() * 4.0f); f.side = r.Mellom(-0.85f, 0.85f); f.avstand = r.Mellom(0.25f, 1.0f);
			f.antall = f.slag == 0 ? 4 + int(r.Null1() * 5.0f) : f.slag == 1 ? 2 : f.slag == 2 ? 9 + int(r.Null1() * 7.0f) : f.slag == 4 ? 2 + int(r.Null1() * 4.0f) : 3;
			f.hz = f.slag == 0 ? r.Mellom(3300.0f, 4200.0f) : f.slag == 1 ? r.Mellom(2500.0f, 3000.0f) : f.slag == 2 ? r.Mellom(4300.0f, 5200.0f) : f.slag == 4 ? r.Mellom(980.0f, 1250.0f) : r.Mellom(1900.0f, 2500.0f);
			f.lengde = f.slag == 1 ? 0.26f : f.slag == 2 ? 0.045f : f.slag == 3 ? 0.17f : f.slag == 4 ? 0.34f : 0.09f; f.pause = f.slag == 2 ? 0.022f : f.slag == 0 ? 0.075f : f.slag == 4 ? 0.13f : 0.10f;
		}
		f.t += 1.0f / T;
		if (f.t < f.lengde)
		{
			const float d = f.t / f.lengde; float hz = f.hz;
			if (f.slag == 0) hz *= f.stavelse % 2 ? 0.80f + 0.05f * d : 1.0f - 0.10f * d;            // meis: to toner fram og tilbake
			else if (f.slag == 1) hz *= f.stavelse ? 0.84f : 1.0f;                                    // to lange fløyt, det siste lavere
			else if (f.slag == 2) hz *= 1.12f - 0.24f * d - 0.012f * float(f.stavelse);               // trille som synker
			else if (f.slag == 4) hz *= 1.0f + 0.32f * std::sin(std::min(1.0f, d * 2.2f) * 1.57f) - 0.38f * d; // måke: et skrik som bikker over og faller
			else hz *= 1.0f + 0.22f * std::sin(d * 3.1f + float(f.stavelse)) + 0.10f * float(f.stavelse); // trost: myke buer oppover
			f.fase += double(hz) / TAKT; f.fase -= std::floor(f.fase); const float e = std::sin(d * RUNDTF * 0.5f), p = float(f.fase) * RUNDTF;
			if (f.slag == 4) legg((std::sin(p) + 0.6f * std::sin(2.0f * p) + 0.35f * std::sin(3.0f * p)) * e * 0.028f * f.avstand * std::min(1.0f, naa[MAAKER]), f.side);
			else legg(std::sin(p) * e * e * 0.050f * f.avstand * std::min(1.0f, naa[FUGLER]), f.side);
		}
		else if (f.t > f.lengde + f.pause) { f.t = 0.0f; if (++f.stavelse >= f.antall) f.antall = 0; }
	}
	// bier og fluer som surrer forbi
	if (naa[INSEKT] > 0.01f)
	{
		bieTid += 1.0f / T; if (bieTid > 5.2f) { bieTid = r.Mellom(-3.0f, 0.0f); bieSide = r.Mellom(-1.0f, 1.0f) > 0.0f ? 1.0f : -1.0f; }
		if (bieTid > 0.0f && bieTid < 3.4f) { const float d = bieTid / 3.4f; bieFase += double(205.0f + 34.0f * std::sin(bieTid * 5.0f) + 16.0f * std::sin(bieTid * 13.0f)) / TAKT; bieFase -= std::floor(bieFase); const float p = float(bieFase) * RUNDTF, e = std::sin(d * RUNDTF * 0.5f); legg((std::sin(p) + 0.7f * std::sin(2.0f * p) + 0.5f * std::sin(3.0f * p) + 0.3f * std::sin(5.0f * p)) * e * e * 0.012f * naa[INSEKT], bieSide * (0.8f - 1.6f * d)); }
	}
	// frosker i myra: to som svarer hverandre
	if (naa[FROSK] > 0.01f) for (int i = 0; i < 2; ++i)
	{
		const double runde = i ? 2.9 : 2.3; froskTid[i] += 1.0 / TAKT; if (froskTid[i] >= runde) froskTid[i] -= runde;
		const float t = float(froskTid[i]); if (t > 0.62f) continue;
		froskFase[i] += (i ? 255.0 : 335.0) * (1.0 + 0.10 * t) / TAKT; froskFase[i] -= std::floor(froskFase[i]); const float p = float(froskFase[i]) * RUNDTF, kvekk = std::max(0.0f, std::sin(t * RUNDTF * (i ? 14.5f : 19.0f))), e = std::sin(t / 0.62f * RUNDTF * 0.5f);
		legg((std::sin(p) + 0.8f * std::sin(3.0f * p) + 0.5f * std::sin(5.0f * p)) * kvekk * e * 0.020f * naa[FROSK], i ? 0.55f : -0.55f);
	}
	// gresshopper: to stykker på hver sin side, litt ute av takt
	if (naa[SIRISS] > 0.01f) for (int i = 0; i < 2; ++i)
	{
		const double runde = i ? 1.31 : 1.07; sirissTid[i] += 1.0 / TAKT; if (sirissTid[i] >= runde) sirissTid[i] -= runde;
		const float t = float(sirissTid[i]); if (t > 0.42f) continue;
		sirissFase[i] += (i ? 4350.0 : 3900.0) / TAKT; sirissFase[i] -= std::floor(sirissFase[i]); const float puls = std::max(0.0f, std::sin(t * RUNDTF * (i ? 21.0f : 17.0f))), e = std::sin(t / 0.42f * RUNDTF * 0.5f);
		const float x = std::sin(float(sirissFase[i]) * RUNDTF) * puls * puls * e * 0.017f * naa[SIRISS]; v += x * (i ? 0.35f : 1.0f); h += x * (i ? 1.0f : 0.35f);
	}
	// en ugle langt borte
	if (naa[UGLE] <= 0.01f) { ugleTid = -1.0f; return; }
	if (ugleTid < 0.0f) { if (--ugleVent <= 0) { ugleTid = 0.0f; ugleFase = 0.0; ugleVent = int(T * r.Mellom(14.0f, 26.0f)); } }
	else
	{
		ugleTid += 1.0f / T; constexpr float naar[4] = {0.0f, 0.95f, 1.22f, 1.50f}, varer[4] = {0.42f, 0.17f, 0.17f, 0.62f};
		for (int i = 0; i < 4; ++i) if (ugleTid >= naar[i] && ugleTid < naar[i] + varer[i])
		{ const float d = (ugleTid - naar[i]) / varer[i]; ugleFase += double(372.0f + 16.0f * std::sin(d * 3.14f)) / TAKT; const float x = float(std::sin(ugleFase * RUNDT)) * std::sin(d * RUNDTF * 0.5f) * 0.060f * naa[UGLE]; v += x * 0.45f; h += x; }
		if (ugleTid > 2.4f) ugleTid = -1.0f;
	}
}

void Lydbilde::Fyll(float* ut, int antall)
{
	const float sakte = 1.0f / (0.9f * T), fort = 1.0f / (0.35f * T);
	for (int n = 0; n < antall; ++n)
	{
		for (int i = 0; i < LAGENE; ++i) naa[i] += (maal[i] - naa[i]) * sakte;
		natur += (maalNatur - natur) * fort; musikk += (maalMusikk - musikk) * fort;
		float nv, nh, mv = 0.0f, mh = 0.0f; Naturen(nv, nh); if (maalMusikk > 0.0f || musikk > 0.001f) Musikken(mv, mh); // uten musikk venter melodien der den var
		const float v = nv * natur + mv * musikk, h = nh * natur + mh * musikk;
		ut[n * 2] = v / (1.0f + 0.35f * std::abs(v)); ut[n * 2 + 1] = h / (1.0f + 0.35f * std::abs(h)); // runder av toppene
	}
}
}
