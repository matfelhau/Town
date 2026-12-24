#pragma once
// Bakken på skjermen: biomene med myke overganger, vann, strand, vadesteder og snø.
// Den settes sammen i biter på 16 x 16 ruter, og bare bitene nær utsnittet finnes. Kartet kan derfor være så stort det vil.

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

class UTexture2D;

/** Landet slik reglene har det: ett tall per rute, B i bredden. */
/** Landet slik skjermen leser det. Paa svarer biomet, og så VANN, VAD og UKJENT, også utenfor kartet. */
struct FLand { static constexpr uint8 BIOM = 15, VANN = 16, VAD = 32, UKJENT = 64; TFunctionRef<uint8(int32, int32)> Paa; };

class FBakke
{
public:
	static constexpr int32 RUTER = 16, PIKSLER = 512, ARTER = 12; // ruter og piksler per bit, og bakkebilder: biomene og så vann
	bool Start(const FString& Mappe);
	/** Kalles før bitene i et bilde hentes. */
	void Ny() { ++Bildenr; Laget = 0; }
	/** Biten med hjørnet i rute Bx * 16, By * 16, eller ingenting når alt er ukjent, for da dekker tåken. bVent: bare hvis det ikke er laget en bit på forhånd i dette bildet alt. */
	const FSlateBrush* Bit(const FLand& L, int32 Bx, int32 By, bool bVinter, bool bVent = false);
	/** Middelfargen til et biom, eller til vannet når Art er ARTER - 1. Til oversiktskartet. */
	FColor Farge(int32 Art, bool bVinter) const { return Middel[bVinter][FMath::Clamp(Art, 0, ARTER - 1)]; }
	/** Hvor vått det er i et punkt målt i ruter: 0 er land, bredden går ved 0.5, og 1 er ute i vannet. Samme regnestykke som bildet av bakken, så planter kan holde seg på riktig side. */
	static double Vaat(const FLand& L, double X, double Y);
	int32 Antall() const { return Biter.Num(); }
	int32 Nye() const { return Laget; } // laget i dette bildet

private:
	static constexpr int32 RAND = 4, SIDE = RUTER + 2 * RAND, MAKS = 160; // så langt utenfor biten naboene kan synes, og så mange biter som tas vare på
	struct FUtsnitt { uint8 Vann[SIDE * SIDE], Vad[SIDE * SIDE], Biom[SIDE * SIDE]; };
	struct FBit { TStrongObjectPtr<UTexture2D> Bilde; FSlateBrush Pensel; uint64 Merke = 0; uint32 Brukt = 0; };
	void Sett(const FUtsnitt& U, int32 Bx, int32 By, bool bVinter, FColor* Ut) const;

	TArray<FColor> Kilde[2][ARTER]; FColor Middel[2][ARTER];
	TMap<FIntVector, TUniquePtr<FBit>> Biter;
	uint32 Bildenr = 0; int32 Laget = 0;
};
