#pragma once
// Stemmene til folk: korte, muntre lyder uten ord. Stemmen regnes ut fra personen hver gang, så den lagres ikke og er alltid den samme.
#include <cstdint>
#include <vector>

namespace gard { struct Folk; }

namespace klang
{
struct Stemme
{
	float hz = 150.0f;      // grunntonen
	float strupe = 1.0f;    // hvor lys klangen er: over 1 er en liten munn og hals, under 1 en stor
	float tempo = 6.0f;     // stavelser i sekundet
	float sving = 0.2f;     // hvor mye tonen går opp og ned
	float luft = 0.05f;     // hes eller klar
};

/** Alltid den samme for samme person. Et barn som blir voksent, får en dypere stemme, men beholder tempoet og svingene sine. */
Stemme StemmeTil(const gard::Folk& f);
/** Hvor sliten stemmen er, fra 0 når man er mett til 1 når man er svak av sult. */
float Sliten(const gard::Folk& f);

constexpr float REPLIKK_MAKS = 2.0f; // sekunder
/** Én replikk i mono, fra -1 til 1. fro bestemmer hva som sies: samme stemme og samme tall gir samme lyd.
 *  varme er fra -1 til 1: uvenner snakker kort, lavt og hardt, og venner lyst og livlig, av og til med latter. */
std::vector<float> Snakk(const Stemme& s, float sliten, uint32_t fro, float varme = 0.0f);
/** Et kort ja eller nei uten ord, til en som får en ordre. */
std::vector<float> Svar(const Stemme& s, bool ja);
}
