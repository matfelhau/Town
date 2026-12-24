// Fra roten: g++ -std=c++20 -O2 -pthread Verktoy/ulikefolk.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/ulike && /tmp/ulike [antall_fro] [forste_fro]
// Fire startfolk per dal. De andre kolonnene prøver samme utseende som barn, gammel og i hver jobb eller rolle.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

using namespace gard;
enum Kolonne { Start, Barn, Gammel, Jobbtoy, Rolle, Antall };
using Rad = std::array<int, Antall>;
using Navn = std::pair<std::string, std::string>;
using Bilde = std::tuple<int, int, std::vector<uint8_t>>;
static constexpr const char* DELER[] = {"form", "oye", "bryn", "nese", "munn"};
static_assert(std::size(DELER) == utseende::ANSIKT);
static std::map<Navn, Rad> tabell;
static std::map<const katalog::Valg*, Navn> rader;

static void Klargjor(const katalog::Katalog& k)
{
	const auto legg = [&](const char* gruppe, const auto& liste) {
		std::map<std::string, int> nr;
		for (const auto& v : liste)
		{
			const int i = ++nr[v.navn]; const Navn navn{gruppe, v.navn + (i == 1 ? "" : "#" + std::to_string(i))};
			rader[&v] = navn; tabell[navn] = {};
		}
	};
	legg("frisyre", k.frisyrer); legg("skjegg", k.skjegg); legg("topp", k.topper); legg("under", k.under);
	legg("over", k.over); legg("sko", k.sko); legg("ting", k.ting); legg("yrke", k.yrker); legg("rolle", k.roller);
	for (int i = 0; i < person::AKSER; ++i) for (int side : {-1, 1}) tabell[{"trekk", person::Trekknavn(person::Akse(i), side)}] = {};
	for (int i = 1; i < int(person::Saer::Antall); ++i) tabell[{"saertrekk", person::Saernavn(person::Saer(i))}] = {};
	for (int i = 0; i < utseende::ANSIKT; ++i) for (size_t j = 0; j < k.ansikt[i].size(); ++j)
		tabell[{"ansikt", DELER[i] + std::string(".") + std::to_string(j)}] = {};
}
static void Tell(const katalog::Valg* v, Kolonne kol) { if (v) ++tabell.at(rader.at(v))[kol]; }

// Flere kataloglinjer gir samme lag. Bruk de samme loddene som Kle for å finne riktig snitt,
// og sjekk mot klærne som ble valgt. Småting som ble tatt av, teller ikke.
static void Antrekk(const katalog::Katalog& k, const Folk& f, const drakt::Drakt& d, Kolonne kol)
{
	using namespace katalog;
	const auto& u = f.utseende; const unsigned hvem = kol == Barn ? f.kvinne ? Jente : Gutt : f.kvinne ? Kvinne : Mann;
	const auto fro = [&](const char* navn) { return Bland(u.fro, katalog::Tall(navn)); };
	const int krus = utseende::Krus(u.g);
	Tell(Loddtrekk(k.frisyrer, fro("frisyre"), hvem, u.stil, [&](const Frisyre& v) { return (!v.gammel || d.gammel) && krus >= v.fra && krus <= v.til; }), kol);
	int blikk = 0;
	const auto velg = [&](const auto& liste, const char* navn, const auto& passer) {
		const auto* v = Loddtrekk(liste, fro(navn), hvem, u.stil, [&](const auto& a) { return blikk + a.blikk <= BLIKK && passer(a); });
		if (!v) throw std::runtime_error(navn);
		Tell(v, kol); blikk += v->blikk; return v;
	};
	const auto alle = [](const auto&) { return true; };
	if (hvem == Mann) velg(k.skjegg, "skjegg", alle);
	const auto* topp = velg(k.topper, "topp", alle);
	const auto* under = velg(k.under, "under", alle);
	const auto* over = velg(k.over, "over", [&](const Over& v) { return !(v.bukse && (under->Skjort() || under->bein == "kne")) && !(v.skjort && !under->Skjort()); });
	const auto* sko = velg(k.sko, "sko", alle);
	const auto liv = [&](const std::string& lag) { return std::any_of(d.liv.begin(), d.liv.end(), [&](const auto& p) { return p.navn == lag; }); };
	if (d.bein != under->bein || d.farge[int(drakt::Plass::Sko)] != sko->farge || (!over->lag.empty() && !liv(over->lag))
		|| std::find(topp->monster.begin(), topp->monster.end(), d.monster) == topp->monster.end()) throw std::runtime_error("Kle og opptellingen er uenige");
	for (const auto& v : k.ting) if (Passer(v, hvem, u.stil))
	{
		const auto& l = v.plass == "hals" ? d.hals : d.pynt;
		if (v.plass == "hatt" ? d.hatt == v.lag : v.plass == "liv" ? liv(v.lag) : std::find(l.begin(), l.end(), v.lag) != l.end()) Tell(&v, kol);
	}
}
static void Person(const katalog::Katalog& k, const Folk& f, const drakt::Drakt& d)
{
	for (int i = 0; i < person::AKSER; ++i) if (const int side = f.person.trekk[i]) ++tabell.at({"trekk", person::Trekknavn(person::Akse(i), side)})[Start];
	if (f.person.saertrekk != person::Saer::Ingen) ++tabell.at({"saertrekk", person::Saernavn(f.person.saertrekk)})[Start];
	int i = 0; for (int del : {d.ansikt, d.oye, d.bryn, d.nese, d.munn}) ++tabell.at({"ansikt", DELER[i++] + std::string(".") + std::to_string(del)})[Start];
	tabell[{"ansikt", "fregner"}][Start] += d.fregner; tabell[{"ansikt", "foflekk"}][Start] += d.foflekk;
	tabell[{"ansikt", "smilehull"}][Start] += d.smilehull;
	Antrekk(k, f, d, Start);
	for (Kolonne kol : {Barn, Gammel})
	{
		utseende::Kledning q; q.kvinne = f.kvinne; q.barn = kol == Barn; q.gammel = kol == Gammel;
		Antrekk(k, f, utseende::Kle(k, f.utseende, q), kol);
	}
	for (int j = 1; j < person::FAG; ++j) Tell(k.FinnYrke(person::Fag(j), f.kvinne), Jobbtoy);
	std::set<std::string> roller;
	for (const auto& r : k.roller) if (roller.insert(r.navn).second)
		for (unsigned hvem : {f.kvinne ? katalog::Kvinne : katalog::Mann, f.kvinne ? katalog::Jente : katalog::Gutt})
			Tell(k.FinnRolle(r.navn, hvem, katalog::Bland(f.utseende.fro, katalog::Tall("rolle"))), Rolle);
}

