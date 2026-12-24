#include "Prognose.h"
#include <cmath>

namespace gard::stat
{
// Hvor mye av tiden fra a til b, i tikk, som er natt
static double Natten(double a, double b) { double ut = 0.0; for (double d = std::floor(a / DOGN) * DOGN; d < b; d += DOGN) ut += std::max(0.0, std::min(b, d + DOGN) - std::max(a, d + NATT)); return ut; }
// Hvor godt en vare kan lages om vinteren, mot ellers i året. Jorden er frosset, og det finnes ingen bær
static double Vinteren(const Bygd& b, int v) { return v == FISK ? double(tall::ARBEID_FISK) / tall::ARBEID_FISK_VINTER * b.Vinterfisk() / tall::GIR_FISK : Mat(v) ? 0.0 : 1.0; }

Prognose Spaa(const Bygd& b, const Statistikk& s)
{
	Prognose p; const Dager v = Aarstiden(b, b.Aar(), int(Aarstid::Vinter)); const double naa = double(b.tikk) / DOGN; p.vinter = std::max(0.0, v.fra - 1 - naa); p.vaar = v.til - naa;
	const std::vector<double> vinter = s.Kurve(R_VINTER, AARSTIDEN); const double fulgt = s.Siden(AARSTIDEN, int(vinter.size()) - 1); p.kjent = fulgt >= 0.5;
	double kaldt = 0.0; for (double k : vinter) kaldt += k > 0.5; kaldt /= double(std::max<size_t>(1, vinter.size()));
	double lager[VARER] = {}, takt[VARER] = {}; const double rom = b.Lagerplass();
	for (int q = 0; q < VARER; ++q) { lager[q] = b.Antall(Vare(q)); const double god = 1.0 - kaldt + kaldt * Vinteren(b, q); if (p.kjent && god > 0.05) takt[q] = s.Verdi(R_LAGET + q, AARSTIDEN) / fulgt / god; } // per dag når det ikke er vinter
	const double mett = double(NATT) * tall::SULT_DAG + double(DOGN - NATT) * tall::SULT_NATT, steg = double(DOGN) / PR_SPAADAG;
	const auto regn = [&](Spaadd& u, bool mat, bool arbeid, std::vector<double>& ut, double& tomt)
	{
		double har[VARER]; for (int q = 0; q < VARER; ++q) har[q] = (mat ? Mat(q) : q == VED) ? lager[q] : 0.0; const auto sum = [&] { double n = 0.0; for (double h : har) n += h; return n; }; ut = {sum()}; tomt = -1.0;
		for (double t = b.tikk; t < double(v.til) * DOGN - 0.5; t += steg)
		{
			const double til = std::min(t + steg, double(v.til) * DOGN), natt = Natten(t, til), lys = til - t - natt; const bool frost = (t + til) * 0.5 >= double(v.fra - 1) * DOGN;
			if (arbeid) for (int q = 0; q < VARER; ++q) if (mat ? Mat(q) : q == VED) har[q] = std::max(har[q], std::min(rom, har[q] + takt[q] * (frost ? Vinteren(b, q) : 1.0) * lys / NATT));
			const double trengs = mat ? u.trengs * (lys * tall::SULT_DAG + natt * tall::SULT_NATT) / mett : frost ? u.trengs * natt / (DOGN - NATT) : 0.0, finnes = sum(); // det spises like mye av alt
			const double igjen = std::max(0.0, finnes - trengs); if (trengs > finnes + 1e-9 && tomt < 0.0) tomt = (t - b.tikk + (til - t) * finnes / trengs) / DOGN; for (double& h : har) h = finnes > 0.0 ? h * igjen / finnes : 0.0; ut.push_back(igjen);
		}
	};
	p.mat.trengs = b.MatPerDag(); p.ved.trengs = b.VedPerNatt(); p.ved.naa = lager[VED]; p.ved.lages = takt[VED] * (p.vinter > 0.0 ? 1.0 : Vinteren(b, VED));
	for (int q = 0; q < VARER; ++q) if (Mat(q)) { p.mat.naa += lager[q]; p.mat.lages += takt[q] * (p.vinter > 0.0 ? 1.0 : Vinteren(b, q)); }
	regn(p.mat, true, true, p.mat.linje, p.mat.tomt); regn(p.mat, true, false, p.mat.uten, p.mat.tomtUten); regn(p.ved, false, true, p.ved.linje, p.ved.tomt); regn(p.ved, false, false, p.ved.uten, p.ved.tomtUten); return p;
}
}
