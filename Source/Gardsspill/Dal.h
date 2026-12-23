#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"

#include "Dal.generated.h"

class UMaterialInterface;
class UProceduralMeshComponent;
class UTexture2D;

/** Viser en dal som Verktoy/dal.js har laget: Content/Dal/<navn>.dal med trekanter, lys og kamera, og teksturene ved siden av. */
UCLASS()
class ADal : public AActor
{
	GENERATED_BODY()

public:
	ADal();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	bool Last(const FString& Fil);
	UTexture2D* Tekstur(const FString& Navn);

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Nett;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Materialer;
	UPROPERTY() TMap<FString, TObjectPtr<UTexture2D>> Teksturer;
	FString Mappe, Bildefil;
	float Tid = 0.0f;
	bool bTatt = false;
};

UCLASS()
class ADalModus : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADalModus();
	virtual void StartPlay() override;
};
