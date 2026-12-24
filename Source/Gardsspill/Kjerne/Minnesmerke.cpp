#include "Minnesmerke.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>
#include <utility>

namespace gard::minnesmerke
{
static_assert(std::size(STANSER) == int(Baand::Antall));

static bool Navn(const std::string& s)
{
	return s.size() <= MAKS_NAVN && s.find_first_not_of(' ') != std::string::npos &&
		std::none_of(s.begin(),s.end(),[](unsigned char c) { return c < ' ' || c == 127; });
}

Nytt Morgen(Merke& m, int dag, bool utbrudd, const std::vector<Tap>& tap)
{
	Nytt n; if (dag <= m.dag) return n;
	if (dag - m.dag > 1) m.rolig = 0; // en dag vi ikke kjenner, teller ikke som rolig
	m.dag = dag; m.passert.clear();
	bool nye = false;
	for (const Tap& t : tap) if (t.bekreftet && t.id >= 0 && Navn(t.navn) && m.rader.size() < MAKS_TAP)
		nye |= m.rader.try_emplace(t.id,Rad{t.navn,0}).second;
	m.rolig = utbrudd || nye ? 0 : std::min(ROLIGE_DAGER, m.rolig + 1);
	if (m.rolig < ROLIGE_DAGER) return n;
	for (auto& [id,r] : m.rader) if (!r.dag) { r.dag = dag; n.navn.push_back(id); }
	if (!m.reist && !n.navn.empty()) { m.reist = dag; n.reist = true; }
	return n;
}

const Rad* Innskrift(const Merke& m, int id)
{
	const auto i = m.rader.find(id); return i != m.rader.end() && i->second.dag ? &i->second : nullptr;
}

int Forbi(Merke& m, int hvem, bool tid, const std::vector<Minne>& minner, uint32_t slump)
{
	if (!m.reist || hvem < 0 || m.rader.contains(hvem) || m.passert.size() >= MAKS_FORBI || !m.passert.insert(hvem).second || !tid) return -1;
	// Det nærmeste båndet teller. Ved like bånd avgjør laveste id, aldri rekkefølgen på minnene.
	int best = -1, styrke = -1;
	for (const Minne& v : minner)
	{
		const int s = int(v.baand); if (s < 0 || s >= int(Baand::Antall) || !Innskrift(m,v.id)) continue;
		if (s > styrke || (s == styrke && v.id < best)) { best = v.id; styrke = s; }
	}
	return best >= 0 && int(slump % PROSENT) < STANSER[styrke] ? best : -1;
}

void Skriv(std::ostream& o, const Merke& m)
{
	o << VERSJON << ' ' << m.dag << ' ' << m.rolig << ' ' << m.reist << ' ' << m.rader.size() << ' ';
	for (const auto& [id,r] : m.rader) o << id << ' ' << r.dag << ' ' << r.navn.size() << ' ' << r.navn << ' ';
	o << m.passert.size() << ' '; for (int id : m.passert) o << id << ' ';
}

bool Les(std::istream& i, Merke& m)
{
	Merke n; int v, antall;
	if (!(i >> v >> n.dag >> n.rolig >> n.reist >> antall) || v != VERSJON || n.dag < 0 || n.rolig < 0 || n.rolig > ROLIGE_DAGER || n.rolig > n.dag ||
		n.reist < 0 || n.reist > n.dag || (n.reist && n.reist <= ROLIGE_DAGER) || antall < 0 || antall > MAKS_TAP || (!n.dag && antall)) return false;
	bool forste = false;
	while (antall--)
	{
		int id, dag, lengde;
		if (!(i >> id >> dag >> lengde) || id < 0 || dag < 0 || dag > n.dag || lengde < 1 || lengde > MAKS_NAVN || i.get() != ' ') return false;
		if (dag ? !n.reist || dag < n.reist : n.rolig == ROLIGE_DAGER) return false;
		std::string s(size_t(lengde),' ');
		if (!i.read(s.data(),lengde) || !Navn(s) || i.get() != ' ' || !n.rader.emplace(id,Rad{std::move(s),dag}).second) return false;
		forste |= dag && dag == n.reist;
	}
	if (forste != (n.reist > 0) || !(i >> antall) || antall < 0 || antall > MAKS_FORBI || (!n.reist && antall)) return false;
	while (antall--) { int id; if (!(i >> id) || id < 0 || n.rader.contains(id) || !n.passert.insert(id).second) return false; }
	m = std::move(n); return true;
}
}
