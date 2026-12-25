#include "Bygd.h"
#include "Byplan.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <istream>
#include <map>
#include <ostream>

// Bygda og de andre byene: hva byene får vite om bygda, hva som skjer når de svarer, og hvem herfra som er ute og reiser.
// Byene selv står i Nabo, og hvor husene deres står, i Byplan. Her flyttes bare folk og varer, og hver vare føres i laget og brukt.
namespace gard
{
using nabo::Nyhet; using nabo::GODS;
constexpr int SE_BYER = 20;                       // tikk mellom hver gang noen ser etter byer og flokker
constexpr int BYBREDDE = (byplan::TOMTER + 1) * byplan::TOMT, BYHOYDE = (byplan::RADER + 1) * byplan::GATE + 4; // så langt fra midten av en by kan det stå noe

int Bygd::HjorneX() const { return ramme ? (ramme / 2 - 1) * FELTB : 0; }
int Bygd::HjorneY() const { return ramme ? (rammeH / 2 - 1) * FELTH : 0; }

nabo::Bygda Bygd::Vi() const
{
	nabo::Bygda v; v.dag = Dag(); v.tid = int(Tid()); v.vinter = Vinterdager(); v.kart = true; v.angrep = true; // de slåss på kartet, se Slagene.cpp og Krigstog.cpp. Innbyggerne avgjør om de drar
	for (const Folk& f : folk) { ++v.folk; v.voksne += !f.barn && !f.gammel; }
	for (const avskjed::En& e : avskjeder.liste) if (!e.gaatt) v.voksne -= int(std::count_if(e.drar.begin(), e.drar.end(), [&](int id) { return std::any_of(folk.begin(), folk.end(), [&](const Folk& f) { return f.id == id && !f.barn && !f.gammel; }); })); // de drar om litt
	if (strid.flokk) v.voksne = 0; // ingen kan sendes ut mens de slåss
	if (startkart) { v.x = startkart->sx; v.y = startkart->sy; }
	v.lager[nabo::Mat] = Mat(); v.lager[nabo::Ved] = Antall(VED); v.lager[nabo::Stein] = Antall(STEIN); for (const auto& [by, a] : skattbok.l) v.skattdel[by] = skatt::Del(a); return v;
}

int Bygd::Ute() const { int n = 0; for (const Ferd& f : ferder) n += int(f.folk.size()); return n; }

// Byene finnes bare der landet er stort nok til at noen kan bo der
void Bygd::NyeNaboer()
{
	utland = {}; dagbok = {}; skattbok = {}; oppsigelser = {}; ferder.clear(); avskjeder = {}; if (!startkart || std::min(ramme / 2 * FELTB, rammeH / 2 * FELTH) < nabo::NAERMEST_MAKS + 60) return;
	const nabo::Bygda vi = Vi(); utland = nabo::NyeByer(*startkart, landfro, vi, std::min(nabo::KANT, ramme / 2 * FELTB), std::min(nabo::KANT, rammeH / 2 * FELTH));
}

bool Bygd::Tomtegrunn(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H && !Vann(x, y) && !Vad(x, y); }

// Nummeret på byen som rekker inn i firkanten, regnet fra og med fra. -1 når det ikke er flere
int Bygd::Byen(int x, int y, int b, int h, int fra) const
{
	const int hx = HjorneX(), hy = HjorneY(); for (int i = fra; i < int(utland.byer.size()); ++i) { const nabo::By& q = utland.byer[size_t(i)]; if (q.x + hx + BYBREDDE >= x && q.x + hx - BYBREDDE < x + b && q.y + hy + BYHOYDE >= y && q.y + hy - BYHOYDE < y + h) return i; } return -1;
}
void Bygd::Byramme(int by, int& x0, int& y0, int& x1, int& y1) const { const nabo::By& q = utland.byer[size_t(by)]; const int x = q.x + HjorneX(), y = q.y + HjorneY(); x0 = std::max(0, x - BYBREDDE); x1 = std::min(ramme * FELTB - 1, x + BYBREDDE); y0 = std::max(0, y - BYHOYDE); y1 = std::min(rammeH * FELTH - 1, y + BYHOYDE); }
byplan::Plan Bygd::Planen(int by) const { const int hx = HjorneX(), hy = HjorneY(); return byplan::Lag(byplan::Fra(utland.byer[size_t(by)], Dag()), [&](int x, int y) { return Tomtegrunn(x + hx, y + hy); }); }

// Der en by står eller har vokst siden i går, er trær og stein ryddet bort. Bare der landet er laget
void Bygd::RyddByer()
{
	const int hx = HjorneX(), hy = HjorneY(); std::vector<int> bort;
	for (const nabo::By& q : utland.byer)
	{
		const int x = q.x + hx, y = q.y + hy; if (x < 0 || y < 0 || x >= ramme * FELTB || y >= rammeH * FELTH || !laget_[size_t(y / FELTH) * ramme + x / FELTB]) continue;
		const byplan::Plan p = Planen(int(&q - utland.byer.data()));
		for (int j = std::max(0, p.y0 + hy - 1); j <= std::min(H - 1, p.y1 + hy + 1); ++j) for (int i = std::max(0, p.x0 + hx - 1); i <= std::min(B - 1, p.x1 + hx + 1); ++i)
			if (const int id = oppslag[size_t(j) * B + i]; id && p.Ryddet(i - hx, j - hy)) { const Slag s = ting.at(id).slag; if (s == Slag::Tre || s == Slag::Berg || s == Slag::Spire || s == Slag::Plante) bort.push_back(id); }
	}
	for (const int id : bort) TaBort(id);
	veggfelt = size_t(-1);
}

// Husene i byer der noen bor, stenger for den som går, som husene i bygda. Regnes ut på nytt når byene eller landet er endret, og lagres ikke
void Bygd::Byvegger()
{
	if (utland.byer.empty() && byvegg.empty()) return;
	if (veggfelt != felt_.size())
	{
		veggfelt = felt_.size(); const int hx = HjorneX(), hy = HjorneY(); std::vector<int> ny;
		for (const nabo::By& q : utland.byer)
		{
			const int x = q.x + hx, y = q.y + hy; if (!q.lever || x < 0 || y < 0 || x >= ramme * FELTB || y >= rammeH * FELTH || !laget_[size_t(y / FELTH) * ramme + x / FELTB]) continue;
			for (const byplan::Sted& s : Planen(int(&q - utland.byer.data())).steder) if (s.slag == byplan::Slag::Hus || s.slag == byplan::Slag::Ruin || s.slag == byplan::Slag::Lager || s.slag == byplan::Slag::Taarn)
				for (int j = std::max(0, s.y + hy); j < std::min(H, s.y + s.h + hy); ++j) for (int i = std::max(0, s.x + hx); i < std::min(B, s.x + s.b + hx); ++i) ny.push_back(j * B + i);
		}
		std::sort(ny.begin(), ny.end());
		for (const int r : byvegg) if (!std::binary_search(ny.begin(), ny.end(), r) && sperret[r] && kjent[r] && !vann[r] && !oppslag[r]) { sperret[r] = 0; Aapnet(r); vandretFra = -1; } // huset er borte
		byvegg = std::move(ny);
	}
	// også det noen nettopp har sett. Avstandene fra bålet står, som når noe annet stenger, for de er fortsatt et trygt minstemål
	for (const int r : byvegg) if (!sperret[r] && !oppslag[r]) { sperret[r] = 1; vandretFra = -1; Ting t; t.x = r % B; t.y = r / B; t.b = t.h = 1; Stengt(t); }
}

void Bygd::Fortell(const Nyhet& n) { dagbok.Legg(utland, n, Dag()); bynytt.push_back(dagbok.linjer.back()); Husk(n); }

// ------------------------------------------------ varer
void Bygd::TaVare(int v, int n, bool solgt) // fra lagrene. Den som spør, vet at det er nok
{
	for (const int id : Alle(Slag::Lager)) if (n > 0) { Ting& t = ting.at(id); const int k = std::min(t.varer[v], n); t.varer[v] -= k; brukt[v] += k; teller.solgt[v] += solgt ? k : 0; n -= k; }
}
void Bygd::Betal(const int gods[GODS])
{
	TaVare(VED, gods[nabo::Ved]); TaVare(STEIN, gods[nabo::Stein]);
	for (int n = std::min(gods[nabo::Mat], Mat()); n > 0; --n) { Vare v = KAAL; for (const Vare q : {FISK, BAER}) if (Antall(q) > Antall(v)) v = q; TaVare(v, 1); } // alltid av det bygda har mest av
}
static Vare Varen(const Bygd& b, nabo::Gods g) { return g == nabo::Ved ? VED : g == nabo::Stein ? STEIN : b.Antall(FISK) < b.Antall(KAAL) ? FISK : KAAL; }
int Bygd::Romfor(nabo::Gods g) const { const Vare v = Varen(*this, g); int n = 0; for (const int id : Alle(Slag::Lager)) n += std::max(0, Rommer(ting.at(id)) - ting.at(id).varer[v]); return n; }
void Bygd::Faa(int v, int n) // varer utenfra
{
	if (n <= 0) return; laget[v] += n; teller.kjopt[v] += n;
	for (const int id : Alle(Slag::Lager)) { Ting& t = ting.at(id); const int k = std::clamp(Rommer(t) - t.varer[v], 0, n); t.varer[v] += k; n -= k; }
	if (!n) return; const auto& b = Alle(Slag::Baal); const int x = b.empty() ? folk.empty() ? B / 2 : folk[0].x : ting.at(b[0]).x, y = b.empty() ? folk.empty() ? H / 2 : folk[0].y : ting.at(b[0]).y; Dropp(x, y, v, n); // fullt lager: resten legges ved bålet
}
void Bygd::Motta(const int gods[GODS])
{
	for (int g = 0; g < GODS; ++g) Faa(Varen(*this, nabo::Gods(g)), gods[g]);
}
// Det flokken tok med ut og ikke ble kvitt, er verken solgt eller kjøpt. Salget ble ført da de dro
void Bygd::Usolgt(const int gods[GODS])
{
	for (int g = 0; g < GODS; ++g)
	{
		const Vare v = Varen(*this, nabo::Gods(g)); const long long n = std::min<long long>(gods[g], teller.solgt[v]); Faa(v, gods[g]); // er maten ført som noe annet, blir resten stående som et bytte
		if (n > 0) { laget[v] -= n; brukt[v] -= n; teller.kjopt[v] -= n; teller.solgt[v] -= n; }
	}
}

// ------------------------------------------------ folk ut og hjem
// De uten arbeid først. Høyst én av foreldrene til et barn drar, så lenge det finnes andre
void Bygd::SendUt(int flokk, int antall, const std::vector<int>& helst)
{
	std::vector<int> valgt; const auto drar = [&](int id) { return std::find(valgt.begin(), valgt.end(), id) != valgt.end(); };
	while (antall-- > 0)
	{
		int best = -1, bv = 1 << 30; for (int i = 0; i < int(folk.size()); ++i)
		{
			const Folk& f = folk[size_t(i)]; if (f.barn || f.gammel || drar(f.id) || avskjed::Skal(avskjeder, f.id)) continue; bool barn = false; for (const Folk& k : folk) barn |= k.barn && (k.mor == f.id || k.far == f.id);
			const int v = (barn ? f.partner < 0 || drar(f.partner) ? 1000 : 10 : 0) + (f.jobb == Jobb::Ingen ? 0 : 5) + (f.kald() ? 20 : 0) + (f.sult < tall::SULT_SPISER ? 3 : 0) + (sykdom::Trinnet(f.syk) != sykdom::Trinn::Frisk ? 200 : 0) + (Sengeliggende(f) ? 20000 : 0) - (std::find(helst.begin(), helst.end(), f.id) != helst.end() ? 10000 : 0); /* den som ligger til sengs, går bare når ingen andre kan */ if (v < bv) { bv = v; best = i; }
		}
		if (best < 0) break;
		valgt.push_back(folk[size_t(best)].id);
	}
	Ferd ferd; ferd.flokk = flokk; if (TarFarvel(flokk)) { std::sort(valgt.begin(), valgt.end()); avskjeder.liste.push_back({flokk, Dag(), false, valgt, {}}); } else for (const int id : valgt) Pakk(id, ferd); // de som drar i krig, tar farvel først
	ferder.push_back(std::move(ferd));
}
// Personen er ute av bygda, og med i ferden
void Bygd::Pakk(int id, Ferd& ferd)
{
	const auto i = std::find_if(folk.begin(), folk.end(), [&](const Folk& q) { return q.id == id; });
	Folk& f = *i; Avbryt(f, false); LeggNed(f); f.x = f.tx; f.y = f.ty; f.steg = 0; f.bane.clear(); f.hytte = -1; f.gaaDit = false; f.ordre = behov::Ordre::Ingen; f.unngaa.clear(); ferd.folk.push_back(f); folk.erase(i);
}

std::vector<int> Bygd::KomHjem(int flokk, int antall) // de som kom hjem
{
	const auto i = std::find_if(ferder.begin(), ferder.end(), [&](const Ferd& f) { return f.flokk == flokk; }); if (i == ferder.end()) return {};
	const Ferd ferd = std::move(*i); ferder.erase(i); const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal)[0]);
	for (Folk f : ferd.folk)
	{
		int r = baal ? NaermesteUte(baal->x, baal->y + 1, true) : -1; if (r < 0) r = NaermesteUte(f.x, f.y); if (r < 0) r = f.y * B + f.x;
		f.x = f.tx = r % B; f.y = f.ty = r / B; f.neste = tikk; f.sult = std::max(f.sult, tall::METT * 2 / 3); f.sultet = f.frost = f.kulde = 0; f.saaFra = -1; // de har spist på veien
		f.behov = behov::Start(uint32_t(f.id)); f.behovVent = f.ordreFrist = 0; f.pratet.clear(); f.naer.clear(); if (f.partner >= 0 && !Finn(f.partner) && !Borte(f.partner) && std::none_of(ferd.folk.begin(), ferd.folk.end(), [&](const Folk& q) { return q.id == f.partner; })) f.partner = -1;
		if (f.jobb == Jobb::Ingen) f.grunn = Grunn::TrengerOppgave;
		folk.push_back(f);
	}
	if (bistand::Flokken(bistandsbok, flokk)) { std::vector<int> hvem; for (const Folk& f : ferd.folk) hvem.push_back(f.id); FraBistand(hvem, flokk, int(ferd.folk.size()) - antall); }
	else if (krigstog::Finn(krigsbok, flokk)) { std::vector<int> hvem; for (const Folk& f : ferd.folk) hvem.push_back(f.id); FraKrigstog(hvem, flokk); }
	else while (antall < int(ferd.folk.size()) && int(folk.size()) > 1) { Dra(folk.back().id); ++antall; } // ikke alle kom tilbake
	for (const Folk& q : ferd.folk) if (const Folk* f = Finn(q.id); f && f->syk.tyngde > 0) { const auto t = sykdom::Trinnet(f->syk); Si(Hendelse::Nytt, sykdom::Tekst(f->navn, {f->id, t, false, -1}), f, 1); } // først nå vet noen hjemme om det
	std::vector<int> hjemme; for (const Folk& q : ferd.folk) if (Finn(q.id)) hjemme.push_back(q.id); return hjemme;
}
std::vector<int> Bygd::Reisende() const { std::vector<int> l; for (const Ferd& q : ferder) for (const Folk& f : q.folk) l.push_back(f.id); return l; }
const Folk* Bygd::Borte(int id) const { for (const Ferd& q : ferder) for (const Folk& f : q.folk) if (f.id == id) return &f; return nullptr; }

