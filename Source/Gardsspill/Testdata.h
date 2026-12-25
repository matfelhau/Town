// Skriver tall fra spillet til tre CSV-filer på denne PC-en, så balanse og fart kan undersøkes etterpå. Ingenting sendes noe sted.
// Formatet er beskrevet i Dokumenter/Testdata.md. Nye kolonner legges til sist.
#pragma once

#include "CoreMinimal.h"
#include "Kjerne/Bygd.h"

class FFeillogg;

// Hvor tiden går i hvert bilde. Målepunktene er de samme som i ytelsesprøven: delene måles hver for seg, og trådene slik motoren måler dem
enum class EDel : uint8 { Regler, Endringer, Verden, Flate, Verktoy, Antall };
struct FMaaler
{
	static constexpr int32 DELER = static_cast<int32>(EDel::Antall), HUSK = 600;
	struct FBilde { float Ms = 0, Del[DELER] = {}, Spilltraad = 0, Tegnetraad = 0, Kort = 0; };
	struct FSum { FBilde Snitt, Verst; double Tregeste = 0.0; int32 Antall = 0; }; // Tregeste: snittet av den tregeste hundredelen av bildene
	void Nytt();                     // et nytt bilde begynner, og det forrige er ferdig målt
	static FSum Regn(const TArray<FBilde>& B);
	static double Minne();           // MB
	double Del[DELER] = {}; FBilde Siste; TArray<FBilde> Bilder; int32 Plass = 0; // de siste 600 i ring. Plass er der neste skal stå
};
struct FTidtaker
{
	FTidtaker(FMaaler* M, EDel D) : T(M ? &M->Del[static_cast<int32>(D)] : nullptr), Fra(FPlatformTime::Seconds()) {}
	~FTidtaker() { if (T) *T += (FPlatformTime::Seconds() - Fra) * 1000.0; }
	double* T; double Fra;
};

struct FTestdata
{
	explicit FTestdata(const FString& InMappe);
	~FTestdata();
	void Bilde(const gard::Bygd& G, const FMaaler::FBilde& B, const TCHAR* InModus, int32 InFart); // én gang per bilde, før hendelsene tømmes
	void Tikket(const gard::Bygd& G);                // etter hvert tikk når tiden spilles fort
	void Skriv(const gard::Bygd& G, const FString& Slag, const FString& Hvem, const FString& Mer); // en hendelse
	void NyBygd() { ++Bygdnr; Sisttikk = -1; Dogn = FDogn(); }       // tallene etter dette gjelder en annen bygd
	void Slutt(const gard::Bygd& G);
	void Valgte(const gard::Bygd& G, const FString& Slag, const FString& Hvem, const FString& Mer); // spilleren ga en jobb eller bygde noe
	void Naa(const gard::Bygd& G) { if (bPaa && Sisttikk >= 0) Tom(true); (void)G; } // skriver det som venter med en gang
	static FString Versjon();                        // hvilken commit spillet er bygget fra
	bool bPaa = true;
	FString Mappe, Filstart, Maalfil, Hendelsesfil, Dagfil, Varsel; // Varsel: noe som er galt, vises av verktøyet

private:
	enum { ANDRE = static_cast<int32>(gard::Jobb::Antall), SOVER, SPISER, LEDIG, LEKER, SLAG }; // arbeid telles etter jobben
	void Tell(const gard::Bygd& G, int32 Tikk);
	void Rad(const gard::Bygd& G);
	void Dag(const gard::Bygd& G, bool bHel);        // én rad for døgnet som er over
	struct FDogn
	{
		int32 Nr = 0, Dag = 0, Aar = 0, Valg = 0, SultFlest = 0, KaldFlest = 0, SultLengst = 0, KaldLengst = 0, Tikk = 0; FString Aarstid; double Fart[4] = {}, Lengst = 0.0, Mellom = 0.0; // Fart: pause, 1x, 4x og annet, i sekunder
		long long Folketikk = 0, Dagtikk = 0, Ledig = 0, SultTikk = 0, KaldTikk = 0, Laget[gard::VARER] = {}, Brukt[gard::VARER] = {}; TMap<int32, long long> Grunner;
	};
	FDogn Dogn; TMap<int32, FIntPoint> Lider; double Sistvalg = 0.0; int32 Sistmaal = -1; bool bAvvik = false; // Lider: hvor mange tikk hver person har vært sulten og kald i strekk
	void Tom(bool bNaa); // skriver det som venter, høyst én gang i sekundet

	struct FForrige { int32 Sultet = 0, Kulde = 0; bool bBarn = false; gard::Jobb Jobb = gard::Jobb::Ingen; };
	FString Maal, Hendelser, Dager, Modus = TEXT("normal"); TMap<int32, FForrige> Forrige; // forrige bilde, for å vite hvorfor noen dro og hvem som fikk en ny jobb
	TUniquePtr<FFeillogg> Feil; long long Brukt[SLAG] = {}; long long Tikktid = 0;
	TArray<FMaaler::FBilde> Bilder; int32 Bygdnr = 1, Sisttikk = -1, Sistrad = -1, Fart = 1; double Start = 0.0, Sistskrevet = 0.0, Egentid = 0.0; bool bSlutt = false;
};
