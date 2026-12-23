#pragma once
// All lyd i spillet, regnet ut i ren C++ uten lydfiler og uten noe fra Unreal. Slik kan prøvene i Tester/lyd_test.cpp høre nøyaktig det spillet spiller.
// Lydeffekt lager én kort lyd, Lydbilde er naturen og musikken som går hele tiden, og Lytter ser på bygda og sier hva som skal høres.
#include "Stemme.h"

#include <cstdint>
#include <map>
#include <vector>

namespace gard { class Bygd; }

namespace klang
{
constexpr int TAKT = 44100; // prøver i sekundet

enum class Effekt : int
{
	Klikk, Loft, Slipp, Kort, Feil,             // knapper og kort
	Hogg, Hakke, Hamre, Plask, Grav,            // slagene i arbeidet
	Knak, Trefall,                              // treet begynner å falle, og lander
	Plukk,                                      // noen fikk noe i hendene. Tonen stiger når det går tett
	Spis, Fottrinn,
	Maal, Ferdig, NyDag, Kveld, Velkommen,      // mål nådd, bygg ferdig, morgen, natt, ny innbygger
	Antall
};
constexpr int PLUKKTRINN = 8;

/** Hvor mange utgaver lyden har. Lyder som gjentas, har flere, så de ikke høres ut som en maskin. */
int Utgaver(Effekt e);
/** Én ferdig lyd i mono, fra -1 til 1. */
std::vector<float> Lydeffekt(Effekt e, int utgave);

/** Hva som er rundt kameraet, alt fra 0 til 1. */
struct Omgivelser { float skog = 0.0f, vann = 0.0f, baal = 0.0f, natt = 0.0f; };

struct Tilfeldig
{
	uint32_t s;
	explicit Tilfeldig(uint32_t fro) : s(fro ? fro : 1u) {}
	float Null1() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s >> 8) / 16777216.0f; }
	float Mellom(float a, float b) { return a + (b - a) * Null1(); }
	float Stoy() { return Null1() * 2.0f - 1.0f; }
};

/** Bakgrunnen: vind, bekk, bål, fugler, gresshopper og ugle, og en melodi for dagen og en for natten med stille pauser mellom. */
class Lydbilde
{
public:
	explicit Lydbilde(uint32_t fro = 1);
	/** Ønsket styrke fra 0 til 1. Alt glir mykt dit. */
	void Sett(const Omgivelser& o, float natur, float musikk, bool nattmusikk);
	/** Lager neste bit i stereo: venstre, høyre, venstre, ... */
	void Fyll(float* ut, int antall);

private:
	struct Tone { double fase = 0.0, skritt = 0.0; float styrke = 0.0f, fall = 0.0f, side = 0.0f, alder = 0.0f, lengde = 0.0f, inn = 0.0f; int klang = 0; };
	struct Fugl { int slag = 0, stavelse = 0, antall = 0; float side = 0.0f, avstand = 0.0f, hz = 0.0f, t = 0.0f, lengde = 0.0f, pause = 0.0f; double fase = 0.0; };
	struct Knitter { float styrke = 0.0f, fall = 0.0f, side = 0.0f, b1 = 0.0f, b2 = 0.0f, a = 0.0f; };

	void Slaa(int midi, float styrke, float sekunder, int klang, float side);
	void Steget();
	void Musikken(float& v, float& h);
	void Naturen(float& v, float& h);

	Omgivelser maal, naa;
	float maalNatur = 0.0f, maalMusikk = 0.0f, natur = 0.0f, musikk = 0.0f;
	bool maalNatt = false, natt = false;
	Tilfeldig r;
	Tone toner[24];
	int prove = 0, steg = 0, pause = 0; float toning = 1.0f;
	std::vector<float> ekkoV, ekkoH; int ekkoplass = 0; float ekkoMykV = 0.0f, ekkoMykH = 0.0f;
	float vindV = 0.0f, vindH = 0.0f, vindV2 = 0.0f, vindH2 = 0.0f, kast = 0.5f, kastMaal = 0.5f; int kastIgjen = 0;
	float bekkV = 0.0f, bekkH = 0.0f, bekkBunn = 0.0f; float boble = 0.0f, bobleHz = 0.0f, bobleSide = 0.0f; double bobleFase = 0.0;
	float glo = 0.0f, glo2 = 0.0f; Knitter knitter[4];
	Fugl fugler[3]; int fuglVent[3] = {}; double sirissFase[2] = {}; double sirissTid[2] = {};
	int ugleVent = 0; float ugleTid = -1.0f; double ugleFase = 0.0;
};

/** Følger bygda fra bilde til bilde. Leser bare, og endrer aldri noe i reglene. */
class Lytter
{
public:
	struct Hendelse { Effekt lyd; float styrke; };
	struct Replikk { int folk; Stemme stemme; float sliten, styrke; uint32_t fro; };
	/** kx og ky er midten av kameraet i ruter. klokke er skjermens tid, som også styrer munnen til dem som prater. Hendelsene er det som skal høres akkurat nå. */
	void Folg(const gard::Bygd& b, double kx, double ky, double dt, double klokke, std::vector<Hendelse>& hendelser);
	/** Det som blir sagt akkurat nå, sterkest først. Aldri flere enn to stemmer om gangen. */
	const std::vector<Replikk>& Replikker() const { return replikker; }
	/** Sekunder hver får snakke før den andre svarer. Samme tall som i TegnFolk. */
	static constexpr double TUR = 2.4;
	const Omgivelser& Rundt() const { return rundt; }

private:
	struct Sett { int x = 0, y = 0; bool spiser = false; double neste = 0.0; long long tur = -1; };
	void Se(const gard::Bygd& b, double kx, double ky);
	std::map<int, Sett> folk; long long sett = -1; // sett: hvor langt den har lest i endringene
	int sistTikk = -1; bool varNatt = false; double tid = 0.0, nesteSe = 0.0;
	Omgivelser rundt; std::vector<Replikk> replikker;
};
}
