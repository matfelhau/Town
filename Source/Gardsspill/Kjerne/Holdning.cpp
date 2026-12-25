#include "Holdning.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::holdning
{
using person::Akse;
namespace
{
constexpr int LYNNE = 20, EGET = 45, MERKBART = 25, NAERT = 60, HOERT = 70; // hvor mye et trekk teller, hvor langt det egne synet når, når en holdning er verd å nevne, og prosenten for det man bare har hørt om, uten at noen man er glad i ble rammet
// Hvor langt hver hendelse flytter hver holdning, i prosent av styrken på minnet. Fremmede flyttes bare når den som gjorde det, kom utenfra
struct Rad { int flytt[SLAG]; };
constexpr Rad T[] =
{
	{{35, 30, 0, 0}},      // drap
	{{15, 50, 0, 20}},     // angrep
	{{10, 15, 0, 0}},      // slagsmål
	{{12, 25, -8, 0}},     // brann. Naboene hjalp til
	{{30, 40, 0, 5}},      // drepte noen som ikke kunne forsvare seg
	{{-6, -30, -8, -15}},  // ble reddet
	{{0, -25, -25, 0}},    // fikk mat
	{{0, 0, -35, 15}},     // sultevinter
	{{0, -15, 0, -5}},     // en avtale ble holdt
	{{8, 30, 0, 0}},       // og brutt
	{{0, -15, -5, -10}},   // en gave
	{{25, 25, 25, 0}},     // tyveri
	{{-8, -20, 0, 0}},     // var gode mot fanger
	{{-12, 25, 0, 0}},     // og onde
	{{8, 0, 0, 0}},        // noen ble funnet død
	{{0, 0, 0, 0}},        // en tilståelse
	{{-10, 0, 0, 0}},      // en dom. Den som er nær den dømte, husker den sterkest
	{{-45, 0, 0, 0}},      // en uskyldig var dømt
	{{-15, -10, 0, 0}},    // noen meglet
	{{0, 0, 0, 0}},        // gammelt sinne
};
static_assert(std::size(T) == size_t(minner::Slag::Antall));

uint32_t Miks(uint32_t h) { h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; return h ^ (h >> 16); }
void Flytt(int& n, int d) { n = std::clamp(n + d * (GRENSE - (d > 0 ? n : -n)) / GRENSE, -GRENSE, GRENSE); } // jo lenger ut man er, desto mindre flytter det, så ingen når helt til enden
}

Syn Start(const person::Person& p, int id, const Syn* mor, const Syn* far)
{
	Syn s; const auto trekk = [&](Akse a) { return p.trekk[int(a)] * LYNNE; };
	const int lynne[SLAG] = {trekk(Akse::Mot) / 2 - trekk(Akse::Selskap) / 2, -trekk(Akse::Selskap) - trekk(Akse::Mot) / 2, trekk(Akse::Flid) / 2 - (p.saertrekk == person::Saer::Gavmild ? 2 * LYNNE : 0), -trekk(Akse::Laere)};
	for (int k = 0; k < SLAG; ++k)
	{
		const uint32_t h = Miks((p.saer ? p.saer : uint32_t(id) * 2654435761u) ^ uint32_t(k + 1) * 40503u); int n = lynne[k] + int(h % uint32_t(2 * EGET + 1)) - EGET;
		int sum = 0, antall = 0; for (const Syn* f : {mor, far}) if (f) { sum += f->naa[k]; ++antall; }
		if (antall) n = (n * (100 - ARV) + sum / antall * ARV) / 100;
		s.utgang[k] = s.naa[k] = std::clamp(n, -GRENSE, GRENSE);
	}
	return s;
}

void Merk(Syn& s, const minner::Hendelse& h, const minner::Minne& m, int alder, bool gammel)
{
	if (m.kilde == minner::Kilde::Gjorde) return; // den som gjorde det, dømmer ikke seg selv
	const bool utenfra = !m.tror.Vaar() && (m.tror.by >= 0 || m.tror.fremmed.nr); const int lett = gammel ? GAMMEL : alder < UNG_TIL ? UNG : 100;
	for (int k = 0; k < SLAG; ++k) if (k != int(Slag::Fremmede) || utenfra) Flytt(s.naa[k], T[int(h.slag)].flytt[k] * m.styrke / 100 * lett / 100 * (m.kilde == minner::Kilde::Hoerte && m.styrke < NAERT ? HOERT : 100) / 100);
}

void Aaret(Syn& s) { for (int k = 0; k < SLAG; ++k) s.naa[k] += (s.utgang[k] - s.naa[k]) * BLEKNER / 100; }

const char* Navn(Slag s, int tall)
{
	static constexpr const char* N[SLAG][2] = {{"Forgiving", "Strict"}, {"Open to strangers", "Wary of strangers"}, {"Wants to share", "To each their own"}, {"Likes new ways", "Likes the old ways"}};
	return std::abs(tall) < MERKBART ? "" : N[int(s)][tall > 0];
}

void Skriv(std::ostream& o, const Syn& s) { for (int k = 0; k < SLAG; ++k) o << s.utgang[k] << ' ' << s.naa[k] << ' '; }
bool Les(std::istream& i, Syn& ut)
{
	Syn s; for (int k = 0; k < SLAG; ++k) { i >> s.utgang[k] >> s.naa[k]; if (!i || std::abs(s.utgang[k]) > GRENSE || std::abs(s.naa[k]) > GRENSE) return false; }
	ut = s; return true;
}
}