// Folk på flukt får bli så lenge det er senger. De voksne først, og barna følger en av dem
void Bygd::Flyktninger(nabo::Folkeflokk hvem, bool alltid)
{
	if (!Deler) return;
	int plass = Sengene() - int(folk.size()) - Ute(), verge = -1; std::stable_sort(hvem.begin(), hvem.end(), [](const nabo::Innbygger& a, const nabo::Innbygger& b) { return a.alder >= nabo::VOKSEN && b.alder < nabo::VOKSEN; });
	const Ting* baal = Alle(Slag::Baal).empty() ? nullptr : &ting.at(Alle(Slag::Baal)[0]); if (!baal) return;
	for (const nabo::Innbygger& q : hvem)
	{
		const bool barn = q.alder < nabo::VOKSEN; const int r = NaermesteUte(baal->x, baal->y + 1, true); if ((plass-- <= 0 && !alltid) || r < 0 || (barn && verge < 0)) return;
		folkelag::Menneske m = folkelag::Innbygger(*Deler, {q.fro, q.biom}, q.nr, nabo::Levd(q.alder)); if (const auto l = Navnene(); std::find(l.begin(), l.end(), m.navn) != l.end()) m.navn = folkelag::LedigNavn(*Deler, m.kvinne, m.hjem, q.fro + uint32_t(q.nr), l);
		const int id = NyttMenneske(m, r % B, r / B); Folk& f = *Finn(id); f.fodeby = q.fro; f.bynr = q.nr; // fortsatt den samme personen for slekta i byen
		if (barn) { f.barn = true; f.gammel = false; f.yrke = person::Fag::Ingen; f.grunn = Grunn::Leker; f.figur = "barn" + std::to_string(2 * (q.nr % (familie::BARNEFIGURER / 2)) + !f.kvinne); (Finn(verge)->kvinne ? f.mor : f.far) = verge; } else if (verge < 0) verge = id;
		Meld(Hendelse::Kom, &f);
	}
}

