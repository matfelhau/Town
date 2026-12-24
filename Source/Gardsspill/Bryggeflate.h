#pragma once
// Den lille brygga der folk fisker mest. Bare skjerm: den endrer ingen regler, stenger ikke for noen og lagres ikke.
// Stedet regnes ut fra stiene folk har slitt og hvor de fisker nå. Bildene tegnes av Bryggebilde.*

#include "CoreMinimal.h"

class UPensel;
struct FStil;
namespace gard { class Bygd; struct Folk; }

class FBryggeflate
{
public:
	/** Kalles hvert bilde. Dt er tiden i spillet, 0 når det står stille. */
	void Stell(const gard::Bygd& G, double Dt);
	void Nullstill() { *this = FBryggeflate(); }
	bool Finnes() const { return Ruter.Num() > 0; }
	/** Er det brygge i ruten? */
	bool Paa(int32 X, int32 Y) const { return Ruter.Contains(FIntPoint(X, Y) - Hjorne); }
	/** Inntil brygga, eller på den. Tre ruter foran, for siv er høyt og skal ikke stå foran den som fisker. */
	bool Ved(int32 X, int32 Y) const { for (int32 J = -3; J <= 1; ++J) for (int32 I = -1; I <= 1; ++I) if (Paa(X + I, Y + J)) return true; return false; }
	/** Ruten på land der brygga begynner. */
	FIntPoint Land() const { return Rot + Hjorne; }
	/** Så langt ut på brygga personen skal tegnes, i ruter fra der reglene har hen. Bare den som fisker fra ruten på land, går ut. */
	FVector2D Utpaa(const gard::Folk& F) const { return Hvem && Nummeret(F) == Hvem ? FVector2D(Vei) * (UTE * Myk) : FVector2D::ZeroVector; }
	/** Dekket og kantene. Tegnes på vannet, før alt som sorteres. */
	void TegnDekk(UPensel& P, bool bVinter, TFunctionRef<FLinearColor(double, double)> Lys) const;
	/** Lykta og kassen ytterst, med foten i verden. Sorteres sammen med folkene. */
	struct FTing { FVector2D Fot; const TCHAR* Navn; };
	TArray<FTing> Tingene() const { TArray<FTing> Ut = Staar; for (FTing& T : Ut) T.Fot += FVector2D(Hjorne) * 32.0; return Ut; }
	/** Der lykta lyser. */
	FVector2D Lykt() const { return Staar.Num() ? Staar[0].Fot + FVector2D(Hjorne) * 32.0 - FVector2D(0, 24) : FVector2D::ZeroVector; }
	TArray<FIntPoint> Alle() const { TArray<FIntPoint> Ut; for (const FIntPoint& Q : Ruter) Ut.Add(Q + Hjorne); return Ut; }

private:
	static constexpr double UTE = 2.6;
	static int32 Nummeret(const gard::Folk& F);
	TArray<FIntPoint> Plass(const gard::Bygd& G, FIntPoint Fra, FIntPoint Retning) const; // rutene i vannet, tom når det ikke er plass
	void Velg(const gard::Bygd& G);
	// Alt er regnet fra Hjorne, så det blir liggende når kartet vokser
	FIntPoint Hjorne = FIntPoint(0, 0), Rot = FIntPoint(0, 0), Vei = FIntPoint(0, 0); TArray<FIntPoint> Ruter; TArray<FTing> Staar;
	TMap<FIntPoint, int32> Fisket; int32 Sett = -1, Dag = -1, Hvem = 0; double Myk = 0.0; // Fisket: hvor mange ganger noen er sett fiske fra ruten
};
