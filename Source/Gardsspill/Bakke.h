#pragma once
// Bakken på skjermen: biomene med myke overganger, vann, strand, vadesteder og snø.
// Den settes sammen i biter på 16 x 16 ruter, og bare bitene nær utsnittet finnes. Kartet kan derfor være så stort det vil.

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Vannbilde.h"

class UTexture2D;

/** Landet slik reglene har det: ett tall per rute, B i bredden. */
/** Landet slik skjermen leser det. Paa svarer biomet, og så VANN, VAD og UKJENT, også utenfor kartet. Strom svarer hvilken vei elvene renner der, med lengden 1, eller 0 når det ikke er kjent. */
struct FLand { static constexpr uint8 BIOM = 15, VANN = 16, VAD = 32, UKJENT = 64; TFunctionRef<uint8(int32, int32)> Paa; TFunctionRef<FVector2D(int32, int32)> Strom; TFunctionRef<int32(int32, int32)> Strand; };

class FBakke
{
public:
	static constexpr int32 RUTER = 16, PIKSLER = 512, ARTER = 16; // ruter og piksler per bit, og bakkebilder: biomene og så vann
	bool Start(const FString& Mappe);
	/** Kalles før bitene i et bilde hentes. */
	void Ny() { ++Bildenr; Laget = 0; Vaate = Tegnet; Tegnet = Forhaand = 0; }
	/** Biten med hjørnet i rute Bx * 16, By * 16, eller ingenting når alt er ukjent, for da dekker tåken. bVent: bare hvis det ikke er laget en bit på forhånd i dette bildet alt. */
	const FSlateBrush* Bit(const FLand& L, int32 Bx, int32 By, bool bVinter, bool bVent = false);
	/** Vannet som renner over en bit fra Bit, eller ingenting når den er tørr. Tegnes på nytt BILDER ganger i sekundet, og alle bitene samtidig, så det aldri er skjøter. Arbeidet gjøres på forhånd, noen biter i hvert bilde. */
	const FSlateBrush* Vann(int32 Bx, int32 By, bool bVinter, double Tid);
	/** Middelfargen til et biom, eller til vannet når Art er ARTER - 1. Til oversiktskartet. */
	FColor Farge(int32 Art, bool bVinter) const { return Middel[bVinter][FMath::Clamp(Art, 0, ARTER - 1)]; }
	/** Hvor vått det er i et punkt målt i ruter: 0 er land, bredden går ved 0.5, og 1 er ute i vannet. Samme regnestykke som bildet av bakken, så planter kan holde seg på riktig side. */
	static double Vaat(const FLand& L, double X, double Y);
	/** Hvor mye strand det er i en rute: 0 er ingen, 255 er ute ved vannet på en bred strand. Strender ligger bare ved havet og store, åpne vann. */
	uint8 Strand(const FLand& L, int32 X, int32 Y) const;
	/** Myk støy fra 0 til 1 i et punkt målt i ruter, til klynger av planter. */
	static double Stoy(double X, double Y, uint32 Fro);
	/** I kildelandet er det øyer av gress i kalken, og på saltsletta rosa flekker av alger. Regnes ut fra plassen på kartet, så plantene kan stå på dem og mønsteret aldri gjentas. */
	static bool Flekk(double X, double Y) { return Flekkens(X, Y) > 0.0; }
	static double Flekkens(double X, double Y);
	/** Hvor slitt bakken er i en rute, fra 0 til 255, se Tun.h. Uten den er alt urørt. */
	TFunction<uint8(int32, int32)> Slitt;
	int32 Antall() const { return Biter.Num(); }
	int32 Nye() const { return Laget; } // laget i dette bildet

private:
	static constexpr int32 RAND = 6, SIDE = RUTER + 2 * RAND, LANGT = 9, VIDT = 16, MAKS = 96; // så langt utenfor biten naboene kan synes, så langt innsjøer merkes, og så mange biter som tas vare på. Helt ute med snø på vei ned er rundt 80 i bruk
	struct FUtsnitt { uint8 Vann[SIDE * SIDE], Vad[SIDE * SIDE], Biom[SIDE * SIDE], Rundt[VIDT * VIDT], Sand[SIDE * SIDE], Slitt[SIDE * SIDE]; }; // Slitt må stå sist, for Bit ser på det for seg
	static constexpr double BILDER = 12.0;
	struct FBit { TStrongObjectPtr<UTexture2D> Bilde, Vannbilde; FSlateBrush Pensel, Vannpensel; uint64 Merke = 0, Slittmerke = 0; uint32 Brukt = 0; TArray<FVannpiksel> Vann; int64 Vanntid = -1, Nestetid = -1; TArray<FColor> Neste; }; // Neste er vannet slik det blir ved Nestetid, til det er tatt i bruk
	void Sett(const FUtsnitt& U, int32 Bx, int32 By, bool bVinter, FColor* Ut, TArray<FVannpiksel>& Vann) const;
	void Vannet(const FUtsnitt& U, const FLand& L, int32 Bx, int32 By, TArray<FVannpiksel>& Vann) const;

	FVannbilde Vannmonster; TArray<FColor> Kilde[2][ARTER]; FColor Middel[2][ARTER];
	TMap<FIntVector, TUniquePtr<FBit>> Biter; mutable TMap<FIntPoint, uint8> Strender; // Strender: svarene fra Strand, til landet endres
	uint32 Bildenr = 0; int32 Laget = 0, Vaate = 0, Tegnet = 0, Forhaand = 0; // biter med vann i forrige bilde og i dette, og hvor mange som er tegnet på forhånd
};
