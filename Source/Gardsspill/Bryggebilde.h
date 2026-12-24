// Brygge og båter på kartet. Dekket er ruter som henger sammen, og kantene kommer der det ikke er brygge ved siden av. Bildene kommer fra Verktoy/brygge.js.
// Kjenner ingen regler: den som kaller, sier hvor det er brygge, hvor båten er, og hvor fort den går. Ingenting lagres.
#pragma once

#include "CoreMinimal.h"
#include "Pensel.h"

struct FBryggebilde
{
	enum class EFarge : uint8 { Tre, Bla, Rod };
	/** Alt en båt trenger for å tegnes. Vei er retningen den peker, i grader der 0 er øst og 90 er sør. Fart er i ruter i sekundet, og 0 når den ligger i ro. */
	struct FBaat { FVector2D Sted = FVector2D::ZeroVector; double Vei = 0.0, Fart = 0.0, Tid = 0.0; EFarge Farge = EFarge::Tre; bool bRor = false; };

	/** Hvilke naboruter som også er brygge: nord 1, øst 2, sør 4, vest 8. Land teller også i nord, så kaien ligger inntil stranda uten kant. */
	static int32 Maske(int32 X, int32 Y, TFunctionRef<bool(int32, int32)> Paa) { return (Paa(X, Y - 1) ? 1 : 0) | (Paa(X + 1, Y) ? 2 : 0) | (Paa(X, Y + 1) ? 4 : 0) | (Paa(X - 1, Y) ? 8 : 0); }
	/** Plankene i én rute. De hører til bakken: tegn dem etter vannet og før alt som sorteres. bStaaende er planker som ligger oppover, for en brygge som er bredere enn den er lang. */
	static void Dekk(UPensel& P, int32 X, int32 Y, bool bStaaende, bool bVinter, const FStil& Stil = FStil());
	/** Kantene mot vannet, med påler og skygge. Tegn dem etter dekket i alle rutene, for de stikker ut i naboruta. */
	static void Kant(UPensel& P, int32 X, int32 Y, int32 Maske, bool bStaaende, bool bVinter, const FStil& Stil = FStil());

	/** Kjølvannet bak båten og ringene rundt den. Tegnes på vannet, før båten. bStor er handelsbåten. */
	static void Kjolvann(UPensel& P, const FBaat& B, bool bStor);
	/** En båt tegnes i to deler med folkene imellom: først Bak, så folkene på Plass, så Frem (som også tegner årene). Sorter alt etter Sted.Y. */
	static void RobaatBak(UPensel& P, const FBaat& B, const FStil& Stil = FStil());
	static void RobaatFrem(UPensel& P, const FBaat& B, const FStil& Stil = FStil());
	static void HandelBak(UPensel& P, const FBaat& B, const FStil& Stil = FStil());
	static void HandelFrem(UPensel& P, const FBaat& B, const FStil& Stil = FStil());
	/** Fotpunktet til den som er med. I robåten er 0 den som ror, og 1 og 2 sitter foran og bak. I handelsbåten er det plass til fire som står. Personen vugger med båten. */
	static FVector2D Plass(const FBaat& B, bool bStor, int32 Nr);
	/** Peker båten mer opp eller ned enn til siden? Da brukes bildene som er sett bakfra. Handelsbåten har bare bilder fra siden. */
	static bool Oppover(const FBaat& B) { constexpr double GRAD = 0.017453292519943295; const double S = FMath::Sin(B.Vei * GRAD), C = FMath::Cos(B.Vei * GRAD); return FMath::Abs(S) > FMath::Abs(C) * 1.2; }

	/** Tauet fra en pæl til en båt som er fortøyd. */
	static void Tau(UPensel& P, FVector2D Fra, FVector2D Til, const FLinearColor& Tone = FLinearColor::White);
	/** Båt som bygges på land. Ferdig er fra 0 til 1. */
	static void Bygges(UPensel& P, FVector2D Fot, double Ferdig, bool bVinter, const FStil& Stil = FStil());
};
