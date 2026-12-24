// Fra reglene til tegningen: gjør et gard::husbygg::Hus om til det FHusbilde trenger. Endrer ingenting.
// Bruk: FHusbilde::FNaa N; ... Husvalg::Arbeidet(H, N); Husbilde.Tegn(*P, Husvalg::Valget(H), N);
#pragma once

#include "Husbilde.h"
#include "Kjerne/Husbygg.h"

namespace Husvalg
{
static_assert(static_cast<int32>(gard::husbygg::Vegg::Antall) == FHusbilde::VEGGER && static_cast<int32>(gard::husbygg::Tak::Antall) == FHusbilde::TAK && static_cast<int32>(gard::husbygg::Dor::Antall) == FHusbilde::DORER); // samme rekkefølge begge steder

inline FHusbilde::FValg Valget(const gard::husbygg::Hus& H)
{
	using namespace gard::husbygg; FHusbilde::FValg V; V.bVenstre = H.venstre; V.bHoyre = H.hoyre; V.bEtasje = H.etasje; V.Vegg = static_cast<uint8>(H.vegg); V.Tak = static_cast<uint8>(H.tak); V.Dor = static_cast<uint8>(H.dor);
	V.bBlomster = (H.pynt & BLOMSTER) != 0; V.bVimpler = (H.pynt & VIMPLER) != 0; V.bLykt = (H.pynt & LYKT) != 0; V.bSpeil = H.speilvendt; return V;
}

inline void Arbeidet(const gard::husbygg::Hus& H, FHusbilde::FNaa& N)
{
	using namespace gard::husbygg; using EA = FHusbilde::EArbeid; const int32 Alt = Koster(H, H.bygger).arbeid; N.Gjort = Alt > 0 ? FMath::Clamp(1.0 - static_cast<double>(H.igjen) / Alt, 0.0, 1.0) : 0.0;
	N.Arbeid = H.bygger == Del::RomHoyre ? EA::Hoyre : H.bygger == Del::RomVenstre ? EA::Venstre : H.bygger == Del::Etasje ? EA::Etasje : H.bygger == Del::Puss || H.bygger == Del::Stein ? EA::Vegger : H.bygger == Del::Reparasjon ? EA::Reparasjon : EA::Ingen;
	N.NyVegg = static_cast<uint8>(H.bygger == Del::Stein ? Vegg::Stein : Vegg::Puss); N.Slitasje = (H.bygger == Del::Reparasjon ? H.fra : H.slitt) * 100 / HELT; // under en reparasjon tar tegningen selv bort slitasjen etter hvert
}
}
