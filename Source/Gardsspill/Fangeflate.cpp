// Fangene i bygda på skjermen: hvor de holder til, og boksen når man peker på en av dem. De tegnes av Nabotegning, som de andre fra byene.
// Hvem som sitter og hvem som ligger, og teksten i boksen, står i Kjerne/Fangeleir.cpp
#include "Tegnehjelp.h"
#include "Kjerne/Fangeleir.h"

using namespace gard;
using namespace tegning;

void ASkog::StellFanger()
{
	FNabosyn& S = Nabosyn; S.Fanger.clear(); if (Bygd.fanger.empty()) { Fangedag = -1; return; }
	if (Fangedag != Bygd.Dag()) { Fangedag = Bygd.Dag(); S.Fangeplass = Aapenplass(S.Leirplass, 8); } // ses på én gang om dagen, så de ikke flytter seg. Et stykke fra bålet, der bygdas egne holder til
	S.Fanger = fangeleir::Folk(Bygd.fanger, Bygd.krigsfolk, S.Fangeplass.X + 0.5, S.Fangeplass.Y + 0.4, Bygd.Natt());
}

int32 ASkog::FangeUnder(FVector2D Skjerm) const
{
	if (Nabosyn.Fanger.empty() || Start > 0.0 || bMeny || bKart || Valgt || Dra != EDra::Ingen || Skjerm.X < 0.0 || Nabotegning.Midt() || PaaFlate(Skjerm) || FolkUnder(Skjerm)) return -1;
	const FVector2D M = TilVerden(Skjerm); for (int32 I = static_cast<int32>(Nabosyn.Fanger.size()) - 1; I >= 0; --I)
	{
		const byplan::Figur& F = Nabosyn.Fanger[I]; const FVector2D D = M - FVector2D(F.x, F.y) * R; const bool bLigger = byplan::Ligger(F.gjor); if (FMath::Abs(D.X) < (bLigger ? 24.0 : 14.0) && D.Y < 5.0 && D.Y > (bLigger ? -20.0 : -42.0)) return I;
	}
	return -1;
}

void ASkog::Fangeboks(int32 I)
{
	const krigsfolk::Fange* F = fangeleir::Finn(Bygd.krigsfolk, Nabosyn.Fanger[I].hvem); if (!F) return;
	const Folk* L = Bygd.Finn(F->lege); const bool bBy = F->by >= 0 && F->by < static_cast<int32>(Bygd.utland.byer.size()); const fangeleir::Boks B = fangeleir::Om(*F, bBy ? Bygd.utland.byer[F->by].navn : "another town", L ? L->navn : "", Bygd.Dag());
	const auto Ord = [](const std::string& T) { return FString(UTF8_TO_TCHAR(T.c_str())); }; Peketittel = Ord(B.tittel); Peketone = Farge(B.fare ? 0xff8a7c : Krem); Pekelinjer.Reset();
	Pekelinjer.Add({TEXT("m_hjelper"), 0.6, Ord(B.helse)}); Pekelinjer.Add({TEXT("hjerte"), 0.8, Ord(B.trives)}); Pekelinjer.Add({TEXT("flagg_hvitt_1"), 0.3, Ord(B.siden)});
}
