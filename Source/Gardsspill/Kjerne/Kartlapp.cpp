#include "Kartlapp.h"
#include <cctype>

namespace gard::kartlapp
{
static bool Siffer(char c) { return c >= '0' && c <= '9'; }
static bool Mellom(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// Et tall fra og med p, høyst maks. p flyttes forbi det
static bool Tall(const std::string& t, size_t& p, uint64_t maks, uint64_t& ut)
{
	if (p >= t.size() || !Siffer(t[p])) return false;
	uint64_t n = 0; for (; p < t.size() && Siffer(t[p]); ++p) { n = n * 10 + uint64_t(t[p] - '0'); if (n > maks) return false; }
	ut = n; return true;
}

// Ordet, og så mellomrom
static bool Ord(const std::string& t, size_t& p, const char* ord)
{
	const std::string o = std::string(ord) + " "; while (p < t.size() && Mellom(t[p])) ++p;
	if (t.compare(p, o.size(), o) != 0) return false;
	p += o.size(); return true;
}

std::string Skriv(const Lapp& l)
{
	std::string t = "seed " + std::to_string(l.fro); if (l.felt > 0) t += " map " + std::to_string(l.felt);
	if (l.x >= 0 && l.y >= 0) t += " tile " + std::to_string(l.x) + "," + std::to_string(l.y);
	t += " day " + std::to_string(l.dag); if (!l.versjon.empty()) t += " version " + l.versjon;
	for (char& c : t) if (Mellom(c)) c = ' ';
	return t;
}

bool Les(const std::string& tekst, Lapp& ut)
{
	if (tekst.size() > size_t(LENGST)) return false;
	constexpr uint64_t FRO = 0xffffffffu, STORST = 1 << 20; Lapp l; uint64_t n = 0, m = 0; size_t p = 0; while (p < tekst.size() && Mellom(tekst[p])) ++p;
	if (Tall(tekst, p, FRO, n)) // bare frøet
	{
		while (p < tekst.size() && Mellom(tekst[p])) ++p; if (p < tekst.size() || !n) return false;
		l.fro = uint32_t(n); ut = l; return true;
	}
	p = tekst.find("seed "); if (p == std::string::npos || (p && std::isalnum(static_cast<unsigned char>(tekst[p - 1])))) return false;
	p += 5; if (!Tall(tekst, p, FRO, n) || !n || (p < tekst.size() && !Mellom(tekst[p]))) return false; l.fro = uint32_t(n);
	if (Ord(tekst, p, "map")) { if (!Tall(tekst, p, STORST, n)) return false; l.felt = int(n); }
	if (Ord(tekst, p, "tile")) { if (!Tall(tekst, p, STORST, n) || p >= tekst.size() || tekst[p] != ',' || !Tall(tekst, ++p, STORST, m)) return false; l.x = int(n); l.y = int(m); }
	if (Ord(tekst, p, "day")) { if (!Tall(tekst, p, STORST, n)) return false; l.dag = int(n); }
	if (Ord(tekst, p, "version")) { l.versjon = tekst.substr(p, tekst.find_first_of("\r\n", p) - p); while (!l.versjon.empty() && Mellom(l.versjon.back())) l.versjon.pop_back(); }
	ut = l; return true;
}
}
