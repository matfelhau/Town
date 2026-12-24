#pragma once
// Lyden av de fire landene langt borte: ørkenen, regnskogen, kildelandet og saltsletta. Landskapslyd (Landskap.*) eier den, og blander den inn.
// Et nytt land er ett tall i Fjernland, ett i Lag og en bit i Neste.
#include <cstdint>

namespace klang
{
/** Hvor mye av hvert land som ligger nær kameraet, fra 0 til 1. */
struct Fjernland { float orken = 0.0f, regnskog = 0.0f, kilder = 0.0f, salt = 0.0f, kildeSide = 0.0f, geysir = 0.0f, geysirSide = 0.0f; /* trykket i den nærmeste geysiren: litt når den rumler, 1 når den spruter */ };

class Biomlyd
{
public:
	explicit Biomlyd(uint32_t fro) : s(fro ? fro : 1u) {}
	void Sett(const Fjernland& o, float natt, float vinter, float uvaer);
	/** Legger neste prøve til i venstre og høyre. */
	void Neste(float& v, float& h);

private:
	enum Lag : int { DYNE, SIKADE, FUGL, FROSK, DRYPP, BOBLER, GEYSIR, SALT, LAGENE };
	float maal[LAGENE] = {}, naa[LAGENE] = {}, side = 0.0f, maalSide = 0.0f, geySide = 0.0f, geyMaalSide = 0.0f; int teller = 0;
	uint32_t s;
	float Null1() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s >> 8) / 16777216.0f; }
	float Stoy() { return Null1() * 2.0f - 1.0f; }
	float Mellom(float a, float b) { return a + (b - a) * Null1(); }
	int Sekunder(float a, float b);
	struct Tone { int vent = 0, igjen = 0; float styrke = 0.0f, inn = 0.0f, fase = 0.0f, skritt = 0.0f, gli = 1.0f, side = 0.0f, grunn = 0.0f; }; // én lyd som høres av og til
	float Spill(Tone& t, float inn, float fall);
	void Start(Tone& t, float hz, float styrke, float gli);
	Tone fugl, frosk[2], drypp, boble[3], knitter; float dyneFase = 0.0f, dyneTid = 0.0f; int dyneVent = 0;
	float sikLav = 0.0f, sikBaand = 0.0f, sikPuls = 0.0f, sikKor = 0.0f, geyTid = 0.0f, geyLav = 0.0f, geyBunn = 0.0f, pust = 0.0f, pustBunn = 0.0f, plystLav = 0.0f, plystBaand = 0.0f, plystHz = 0.0f, plystMaal = 0.0f, plystStyrke = 0.0f, plystTil = 0.0f; int plystVent = 0;
};
}
