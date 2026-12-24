#pragma once
namespace gard { class Bygd; }
namespace gard::stikobling
{
// Bare kjente ruter folk fortsatt kan gå på. Svake spor er under grensen for tråkk.
struct Fordeling
{
	int aapne = 0, svake = 0, trakk = 0, sti = 0, vei = 0;
	int Spor() const { return svake + trakk + sti + vei; }
	bool operator==(const Fordeling&) const = default;
};
Fordeling Tell(const Bygd& g);
}
