#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "Lyd.generated.h"

class UAudioComponent;
class USoundWaveProcedural;
namespace gard { class Bygd; }

/** Samme rekkefølge som klang::Effekt i Kjerne/Klang.h, som forklarer lydene. */
enum class ELyd : uint8
{
	Klikk, Loft, Slipp, Kort, Feil,
	Hogg, Hakke, Hamre, Plask, Grav,
	Knak, Trefall, Plukk, Spis, Fottrinn,
	Maal, Ferdig, NyDag, Kveld, Velkommen,
	Antall,
	// Navnene Spill.cpp bruker til den tar i bruk de nye
	Stein = Hogg, Treff = Hakke, Liv = Maal, Pakke = Ferdig, NyttKort = NyDag
};

struct FLydbilde;

/** Spiller lydene, naturen og musikken fra Kjerne/Klang. Alt regnes ut her, uten lydfiler. */
UCLASS()
class ULyd : public UActorComponent
{
	GENERATED_BODY()

public:
	void Start();
	void Spill(ELyd Lyd, float Styrke = 1.0f);
	/** Alt som følger bygda av seg selv: natur, døgn, musikk, fottrinn, spising og trær som faller. Kalles hvert bilde i stedet for Musikk. Kamera er i ruter. */
	void Folg(const gard::Bygd& Bygd, FVector2D Kamera, float Dt, int32 Fart, bool bMeny);
	/** Bare melodien, uten natur og døgn. Kalles hvert bilde. Trykk er ikke i bruk. */
	void Musikk(float Styrke, float Trykk);
	bool bStille = false;

private:
	void Fyll();
	// Faste stemmer som går hele tiden og får lydene lagt i kø
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Stemmer;
	UPROPERTY() TArray<TObjectPtr<USoundWaveProcedural>> Bolger;
	UPROPERTY() TObjectPtr<UAudioComponent> Bakgrunnstemme;
	UPROPERTY() TObjectPtr<USoundWaveProcedural> Bakgrunnbolge;
	TSharedPtr<FLydbilde> Bakgrunn;
	TArray<double> Ledig; // når hver stemme er ferdig
	TArray<TArray<TArray<int16>>> Ferdige; // utgavene av hver lyd
	TArray<double> SistSpilt;
	TArray<int32> Sistutgave;
};
