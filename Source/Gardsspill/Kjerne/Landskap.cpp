#include "Landskap.h"

#include "Bygd.h"
#include "Villfare.h"

#include <algorithm>
#include <cmath>

namespace klang
{
static_assert(gard::ALLE_BIOMER <= BIOMPLASS, "et nytt biom trenger lyd her og i Lydbilde.cpp");
namespace
{
constexpr float T = 44100.0f, RUNDT = 6.2831853f;
constexpr int ORKEN = 11, REGNSKOG = 12, KILDER = 13, SALT = 14; // som i gard::Biom. De tre siste er ikke på kartet ennå
constexpr int SER = 14, BRED = 4; // hvor mange ruter unna noe høres, og hvor langt fra land en rute må ligge for å høre til en innsjø
constexpr int GLI = 32;           // styrken flyttes for hver 32. prøve. Det er tett nok til at ingen hører trinnene
// Hvor sterkt hvert lag er. Alt skal ligge under arbeidet i bygda
constexpr float RUMLER = 0.35f, SANDFOKK = 2.5f; // trykket rett før en geysir spruter, og hvor mye mer sanden visler i en sandstorm
constexpr float STYRKE_HAV = 0.55f, STYRKE_DRAG = 0.030f, STYRKE_STRYK = 0.070f, STYRKE_OVN = 0.60f, STYRKE_SMELL = 0.30f, STYRKE_KLUKK = 0.030f, STYRKE_KRONE = 0.16f, STYRKE_SPETT = 0.050f, STYRKE_KNIRK = 0.012f, STYRKE_STEIN = 0.024f, STYRKE_SAND = 0.020f, STYRKE_LERKE = 0.012f;
//                                 Skog   Eng    Fjell  Myr    Lauv   Kyst   Tundra Blomst Kløft  Aske   Kjempe Ørken  Regnsk Kilder Salt
constexpr float TINDE_I[BIOMPLASS] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.25f, 0.0f, 0.6f, 0.3f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f};
constexpr float SAND_I[BIOMPLASS] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.10f, 0.0f, 0.0f, 1.0f, 0.5f, 0.0f, 1.0f, 0.0f, 0.15f, 0.35f}; // kløften og ørkenen er det tørreste landet i spillet
constexpr float ENG_I[BIOMPLASS] = {0.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
float Klem(float x, float a, float b) { return std::min(b, std::max(a, x)); }
float Naer(double avstand) { const float x = Klem(float((SER - avstand) / (SER - 1.0)), 0.0f, 1.0f); return x * x; }

// Det nærmeste av et slag, og hvilken side det meste av det ligger på
struct Funn
{
	double naermest = 1e9; float sum = 0.0f, venstre = 0.0f;
	void Ta(double dx, double dy, float vekt = 1.0f) { const double d = std::hypot(dx, dy); naermest = std::min(naermest, d); const float n = Naer(d) * vekt; sum += n; venstre += n * float(dx) / SER; }
	float Styrke() const { return Naer(naermest); }
	float Side() const { return sum > 0.0f ? Klem(venstre / sum * 1.4f, -0.8f, 0.8f) : 0.0f; }
};

// Trykket i en geysir nå, fra 0 til 1, eller -1 når berget ikke er en geysir. Slik skjermen tegner den, se Tingbilde.cpp
float Trykket(const gard::Bygd& b, int x, int y)
{
	namespace vf = gard::villfare; const gard::Kart::Punkt h = b.Starthjorne(); const uint32_t fro = b.Startkart() ? b.Startkart()->fro : 0; if (vf::Steinen(fro, x - h.x, y - h.y) != vf::Kildestein::Geysir) return -1.0f;
	const int n = vf::Utbrudd(fro, x - h.x, y - h.y, b.tikk); return n >= 0 ? Klem(float(vf::GEYSIR_SPRUTER - n) * 0.05f, 0.0f, 1.0f) : n >= -vf::GEYSIR_RUMLER ? RUMLER * (0.4f + 0.6f * float(n + vf::GEYSIR_RUMLER) / float(vf::GEYSIR_RUMLER)) : 0.0f;
}
}