const nabo::By* Bygd::Fodebyen(const Folk& f) const { if (f.bynr) for (const nabo::By& b : utland.byer) if (b.fro == f.fodeby) return &b; return nullptr; }

// Delen FODEBY i lagringen: de som er født i en annen by, også når de er ute og reiser
bool Bygd::HarFremmede() const { for (const Folk& f : folk) if (f.bynr) return true; for (const Ferd& q : ferder) for (const Folk& f : q.folk) if (f.bynr) return true; return false; }
void Bygd::SkrivFremmede(std::ostream& o) const
{
	std::vector<const Folk*> l; for (const Folk& f : folk) if (f.bynr) l.push_back(&f); for (const Ferd& q : ferder) for (const Folk& f : q.folk) if (f.bynr) l.push_back(&f);
	o << l.size(); for (const Folk* f : l) o << ' ' << f->id << ' ' << f->fodeby << ' ' << f->bynr;
}
bool Bygd::LesFremmede(std::istream& i)
{
	std::map<int, Folk*> alle; for (Folk& f : folk) alle[f.id] = &f; for (Ferd& q : ferder) for (Folk& f : q.folk) alle[f.id] = &f;
	size_t n = 0; if (!(i >> n) || n > alle.size()) return false;
	while (n--) { int id = 0, nr = 0; uint32_t fro = 0; const bool lest = bool(i >> id >> fro >> nr); const auto f = alle.find(id); if (!lest || f == alle.end() || nr < 1) return false; f->second->fodeby = fro; f->second->bynr = nr; alle.erase(f); }
	return true;
}

