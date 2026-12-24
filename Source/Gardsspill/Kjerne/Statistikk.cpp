#include "Statistikk.h"
#include <charconv>
#include <cmath>
#include <cstdlib>

namespace gard::stat
{
const char* Varenavn(int v) { static const char* N[] = {"Wood", "Stone", "Fish", "Cabbage", "Berries", "Iron", "Coal", "Crystals"}; return v >= 0 && v < int(std::size(N)) ? N[v] : "Other goods"; }

static std::vector<Rekke> LagRekker()
{
	std::vector<Rekke> r(REKKER); const auto en = [&](int nr, const char* noekkel, const char* navn, Kort k, Type t, bool av = false, bool desimal = false) { r[nr] = {noekkel, navn, k, t, av, desimal}; };
	const Type N = Type::Nivaa, S = Type::Strom, A = Type::Sum;
	for (int v = 0; v < VARER; ++v)
	{
		const std::string nr = std::to_string(v); r[R_LAGET + v] = {"laget" + nr, Varenavn(v), Kort::Laget, S}; r[R_BRUKT + v] = {"brukt" + nr, Varenavn(v), Kort::Brukt, S}; r[R_LAGER + v] = {"lager" + nr, Varenavn(v), Kort::Lager, N};
	}
	for (int j = 0; j < JOBBER; ++j) r[R_JOBB + j] = {"jobb" + std::to_string(j), Bygd::Tekst(Jobb(j)), Kort::Jobber, N};
	en(R_VINTER, "vinter", "Winter", Kort::Skjult, N); en(R_NATT, "natt", "Night", Kort::Skjult, N);
	en(R_MATDAGER, "matdager", "Days of food", Kort::Rekker, N, false, true); en(R_VEDNETTER, "vednetter", "Winter nights of wood", Kort::Rekker, N, false, true);
	en(R_FOLK, "folk", "Everyone", Kort::Folket, N); en(R_VOKSNE, "voksne", "Adults", Kort::Folket, N); en(R_BARN, "barn", "Children", Kort::Folket, N); en(R_GAMLE, "gamle", "Elders", Kort::Folket, N, true); en(R_KVINNER, "kvinner", "Women and girls", Kort::Folket, N, true); en(R_MENN, "menn", "Men and boys", Kort::Folket, N, true); en(R_PAR, "par", "Couples", Kort::Folket, N, true);
	en(R_FODT, "fodt", "Born", Kort::Kommer, A); en(R_KOM, "kom", "Moved in", Kort::Kommer, A); en(R_VOKSEN, "voksen", "Grew up", Kort::Kommer, A); en(R_NYTTPAR, "nyttpar", "New couples", Kort::Kommer, A); en(R_DRO, "dro", "Moved away", Kort::Kommer, A);
	en(R_METTHET, "metthet", behov::Navn(behov::Slag::Mat), Kort::Velferd, N); en(R_HUMOR, "humor", "Mood", Kort::Velferd, N);
	for (int s = 1; s < behov::SLAG; ++s) r[R_BEHOV + s - 1] = {"behov" + std::to_string(s), behov::Navn(behov::Slag(s)), Kort::Velferd, N};
	 en(R_ERFARING, "erfaring", "Best skill, average %", Kort::Velferd, N, true); en(R_ALDER, "alder", "Average age, days", Kort::Velferd, N, true);
	en(R_SULTNE, "sultne", "Hungry", Kort::Noed, N); en(R_KALDE, "kalde", "Cold", Kort::Noed, N); en(R_UTENSENG, "utenseng", "Without a bed", Kort::Noed, N); en(R_LAVT, "lavt", "Low on something", Kort::Noed, N);
	static const char* T[] = {"Working", "Walking", "Carrying goods", "Eating", "Washing and breaks", "Talking", "Sleeping", "Free time"}; static_assert(std::size(T) == BRUK); for (int t = 0; t < BRUK; ++t) { r[R_TID + t] = {"dagen" + std::to_string(t), T[t], Kort::Tiden, N}; r[R_TID + t].dagen = true; }
	en(R_HUS, "hus", "Houses", Kort::Bygg, N); en(R_LAGRE, "lagre", "Storage buildings", Kort::Bygg, N); en(R_JORDER, "jorder", "Field plots", Kort::Bygg, N); en(R_TOMTER, "tomter", "Building sites", Kort::Bygg, N); en(R_HAUGER, "hauger", "Piles on the ground", Kort::Bygg, N, true);
	en(R_FELT, "felt", "Trees chopped", Kort::Land, S); en(R_STEINFJERNET, "steinfjernet", "Rocks cleared", Kort::Utfoert, S); en(R_FANGST, "fangst", "Catches of fish", Kort::Utfoert, S); en(R_SAADD, "saadd", "Plots sown", Kort::Utfoert, S); en(R_VANNET, "vannet", "Plots watered", Kort::Utfoert, S); en(R_HOSTET, "hostet", "Plots harvested", Kort::Utfoert, S); en(R_BYGDHUS, "bygdhus", "Houses built", Kort::Utfoert, S, true); en(R_BYGDLAGER, "bygdlager", "Storage buildings built", Kort::Utfoert, S, true);
	en(R_MAALTID, "maaltid", "Meals eaten", Kort::Hverdag, S); en(R_LEVERT, "levert", "Goods carried home", Kort::Hverdag, S); en(R_PRAT, "prat", "Chats", Kort::Hverdag, S); en(R_BRENT, "brent", "Firewood burned", Kort::Hverdag, S); en(R_SKRITT, "skritt", "Steps walked", Kort::Hverdag, S, true);
	en(R_HYTTER, "hytter", "Workplaces", Kort::Bygg, N); en(R_BYGDHYTTE, "bygdhytte", "Workplaces built", Kort::Utfoert, S);
	en(R_KJENTLAND, "kjentland", "Known land, tiles", Kort::Skjult, N); en(R_NYTTLAND, "nyttland", "New land, tiles", Kort::Land, S, true); en(R_BIOMER, "biomer", "Kinds of land seen", Kort::Skjult, N); en(R_LENGST, "lengst", "Farthest from the campfire now, tiles", Kort::Skjult, N);
	en(R_PLANTET, "plantet", "Trees planted", Kort::Land, S); en(R_VOKST, "vokst", "Planted trees grown up", Kort::Land, S); en(R_UNGE, "unge", "Young trees growing", Kort::Skjult, N);
	en(R_VENNEPAR, "vennepar", "Friendships", Kort::Forhold, N); en(R_NAERPAR, "naerpar", "Close friendships", Kort::Forhold, N); en(R_UVENNPAR, "uvennpar", "Rivalries", Kort::Forhold, N); en(R_FIENDEPAR, "fiendepar", "Bitter enemies", Kort::Forhold, N);
	const auto sent = [&](int nr, const std::string& noekkel, const char* navn, Kort k, Type t) { r[nr] = {noekkel, navn, k, t, false, false, true}; };
	sent(R_SULTET, "sultet", "Began to starve", Kort::Uhell, A); sent(R_FROS, "fros", "Cold nights", Kort::Uhell, A); sent(R_UHELL, "uhell", "Toilet accidents", Kort::Uhell, A); sent(R_SOVNET, "sovnet", "Collapsed, too tired", Kort::Uhell, A);
	sent(R_HYTTEBAER, "hyttebaer", "Berries gathered", Kort::Hyttene, S); sent(R_HYTTEVED, "hytteved", "Wood from foresters", Kort::Hyttene, S); sent(R_HYTTEHENT, "hyttehent", "Taken to storage", Kort::Hyttene, S);
	sent(R_VENTBAER, "ventbaer", "Berries waiting", Kort::Hyttelager, N); sent(R_VENTVED, "ventved", "Wood waiting", Kort::Hyttelager, N); sent(R_FULLHYTTE, "fullhytte", "Full workplaces", Kort::Hyttelager, N); sent(R_HYTTEFOLK, "hyttefolk", "People working there", Kort::Hyttelager, N);
	// det som kommer fra Tellere
	static const char* D[] = {"Old age", "Hunger", "Cold", "Sickness", "Attack", "Murder", "Thirst", "Snakebite", "Wolves"}; static_assert(std::size(D) == DODSFALL); for (int d = 0; d < DODSFALL; ++d) sent(R_DODE + d, "dode" + std::to_string(d), D[d], Kort::Dode, A);
	for (int v = 0; v < VARER; ++v) { const std::string nr = std::to_string(v); sent(R_KJOPT + v, "kjopt" + nr, Varenavn(v), Kort::Kjopt, S); sent(R_SOLGT + v, "solgt" + nr, Varenavn(v), Kort::Solgt, S); sent(R_TAPT + v, "tapt" + nr, Varenavn(v), Kort::Tapt, A); }
	static const char* W[] = {"Clear", "Rain", "Storm", "Snow"}; static_assert(std::size(W) == size_t(Vaer::Antall)); for (int w = 0; w < int(Vaer::Antall); ++w) sent(R_VAER + w, "vaer" + std::to_string(w), W[w], Kort::Vaeret, N);
	sent(R_VENNER, "venner", "New friends", Kort::Vennskap, A); sent(R_UVENNER, "uvenner", "New rivals", Kort::Vennskap, A); sent(R_FORSONT, "forsont", "Made peace", Kort::Vennskap, A);
	sent(R_DRAPSFORSOK, "drapsforsok", "Attacks between people", Kort::Strid, A); sent(R_OPPKLART, "oppklart", "Crimes solved", Kort::Strid, A); sent(R_UOPPKLART, "uoppklart", "Never solved", Kort::Strid, A);
	sent(R_HANDLER, "handler", "Trades", Kort::Handel, A); sent(R_REISER, "reiser", "Trips to other towns", Kort::Handel, A); sent(R_HJELPERE, "hjelpere", "Helping with other work", Kort::Jobber, N); sent(R_ANGREP, "angrep", "Raids", Kort::Krig, A); sent(R_VUNNET, "vunnet", "Beaten back", Kort::Krig, A); sent(R_FIENDER, "fiender", "Enemies killed", Kort::Krig, A); sent(R_HUSBRENT, "husbrent", "Our buildings burned down", Kort::Krig, A); sent(R_LYN, "lyn", "Lightning strikes", Kort::Uhell, A);
	sent(R_GRUVEUT, "gruveut", "Mined", Kort::Hyttene, S); sent(R_VENTGRUVE, "ventgruve", "Stone and ore waiting", Kort::Hyttelager, N); for (const Virkerekke& q : Virkerekker()) sent(q.nr, q.noekkel, q.navn, q.kort, q.type);
	return r;
}
const std::vector<Rekke>& Rekker() { static const std::vector<Rekke> R = LagRekker(); return R; }

std::string Rekordnavn(int nr)
{
	if (nr < REK_FOLK) { std::string v = Varenavn(nr < REK_MEST ? nr - REK_DAG : nr - REK_MEST); v[0] = char(v[0] + 32); return "Most " + v + (nr < REK_MEST ? " in one day" : " by one person"); }
	static const char* N[] = {"Most people", "Most food stored", "Most wood stored", "Steps in one day", "Longest walk", "Most goods carried", "Hardest worker", "Biggest appetite", "Most talkative", "Most trees chopped", "Most cold nights", "Most trees planted", "Farthest from home", "Most new land in one day", "Most friends", "Most free time"}; return N[nr - REK_FOLK];
}
const char* Rekordenhet(int nr, long long tall)
{
	if (nr < REK_FOLK) return "";
	static const char* E[] = {"person", "food", "wood", "step", "step", "goods", "", "meal", "chat", "tree", "night", "tree", "tile", "tile", "friend", ""}; if (tall == 1) return E[nr - REK_FOLK];
	static const char* N[] = {"people", "food", "wood", "steps", "steps", "goods", "", "meals", "chats", "trees", "nights", "trees", "tiles", "tiles", "friends", ""}; return N[nr - REK_FOLK];
}

// ------------------------------------------------ historiene
void Statistikk::Tomme()
{
	const int aar = 4 * AARSDAGER, hver[TIDSROM] = {1, AARSDAGER, aar, 10 * aar, 1}; // en prøve er 1/120 døgn, så 120 punkter dekker akkurat tidsrommet
	for (int i = 0; i < TIDSROM; ++i) { Historie& h = hist[i]; h = Historie(); h.hver = hver[i] * PR_DOGN / PUNKTER; if (h.hver < 1) h.hver = 1; h.p.assign(size_t(REKKER) * PUNKTER, 0); h.sum.assign(REKKER, 0); }
}

static long long Snitt(long long s, long long n) { return n ? (s >= 0 ? (s + n / 2) / n : -((-s + n / 2) / n)) : 0; }

// En prøve til. Er punktet fullt, legges det i ringen. Historien om alt har ingen ring: når den er full, slås punktene sammen to og to
void Statistikk::Legg(Historie& h, bool alt)
{
	const auto& R = Rekker(); for (int r = 0; r < REKKER; ++r) h.sum[r] += naa[r];
	if (++h.k < h.hver) return;
	if (alt && h.n == PUNKTER)
	{
		for (int r = 0; r < REKKER; ++r) for (int i = 0; i < PUNKTER / 2; ++i) { const long long s = (long long)(P(h, r, 2 * i)) + P(h, r, 2 * i + 1); P(h, r, i) = int32_t(R[r].type == Type::Nivaa ? Snitt(s, 2) : s); }
		h.n /= 2; h.hver *= 2; return; // punktet som er i gang, blir dobbelt så langt og går videre
	}
	const int i = h.n % PUNKTER; for (int r = 0; r < REKKER; ++r) { P(h, r, i) = int32_t(R[r].type == Type::Nivaa ? Snitt(h.sum[r], h.k) : h.sum[r]); h.sum[r] = 0; }
	h.k = 0; ++h.n; if (h.n >= 2 * PUNKTER) h.n -= PUNKTER; // n sier både hvor mange og hvor i ringen
}

std::vector<double> Statistikk::Kurve(int r, int rom) const
{
	const Historie& h = hist[rom]; const Type t = Rekker()[r].type; const int n = Antall(h), m = n + (h.k > 0); std::vector<double> ut(size_t(m), 0.0);
	const auto verdi = [&](int i) { return i < n ? double(P(h, r, i)) : t == Type::Nivaa ? double(h.sum[r]) / h.k : double(h.sum[r]); }; const auto lengde = [&](int i) { return i < n ? h.hver : h.k; };
	if (t == Type::Nivaa)
	{
		const bool dagen = Rekker()[r].dagen, behovet = Rekker()[r].kort == Kort::Velferd; const int vindu = rom == DOGNET ? (dagen ? 6 : 1) : !dagen && !behovet ? 1 : std::max(1, PR_DOGN / h.hver); double s = 0.0, l = 0.0; // delene av dagen og behovene går opp og ned hvert døgn. Bare i det korteste tidsrommet er det det man vil se
		for (int i = 0; i < m; ++i) { s += verdi(i) * lengde(i); l += lengde(i); if (i >= vindu) { s -= verdi(i - vindu) * lengde(i - vindu); l -= lengde(i - vindu); } ut[size_t(i)] = std::max(0.0, s / l) / 10.0; } return ut;
	}
	double s = 0.0, l = 0.0; constexpr int VINDU = 10; // en strøm jevnes ut over en tolvtedel av tidsrommet, ellers er den bare pigger
	for (int i = 0; i < m; ++i)
	{
		s += verdi(i); l += lengde(i); if (t == Type::Sum) { ut[size_t(i)] = s; continue; }
		if (i >= VINDU) { s -= verdi(i - VINDU); l -= lengde(i - VINDU); }
		ut[size_t(i)] = s * PR_DOGN / std::max(l, double(VINDU) * h.hver); // de aller første punktene får ikke blåse opp tallet
	}
	return ut;
}
double Statistikk::Verdi(int r, int rom) const
{
	const Historie& h = hist[rom]; const int n = Antall(h); if (Rekker()[r].type == Type::Nivaa)
	{
		if (!Rekker()[r].dagen) return naa[r] / 10.0;
		double s = double(h.sum[r]), l = h.k; for (int i = 0; i < n; ++i) { s += double(P(h, r, i)) * h.hver; l += h.hver; } return l > 0.0 ? s / l / 10.0 : 0.0;
	}
	double s = double(h.sum[r]); for (int i = 0; i < n; ++i) s += P(h, r, i); return s;
}
double Statistikk::Siden(int rom, int i) const { const Historie& h = hist[rom]; return i <= 0 ? 0.0 : double(h.k ? h.k + (i - 1) * h.hver : i * h.hver) / PR_DOGN; }

// ------------------------------------------------ følge med
// Stedene varer ligger til de hentes
template <class F> static void Lagrene(const Bygd& b, F f) { for (Slag s : {Slag::Lager, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Gruvehus, Slag::Smie}) for (int id : b.Alle(s)) f(b.ting.at(id)); }
static bool Sover(const Folk& f) { return f.plan.gjor == Gjor::Sov && f.bane.empty() && !f.steg; }
static bool Arbeidsplassen(Slag s) { return s == Slag::Skole || Bygd::Plassen(s); } // skolen har egne regler, så den står ikke i tabellen
static Bruk Bruker(const Folk& f)
{
	const Plan& p = f.plan; if (Sover(f)) return SOVER;
	switch (p.gjor)
	{
	case Gjor::Ingenting: return f.fritid == Fritid::Prat ? PRATER : LEDIG;
	case Gjor::Arbeid: return p.begynt || p.jobb == Jobb::Utforsk ? ARBEIDER : GAAR; // for den som utforsker, er det å gå selve arbeidet
	case Gjor::Gaa: return p.jobb == Jobb::Utforsk ? ARBEIDER : GAAR;
	case Gjor::Hent: case Gjor::Lever: return FRAKTER;
	case Gjor::Spis: return p.begynt ? SPISER : GAAR;
	case Gjor::Dekk: return !p.begynt ? GAAR : p.behov == int(behov::Slag::Prat) ? PRATER : STELLER;
	case Gjor::Skole: return p.begynt ? ARBEIDER : GAAR; // læreren arbeider, og for et barn er skolen arbeidet
	default: return GAAR;
	}
}

// Husker hvordan det er nå, så neste tikk har noe å sammenlignes med
// Gravene telles av bygda selv. Tellere har dem bare når noen andre melder om dem, og da skal ingen telles to ganger
static long long Doede(const Bygd& b, const Tellere& t, int d) { return std::max(b.dode[d], t.dode[d]); }
void Statistikk::Fest(const Bygd& b, const Tellere& t)
{
	for (const Folk& f : b.folk) { Foer& a = foer[f.id]; a.x = f.x; a.y = f.y; a.vare = f.vare; a.antall = f.antall; a.tilTomt = f.tilTomt; a.partner = f.partner; a.kulde = f.kulde; a.sultet = f.sultet; a.barn = f.barn; a.sov = Sover(f); a.prat = f.fritid == Fritid::Prat; a.behov = f.behov; a.plan = f.plan; a.virke = Virke::Av(f); }
	if (foer.size() > b.folk.size()) std::erase_if(foer, [&](const auto& q) { return std::none_of(b.folk.begin(), b.folk.end(), [&](const Folk& f) { return f.id == q.first; }); }); // noen har dratt
	for (int v = 0; v < VARER; ++v) { laget[v] = b.laget[v]; brukt[v] = b.brukt[v]; }
	Festvirket(b); talt = t; for (int d = 0; d < DODSFALL; ++d) talt.dode[d] = Doede(b, t, d); byggved = b.byggved; flokk = b.utland.nesteFlokk; laa.clear(); Lagrene(b, [&](const Ting& q) { std::copy(std::begin(q.varer), std::end(q.varer), laa[q.id].begin()); }); sett = b.Sett(); tikk = b.tikk; B = b.B; H = b.H;
}

// Hvem som er noe mer enn bekjente av dem som bor her. Begge må kalle det et vennskap, men det holder at én ser på den andre som uvenn, som i reglene
std::map<std::pair<int, int>, int> Statistikk::Parene(const Bygd& b) const
{
	// hver side av hvert forhold, sortert så de to sidene ligger ved siden av hverandre
	const auto alle = slekt::Bosatte(b); std::vector<int> her; for (const Folk* f : alle) her.push_back(f->id); std::sort(her.begin(), her.end());
	std::vector<std::pair<std::pair<int, int>, int>> sider; for (const Folk* p : alle) for (const auto& [id, k] : p->person.kjente) if (const Folk& f = *p; k.nivaa != person::Forhold::Bekjent && id != f.id && std::binary_search(her.begin(), her.end(), id)) sider.push_back({{std::min(id, f.id), std::max(id, f.id)}, int(k.nivaa)});
	std::sort(sider.begin(), sider.end()); std::map<std::pair<int, int>, int> ut;
	for (size_t i = 0; i < sider.size(); ++i) { const auto& [q, n] = sider[i]; const bool to = i + 1 < sider.size() && sider[i + 1].first == q; if (to || n < 0) ut.emplace_hint(ut.end(), q, n); i += to; } // den laveste siden kommer først
	return ut;
}

// Ser etter nye vennskap og uvennskap. Den som er ny i bygda, har med seg dem man kjenner fra før, og det er ikke noe som har skjedd her
void Statistikk::Forhold(const Bygd& b)
{
	auto ny = Parene(b); const auto fra = [](const auto& m, const auto& q) { const auto i = m.find(q); return i == m.end() ? 0 : i->second; };
	for (const auto& [q, n] : ny) if (foer.count(q.first) && foer.count(q.second)) { const int g = fra(par, q); if (n > 0 && g <= 0) Tell(R_VENNER); if (n < 0 && g >= 0) Tell(R_UVENNER); if (n > 0 && g < 0) Tell(R_FORSONT); }
	for (const auto& [q, g] : par) if (g < 0 && !fra(ny, q) && folk.count(q.first) && folk.count(q.second)) Tell(R_FORSONT);
	par = std::move(ny); for (auto& [id, f] : folk) f.venner = f.uvenner = 0;
	for (const auto& [q, n] : par) for (int id : {q.first, q.second}) if (const auto f = folk.find(id); f != folk.end()) ++(n > 0 ? f->second.venner : f->second.uvenner);
}
// Humøret er det dyreste å regne ut, så hver får sin tur i løpet av tiden mellom to prøver
void Statistikk::Humoret(const Bygd& b, int fra, int antall) { const size_t n = b.folk.size(); for (size_t i = n * size_t(fra) / STEG; i < n * size_t(fra + antall) / STEG; ++i) { humor += b.Humor(b.folk[i]); ++humorfolk; } }
static size_t Pratet(const Bygd& b) { size_t n = b.folk.size(); for (const Folk& f : b.folk) n += f.pratet.size(); return n; }

void Statistikk::Start(const Bygd& b, const Tellere& t)
{
	*this = Statistikk(); bok.Start(b); sinke.Start(b); Tomme(); dag = b.Dag(); sistProve = b.tikk / STEG; for (const Folk* f : slekt::Bosatte(b)) { Ferd& a = folk[f->id]; a.navn = f->navn; a.fra = dag; }
	b.Endret(lest, [](const Endring&) {}); Fest(b, t); for (const Folk& f : b.folk) if (!f.barn) ++tid[size_t(Bruker(f))]; Humoret(b, 0, STEG); par = Parene(b); pratet = Pratet(b); Forhold(b); Prove(b);
}

void Statistikk::NyRekord(int nr, long long n, int d, const std::string& navn, int hvem) { Rekord& r = rekorder[size_t(nr)]; if (n > r.tall) r = {n, d, navn, hvem}; }
void Statistikk::Personrekorder(int id, const Ferd& f, int d)
{
	for (int v = 0; v < VARER; ++v) NyRekord(REK_MEST + v, f.laget[v], d, f.navn, id);
	NyRekord(REK_SKRITT, f.skritt, d, f.navn, id); NyRekord(REK_LEVERT, f.levert, d, f.navn, id); NyRekord(REK_ARBEID, f.arbeid, d, f.navn, id); NyRekord(REK_MAALTID, f.maaltid, d, f.navn, id); NyRekord(REK_PRAT, f.prat, d, f.navn, id); NyRekord(REK_FELT, f.felt, d, f.navn, id); NyRekord(REK_KALDE, f.kalde, d, f.navn, id); NyRekord(REK_PLANTET, f.plantet, d, f.navn, id); NyRekord(REK_LENGST, f.lengst, d, f.navn, id); NyRekord(REK_VENNER, f.venner, d, f.navn, id); NyRekord(REK_LEDIG, f.fri, d, f.navn, id);
}

void Statistikk::Nydag(Ferd& f)
{
	const Dag naa = f.Hittil(); if (naa[D_TIKK] <= f.fradag[D_TIKK]) return;
	Dag d; for (size_t k = 0; k < d.size(); ++k) d[k] = naa[k] - f.fradag[k]; f.fradag = naa; if (f.dager.size() >= DAGBOK) f.dager.erase(f.dager.begin()); f.dager.push_back(d);
}
std::vector<double> Ferd::Dagene(int tall) const
{
	std::vector<double> ut; const auto en = [&](const Dag& d) { const double t = double(std::max(1LL, d[D_TIKK])), v = double(d[size_t(tall)]); ut.push_back(tall == D_ARBEID || tall == D_FRI ? v * 100.0 / t : tall == D_METT ? v / t : v); };
	for (const Dag& d : dager) en(d); Dag d = Hittil(); for (size_t k = 0; k < d.size(); ++k) d[k] -= fradag[k]; en(d); return ut;
}

void Statistikk::Folg(const Bygd& b, const Tellere& te)
{
	if (tikk < 0 || b.tikk < tikk || b.B != B || b.H != H) { Start(b, te); return; } // en annen bygd
	bok.Folg(b); sinke.Folg(b);
	const auto nytt = [](long long er, long long var) { return std::max(0LL, er - var); };
	long long ny[VARER] = {}, borte[VARER] = {}; for (int v = 0; v < VARER; ++v)
	{
		// det som er handlet eller tapt, står også i regnskapet til bygda, men ingen her har laget eller brukt det
		const long long k = nytt(te.kjopt[v], talt.kjopt[v]), s = nytt(te.solgt[v], talt.solgt[v]), m = nytt(te.tapt[v], talt.tapt[v]); Tell(R_KJOPT + v, k); Tell(R_SOLGT + v, s); Tell(R_TAPT + v, m);
		if (const long long igjen = talt.solgt[v] - te.solgt[v]; igjen > 0) { totalt[size_t(R_SOLGT + v)] -= igjen; naa[size_t(R_SOLGT + v)] = std::max(0LL, naa[size_t(R_SOLGT + v)] - igjen); } // kom usolgt hjem, se Bygd::Usolgt
		ny[v] = nytt(b.laget[v] - laget[v], k); borte[v] = nytt(b.brukt[v] - brukt[v], s + m); Tell(R_LAGET + v, ny[v]); Tell(R_BRUKT + v, borte[v]); dagLaget[v] += ny[v];
	}
	long long dode = 0; for (int d = 0; d < DODSFALL; ++d) { const long long n = nytt(Doede(b, te, d), talt.dode[d]); Tell(R_DODE + d, n); dode += n; }
	Tell(R_DRAPSFORSOK, nytt(te.drapsforsok, talt.drapsforsok)); Tell(R_OPPKLART, nytt(te.oppklart, talt.oppklart)); Tell(R_UOPPKLART, nytt(te.uoppklart, talt.uoppklart));
	for (const auto& q : b.ferder) if (q.flokk >= flokk) Tell(R_REISER);
	Tell(R_HANDLER, nytt(te.handler, talt.handler)); Tell(R_ANGREP, nytt(te.angrep, talt.angrep)); Tell(R_VUNNET, nytt(te.vunnet, talt.vunnet)); Tell(R_FIENDER, nytt(te.fiender, talt.fiender)); Tell(R_HUSBRENT, nytt(te.husbrent, talt.husbrent)); Tell(R_LYN, nytt(te.lyn, talt.lyn)); ++vaer[size_t(te.vaer)];
	const long long land = std::max(0LL, b.Sett() - sett); Tell(R_NYTTLAND, land); dagLand += land;
	const auto finn = [&](int id) -> const Ting* { const auto i = b.ting.find(id); return i == b.ting.end() ? nullptr : &i->second; };

	// ting som er endret
	b.Endret(lest, [&](const Endring& e)
	{
		if (e.fra == int(Slag::Tre) && e.til == int(Slag::Spire)) Tell(R_FELT);
		if (e.fra == int(Slag::Berg) && e.til < 0) Tell(R_STEINFJERNET);
		if (e.til == int(Slag::Plante)) Tell(R_PLANTET); if (e.fra == int(Slag::Plante) && e.til == int(Slag::Tre)) Tell(R_VOKST);
		if (e.fra == int(Slag::Tomt) && e.til >= 0) { if (e.til == int(Slag::Hus)) Tell(R_BYGDHUS); else if (e.til == int(Slag::Lager)) Tell(R_BYGDLAGER); else if (Arbeidsplassen(Slag(e.til))) Tell(R_BYGDHYTTE); }
		if (e.til < 0) steder.erase(e.id);
	});
	if (b.Natt() || b.tikk % DOGN == 0) Tell(R_BRENT, std::max(0LL, borte[VED] - (b.byggved - byggved)));

	// folk, sammenlignet med hvordan de var sist
	const auto rom = [](const Ting* t) { return t && (t->slag == Slag::Lager || Bygd::Plassen(t->slag)); }; std::map<int, std::array<int, VARER>> rett; // rett: det som er kommet inn minus det som er tatt ut, etter det folk gjorde
	const auto gir = [](const Ting& t, int v) { const Arbeidsplass* a = Bygd::Plassen(t.slag); return a && a->Gir(v); }; // resten som ligger der, er det arbeiderne bruker selv
	const auto inn = [&](const Ting& t, long long n, int v) { steder[t.id].inn += n; if (t.slag == Slag::Gruvehus && gir(t, v)) Tell(R_GRUVEUT, n); if (t.slag == Slag::Sankerhytte) Tell(R_HYTTEBAER, n); if (t.slag == Slag::Skogvokterhytte) Tell(R_HYTTEVED, n); };
	const auto ut = [&](const Ting& t, long long n, int v) { steder[t.id].ut += n; if (gir(t, v)) Tell(R_HYTTEHENT, n); };
	const Ting* baal = b.Alle(Slag::Baal).empty() ? nullptr : finn(b.Alle(Slag::Baal)[0]);
	for (const Folk& f : b.folk)
	{
		const auto i = foer.find(f.id); const bool hjemkommet = i == foer.end() && folk.count(f.id); Ferd& a = folk[f.id]; if (hjemkommet) continue; if (i == foer.end()) { a.navn = f.navn; a.fra = b.Dag(); Tell(f.barn ? R_FODT : R_KOM); continue; }
		const Foer& g = i->second; const Plan& p = g.plan; const bool sov = Sover(f);
		if (g.barn && !f.barn) Tell(R_VOKSEN); if (g.partner < 0 && f.partner > f.id) Tell(R_NYTTPAR);
		if (!g.sultet && f.sultet) Tell(R_SULTET); if (f.kulde > g.kulde) { Tell(R_FROS); ++a.kalde; }
		if (!g.prat && f.fritid == Fritid::Prat) 
		{
			// en prat har to, men er bare én. Den andre kan holde på med arbeidet sitt imens, og da er det bare her det synes
			++a.prat; const auto m = std::find_if(b.folk.begin(), b.folk.end(), [&](const Folk& q) { return q.id == f.med; }); const bool begge = m != b.folk.end() && m->fritid == Fritid::Prat && m->med == f.id;
			if (!begge || f.id < f.med) Tell(R_PRAT); if (!begge && m != b.folk.end()) ++folk[m->id].prat;
		}
		if (const int n = std::max(std::abs(f.x - g.x), std::abs(f.y - g.y)); n && n <= 2) { a.skritt += n; dagSkritt += n; Tell(R_SKRITT, n); if (baal) a.lengst = std::max(a.lengst, (long long)(std::max(std::abs(f.x - baal->x), std::abs(f.y - baal->y)))); } // lenger er å bli flyttet
		if (!g.sov && sov) if (const Ting* t = finn(f.plan.maal); t && (t->slag == Slag::Hus || t->slag == Slag::Baal)) ++steder[t->id].netter;
		if (p.gjor == Gjor::Lever && g.antall > f.antall) { const int n = g.antall - f.antall; if (const Ting* t = finn(p.maal); rom(t) && t->id != g.tilTomt /* materialer til en oppgradering blir ikke liggende */) { inn(*t, n, g.vare); rett[t->id][size_t(g.vare)] += n; if (t->slag == Slag::Lager) { a.levert += n; Tell(R_LEVERT, n); } } }
		if (p.gjor == Gjor::Hent && f.antall > g.antall) if (const Ting* t = finn(p.maal); rom(t)) { ut(*t, f.antall - g.antall, f.vare); rett[t->id][size_t(f.vare)] -= f.antall - g.antall; }
		if (f.plan.gjor == Gjor::Spis && f.plan.begynt && !(p.gjor == Gjor::Spis && p.begynt)) { ++a.maaltid; if (f.plan.vare >= 0) ++a.spist[f.plan.vare]; Tell(R_MAALTID); if (const Ting* t = finn(p.maal); p.gjor == Gjor::Spis && rom(t)) { ut(*t, 1, f.plan.vare); --rett[t->id][size_t(f.plan.vare)]; } }
		if (p.gjor == Gjor::Arbeid && p.begynt && p.jobb != Jobb::Bygg && (f.plan.gjor != Gjor::Arbeid || !f.plan.begynt))
		{
			// arbeidet er slutt. Ble det avbrutt, står det igjen hvor mye som mangler
			const Ting* t = finn(p.maal); const bool ferdig = p.jobb == Jobb::Sank ? f.kurv == 0 : p.maal < 0 ? f.kast == 0 : !t || t->arbeid == 0;
			if (ferdig && p.vare >= 0) { const long long n = std::min((long long)(p.antall), ny[p.vare]); a.laget[p.vare] += n; ny[p.vare] -= n; }
			if (ferdig && (p.jobb == Jobb::Hogg || p.jobb == Jobb::Skog) && t && t->slag == Slag::Spire) ++a.felt;
			if (p.sted >= 0) if (const Ting* q = b.Paa(p.sted % B, p.sted / B); q && q->slag == Slag::Plante) ++a.plantet;
			if (ferdig && p.jobb == Jobb::Fiske) Tell(R_FANGST);
			if (ferdig && p.jobb == Jobb::Dyrk && t) { if (p.antall) { Tell(R_HOSTET); steder[t->id].hostet += p.antall; } else Tell(t->vaat ? R_VANNET : R_SAADD); }
		}
		const Bruk br = Bruker(f); ++*std::array{&a.arbeid, &a.gaar, &a.frakter, &a.spiser, &a.steller, &a.prater, &a.sover, &a.fri}[size_t(br)]; if (!f.barn) ++tid[size_t(br)]; if (br == ARBEIDER && f.plan.gjor != Gjor::Skole) ++a.jobbtid[size_t(f.plan.jobb)];
		// et uhell og en som stuper, står ikke i bygda etterpå, men behovene hopper på en måte de ellers aldri gjør
		const auto& b0 = g.behov.tall; const auto& b1 = f.behov.tall; if (b1[int(behov::Slag::Do)] == behov::FULLT && b0[int(behov::Slag::Do)] < behov::Prosent(1) && b1[int(behov::Slag::Vask)] <= b0[int(behov::Slag::Vask)]) Tell(R_UHELL);
		if (b0[int(behov::Slag::Sovn)] > 0 && !b1[int(behov::Slag::Sovn)]) Tell(R_SOVNET);
		a.sulten += f.sult < tall::SULT_SPISER; a.kald += f.kald(); a.ersyk = f.syk.tyngde > 0; a.syk += a.ersyk; a.mett += std::clamp(f.sult, 0, tall::METT) * 100LL / tall::METT;
	}
	// noen som alt står der, legger fra seg i samme tikk som de bestemmer seg. Da er det bare varene som viser det, og hver av dem må ha stått ved lageret og mistet så mange. Flere kan gjøre det samtidig, på samme lager eller hvert sitt
	std::vector<int> gjort; Lagrene(b, [&](const Ting& t)
	{
		const auto i = laa.find(t.id); const auto r = rett.find(t.id); for (int v = 0; v < VARER; ++v)
		{
			int n = t.varer[v] - (i == laa.end() ? 0 : i->second[size_t(v)]) - (r == rett.end() ? 0 : r->second[size_t(v)]); if (!n) continue;
			if (n < 0) { ut(t, -n, v); continue; } inn(t, n, v); if (t.slag != Slag::Lager) continue;
			for (const Folk& f : b.folk) if (const auto q = foer.find(f.id); q != foer.end() && q->second.plan.gjor != Gjor::Lever && q->second.vare == v && f.x >= t.x - 1 && f.x <= t.x + t.b && f.y >= t.y - 1 && f.y <= t.y + t.h && std::find(gjort.begin(), gjort.end(), f.id) == gjort.end())
				if (const int d = q->second.antall - (f.vare == v ? f.antall : 0); d > 0 && d <= n) { folk[f.id].levert += d; Tell(R_LEVERT, d); gjort.push_back(f.id); n -= d; if (!n) break; }
		}
	});
	// var det bare et siste slag igjen, begynte og sluttet arbeidet i samme tikk. Da kjennes det igjen på at noen har fått varen i hendene
	for (int v = 0; v < VARER; ++v) if (ny[v] > 0) for (const Folk& f : b.folk) if (const auto i = foer.find(f.id); i != foer.end() && f.vare == v && i->second.plan.gjor != Gjor::Hent)
		if (const long long n = std::min(ny[v], (long long)(f.antall - (i->second.vare == v ? i->second.antall : 0))); n > 0 && n <= tall::GIR_VED && ny[v] <= tall::GIR_VED) { folk[f.id].laget[v] += n; ny[v] -= n; }
	++tidtikk; Humoret(b, b.tikk % STEG, 1);
	// de som er borte for godt. Den som er ute og reiser, hører til her, og får fortsette med tallene sine etterpå
	if (folk.size() != b.folk.size())
	{
		std::vector<int> her, vekk; for (const Folk* f : slekt::Bosatte(b)) her.push_back(f->id); std::sort(her.begin(), her.end()); for (const auto& [id, f] : folk) if (!std::binary_search(her.begin(), her.end(), id)) vekk.push_back(id);
		const auto grav = [&](int id) { return std::any_of(b.graver.begin(), b.graver.end(), [&](const livslop::Grav& g) { return g.hvem.id == id; }); }; std::stable_partition(vekk.begin(), vekk.end(), grav); // de med grav først, så en som drar i samme tikk, ikke regnes som død
		for (int id : vekk) { if (dode > 0) --dode; else Tell(R_DRO); Personrekorder(id, folk[id], b.Dag()); folk.erase(id); }
	}
	if (const size_t n = Pratet(b); n != pratet || b.Dag() != dag) { pratet = n; Forhold(b); } // forholdene endres bare når noen prater, og om morgenen
	Virket(b); Fest(b, te);
	if (b.Dag() != dag)
	{
		for (auto& [id, f] : folk) Nydag(f);
		for (int v = 0; v < VARER; ++v) { NyRekord(REK_DAG + v, dagLaget[v], dag); dagLaget[v] = 0; } NyRekord(REK_DAGSKRITT, dagSkritt, dag); dagSkritt = 0; NyRekord(REK_LAND, dagLand, dag); dagLand = 0; dag = b.Dag();
	}
	if (b.tikk / STEG != sistProve) { sistProve = b.tikk / STEG; Prove(b); }
}

void Statistikk::Prove(const Bygd& b)
{
	bybok.Folg(b);
	const auto alle = slekt::Bosatte(b); const int n = int(alle.size()), hjemme = int(b.folk.size()); int mat = 0; for (int v = 0; v < VARER; ++v) { const int a = b.Antall(Vare(v)); Sett(R_LAGER + v, 10LL * a); if (Mat(v)) mat += a; }
	int jobb[JOBBER] = {}, barn = 0, gamle = 0, kvinner = 0, antallpar = 0, sultne = 0, kalde = 0; long long mett = 0, evne = 0, alder = 0;
	for (const Folk* p : alle) { const Folk& f = *p; barn += f.barn; gamle += f.gammel; kvinner += f.kvinne; antallpar += f.partner > f.id; alder += f.alder; if (!f.barn) evne += *std::max_element(f.evne, f.evne + JOBBER); }
	for (const Folk& f : b.folk) { if (!f.barn && f.jobb < Jobb::Antall) ++jobb[int(f.jobb)]; sultne += f.sult < tall::SULT_SPISER; kalde += f.kald(); mett += f.sult; } // behovene og jobbene gjelder dem som er hjemme
	int hjelpere = 0; for (const Folk& f : b.folk) hjelpere += Hjelper(f); Sett(R_HJELPERE, 10LL * hjelpere); totalt[R_HJELPERE] += hjelpere;
	for (int j = 0; j < JOBBER; ++j) Sett(R_JOBB + j, 10LL * jobb[j]);
	const int senger = b.Sengene(), voksne = n - barn;
	Sett(R_VINTER, b.Tid() == Aarstid::Vinter ? 10 : 0); Sett(R_NATT, b.Natt() ? 10 : 0); Sett(R_MATDAGER, 10LL * mat / std::max(1, b.MatPerDag())); Sett(R_VEDNETTER, 10LL * b.Antall(VED) / std::max(1, b.VedPerNatt()));
	Sett(R_FOLK, 10LL * n); Sett(R_VOKSNE, 10LL * voksne); Sett(R_BARN, 10LL * barn); Sett(R_GAMLE, 10LL * gamle); Sett(R_KVINNER, 10LL * kvinner); Sett(R_MENN, 10LL * (n - kvinner)); Sett(R_PAR, 10LL * antallpar);
	Sett(R_METTHET, hjemme ? mett * 1000 / tall::METT / hjemme : 0); Sett(R_ERFARING, voksne ? 10 * evne / voksne : 0); Sett(R_ALDER, n ? 10 * alder / n : 0); Sett(R_SULTNE, 10LL * sultne); Sett(R_KALDE, 10LL * kalde); Sett(R_UTENSENG, 10LL * std::max(0, n - senger));
	long long tidalt = 0; for (long long t : tid) tidalt += t; for (int i = 0; i < BRUK; ++i) { if (tidalt) Sett(R_TID + i, (1000 * tid[size_t(i)] + tidalt / 2) / tidalt); tid[size_t(i)] = 0; } // promille av tiden til de voksne
	long long behovet[behov::SLAG] = {}; int lavt = 0; for (const Folk& f : b.folk) { bool l = false; for (int s = 1; s < behov::SLAG; ++s) { behovet[s] += f.behov.tall[s]; l |= f.behov.tall[s] < behov::Prosent(behov::LAVT); } lavt += l; }
	if (humorfolk) Sett(R_HUMOR, 10 * humor / humorfolk); humor = humorfolk = 0; for (int s = 1; s < behov::SLAG; ++s) Sett(R_BEHOV + s - 1, hjemme ? 1000 * behovet[s] / behov::FULLT / hjemme : 0); Sett(R_LAVT, 10LL * lavt);
	int forhold[5] = {}; for (const auto& [q, k] : par) ++forhold[k + 2]; Sett(R_VENNEPAR, 10LL * (forhold[3] + forhold[4])); Sett(R_NAERPAR, 10LL * forhold[4]); Sett(R_UVENNPAR, 10LL * (forhold[0] + forhold[1])); Sett(R_FIENDEPAR, 10LL * forhold[0]);
	int vent[3] = {}, fulle = 0, hytter = 0, hyttefolk = 0; for (Slag s : {Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Gruvehus}) for (int id : b.Alle(s)) { const int h = b.Fylt(b.ting.at(id)); vent[s == Slag::Gruvehus ? 2 : s == Slag::Skogvokterhytte] += h; fulle += h >= b.Rommer(b.ting.at(id)); ++hytter; } for (const Folk& f : b.folk) hyttefolk += f.hytte >= 0;
	Sett(R_VENTBAER, 10LL * vent[0]); Sett(R_VENTVED, 10LL * vent[1]); Sett(R_VENTGRUVE, 10LL * vent[2]); totalt[R_VENTGRUVE] += int(b.Alle(Slag::Gruvehus).size()); Sett(R_FULLHYTTE, 10LL * fulle); Sett(R_HYTTEFOLK, 10LL * hyttefolk); totalt[R_VENTBAER] += int(b.Alle(Slag::Sankerhytte).size()); totalt[R_VENTVED] += int(b.Alle(Slag::Skogvokterhytte).size()); totalt[R_FULLHYTTE] += hytter; totalt[R_HYTTEFOLK] += hytter; // vises når det finnes en hytte
	const bool annet = totalt[R_VAER] > 0 || std::any_of(vaer.begin() + 1, vaer.end(), [](long long v) { return v > 0; }); for (size_t w = 0; w < vaer.size(); ++w) { if (tidtikk && annet) { Sett(R_VAER + int(w), 1000 * vaer[w] / tidtikk); totalt[size_t(R_VAER) + w] += vaer[w]; } vaer[w] = 0; } // i prosent av tiden. Er det alltid klart, er det ikke noe vær å vise
	tidtikk = 0;
	Virkenivaa(b);
	const auto ant = [&](Slag s) { return 10LL * int(b.Alle(s).size()); }; long long arbeidsplasser = 0; for (int s = int(Slag::Lager); s <= int(Slag::Legehytte); ++s) if (Arbeidsplassen(Slag(s))) arbeidsplasser += ant(Slag(s)); Sett(R_HUS, ant(Slag::Hus)); Sett(R_LAGRE, ant(Slag::Lager)); Sett(R_JORDER, ant(Slag::Aaker)); Sett(R_TOMTER, ant(Slag::Tomt)); Sett(R_HAUGER, ant(Slag::Haug));
	int lengst = 0, biomer = 0; if (!b.Alle(Slag::Baal).empty()) { const Ting& t = b.ting.at(b.Alle(Slag::Baal)[0]); for (const Folk& f : b.folk) lengst = std::max({lengst, std::abs(f.x - t.x), std::abs(f.y - t.y)}); } for (uint32_t m = b.Biomer(); m; m &= m - 1) ++biomer;
	Sett(R_LENGST, 10LL * lengst); Sett(R_BIOMER, 10LL * biomer); Sett(R_KJENTLAND, std::min(10LL * b.Sett(), (long long)(INT32_MAX))); Sett(R_HYTTER, arbeidsplasser); Sett(R_UNGE, ant(Slag::Plante));
	NyRekord(REK_FOLK, n, b.Dag()); NyRekord(REK_MAT, mat, b.Dag()); NyRekord(REK_VED, b.Antall(VED), b.Dag()); for (const auto& [id, f] : folk) { Personrekorder(id, f, b.Dag()); bok.Gjort(id, slekt::Linje::Laget, f.Laget()); bok.Gjort(id, slekt::Linje::Felt, f.felt); bok.Gjort(id, slekt::Linje::Plantet, f.plantet); bok.Gjort(id, slekt::Linje::Levert, f.levert); }

	// det samme for hver dag, så årene kan sammenlignes. Den første prøven om morgenen er det siste som skjedde dagen før
	if (prover)
	{
		std::array<long long, AARSTALL> a{}; for (int v = 0; v < VARER; ++v) if (Mat(v)) { a[A_MAT] += naa[size_t(R_LAGET + v)]; a[A_SPIST] += naa[size_t(R_BRUKT + v)]; } for (int d = 0; d < DODSFALL; ++d) a[A_DODE] += naa[size_t(R_DODE + d)];
		a[A_FOLK] = n; a[A_FODT] = naa[R_FODT]; a[A_KOM] = naa[R_KOM]; a[A_DRO] = naa[R_DRO]; a[A_MATMINST] = mat; a[A_VED] = naa[size_t(R_LAGET + int(VED))]; a[A_BRENT] = naa[R_BRENT]; a[A_VEDMINST] = b.Antall(VED); a[A_STEIN] = naa[size_t(R_LAGET + int(STEIN))]; a[A_HUS] = naa[R_BYGDHUS] + naa[R_BYGDLAGER] + naa[R_BYGDHYTTE];
		a[A_SULTNE] = naa[R_SULTNE]; a[A_KALDE] = naa[R_KALDE]; a[A_HUMOR] = naa[R_HUMOR]; a[A_JOBBER] = naa[size_t(R_TID + int(ARBEIDER))]; a[A_GAAR] = naa[size_t(R_TID + int(GAAR))] + naa[size_t(R_TID + int(FRAKTER))]; aarbok.Legg(std::max(1, (b.tikk - 1) / DOGN + 1), a);
	}

	++prover; for (int i = 0; i < TIDSROM; ++i) Legg(hist[size_t(i)], i == ALT);
	const auto& R = Rekker(); for (int r = 0; r < REKKER; ++r) if (R[size_t(r)].type != Type::Nivaa) naa[size_t(r)] = 0;
}

// ------------------------------------------------ lagring
// Hver rekke har en nøkkel, så rekker kan komme til eller flyttes uten at gamle filer slutter å virke. Like tall etter hverandre skrives som tall*antall
static const std::string_view MERKE = "\nTALL2 ", GAMMELT = "\nTALL1 "; // i den gamle var dagen delt i fem
static const std::string_view HVEMMERKE = "\nREKHVEM1 ";
namespace
{
struct Ut { std::string s; void operator()(long long v) { char c[24]; s.append(c, std::to_chars(c, c + 24, v).ptr); s += ' '; } void operator()(const std::string& v) { s += v.empty() ? "-" : v; s += ' '; } };
struct Inn
{
	std::string_view s; bool ok = true; long long lik = 0, igjen = 0;
	std::string_view Ord() { while (!s.empty() && s[0] == ' ') s.remove_prefix(1); const size_t n = std::min(s.find(' '), s.size()); const auto o = s.substr(0, n); s.remove_prefix(n); if (o.empty()) ok = false; return o; }
	long long Tall(long long fra = -(1LL << 60), long long til = 1LL << 60) { const auto o = Ord(); long long v = 0; const auto r = std::from_chars(o.data(), o.data() + o.size(), v); if (r.ec != std::errc() || r.ptr != o.data() + o.size() || v < fra || v > til) { ok = false; return 0; } return v; }
	std::string Navn() { const auto o = Ord(); return o == "-" ? std::string() : std::string(o); }
	int32_t Punkt() { if (!igjen) { const auto o = Ord(); const auto r = std::from_chars(o.data(), o.data() + o.size(), lik); igjen = 1; if (r.ec == std::errc() && r.ptr != o.data() + o.size() && *r.ptr == '*') { const auto q = std::from_chars(r.ptr + 1, o.data() + o.size(), igjen); if (q.ec != std::errc() || igjen < 1) ok = false; } else if (r.ec != std::errc() || r.ptr != o.data() + o.size()) ok = false; if (lik < INT32_MIN || lik > INT32_MAX) ok = false; if (!ok) { igjen = 1; lik = 0; } } --igjen; return int32_t(lik); }
};
// Nye tall for en person legges bakerst. Filen sier hvor mange den har, så en gammel fil kan leses
template <class F> auto Ferdtall(F& f) { return std::array{&f.skritt, &f.levert, &f.maaltid, &f.prat, &f.felt, &f.kalde, &f.arbeid, &f.gaar, &f.spiser, &f.sover, &f.fri, &f.plantet, &f.lengst, &f.sulten, &f.kald, &f.syk, &f.mett, &f.ersyk, &f.venner, &f.uvenner, &f.frakter, &f.steller, &f.prater}; }
}

std::string Statistikk::Lagre() const
{
	Ut o; o.s.reserve(1 << 17); o.s = bok.Lagre() + sinke.Lagre() + aarbok.Lagre() + bybok.Lagre(); o.s += HVEMMERKE; o(REKORDER); for (const Rekord& r : rekorder) o(r.hvem); o(std::string("SLUTT")); o.s += MERKE; const auto& R = Rekker(); o(PUNKTER); o(PR_DOGN); o(AARSDAGER); o(VARER); o(REKKER); o(prover); o(dag); o(dagSkritt); o(dagLand); for (long long v : dagLaget) o(v); for (long long v : tid) o(v); o(humor); o(humorfolk); for (long long v : vaer) o(v); o(tidtikk);
	for (const Historie& h : hist) { o(h.hver); o(h.k); o(Antall(h)); }
	for (int r = 0; r < REKKER; ++r)
	{
		o(R[size_t(r)].noekkel); o(int(R[size_t(r)].type)); o(totalt[size_t(r)]); o(naa[size_t(r)]);
		for (const Historie& h : hist) { o(h.sum[size_t(r)]); const int n = Antall(h); for (int i = 0; i < n;) { const int32_t v = P(h, r, i); int j = i + 1; while (j < n && P(h, r, j) == v) ++j; o(v); if (j - i > 1) { o.s.back() = '*'; o(j - i); } i = j; } }
	}
	const Ferd ingen; o((long long)(Ferdtall(ingen).size())); o(JOBBER); o(DAGTALL); o((long long)(folk.size())); for (const auto& [id, f] : folk) { o(id); o(f.navn); o(f.fra); for (long long v : f.laget) o(v); for (const long long* v : Ferdtall(f)) o(*v); for (long long v : f.spist) o(v); for (long long v : f.jobbtid) o(v); for (long long v : f.fradag) o(v); o((long long)(f.dager.size())); for (const Dag& d : f.dager) for (long long v : d) o(v); }
	o((long long)(steder.size())); for (const auto& [id, s] : steder) { o(id); o(s.inn); o(s.ut); o(s.netter); o(s.hostet); }
	o(REKORDER); for (const Rekord& r : rekorder) { o(r.tall); o(r.dag); o(r.navn); }
	o(std::string("SLUTT")); return std::move(o.s);
}

bool Statistikk::Last(std::string_view fil, const Bygd& b, const Tellere& t)
{
	Start(b, t); bok.Last(fil, b); sinke.Last(fil, b); aarbok.Last(fil); bybok.Last(fil, b); size_t m = fil.rfind(MERKE); const bool gammel = m == std::string_view::npos; if (gammel) m = fil.rfind(GAMMELT); if (m == std::string_view::npos) return false;
	Statistikk n = *this; Inn i{fil.substr(m + MERKE.size())};
	if (i.Tall() != PUNKTER || i.Tall() != PR_DOGN || i.Tall() != AARSDAGER || !i.ok) return false; // andre tidsrom
	const int varer = int(i.Tall(1, VARER)), rekker = int(i.Tall(1, 1000)); n.prover = i.Tall(0); n.dag = int(i.Tall(1, 1 << 30)); n.dagSkritt = i.Tall(0); n.dagLand = i.Tall(0); for (int v = 0; v < varer; ++v) n.dagLaget[v] = i.Tall(0); if (gammel) { for (int k = 0; k < 5; ++k) i.Tall(0); n.tid.fill(0); } else { for (long long& v : n.tid) v = i.Tall(0); n.humor = i.Tall(0); n.humorfolk = i.Tall(0); } if (gammel) n.humor = n.humorfolk = 0; for (long long& v : n.vaer) v = i.Tall(0); n.tidtikk = int(i.Tall(0, 1 << 30));
	n.Tomme(); for (Historie& h : n.hist) { const long long hver = i.Tall(1, 1 << 30); if (&h == &n.hist[ALT]) h.hver = int(hver); else if (hver != h.hver) return false; h.k = int(i.Tall(0, h.hver - 1)); h.n = int(i.Tall(0, PUNKTER)); }
	if (!i.ok) return false;
	n.totalt.fill(0); n.naa.fill(0); std::map<std::string, int> nr; for (int r = 0; r < REKKER; ++r) nr[Rekker()[size_t(r)].noekkel] = r;
	for (int q = 0; q < rekker && i.ok; ++q)
	{
		const auto f = nr.find(i.Navn()); const int type = int(i.Tall(0, 2)), r = f != nr.end() && int(Rekker()[size_t(f->second)].type) == type ? f->second : -1; const long long a = i.Tall(), c = i.Tall(); if (r >= 0) { n.totalt[size_t(r)] = a; n.naa[size_t(r)] = c; }
		for (Historie& h : n.hist) { const long long s = i.Tall(); if (r >= 0) h.sum[size_t(r)] = s; for (int k = 0; k < h.n && i.ok; ++k) { const int32_t v = i.Punkt(); if (r >= 0) n.P(h, r, k) = v; } if (i.igjen) i.ok = false; }
	}
	// antall varer i filen kan være færre enn nå. De nye begynner på null
	const Ferd ingen; const size_t ferdtall = size_t(i.Tall(0, (long long)(Ferdtall(ingen).size()))); const int jobber = int(i.Tall(0, JOBBER)), dagtall = int(i.Tall(1, DAGTALL)); const auto en = [&](Dag& d) { for (int k = 0; k < dagtall; ++k) d[size_t(k)] = i.Tall(0); };
	const auto varene = [&](Ferd& f) { for (int v = 0; v < varer; ++v) f.laget[v] = i.Tall(0); const auto alle = Ferdtall(f); for (size_t v = 0; v < ferdtall; ++v) *alle[v] = i.Tall(0); for (int v = 0; v < varer; ++v) f.spist[v] = i.Tall(0); for (int j = 0; j < jobber; ++j) f.jobbtid[j] = i.Tall(0); en(f.fradag); for (long long k = i.Tall(0, DAGBOK); k > 0 && i.ok; --k) en(f.dager.emplace_back()); };
	for (long long k = i.Tall(0, 100000); k > 0 && i.ok; --k) { const int id = int(i.Tall(0, INT32_MAX)); Ferd f; f.navn = i.Navn(); f.fra = int(i.Tall(1, 1 << 30)); varene(f); if (n.folk.count(id)) n.folk[id] = f; }
	n.steder.clear(); for (long long k = i.Tall(0, 1000000); k > 0 && i.ok; --k) { const int id = int(i.Tall(0, INT32_MAX)); Sted s; s.inn = i.Tall(0); s.ut = i.Tall(0); s.netter = i.Tall(0); s.hostet = i.Tall(0); if (b.ting.count(id)) n.steder[id] = s; }
	// rekordene ligger vare for vare, så de må også finne plassen sin når det er kommet nye varer
	n.rekorder.fill({}); const long long rek = i.Tall(2 * varer, REKORDER); for (int k = 0; k < rek && i.ok; ++k) { Rekord r; r.tall = i.Tall(0); r.dag = int(i.Tall(0, 1 << 30)); r.navn = i.Navn(); const int hvor = k < varer ? REK_DAG + k : k < 2 * varer ? REK_MEST + k - varer : REK_FOLK + k - 2 * varer; if (hvor < REKORDER) n.rekorder[size_t(hvor)] = r; }
	if (i.Ord() != "SLUTT" || !i.ok) return false;
	// hvem som satte rekordene, står i sin egen del. En fil fra før den fantes, har bare navnet, og det holder når bare én har hatt det
	std::array<int, REKORDER> satt{}; if (const size_t q = fil.rfind(HVEMMERKE); q != std::string_view::npos) { Inn h{fil.substr(q + HVEMMERKE.size())}; const int antall = int(h.Tall(0, REKORDER)); std::array<int, REKORDER> lest1{}; for (int k = 0; k < antall && h.ok; ++k) { const int hvor = k < varer ? REK_DAG + k : k < 2 * varer ? REK_MEST + k - varer : REK_FOLK + k - 2 * varer; const int id = int(h.Tall(0, INT32_MAX)); if (hvor < REKORDER) lest1[size_t(hvor)] = id; } if (h.ok && h.Ord() == "SLUTT") satt = lest1; }
	for (int k = 0; k < REKORDER; ++k) if (Rekord& r = n.rekorder[size_t(k)]; !r.navn.empty()) { const slekt::Blad* a = bok.Finn(satt[size_t(k)]); if (a && a->navn == r.navn) { r.hvem = satt[size_t(k)]; continue; } int treff = 0; for (const auto& [id, blad] : bok.Alle()) if (blad.navn == r.navn) { ++treff; r.hvem = id; } if (treff != 1) r.hvem = 0; }
	*this = std::move(n); return true;
}
}
