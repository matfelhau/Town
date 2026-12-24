#pragma once
// Bildet på oversiktskartet: land med strandlinje, trær, berg og hus som små tegn, stiene folk har tråkket, og mørkt hav av ukjent land rundt.
// Kjenner ikke Bygd eller ASkog. Den som åpner kartet, sier hva som er på rutene. Bildet lages noen rader om gangen, så spillet ikke hakker.

#include "CoreMinimal.h"
#include "Bakke.h"

class UPensel;

enum class EKarttegn : uint8 { Ingen, Tre, Berg, Aaker, Hus, Lager, Hytte, Baal, Skole };
enum class EKartvei : uint8 { Ingen, Vei, Bru };

/** Et tegn som står alene, med foten i ruter. */
struct FKarthus { FVector2D Fot; EKarttegn Hva = EKarttegn::Hus; };

/** Det kartet trenger å vite om landet akkurat nå. */
struct FKartland
{
	TFunctionRef<uint8(int32, int32)> Paa;         // som FLand::Paa
	TFunctionRef<EKarttegn(int32, int32)> Staar;   // Tre, Berg eller Aaker på ruten
	TFunctionRef<uint8(int32, int32)> Slitt;       // stiene, som FTun::Paa
	TFunctionRef<EKartvei(int32, int32)> Lagt;     // steinvei eller bru
	TFunctionRef<void(TArray<FIntPoint>&)> Lagteruter; // alle rutene Lagt svarer noe på, så ikke hele landet må letes gjennom
	const FBakke& Bakke; const TArray<FKarthus>& Hus; bool bVinter = false;
};

class FKartbilde
{
public:
	/** Navnet på et stort område, midt i det. */
	struct FNavn { FVector2D Sted; const TCHAR* Tekst = nullptr; };

	/** Hele kartet med en gang, når det åpnes. Utsnitt er i ruter, og Str er punkter på bildet. */
	void Lag(UPensel& P, const FKartland& L, const FBox2D& Utsnitt, FIntPoint Str);
	/** Noen rader til av det neste bildet. Bildet og utsnittet byttes når alle er ferdige. */
	void Videre(UPensel& P, const FKartland& L, const FBox2D& Utsnitt, FIntPoint Str);
	const TArray<FNavn>& Navnene() const { return Navn; }
	int32 Veistreker() const { return Streker; } // på bildet som vises. For selvtesten
	/** Rutene bildet som vises nå, dekker. */
	const FBox2D& Vises() const { return Vist; }
	/** Utsnittet kartet viser: alt det kjente landet, med luft rundt og formen til rammen, og aldri så lite at rutene blir store klosser. */
	static FBox2D Utsnitt(const FIntRect& Kjent, FVector2D Ramme);

private:
	void Start(const FBox2D& Utsnitt, FIntPoint Str); void Ferdig(UPensel& P, const FKartland& L);
	void Land(const FKartland& L, int32 Rad); void Farg(const FKartland& L, int32 Rad); void Veiene(const FKartland& L); void Tegnene(const FKartland& L); void FinnNavn(const FKartland& L);
	void Stempel(const TCHAR* const* Rader, int32 H, FIntPoint Fot, const FColor* Toner);

	TArray<uint8> Slag; TArray<FColor> Farger; TArray<FNavn> Navn; FBox2D Syn = FBox2D(FVector2D::ZeroVector, FVector2D(1.0, 1.0)), Vist = Syn; FIntPoint Storrelse = FIntPoint(0, 0); double Punkt = 1.0; int32 Rad = -1, Forstorr = 1, Streker = 0;
};