Omland SeOmland(const gard::Bygd& b, double kx, double ky)
{
	using namespace gard;
	Omland o; Funn hav, elv, stryk, sjo, ovn, kilde; int av[BIOMPLASS] = {}; int vidt = 0, traer = 0, kjent = 0; float tinde = 0.0f, sand = 0.0f, eng = 0.0f; double geysir = 1e9;
	const int x0 = std::max(0, int(kx) - SER), x1 = std::min(b.B - 1, int(kx) + SER), y0 = std::max(0, int(ky) - SER), y1 = std::min(b.H - 1, int(ky) + SER);
	for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x)
	{
		if (!b.Kjent(x, y)) continue;
		if (b.Vad(x, y)) { stryk.Ta(x + 0.5 - kx, y + 0.5 - ky); continue; }
		if (b.Vann(x, y))
		{
			if (b.BiomPaa(x, y) == Biom::Kyst) hav.Ta(x + 0.5 - kx, y + 0.5 - ky);
			else { const bool bred = b.Vann(x - BRED, y) && b.Vann(x + BRED, y) && b.Vann(x, y - BRED) && b.Vann(x, y + BRED); vidt += bred; (bred ? sjo : elv).Ta(x + 0.5 - kx, y + 0.5 - ky); }
			continue;
		}
		const int i = int(b.BiomPaa(x, y)); const Ting* her = b.Paa(x, y); if (i == KILDER && her && her->slag == Slag::Berg)
		{
			const double dx = x + 0.5 - kx, dy = y + 0.5 - ky, d = std::hypot(dx, dy); kilde.Ta(dx, dy); // terrassene og geysirene. Bare den nærmeste geysiren høres, så det ikke spruter hele tiden
			if (d < geysir) if (const float p = Trykket(b, x, y); p >= 0.0f) { geysir = d; o.fjernt.geysir = p * Naer(d); o.fjernt.geysirSide = Klem(float(dx) / SER * 1.4f, -0.8f, 0.8f); }
		}
		if ((x + y) % 2) continue; // annenhver rute er nok til å kjenne landet
		++kjent; ++av[i]; tinde += TINDE_I[i]; sand += SAND_I[i]; eng += ENG_I[i]; if (her && her->slag == Slag::Tre) ++traer;
	}
	// kanten av en innsjø er smal som en elv, men den renner ikke
	const float stille = std::min(1.0f, float(vidt) / 12.0f); o.hav = hav.Styrke(); o.havSide = hav.Side(); o.elv = elv.Styrke() * (1.0f - 0.85f * stille); o.elvSide = elv.Side(); o.stryk = stryk.Styrke(); o.strykSide = stryk.Side(); o.sjo = std::max(elv.Styrke(), sjo.Styrke()) * stille;
	const float del = kjent ? 1.0f / float(kjent) : 0.0f; o.tinde = tinde * del; o.sand = sand * del; o.eng = b.Tid() == Aarstid::Vaar ? eng * del : 0.0f; o.dyp = Klem((float(traer) * del - 0.10f) / 0.16f, 0.0f, 1.0f);
	o.fjernt.orken = float(av[ORKEN]) * del; o.fjernt.regnskog = float(av[REGNSKOG]) * del; o.fjernt.salt = float(av[SALT]) * del; o.fjernt.kilder = std::max(0.45f * float(av[KILDER]) * del, kilde.Styrke()); o.fjernt.kildeSide = kilde.Side(); o.dyp *= 1.0f - o.fjernt.regnskog; // ingen hakkespett i regnskogen
	if (b.Tid() == Aarstid::Vinter) for (const int id : b.Alle(Slag::Hus)) if (const Ting& t = b.ting.at(id); t.varme > 0) ovn.Ta(t.x + t.b * 0.5 - kx, t.y + t.h * 0.5 - ky);
	o.ovn = std::min(1.0f, ovn.sum); o.ovnSide = ovn.Side(); return o;
}

int Landskapslyd::Sekunder(float a, float b) { return int(T * Mellom(a, b)); }

void Landskapslyd::Sett(const Omland& o, float natt, float vinter, float uvaer)
{
	const float dag = 1.0f - natt, ro = 1.0f - 0.7f * uvaer; fjernt.Sett(o.fjernt, natt, vinter, uvaer);
	maal[HAV] = o.hav; maalSide[HAV] = o.havSide; maal[STRYK] = o.stryk * (1.0f - 0.5f * vinter); maalSide[STRYK] = o.strykSide; maalSide[ELV] = o.elvSide; maal[SJO] = o.sjo * (1.0f - 0.9f * vinter) * ro;
	maal[OVN] = o.ovn * natt; maalSide[OVN] = o.ovnSide; maal[DYP] = o.dyp; maalDag = dag * (1.0f - uvaer); maal[TINDE] = o.tinde; maal[SAND] = o.sand * (1.0f - 0.6f * vinter) * (1.0f + SANDFOKK * uvaer * o.fjernt.orken); maal[ENG] = o.eng * dag * dag * (1.0f - std::min(1.0f, uvaer * 1.5f));
}

