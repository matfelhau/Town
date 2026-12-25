// Avlingene på jordene: hva som blir sådd, og jordet spilleren har valgt noe for. Tallene står i Avling.h, og arbeidet på jordet i Bygd.cpp.
// Alt som høstes, er samme matvare i lageret (KAAL). Folk velger selv, og spilleren kan velge for et helt jorde.
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard
{
constexpr int STELL = 125;      // prosent av veksttiden det tar i praksis, for ingen vanner i samme øyeblikk som jorda blir tørr
constexpr int NOK_TIL_AA_VENTE = 8; // dager med mat før noen sår noe som bruker lengre tid enn kålen

bool Bygd::Rekker(int slag) const
{
	if (!avling::KanSaa(slag, int(Tid()))) return false;
	int dager = 0; while (Tid(Dag() + dager) != Aarstid::Vinter) ++dager; // i dag medregnet
	return dager * DOGN - tikk % DOGN >= avling::SLAG[slag].vekst * STELL / 100;
}

int Bygd::Saavalg(const Ting& t) const
{
	const bool selv = Folkene(selvstyre::Omraade::Mat); if (!selv && t.onske >= 0 && Rekker(t.onske)) return t.onske; // bestemmer folkene over maten, venter det spilleren ønsket seg, til hen styrer den igjen
	std::vector<int> kan; const bool nok = Mat() >= NOK_TIL_AA_VENTE * MatPerDag(); for (const int s : avling::JORDENE) if (Rekker(s) && (nok || avling::SLAG[s].vekst <= tall::MODEN)) kan.push_back(s);
	if (kan.empty()) return avling::KAAL; // for sent på høsten til at noe blir modent
	// en rad har én avling, så bonden ser etter hva som står ved siden av. En ny rad får det det er minst av
	const auto med = [&](int s) { return std::find(kan.begin(), kan.end(), s) != kan.end(); };
	for (const int x : {t.x - 1, t.x + 1}) if (const Ting* n = Paa(x, t.y); n && n->slag == Slag::Aaker && n->saadd && (selv || n->onske < 0) && med(n->avling)) return n->avling;
	int antall[avling::ANTALL] = {}; for (const int id : Alle(Slag::Aaker)) if (const Ting& a = ting.at(id); a.saadd) ++antall[a.avling];
	return *std::min_element(kan.begin(), kan.end(), [&](int a, int b) { return antall[a] < antall[b]; });
}

std::vector<int> Bygd::Jordet(int id) const
{
	std::vector<int> ut; const auto i = ting.find(id); if (i == ting.end() || i->second.slag != Slag::Aaker) return ut; ut.push_back(id);
	for (size_t k = 0; k < ut.size(); ++k)
	{
		const Ting& t = ting.at(ut[k]); for (const auto& [x, y] : {std::pair{t.x - 1, t.y}, {t.x + 1, t.y}, {t.x, t.y - 1}, {t.x, t.y + 1}}) if (const Ting* n = Paa(x, y); n && n->slag == Slag::Aaker && std::find(ut.begin(), ut.end(), n->id) == ut.end()) ut.push_back(n->id);
	}
	return ut;
}

int Bygd::Velgavling(int id, int slag)
{
	if (slag != -1 && std::find(std::begin(avling::JORDENE), std::end(avling::JORDENE), slag) == std::end(avling::JORDENE)) return 0;
	const auto l = Jordet(id); for (const int i : l) ting.at(i).onske = slag; return int(l.size());
}

// Bare rutene som ikke er helt vanlig kål. Uten delen er alt kål, og folk velger
static bool Uvanlig(const Ting& t) { return t.avling != avling::KAAL || t.onske >= 0; }
bool Bygd::HarAvlinger() const { const auto& l = Alle(Slag::Aaker); return std::any_of(l.begin(), l.end(), [&](int id) { return Uvanlig(ting.at(id)); }); }
void Bygd::SkrivAvlinger(std::ostream& o) const
{
	const auto& l = Alle(Slag::Aaker); o << std::count_if(l.begin(), l.end(), [&](int id) { return Uvanlig(ting.at(id)); }) << ' ';
	for (const int id : l) if (const Ting& t = ting.at(id); Uvanlig(t)) o << id << ' ' << t.avling << ' ' << t.onske << ' ';
}
bool Bygd::LesAvlinger(std::istream& i)
{
	const auto dyrkes = [](int s) { return std::find(std::begin(avling::JORDENE), std::end(avling::JORDENE), s) != std::end(avling::JORDENE); };
	int n = 0; if (!(i >> n) || n < 0) return false;
	while (n--) { int id, a, o; if (!(i >> id >> a >> o) || !dyrkes(a) || (o != -1 && !dyrkes(o))) return false; const auto t = ting.find(id); if (t == ting.end() || t->second.slag != Slag::Aaker) return false; t->second.avling = a; t->second.onske = o; }
	return true;
}
}
