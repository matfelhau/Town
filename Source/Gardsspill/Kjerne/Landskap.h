#pragma once
// Lyden av landskapet kameraet ser på: hav, elv, stryk, innsjø, dyp skog, fjell, tørr vind, blomstereng om våren, og ovnene i husene en vinternatt.
// SeOmland leser bygda og sier hva som er der. Landskapslyd lager lyden, og Lydbilde blander den inn i naturen. Et nytt lag er ett tall i Omland, ett i Lag og en linje i Sett og Neste.
#include "Biomlyd.h"

#include <cstdint>

namespace gard { class Bygd; }

namespace klang
{
constexpr int BIOMPLASS = 15; // så mange biomer lyden er klar for. Tabellene her og i Lydbilde.cpp har tall for regnskogen, kildelandet og saltsletta før de er på kartet
/** Hva som finnes nær kameraet, fra 0 til 1. Side er hvor det ligger, fra -1 (venstre) til 1 (høyre). */
struct Omland
{
	float hav = 0.0f, elv = 0.0f, stryk = 0.0f, sjo = 0.0f; // stryk er vadestedene. En foss skal også stå her når den finnes
	float havSide = 0.0f, elvSide = 0.0f, strykSide = 0.0f;
	float dyp = 0.0f, tinde = 0.0f, sand = 0.0f, eng = 0.0f; // tett skog, fjell, tørt land og blomstereng om våren
	float ovn = 0.0f, ovnSide = 0.0f;                        // hus som fyrer
	Fjernland fjernt;                                        // ørken, regnskog, kildeland og saltslette, se Biomlyd.h
};
/** Leser bare det noen har sett, så lyden aldri røper hva som ligger i tåken. kx og ky er midten av kameraet i ruter. */
Omland SeOmland(const gard::Bygd& b, double kx, double ky);

class Landskapslyd
{
public:
	explicit Landskapslyd(uint32_t fro) : fjernt(fro ^ 0x5bd1e995u), s(fro ? fro : 1u) {}
	/** natt, vinter og uvaer fra 0 til 1. Alt glir mykt dit. */
	void Sett(const Omland& o, float natt, float vinter, float uvaer);
	/** Legger neste prøve til i venstre og høyre. */
	void Neste(float& v, float& h);

private:
	enum Lag : int { HAV, STRYK, ELV /* bare siden, lyden er bekken i Lydbilde */, OVN, SJO, DYP, TINDE, SAND, ENG, LAGENE };
public:
	float ElvSide() const { return side[ELV]; } // så bekken og bølgene i Lydbilde kommer fra samme kant
	float HavSide() const { return side[HAV]; }
private:
	float maal[LAGENE] = {}, naa[LAGENE] = {}, maalSide[LAGENE] = {}, side[LAGENE] = {}, maalDag = 1.0f, dagen = 1.0f; int teller = 0;
	Biomlyd fjernt; uint32_t s;
	float Null1() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s >> 8) / 16777216.0f; }
	float Stoy() { return Null1() * 2.0f - 1.0f; }
	float Mellom(float a, float b) { return a + (b - a) * Null1(); }
	int Sekunder(float a, float b);
	struct Slagrekke { int vent = 0, igjen = 0; float t = 0.0f, styrke = 0.0f, fase = 0.0f, skritt = 0.0f, fall = 0.0f, side = 0.0f; }; // noe som høres av og til: klukk, hakkespett, småstein
	Slagrekke klukk, spett, stein, knirk, lerke; float lerkeGli = 0.0f, lerkeInn = 0.0f, knirkLav = 0.0f, knirkBaand = 0.0f;
	double dyning = 0.0; float dyp1 = 0.0f, dyp2 = 0.0f, sus = 0.0f, bruV = 0.0f, bruH = 0.0f, bruBunn = 0.0f, krone = 0.0f, krone2 = 0.0f;
	float sandLav = 0.0f, vindkast = 0.3f, vindmaal = 0.3f; int vindIgjen = 0; float glo = 0.0f, glo2 = 0.0f, smell = 0.0f, smellLav = 0.0f, smellFall = 0.0f;
};
}
