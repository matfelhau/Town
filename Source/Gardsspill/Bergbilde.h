#pragma once
// Bergknauser på skjermen. Ruter med berg som henger sammen, blir ett bilde, som regnes ut i Kjerne/Bergform.* når rutene endrer seg. Bestemmer ingenting i spillet.

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

#include "Kjerne/Bergform.h"

class UPensel;
class UTexture2D;

class FBergbilde
{
public:
	/** Det tegningen må vite om en rute: Rest er 0 uten berg og ellers 1 til FULL, og Malm er som i bergform::Malm. */
	struct FRute { int32 Rest = 0, Malm = 0; };
	/** Finner knausene i utsnittet og sørger for at de er regnet ut. Kalles én gang per bilde, før Tegn. Inn får hvor langt fram hver stripe hører til, og nummeret til Tegn. */
	void Samle(const FIntRect& Syn, bool bVinter, TFunctionRef<FRute(int32, int32)> Paa, TFunctionRef<gard::bergform::Farge(int32, int32)> Farge, TFunctionRef<void(double, int32)> Inn);
	void Tegn(UPensel& P, int32 Nr, TFunctionRef<FLinearColor(double, double)> Lys) const;
	/** Ruten med berget som synes i dette punktet, også når det er siden eller toppen av berget som treffes. */
	bool Treff(FVector2D Sted, FIntPoint& Ut) const;
	int32 Antall() const { return Knauser.Num(); }
	int32 Nye() const { return Laget; } // regnet ut i dette bildet

private:
	static constexpr int32 GANGER = 2, LUFT = 6, REKKE = 16, MAKS = 64; // piksler per piksel i bildet, ruter utenfor utsnittet som regnes ut på forhånd, så langt en knaus kan gå fra den første ruten, og så mange bilder som tas vare på
	struct FStripe { int32 Rad = 0, Topp = 0, Hoyde = 0, V = 0; bool bBerg = false; }; // Topp er i piksler på kartet, V er hvor den ligger i bildet
	struct FKnaus { TStrongObjectPtr<UTexture2D> Bilde; FSlateBrush Pensel; uint64 Merke = 0; uint32 Brukt = 0; int32 X = 0, B = 0, H = 0; TArray<FStripe> Striper; TArray<bool> Dekt; TSet<FIntPoint> Ruter; };
	struct FUtkast { FIntVector Plass; uint64 Merke; gard::bergform::Ruter Ruter; gard::bergform::Farge Farge; TSet<FIntPoint> Alle; gard::bergform::Bilde Ferdig; };
	static void LagBilde(const FUtkast& U, FKnaus& K);
	struct FVises { const FKnaus* Knaus; int32 Stripe; };
	TMap<FIntVector, TUniquePtr<FKnaus>> Knauser; TArray<FVises> Vises;
	uint32 Bildenr = 0; int32 Laget = 0;
};
