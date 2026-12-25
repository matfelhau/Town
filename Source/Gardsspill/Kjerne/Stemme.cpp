#include "Stemme.h"

#include "Bygd.h"
#include "Klang.h"

#include <algorithm>
#include <cmath>

namespace klang
{
namespace
{
constexpr float RUNDTF = 6.2831853f;
// Tall som sprer nummer etter nummer jevnt fra 0 til 1, så to som kommer rett etter hverandre, aldri høres like ut
float Spredt(int id, double steg) { const double x = id * steg; return float(x - std::floor(x)); }

struct Vokal { float a, b, c; }; // de tre tonene i munnen som gjør en vokal
constexpr Vokal VOKALER[6] = {{760, 1250, 2600}, {480, 880, 2500}, {470, 1850, 2550}, {330, 2150, 2900}, {360, 760, 2400}, {560, 1550, 2500}}; // a, å, e, i, o, ø

struct Klangrom
{
	float lav = 0.0f, baand = 0.0f;
	float Gjennom(float inn, float hz, float bred)
	{
		const float f = 2.0f * std::sin(RUNDTF * 0.5f * std::min(6500.0f, hz) / float(TAKT));
		lav += f * baand; const float hoy = inn - lav - bred * baand; baand += f * hoy; return baand * bred;
	}
};
struct Stavelse { float start, lengde, tone; Vokal vokal; float lukket; bool sus; };

/** Sier stavelsene med stemmen. spor: den siste går opp. */
std::vector<float> Uttal(const Stemme& s, const std::vector<Stavelse>& ord, float sliten, float god, float sur, bool spor, Tilfeldig& r)
{
	const float slutt = ord.back().start + ord.back().lengde;
	std::vector<float> d(size_t((slutt + 0.06f) * float(TAKT)), 0.0f);

	const float grunn = s.hz * (1.0f - 0.10f * sliten) * (1.0f + 0.06f * god - 0.10f * sur), luft = s.luft + 0.10f * sliten + 0.10f * sur; Klangrom rom[3]; size_t nr = 0;
	float tone = ord[0].tone, styrke = 0.0f, brus = 0.0f, mykt = 0.0f, fase = 0.0f; Vokal v = ord[0].vokal; const float glid = 1.0f / (0.022f * float(TAKT)), toneglid = 1.0f / (0.035f * float(TAKT));
	for (size_t n = 0; n < d.size(); ++n)
	{
		const float naa = float(n) / float(TAKT); while (nr + 1 < ord.size() && naa >= ord[nr + 1].start) ++nr;
		const Stavelse& o = ord[nr]; const float del = std::clamp((naa - o.start) / o.lengde, 0.0f, 1.0f); const bool sist = nr + 1 == ord.size();
		// tonen buer over hver stavelse, og skjelver bittelitt
		const float bue = 1.0f + 0.05f * std::sin(del * RUNDTF * 0.5f) + (sist ? (spor ? 0.26f : -0.16f - 0.10f * sliten) * del * del : 0.0f);
		tone += (o.tone * bue - tone) * toneglid; const float hz = grunn * tone * (1.0f + 0.008f * std::sin(naa * RUNDTF * 5.6f));
		v.a += (o.vokal.a - v.a) * glid; v.b += (o.vokal.b - v.b) * glid; v.c += (o.vokal.c - v.c) * glid;
		// munnen åpner seg i starten av stavelsen og lukkes mot slutten. lukket er hvor hard medlyden er
		const bool inne = naa >= o.start && naa < o.start + o.lengde; const float aapne = std::min(1.0f, del * 5.0f), lukke = std::min(1.0f, (1.0f - del) * (sist ? 2.2f : 5.0f));
		const float maal = inne ? 1.0f - o.lukket * (1.0f - std::min(aapne, lukke)) : 0.0f; styrke += ((sist && inne ? maal * std::min(1.0f, lukke) : maal) - styrke) * (1.0f / (0.006f * float(TAKT)));

		// stemmebåndet: en myk sagtann der spranget er rundet av, så det ikke skurrer i lyse stemmer
		const float skritt = hz / float(TAKT); fase += skritt; if (fase >= 1.0f) fase -= 1.0f;
		float sag = 1.0f - 2.0f * fase; if (fase < skritt) { const float x = fase / skritt; sag -= 1.0f - (2.0f * x - x * x); } else if (fase > 1.0f - skritt) { const float x = (fase - 1.0f) / skritt; sag += (x + 1.0f) * (x + 1.0f); }
		mykt += (sag - mykt) * 0.34f; const float stoy = r.Stoy(), kilde = mykt * (1.0f - luft) + stoy * luft * 1.6f;
		const float st = s.strupe; float x = 0.9f * mykt * 0.22f + rom[0].Gjennom(kilde, v.a * st, 0.20f) * 1.5f + rom[1].Gjennom(kilde, v.b * st, 0.13f) * 1.1f + rom[2].Gjennom(kilde, v.c * st, 0.11f) * 0.7f;
		// noen stavelser begynner med et lite pust, som en s eller f uten å være det
		const float pust = o.sus && del < 0.28f ? std::sin(del / 0.28f * RUNDTF * 0.5f) : 0.0f; brus += (stoy - brus) * 0.45f; x += (stoy - brus) * pust * 0.16f;
		d[n] = x * styrke;
	}
	float hoyest = 0.0001f; for (const float x : d) hoyest = std::max(hoyest, std::abs(x));
	const float topp = 0.34f * (1.0f - 0.30f * sliten); const size_t kant = size_t(TAKT) / 100;
	for (size_t n = 0; n < d.size(); ++n) { d[n] *= topp / hoyest; if (n < kant) d[n] *= float(n) / float(kant); if (n + kant >= d.size()) d[n] *= float(d.size() - 1 - n) / float(kant); }
	return d;
}
}

Stemme StemmeTil(const gard::Folk& f)
{
	const float a = Spredt(f.id, 0.6180339887), b = Spredt(f.id, 0.7548776662), c = Spredt(f.id, 0.5698402910);
	Stemme s;
	if (f.barn) { s.hz = 310.0f + 110.0f * a; s.strupe = 1.26f + 0.12f * b; }
	else if (f.kvinne) { s.hz = 178.0f + 92.0f * a; s.strupe = 1.06f + 0.12f * b; }
	else { s.hz = 92.0f + 68.0f * a; s.strupe = 0.86f + 0.14f * b; }
	s.tempo = 5.0f + 3.2f * c + (f.barn ? 0.8f : 0.0f); s.sving = 0.12f + 0.20f * b; s.luft = 0.03f + 0.07f * c;
	if (f.gammel) { s.tempo *= 0.80f; s.luft += 0.08f; }
	return s;
}

float Sliten(const gard::Folk& f)
{
	return std::clamp(float(gard::tall::SULT_SPISER - f.sult) / float(gard::tall::SULT_SPISER - gard::tall::SULT_SVAK), 0.0f, 1.0f);
}

std::vector<float> Snakk(const Stemme& s, float sliten, uint32_t fro, float varme)
{
	Tilfeldig r(fro * 2654435761u + 91u); for (int i = 0; i < 4; ++i) r.Null1();
	// Hva som sies: en rekke stavelser, der noen er lange og noen henger sammen. Den siste går opp som et spørsmål, eller ned
	const float god = std::clamp(varme, 0.0f, 1.0f), sur = std::clamp(-varme, 0.0f, 1.0f);
	const float tempo = s.tempo * (1.0f - 0.40f * sliten) * (1.0f + 0.10f * god + 0.18f * sur), sving = s.sving * (1.0f - 0.65f * sliten) * (1.0f + 0.5f * god - 0.6f * sur); const bool spor = r.Null1() < 0.35f && sliten < 0.5f && sur < 0.3f;
	std::vector<Stavelse> ord; float t = 0.02f; const float maks = REPLIKK_MAKS - 0.45f; const int antall = std::max(3, int(r.Mellom(4.0f, 9.5f) * (1.0f - 0.45f * sliten) * (1.0f - 0.45f * sur)));
	for (int i = 0; i < antall && t < maks; ++i)
	{
		const bool sist = i == antall - 1; const float lengde = std::min((sist ? 1.7f : r.Null1() < 0.25f ? 1.4f : r.Mellom(0.75f, 1.0f)) / tempo, REPLIKK_MAKS - 0.08f - t);
		const float fall = 0.10f - (0.20f + 0.10f * sliten) * float(i) / float(antall); // setningen synker litt mot slutten
		ord.push_back({t, lengde, 1.0f + fall + sving * r.Mellom(-1.0f, 1.0f), VOKALER[int(r.Null1() * 5.99f)], std::max(0.9f * sur, r.Mellom(0.25f, 0.95f)), r.Null1() < 0.22f});
		t += lengde * (sist ? 1.0f : 0.96f); if (!sist && r.Null1() < 0.14f + 0.15f * sliten) t += 0.09f + 0.10f * sliten; // et lite pust mellom to ord
	}
	// latter mellom gode venner: korte, luftige støt som faller i tonen
	if (god > 0.0f && r.Null1() < 0.45f * god * (1.0f - sliten)) { const int n = int(r.Mellom(3.0f, 5.9f)); float topp = r.Mellom(1.35f, 1.55f); const Vokal ha = VOKALER[r.Null1() < 0.7f ? 0 : 2]; for (int i = 0; i < n && t < REPLIKK_MAKS - 0.24f; ++i) { ord.push_back({t, 0.125f, topp, ha, 1.0f, true}); t += 0.14f; topp *= 0.93f; } }
	return Uttal(s, ord, sliten, god, sur, spor, r);
}

std::vector<float> Svar(const Stemme& s, bool ja)
{
	Tilfeldig r(ja ? 5u : 9u); const float k = 1.0f / s.tempo; // «mhm», eller to korte som faller
	if (ja) return Uttal(s, {{0.02f, 0.7f * k, 0.98f, VOKALER[1], 0.5f, false}, {0.02f + 0.75f * k, 1.2f * k, 1.18f, VOKALER[5], 0.9f, false}}, 0.0f, 0.5f, 0.0f, true, r);
	return Uttal(s, {{0.02f, 0.8f * k, 1.02f, VOKALER[2], 0.9f, false}, {0.02f + 0.95f * k, 1.1f * k, 0.86f, VOKALER[1], 0.95f, false}}, 0.0f, 0.0f, 0.4f, false, r);
}
}