static int Tall(const char* s)
{
	const char* slutt = s + std::char_traits<char>::length(s); int n;
	const auto r = std::from_chars(s, slutt, n);
	if (r.ec != std::errc{} || r.ptr != slutt || n < 0 || n > 1000000) throw std::runtime_error("ugyldig frø eller antall");
	return n;
}
int main(int argc, char** argv) try
{
	const int antall = argc > 1 ? Tall(argv[1]) : 2500, fra = argc > 2 ? Tall(argv[2]) : 1;
	if (!antall || argc > 3) throw std::runtime_error("bruk ulikefolk [antall_fro] [forste_fro]");
	std::ifstream tekst("Content/Bilder/folk.txt", std::ios::binary), fil("Content/Bilder/deler.bin", std::ios::binary);
	auto k = std::make_shared<katalog::Katalog>(); drakt::Lager lager;
	const std::vector<uint8_t> data((std::istreambuf_iterator<char>(fil)), {});
	if (!tekst || !k->Les(std::string(std::istreambuf_iterator<char>(tekst), {})) || !lager.Les(data.data(), data.size()))
		throw std::runtime_error("les folk.txt og deler.bin fra roten " + k->feil);
	Bygd::Deler = k; Klargjor(*k); std::map<std::string, int> navn; std::map<Bilde, int> bilder;
	long long navnepar = 0, bildepar = 0; int folk = 0, sammeDal = 0;
	for (int fro = fra; fro < fra + antall; ++fro)
	{
		Bygd g; g.NyDal(uint32_t(fro)); std::set<std::string> her;
		for (const Folk& f : g.folk)
		{
			const auto d = g.Klaer(f); auto b = lager.Tegn(d, drakt::Stilling::Vanlig);
			if (b.rgba.empty() || !k->FinnStil(f.utseende.stil)) throw std::runtime_error("mangler bilde eller stil");
			++folk; sammeDal += !her.insert(f.navn).second; navnepar += navn[f.navn]++;
			bildepar += bilder[{b.b, b.h, std::move(b.rgba)}]++; Person(*k, f, d);
		}
	}
	std::cout << "gruppe,navn,start,som_barn,som_gammel,hvert_fag,hver_rolle_voksen_og_barn\n";
	const auto sum = [](const char* felt, long long n) { std::cout << "sum," << felt << ',' << n << ",,,,\n"; };
	sum("folk", folk); sum("ulike_navn", navn.size()); sum("navn_etter_forste", folk - navn.size());
	sum("like_navnepar", navnepar); sum("gjentatt_i_dalen", sammeDal); sum("ulike_bilder", bilder.size());
	sum("bilder_etter_forste", folk - bilder.size()); sum("like_bildepar", bildepar);
	for (const auto& [n, ant] : navn) std::cout << "navn," << n << ',' << ant << ",,,,\n";
	for (const auto& [n, rad] : tabell)
	{
		std::cout << n.first << ',' << n.second;
		for (int v : rad) std::cout << ',' << v;
		std::cout << '\n';
	}
}
catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
