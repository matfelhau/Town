// Ett bilde: først verdenen (Verden.cpp), så flaten oppå (Flate.cpp)
#include "Spill.h"
#include "Utvikler.h"
#include "Meny.h"

int32 ASkog::Tegn(const FGeometry& Plass, FSlateWindowElementList& Ut, int32 Lag)
{
	if (!P) return Lag;
	P->Ny(Plass); const FVector2D Skjerm = Vindu; if (P->Vindu.X < 2.0) return Lag;
	const double K = P->Vindu.Y / FMath::Max(1.0, Skjerm.Y); // vindusskalering
	FMaaler* M = Utvikler ? &Utvikler->Maaler : nullptr; P->Kamera(Kamera, Zoom * K); SettNabosyn(); { const FTidtaker T(M, EDel::Verden); TegnVerden(); }
	P->Kamera(P->Vindu * 0.5 / (Flateskala() * K), Flateskala() * K); const bool bBare = Meny && (Meny->bFoto || Meny->Framside()); // bare verdenen, uten knapper
	{ const FTidtaker T(M, EDel::Flate); if (Start > 0.0 && !bBare) TegnStart(); else if (!bBare) { TegnFilmmorke(); if (!bKart) Nabotegning.Merker(Nabosyn, [this](FVector2D V) { return ((V - Kamera) * Zoom + Vindu * 0.5) / Flateskala(); }); TegnFlate(); Nabotegning.Flate(Nabosyn); TegnBybilde(); TegnKart(); TegnMeldinger(); } }
	if (Utvikler && !bBare) { const FTidtaker T(M, EDel::Verktoy); Utvikler->Tegn(); } if (Meny && !Meny->bFoto) Meny->Tegn();
	P->Send(Ut, Plass, Lag); return Lag;
}