// ------------------------------------------------ hver dag, og det spilleren velger
void Bygd::Utland()
{
	if (utland.byer.empty()) return;
	for (Ferd& q : ferder) for (Folk& f : q.folk) ++f.alder;
	std::set<int> varslet; for (const nabo::Flokk& f : utland.flokker) if (f.sett && f.til == nabo::VI) varslet.insert(f.id); // de som er sett på veien, kommer ikke uventet
	Handelsfrist(); const nabo::Bygda vi = Vi(); for (const Folk& f : folk) if (nabo::Vekk(utland, *startkart, vi, f.x - HjorneX(), f.y - HjorneY())) break; // høyst én rute om dagen, for hver tar litt tid
	std::map<int, nabo::Aerend> reiser; std::map<int, nabo::Gods> vil; for (const nabo::Flokk& f : utland.flokker) if (f.fra == nabo::VI) { reiser[f.id] = f.aerend; vil[f.id] = f.vil; }
	std::map<int, std::set<int>> reist; for (const Ferd& q : ferder) for (const Folk& f : q.folk) reist[q.flokk].insert(f.id);
	const std::vector<Nyhet> nytt = nabo::NyMorgen(utland, vi); std::vector<int> forlikt, hjemme, farvel; for (const Nyhet& n : nytt)
	{
		if (n.slag == Nyhet::Hosdem) { bistand::Slaget(bistandsbok, n); continue; } // ingen her vet det ennå
		const bool hjalp = n.slag == Nyhet::Hjem && bistand::Flokken(bistandsbok, n.flokk);
		if (n.slag == Nyhet::Hjem || n.slag == Nyhet::Fred) { const std::vector<int> kom = KomHjem(n.flokk, n.tall); if (const avskjed::En* e = avskjed::Finn(avskjeder, n.flokk)) { hjemme.insert(hjemme.end(), kom.begin(), kom.end()); farvel.insert(farvel.end(), e->kom.begin(), e->kom.end()); } }
		if (n.slag != Nyhet::Handler && n.slag != Nyhet::Krever) { int faar[GODS], tar[GODS]; for (int g = 0; g < GODS; ++g) { faar[g] = std::max(0, n.gods[g]); tar[g] = std::max(0, -n.gods[g]); }
			const auto r = reiser.find(n.flokk); const nabo::Aerend a = n.slag != Nyhet::Hjem || r == reiser.end() ? nabo::Aerend::Antall : r->second; const bool byttet = a == nabo::Aerend::Handel && faar[vil[n.flokk]] > 0; // de har aldri med seg det de vil ha
			teller.handler += byttet; if (!byttet && (a == nabo::Aerend::Handel || a == nabo::Aerend::Hjelp || a == nabo::Aerend::Fred)) Usolgt(faar); else Motta(faar);
			Betal(tar);
		}
		if (n.slag == Nyhet::Fred) forlikt.push_back(n.by);
		if (const auto r = reiser.find(n.flokk); hjalp) continue; /* Bistand har fortalt hvordan det gikk */ else if (n.slag != Nyhet::Hjem || !n.tall || r == reiser.end() || (r->second != nabo::Aerend::Bud && r->second != nabo::Aerend::Laan)) Fortell(n); // budet har med seg et svar, se Forbund.cpp
		else if (r->second == nabo::Aerend::Laan) Si(Hendelse::Nytt, "Our workers are home from " + utland.byer[size_t(n.by)].navn, nullptr);
		if (n.slag == Nyhet::Flyktninger) // de voksne bestemmer om de slipper inn
		{
			if (Stemmer(avgjorelse::Slag::Flyktninger, n.by).valg == 1) Flyktninger(n.hvem);
			else { byskjerm::Linje l; l.dag = l.hendte = Dag(); l.by = n.by; l.slag = n.slag; l.ord = "We turned away the people from " + utland.byer[size_t(n.by)].navn; dagbok.Legg(l); bynytt.push_back(l); }
		}
	}
	if (std::vector<krigsfolk::Hendelse> l; !forlikt.empty()) { for (const int by : forlikt) Forsont(by, l); Fortell(std::move(l)); }
	Skattemorgen(nytt); Alliansemorgen(nytt, reiser, reist); Handelsmorgen(); Baatmorgen(); Krigsmorgen(); Slagstart(varslet); RyddByer(); Krigsforslag(); Uteslagstart();
	std::sort(hjemme.begin(), hjemme.end()); std::sort(farvel.begin(), farvel.end()); std::erase_if(avskjeder.liste, [&](const avskjed::En& e) { return std::none_of(ferder.begin(), ferder.end(), [&](const Ferd& q) { return q.flokk == e.flokk; }); }); Avskjedsmorgen(hjemme, farvel);
}

