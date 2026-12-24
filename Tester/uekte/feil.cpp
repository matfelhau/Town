// Vanlige feil som den uekte motoren skal oppdage. Uten FEIL, eller med 0, er alt riktig. Hvert annet tall legger inn én feil.
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"

class AProve : public APlayerController
{
public:
#if FEIL == 1
	virtual bool InputKey(const FKey& K) override; // finnes ikke i klassen over
#else
	virtual bool InputKey(const FInputKeyEventArgs& A) override;
#endif
};

FString Prov(const FString& Navn, int32 Antall, int64 Mange, double Sted)
{
	TArray<FString> L; TUniquePtr<int32> P = MakeUnique<int32>(1);
#if FEIL == 2
	L.Add(FString::Printf(TEXT("%s"), Navn)); // mangler stjerne
#elif FEIL == 3
	L.Add(FString::Printf(TEXT("%d"), Mange)); // skal være %lld
#elif FEIL == 4
	L.Add(FString::Printf(TEXT("%s og %d"), *Navn)); // for få verdier
#elif FEIL == 5
	L.Add(FString::FromInt(FMath::Max(Antall, 0.5))); // heltall mot desimaltall
#elif FEIL == 6
	L.push_back(Navn); // finnes i std::vector, ikke i TArray
#elif FEIL == 7
	TUniquePtr<int32> Q = P; L.Add(FString::FromInt(*Q)); // kan ikke kopieres
#elif FEIL == 8
	if (FFileHelper::SaveStringToFile(Navn, Navn)) L.Reset(); // navnet på filen skal ha stjerne
#elif FEIL == 9
	constexpr FIntPoint Naboer[] = {{1, 0}, {0, 1}}; L.Add(FString::FromInt(Naboer[0].X)); // punktene i Unreal kan ikke lages før spillet kjører
#endif
	L.Add(FString::Printf(TEXT("%s, %d, %lld, %.1f%%, %s"), *Navn, Antall + *P, Mange, Sted, Antall > 1 ? TEXT("ja") : TEXT("nei"))); UE_LOG(LogTemp, Display, TEXT("%s"), *L.Last());
	return L[0] + FString::FromInt(FMath::RoundToInt32(FMath::Max(Sted, 0.5f)));
}
