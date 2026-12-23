#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "Lyd.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

enum class ELyd : uint8
{
	// Knapper og kort
	Klikk, Loft, Slipp, Kort, Feil,
	// Våpnene, én per type, og papirsplinten fra Magnet
	Ildkule, Bolge, Stein, Lyn, Splint,
	// Kampen
	Eksplosjon, Treff, Dod, HeltTruffet,
	Plukk, // tonen stiger av seg selv når det plukkes tett
	Liv, // limstift eller Skip
	// Store øyeblikk
	Pakke, Utvikling, Samspill, NyttKort, Visket, Boss, BossDod, Soloppgang, Tapt,
	Antall
};

struct FMusikk;

/** Lager korte 8-bits lyder og nattens musikk selv, uten lydfiler. */
UCLASS()
class ULyd : public UActorComponent
{
	GENERATED_BODY()

public:
	void Start();
	void Spill(ELyd Lyd, float Styrke = 1.0f);
	/** Bakgrunnsmusikken. Kalles hvert bilde. Styrke 0 til 1 er hvor høyt, Trykk 0 til 1 er hvor tett. Begge glir mykt. */
	void Musikk(float Styrke, float Trykk);
	bool bStille = false;

private:
	// Faste stemmer som går hele tiden og får lydene lagt i kø
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Stemmer;
	UPROPERTY() TArray<TObjectPtr<USoundWaveProcedural>> Bolger;
	UPROPERTY() TObjectPtr<UAudioComponent> Musikkstemme;
	UPROPERTY() TObjectPtr<USoundWaveProcedural> Musikkbolge;
	TSharedPtr<FMusikk> Musikken;
	TArray<double> Ledig; // når hver stemme er ferdig
	TArray<TArray<int16>> Ferdige; // én utregnet lyd per ELyd, og til slutt trinnene i Plukk
	TArray<double> SistSpilt;
	int32 Plukktrinn = 0;
};