// Byer og flokker noen ser akkurat nå. En by er sett når noen ser torget eller nabotomtene
void Bygd::SeByer()
{
	const int hx = HjorneX(), hy = HjorneY(); const auto naer = [&](int x, int y) { if (!Alle(Slag::Baal).empty()) if (const Ting& b = ting.at(Alle(Slag::Baal)[0]); std::abs(b.x - x) < 80 && std::abs(b.y - y) < 80) return true; for (const Folk& f : folk) if (std::abs(f.x - x) < 40 && std::abs(f.y - y) < 40) return true; return false; };
	for (int i = 0; i < int(utland.byer.size()); ++i)
	{
		const int x = utland.byer[size_t(i)].x + hx, y = utland.byer[size_t(i)].y + hy; if (!naer(x, y)) continue;
		bool ser = false; for (int b = -1; b < 2; ++b) for (int a = -1; a < 2; ++a) ser = ser || Synlig(x + a * byplan::TOMT, y + b * byplan::GATE);
		if (ser && nabo::Se(utland, i, Dag())) { Nyhet n; n.by = i; n.dag = Dag(); Fortell(n); }
	}
	Fastbytte(byhandel::Bytt(byhandel, utland, Vi())); // de som venter på det vi lovet, får det så snart vi har det
	const nabo::Bygda vi = Vi(); std::vector<Nyhet> nytt;
	for (const nabo::Flokk& f : utland.flokker)
	{
		if (f.sett || (f.aerend == nabo::Aerend::Angrep && Natt())) continue; /* om natten sover alle, og ingen ser dem som vil bygda vondt */ const ferdsel::Punkt p = Underveis(f, vi, double(tikk % DOGN) / DOGN); const int x = int(std::floor(p.x + 0.5)), y = int(std::floor(p.y + 0.5)); if (!naer(x + hx, y + hy) || !Synlig(x + hx, y + hy) || Vann(x + hx, y + hy)) continue;
		Nyhet n; n.slag = Nyhet::Paavei; n.by = f.fra; n.dag = Dag(); n.tall = f.folk; n.flokk = f.id; n.annen = f.hjem ? f.fra : f.til; nytt.push_back(n);
	}
	for (const Nyhet& n : nytt) if (nabo::SeFlokk(utland, n.flokk) && n.annen == nabo::VI) Fortell(n); // andre på veien synes, men er ikke noen nyhet
}

