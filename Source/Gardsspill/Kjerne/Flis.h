#pragma once
// En tabell med ett tall per rute, som brukes som en vanlig vector med y * B + x. Et lite kart ligger flatt.
// En stor verden er delt i sider på 64 x 64 ruter, og bare de sidene noen har skrevet i, finnes. Alt annet gir verdien tabellen ble laget med.
// Bredden må da være 4096, 8192, 16384 eller 32768 og like stor som høyden, så siden finnes med skift og uten deling.
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace gard
{
template <class T> class Flis
{
	static constexpr int S = 6; static constexpr size_t RUTER = size_t(1) << (2 * S), M = (size_t(1) << S) - 1;
	std::vector<T> d; std::vector<uint32_t> side; size_t n = 0; int skift = 0; // side: hvor hver side ligger i d. Side 0 er den tomme, som alle deler. skift er 0 når tabellen er flat
	size_t Side(size_t r) const { return (r >> (skift + S)) << (skift - S) | (r >> S & ((size_t(1) << (skift - S)) - 1)); }
	size_t Paa(size_t r) const { return (r >> skift & M) << S | (r & M); }
public:
	static constexpr int Skift(size_t n) { for (int k = 12; k <= 15; ++k) if (n == size_t(1) << (2 * k)) return k; return 0; } // 0 når tabellen er flat
	Flis() = default;
	Flis(size_t antall, T v) { assign(antall, v); }
	Flis& operator=(const std::vector<T>& v) { return *this = std::vector<T>(v); }
	Flis& operator=(std::vector<T>&& v) { d = std::move(v); side.clear(); n = d.size(); skift = 0; return *this; }
	void assign(size_t antall, T v)
	{
		n = antall; skift = Skift(n); d.assign(skift ? RUTER : n, v); side.clear(); if (skift) side.assign(n >> (2 * S), 0);
	}
	bool delt() const { return skift > 0; } static constexpr int SIDE = 1 << S; // er rutene rundt i den samme siden, ligger raden under SIDE plasser lenger ut
	size_t size() const { return n; } bool empty() const { return !n; }
	const T& operator[](size_t r) const { return skift ? d[size_t(side[Side(r)]) << (2 * S) | Paa(r)] : d[r]; }
	T& operator[](size_t r) // å skrive i en side som ikke finnes, lager den. Referansen gjelder bare til neste gang en side lages
	{
		if (!skift) return d[r];
		uint32_t& s = side[Side(r)]; if (!s) { s = uint32_t(d.size() >> (2 * S)); const T v = d[0]; d.resize(d.size() + RUTER, v); }
		return d[size_t(s) << (2 * S) | Paa(r)];
	}
	operator std::vector<T>() const { return d; } bool operator==(const std::vector<T>& v) const { return !skift && d == v; } // bare når tabellen er flat
	size_t minne() const { return d.capacity() * sizeof(T) + side.capacity() * 4; }
	bool operator==(const Flis& a) const { if (n != a.n) return false; if (!skift) return d == a.d; for (size_t s = 0; s < side.size(); ++s) for (size_t i = 0; i < RUTER; ++i) if ((side[s] || a.side[s]) && d[size_t(side[s]) << (2 * S) | i] != a.d[size_t(a.side[s]) << (2 * S) | i]) return false; return true; }
	auto begin() { return d.begin(); } auto end() { return d.end(); } // bare når tabellen er flat
	auto begin() const { return d.begin(); } auto end() const { return d.end(); }
};
}
