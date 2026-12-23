#pragma once

#include "CoreMinimal.h"
#include "Rendering/RenderingCommon.h"
#include "Styling/SlateBrush.h"
#include "UObject/Object.h"

#include "Pensel.generated.h"

class FSlateWindowElementList;
struct FGeometry;
class UTexture2D;

struct FFigur { FVector2f Hjorne, Storrelse, Fot; };

/** Hvordan en figur skal stå. Sted er føttene. */
struct FStil
{
	FVector2D Skala = FVector2D(1.0, 1.0);
	double Vinkel = 0.0;  // grader rundt føttene
	double Svai = 0.0;    // hvor langt toppen skyves bortover
	FLinearColor Tone = FLinearColor::White;
	float Topp = 0.0f, Bunn = 1.0f; // hvilken del av høyden som vises
	bool bSpeil = false;
};

/** Samler tusenvis av figurer fra ett bildeark i ett eneste kall til skjermkortet. */
UCLASS()
class UPensel : public UObject
{
	GENERATED_BODY()

public:
	bool Start();
	void Ny(const FGeometry& Plass);
	/** Utsnittet av verden: Midt vises midt i vinduet, og hver piksel blir Skala stor. */
	void Kamera(FVector2D InMidt, double InSkala) { Midt = InMidt; Skala = InSkala; }
	/** bDekke: en ensfarget hinne over bakken i stedet for bildet, for eksempel snø. Må tegnes før alt annet. */
	void Bakke(FVector2D Hjorne, FVector2D Storrelse, TFunctionRef<FLinearColor(double, double)> Lys, bool bDekke = false);
	void Figur(const FFigur& F, FVector2D Sted, const FStil& Stil = FStil());
	void Figur(const TCHAR* Navn, FVector2D Sted, const FStil& Stil = FStil()) { Figur(Finn(Navn), Sted, Stil); }
	void Figur(const TCHAR* Navn, bool bVinter, FVector2D Sted, const FStil& Stil = FStil()) { Figur(Finn(Navn, bVinter), Sted, Stil); }
	void Flate(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone);
	void Panel(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone, double Lofting = 3.0);
	void Tekst(const FString& Ord, FVector2D Sted, const FLinearColor& Tone, double Storrelse = 1.0, double Justering = 0.0, bool bSkygge = true);
	double Bredde(const FString& Ord, double Storrelse = 1.0) const;
	bool Har(TCHAR C) const { return C == ' ' || (C < 256 && Bokstaver[C].Storrelse.X > 0.0f); } // finnes tegnet i skriften?
	/** Bilder som ikke ligger på arket, for eksempel skiltet på forsiden og bildene av lagringene. De tegnes oppå alt annet. */
	bool Les(const FString& Nokkel, const FString& Sti, int32 Ganger = 1);
	void Glem(const FString& Nokkel) { Lose.Remove(Nokkel); Penslene.Remove(Nokkel); }
	FVector2D Maal(const FString& Nokkel) const { const TSharedPtr<FSlateBrush>* F = Penslene.Find(Nokkel); return F ? FVector2D((*F)->ImageSize) : FVector2D::ZeroVector; }
	void Bilde(const FString& Nokkel, FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone = FLinearColor::White, float Topp = 0.0f, float Bunn = 1.0f);
	void Send(FSlateWindowElementList& Ut, const FGeometry& Plass, int32& Lag);
	const FFigur& Finn(const FString& Navn) const;
	const FFigur& Finn(const FString& Navn, bool bVinter) const { const FFigur* F = bVinter ? Vinterfigurer.Find(Navn) : nullptr; return F ? *F : Finn(Navn); } // vinterutgaven når den finnes
	static FLinearColor Farge(uint32 Rgb, float Dekning = 1.0f) { return FLinearColor(((Rgb >> 16) & 255) / 255.0f, ((Rgb >> 8) & 255) / 255.0f, (Rgb & 255) / 255.0f, Dekning); }

	FVector2D Vindu = FVector2D(1280.0, 720.0);

private:
	struct FBunke { TArray<FSlateVertex> Punkter; TArray<SlateIndex> Tall; };
	void Kvad(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor (&C)[4]);
	FVector2f Pa(FVector2D V) const { return FVector2f((V - Midt) * Skala + Vindu * 0.5); }

	UPROPERTY(Transient) TObjectPtr<UTexture2D> Arkbilde;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Bakkebilde;
	FSlateBrush Ark, Grunn;
	TMap<FString, FFigur> Figurer, Vinterfigurer; // de siste heter det samme med _v til slutt på arket
	FFigur Bokstaver[256];
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UTexture2D>> Lose;
	TMap<FString, TSharedPtr<FSlateBrush>> Penslene; struct FLost { FBunke B; TSharedPtr<FSlateBrush> P; }; TArray<FLost> Losebunker;
	FBunke Oppe, Nede;
	FSlateRenderTransform Flytting;
	FVector2D Midt = FVector2D::ZeroVector;
	double Skala = 1.0;
};