void Landskapslyd::Neste(float& v, float& h)
{
	fjernt.Neste(v, h);
	if (teller-- <= 0)
	{
		teller = GLI - 1; constexpr float sakte = GLI / (1.6f * T), sidelengs = GLI / (1.0f * T);
		for (int i = 0; i < LAGENE; ++i) { naa[i] += (maal[i] - naa[i]) * sakte; if (naa[i] < 0.0005f && maal[i] <= 0.0f) naa[i] = 0.0f; side[i] += (maalSide[i] - side[i]) * sidelengs; }
		dagen += (maalDag - dagen) * sakte;
	}
	const auto legg = [&](float x, float hvor) { v += x * (1.0f - hvor); h += x * (1.0f + hvor); };
	const auto lyder = [&](Lag l) { return naa[l] > 0.004f; };
	// havet: dønningen langt ute, og vannet som trekker seg tilbake over småstein
	if (lyder(HAV))
	{
		dyning += 1.0 / (T * 11.3); if (dyning >= 1.0) dyning -= 1.0; const float t = float(dyning), sving = t < 0.45f ? t / 0.45f : 1.0f - (t - 0.45f) / 0.55f, n = Stoy();
		dyp1 += (n - dyp1) * 0.010f; dyp2 += (dyp1 - dyp2) * 0.0025f; legg((dyp1 - dyp2) * (0.35f + 0.65f * sving * sving) * naa[HAV] * STYRKE_HAV, side[HAV] * 0.5f);
		sus += (n - sus) * 0.42f; const float ut = t > 0.45f ? std::sin((t - 0.45f) / 0.55f * RUNDT * 0.5f) : 0.0f; legg((n - sus) * ut * ut * naa[HAV] * STYRKE_DRAG, side[HAV]);
	}
	// stryket: vann som presses mellom steiner
	if (lyder(STRYK))
	{
		bruV += (Stoy() - bruV) * 0.24f; bruH += (Stoy() - bruH) * 0.24f; bruBunn += ((bruV + bruH) * 0.5f - bruBunn) * 0.020f; const float g = naa[STRYK] * STYRKE_STRYK;
		v += (bruV - bruBunn) * g * (1.0f - side[STRYK] * 0.6f); h += (bruH - bruBunn) * g * (1.0f + side[STRYK] * 0.6f);
	}
	// innsjøen: et lite klukk mot land av og til
	if (lyder(SJO))
	{
		if (--klukk.vent <= 0) { klukk.vent = Sekunder(0.35f, 2.2f); klukk.styrke = Mellom(0.3f, 1.0f); klukk.skritt = Mellom(260.0f, 520.0f) / T; klukk.side = Mellom(-0.7f, 0.7f); klukk.fase = klukk.t = 0.0f; }
		if (klukk.styrke > 0.003f) { klukk.t += 1.0f; klukk.skritt *= 1.00005f; klukk.fase += klukk.skritt; if (klukk.fase >= 1.0f) klukk.fase -= 1.0f; klukk.styrke *= 0.99945f; legg(std::sin(klukk.fase * RUNDT) * klukk.styrke * std::min(1.0f, klukk.t / 500.0f) * naa[SJO] * STYRKE_KLUKK, klukk.side); }
	}
	// dyp skog: et mørkt sus høyt oppe, en stamme som knirker, og en hakkespett langt inne
	if (lyder(DYP))
	{
		const float g = naa[DYP]; krone += (Stoy() - krone) * 0.022f; krone2 += (krone - krone2) * 0.004f; legg((krone - krone2) * g * STYRKE_KRONE, 0.0f);
		if (--knirk.vent <= 0) { knirk.vent = Sekunder(11.0f, 27.0f); knirk.styrke = g > 0.4f ? Mellom(0.4f, 1.0f) : 0.0f; knirk.t = 0.0f; knirk.skritt = Mellom(26.0f, 44.0f) / T; knirk.side = Mellom(-0.8f, 0.8f); }
		if (knirk.styrke > 0.0f)
		{
			knirk.t += 1.0f / T; const float d = knirk.t / 0.8f; if (d >= 1.0f) knirk.styrke = 0.0f;
			else { knirk.fase += knirk.skritt * (1.0f + 0.9f * d); float puls = 0.0f; if (knirk.fase >= 1.0f) { knirk.fase -= 1.0f; puls = 6.0f; } const float k = RUNDT * 430.0f / T; knirkLav += k * knirkBaand; knirkBaand += k * (puls - knirkLav - 0.35f * knirkBaand); legg(knirkBaand * std::sin(d * RUNDT * 0.5f) * knirk.styrke * g * STYRKE_KNIRK * 10.0f, knirk.side); }
		}
	}
	if (lyder(DYP) || lyder(TINDE))
	{
		// hakkespetten og småsteinene er begge en rekke korte slag
		const auto rekke = [&](Slagrekke& q, float g, float fra, float til, int minst, int mest, float hzA, float hzB, float mellomA, float mellomB, float fall)
		{
			if (--q.vent <= 0)
			{
				if (q.igjen <= 0) { q.vent = Sekunder(fra, til); q.igjen = minst + int(Null1() * float(mest - minst + 1)); q.side = Mellom(-0.85f, 0.85f); q.t = Mellom(0.4f, 1.0f); }
				else { --q.igjen; q.styrke = g > 0.05f ? q.t * Mellom(0.75f, 1.0f) : 0.0f; q.fase = 0.0f; q.skritt = Mellom(hzA, hzB) / T; q.fall = fall; q.vent = Sekunder(mellomA, mellomB); if (q.igjen == 0) q.vent = Sekunder(fra, til); }
			}
			if (q.styrke <= 0.002f) return 0.0f;
			q.fase += q.skritt; if (q.fase >= 1.0f) q.fase -= 1.0f; const float x = std::sin(q.fase * RUNDT) * q.styrke; q.styrke *= q.fall; return x * g;
		};
		if (lyder(DYP)) legg(rekke(spett, naa[DYP] * naa[DYP] * dagen, 16.0f, 38.0f, 9, 15, 880.0f, 960.0f, 0.050f, 0.056f, 0.9962f) * STYRKE_SPETT, spett.side);
		if (lyder(TINDE)) legg(rekke(stein, naa[TINDE], 14.0f, 34.0f, 4, 9, 1500.0f, 3100.0f, 0.06f, 0.30f, 0.9935f) * STYRKE_STEIN, stein.side);
	}
	// tørt land: sand og tørt gress som visler når vinden tar tak
	if (lyder(SAND))
	{
		if (--vindIgjen <= 0) { vindmaal = Mellom(0.05f, 1.0f); vindIgjen = Sekunder(1.8f, 5.5f); } vindkast += (vindmaal - vindkast) * (1.0f / (1.4f * T));
		const float n = Stoy(); sandLav += (n - sandLav) * 0.38f; legg((n - sandLav) * vindkast * vindkast * naa[SAND] * STYRKE_SAND, (vindkast - 0.5f) * 0.9f);
	}
	// enga om våren: en lerke som henger høyt oppe og synger lange, raske strofer
	if (lyder(ENG))
	{
		if (--lerke.vent <= 0) { lerke.vent = Sekunder(0.055f, 0.115f); if (lerke.igjen <= 0) { lerke.vent = Sekunder(5.0f, 13.0f); lerke.igjen = 35 + int(Null1() * 45.0f); lerke.side = Mellom(-0.6f, 0.6f); lerke.styrke = 0.0f; } else { --lerke.igjen; lerke.styrke = Null1() < 0.86f ? Mellom(0.45f, 1.0f) : 0.0f; lerke.skritt = Mellom(2900.0f, 4700.0f) / T; lerkeGli = Mellom(-0.000045f, 0.000060f); lerkeInn = 0.0f; } }
		if (lerke.styrke > 0.004f) { lerkeInn = std::min(1.0f, lerkeInn + 1.0f / 260.0f); lerke.skritt *= 1.0f + lerkeGli; lerke.fase += lerke.skritt; if (lerke.fase >= 1.0f) lerke.fase -= 1.0f; lerke.styrke *= 0.99955f; legg(std::sin(lerke.fase * RUNDT) * lerke.styrke * lerkeInn * naa[ENG] * STYRKE_LERKE, lerke.side); }
	}
	// ovnene i husene: dyp, dempet glo, og smell som høres gjennom en vegg
	if (lyder(OVN))
	{
		const float g = naa[OVN], hvor = side[OVN] * 0.7f; glo += (Stoy() - glo) * 0.012f; glo2 += (glo - glo2) * 0.003f; legg((glo - glo2) * g * STYRKE_OVN * 0.5f, hvor);
		if (smell < 0.004f && Null1() < 5.0f / T) { const float x = Null1(); smell = 0.15f + 0.85f * x * x; smellFall = std::exp(-1.0f / (Mellom(0.002f, 0.009f) * T)); }
		if (smell >= 0.004f) { smell *= smellFall; smellLav += (Stoy() * smell - smellLav) * 0.13f; legg(smellLav * g * STYRKE_SMELL, hvor); }
	}
}
}