void Bygd::Gjennomfor(const byskjerm::Svar& s)
{
	using byskjerm::Svar; if (s.hva == Svar::Enig && allianser.tilbud == s.by && Stemmer(s.by).valg == 1) { allianse::Inngaa(allianser, utland, s.by, Dag()); allianse::Nytt n; n.slag = allianse::Nytt::Sagt_ja; n.by = s.by; n.dag = Dag(); Fortell(n); }
	if (s.hva == Svar::Siopp) { SiOpp(s.by); return; }
	if (s.hva == Svar::Skatt) { Krevskatt(s.by, s.folk); return; }
	if (s.hva == Svar::Krig) { GaaTilKrig(s.by, krigstog::Maal(std::clamp(s.folk, 0, int(krigstog::Maal::Antall) - 1))); return; }
	if (s.hva == Svar::Reisende) { SvarReisende(s.by, s.folk); return; }
	if (s.hva == Svar::Avslutt) { if (const auto i = byhandel.avtaler.find(s.by); i != byhandel.avtaler.end()) byhandel::Slutt(byhandel, s.by, !i->second.slutt); return; }
	if (s.hva != Svar::Sendt && s.hva != Svar::Byttet && s.hva != Svar::Betalt) return;
	if (s.hva == Svar::Sendt && !utland.flokker.empty())
	{
		// Klikket har alt lagt gaven sist i utland. Angre både varene og nummeret før noen går hjemmefra.
		const nabo::Flokk& gave = utland.flokker.back();
		if (gave.id == s.flokk && gave.fra == nabo::VI && gave.aerend == nabo::Aerend::Hjelp &&
			std::any_of(utland.flokker.begin(), utland.flokker.end(), [&](const nabo::Flokk& f) { return f.fra == nabo::VI && f.til == gave.til && f.aerend == nabo::Aerend::Bud; }))
		{
			Si(Hendelse::Nytt, "Wait for our messenger to return from " + utland.byer[size_t(gave.til)].navn + " before sending a gift", nullptr);
			for (int g = 0; g < nabo::GODS; ++g) utland.inn[g] -= gave.gods[g];
			utland.nesteFlokk = gave.id; utland.flokker.pop_back(); return;
		}
	}
	if (s.hva == Svar::Byttet) ++teller.handler;
	Betal(s.tar); Motta(s.faar); if (s.hva != Svar::Sendt) return;
	if (s.fast) byhandel::Spoer(byhandel, s.by, s.flokk, s.v);
	std::vector<int> helst; if (const krigsfolk::Venn* w = allianse::Vennene(krigsfolk, s.by)) for (const nabo::Flokk& f : utland.flokker) if (f.id == s.flokk && f.aerend == nabo::Aerend::Bud) helst = {w->hvem}; // den som har en venn der, går med budet
	SendUt(s.flokk, s.folk, helst);
}
}
