#include "Bybok.h"
#include <algorithm>
#include <sstream>

namespace gard::stat
{
constexpr int AARET = 4 * tall::AARSDAGER; static const std::string_view BMERKE = "\nBYBOK1 ";

void Bybok::Folg(const Bygd& b)
{
	const auto& vet = b.utland.vet; for (int i = 0; i < int(vet.size()); ++i)
	{
		const nabo::Vet& v = vet[size_t(i)]; if (v.dag < 0) continue; const Nytt n{v.dag, v.lever ? v.folk : 0, v.tillit, v.lever}; auto& l = byer[i];
		if (!l.empty() && l.back() == n) continue; if (!l.empty() && l.back().dag >= n.dag) { l.back() = n; continue; } // det nyeste om samme dag gjelder
		l.push_back(n); if (l.size() > BYPUNKTER) { std::vector<Nytt> k; for (size_t q = 0; q < l.size(); ++q) if (q >= l.size() / 2 || q % 2 == 0) k.push_back(l[q]); l = std::move(k); }
	}
}
std::string Bybok::Lagre() const
{
	std::ostringstream o; o << BMERKE << byer.size() << ' '; for (const auto& [by, l] : byer) { o << by << ' ' << l.size() << ' '; for (const Nytt& n : l) o << n.dag << ' ' << n.folk << ' ' << n.tillit << ' ' << n.lever << ' '; } o << "SLUTT"; return o.str();
}
bool Bybok::Last(std::string_view fil, const Bygd& b)
{
	byer.clear(); const size_t m = fil.rfind(BMERKE); if (m == std::string_view::npos) return false; std::istringstream i{std::string(fil.substr(m + BMERKE.size(), 1 << 20))}; std::map<int, std::vector<Nytt>> ny; size_t antall = 0; if (!(i >> antall) || antall > b.utland.vet.size()) return false;
	while (antall--)
	{
		int by = -1; size_t n = 0; if (!(i >> by >> n) || by < 0 || by >= int(b.utland.vet.size()) || ny.count(by) || !n || n > BYPUNKTER) return false; auto& l = ny[by];
		while (n--) { Nytt q; if (!(i >> q.dag >> q.folk >> q.tillit >> q.lever) || q.dag < 0 || q.dag > b.Dag() + 1 || q.folk < 0 || q.folk > 100000 || (!l.empty() && q.dag <= l.back().dag)) return false; l.push_back(q); }
	}
	std::string slutt; if (!(i >> slutt) || slutt != "SLUTT") return false; byer = std::move(ny); return true;
}

std::vector<Byrad> Storst(const Bygd& b, const Bybok& bok, int folkFor)
{
	const int vi = int(b.folk.size()) + b.Ute(); std::vector<Byrad> ut{{-1, vi, folkFor < 0 ? 0 : vi - folkFor, b.Dag(), folkFor >= 0}};
	for (const auto& [by, l] : bok.Alle()) if (l.back().lever) { const auto foer = std::find_if(l.begin(), l.end(), [&](const Bybok::Nytt& n) { return n.dag >= b.Dag() - AARET; }); ut.push_back({by, l.back().folk, foer == l.end() ? 0 : l.back().folk - foer->folk, l.back().dag, foer != l.end() && foer->dag < l.back().dag}); }
	std::stable_sort(ut.begin(), ut.end(), [](const Byrad& x, const Byrad& y) { return x.folk > y.folk; }); return ut;
}
}
