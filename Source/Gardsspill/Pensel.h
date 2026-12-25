#pragma once

#include "CoreMinimal.h"
#include "Rendering/RenderingCommon.h"
#include "Styling/SlateBrush.h"
#include "UObject/Object.h"

#include "Bakke.h"
#include "Kjerne/Drakt.h"
#include "Kjerne/Katalog.h"

#include <memory>

#include "Pensel.generated.h"

class FSlateWindowElementList;
struct FGeometry;
class UTexture2D;

// Storrelse og Fot er slik bildet ble tegnet. På arket er tomme kanter klippet bort: bare det mellom Fra og Til hører til bildet, og resten av ruten eies av andre
struct FFigur { FVector2f Hjorne, Storrelse, Fot, Fra = FVector2f(-1.0e6f, -1.0e6f), Til = FVector2f(1.0e6f, 1.0e6f); bool bFolkeark = false; }; // bFolkeark: ligger på arket med de ferdige figurene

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
	bool FarPlass() const; // tar skjermkortet hele arket? Ellers vises alt som hvite firkanter
	void Ny(const FGeometry& Plass);
	/** Utsnittet av verden: Midt vises midt i vinduet, og hver piksel blir Skala stor. */
	void Kamera(FVector2D InMidt, double InSkala) { Midt = InMidt; Skala = InSkala; }
	/** Bakken i utsnittet, men aldri utenfor Del, som er i ruter. Sno er fra 0 til 1. bBytter: snøen kommer eller går snart, så bakken til den andre årstiden lages på forhånd. Må tegnes før alt annet. */
	void Land(const FLand& L, const FIntRect& Del, TFunctionRef<FLinearColor(double, double)> Lys, double Sno, double Tid, bool bBytter = false);
	/** Tåken over det ukjente. Tett gir hvor tett den er i hvert rutehjørne, fra 0 til 1. Det som tegnes etterpå, ligger over den. */
	void Taake(TFunctionRef<float(int32, int32)> Tett, const FLinearColor& Lys);
	/** Et bilde laget i farten, for eksempel oversiktskartet. Tall skal ha B * H farger. */
	void SettKart(const TArray<FColor>& Tall, int32 B, int32 H);
	void Kart(FVector2D Hjorne, FVector2D Storrelse);
	/** En del av et eget bilde, med lyset i hvert hjørne: øverst til venstre og så med klokka. Bilde må leve til bildet er sendt. */
	void Utsnitt(const FSlateBrush& Bilde, FVector2D Hjorne, FVector2D Storrelse, FVector2D Uv0, FVector2D Uv1, const FLinearColor (&Tone)[4]);
	/** Alt som tegnes etterpå, kuttes ved kanten av denne ruten, og Synlig() svarer bare for den. Regnet som alt annet i utsnittet. Slutt() tar den bort. */
	void Kutt(FVector2D Hjorne, FVector2D Storrelse) { Kutt0 = Pa(Hjorne); Kutt1 = Pa(Hjorne + Storrelse); bKutt = true; }
	void Slutt() { bKutt = false; }
	const FBakke& Grunnen() const { return Biter; }
	void SettSlitt(TFunction<uint8(int32, int32)> F) { Biter.Slitt = MoveTemp(F); }
	FIntRect Synlig() const; // rutehjørnene i utsnittet
	void Figur(const FFigur& F, FVector2D Sted, const FStil& Stil = FStil());
	void Figur(const TCHAR* Navn, FVector2D Sted, const FStil& Stil = FStil()) { Figur(Finn(Navn), Sted, Stil); }
	void Figur(const TCHAR* Navn, bool bVinter, FVector2D Sted, const FStil& Stil = FStil()) { Figur(Finn(Navn, bVinter), Sted, Stil); }
	/** En figur som ligger flatt på bakken og er større enn en rute. Lyset regnes ut i rutehjørnene, som i Land, så den ikke lyser mer enn bakken rundt. */
	void Paabakken(const FFigur& F, FVector2D Sted, TFunctionRef<FLinearColor(double, double)> Lys);
	void Paabakken(const TCHAR* Navn, bool bVinter, FVector2D Sted, TFunctionRef<FLinearColor(double, double)> Lys) { Paabakken(Finn(Navn, bVinter), Sted, Lys); }
	void Flate(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone);
	void Panel(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone, double Lofting = 3.0);
	void Tekst(const FString& Ord, FVector2D Sted, const FLinearColor& Tone, double Storrelse = 1.0, double Justering = 0.0, bool bSkygge = true);
	double Bredde(const FString& Ord, double Storrelse = 1.0) const;
	bool Har(TCHAR C) const { return C == ' ' || (C < 256 && Bokstaver[C].Storrelse.X > 0.0f); } // finnes tegnet i skriften?
	/** Bilder som ikke ligger på arket, for eksempel skiltet på forsiden og bildene av lagringene. */
	bool Les(const FString& Nokkel, const FString& Sti, int32 Ganger = 1);
	void Glem(const FString& Nokkel) { Lose.Remove(Nokkel); Penslene.Remove(Nokkel); }
	FVector2D Maal(const FString& Nokkel) const { const TSharedPtr<FSlateBrush>* F = Penslene.Find(Nokkel); return F ? FVector2D((*F)->ImageSize) : FVector2D::ZeroVector; }
	void Bilde(const FString& Nokkel, FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone = FLinearColor::White, float Topp = 0.0f, float Bunn = 1.0f);
	void Send(FSlateWindowElementList& Ut, const FGeometry& Plass, int32& Lag);
	const FFigur& Finn(const FString& Navn) const;
	bool Finnes(const FString& Navn) const { return Figurer.Contains(Navn); } // på arket
	const FFigur& Finn(const FString& Navn, bool bVinter) const { const FFigur* F = bVinter ? Vinterfigurer.Find(Navn) : nullptr; return F ? *F : Finn(Navn); } // vinterutgaven når den finnes
	/** Leser delene folk settes sammen av. Tom når noe mangler, og da tegnes folk med de ferdige bildene. */
	std::shared_ptr<const gard::katalog::Katalog> LesFolk();
	/** Navnet å tegne denne drakten med, etter "f_" og med de vanlige endelsene. Samme drakt gir alltid samme navn. */
	FString Person(const gard::drakt::Drakt& Drakt);
	static FLinearColor Farge(uint32 Rgb, float Dekning = 1.0f) { return FLinearColor(((Rgb >> 16) & 255) / 255.0f, ((Rgb >> 8) & 255) / 255.0f, (Rgb & 255) / 255.0f, Dekning); }

	FVector2D Vindu = FVector2D(1280.0, 720.0);

private:
	struct FBunke { const FSlateBrush* Bilde = nullptr; TArray<FSlateVertex> Punkter; TArray<SlateIndex> Tall; };
	FBunke& Bunke(const FSlateBrush& Bilde); // alt med samme bilde etter hverandre går i samme kall
	void Kvad(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor (&C)[4]);
	void Kvadkutt(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor (&C)[4]);
	FVector2f Kutt0, Kutt1; bool bKutt = false; // i piksler på skjermen
	FVector2f Pa(FVector2D V) const { return FVector2f((V - Midt) * Skala + Vindu * 0.5); }

	// Folk settes sammen når de trengs, og legges på ledige plasser nederst på arket. Er det fullt, må den som ikke er vist på lengst, vike
	struct FKlipp { FString Navn; FFigur Figur; int64 Vist = -1; };
	const FFigur* SettSammen(const FString& Navn) const;
	void LastOpp(FIntPoint Hjorne, FIntPoint Storrelse, const TArray<FColor>& Bilde) const; // hele plassen, i arkets egne piksler
	gard::drakt::Lager Lager;
	TArray<gard::drakt::Drakt> Drakter;
	TMap<FString, int32> Draktnr;
	mutable TArray<FKlipp> Klipp;
	mutable TMap<FString, int32> Klippnr;
	int64 Runde = 0; // hvor mange bilder som er tegnet
	mutable int32 Nye = 0; // hvor mange folk som er satt sammen i dette bildet
	int32 Arkbunn = 0; // der de ferdige bildene slutter

	UPROPERTY(Transient) TObjectPtr<UTexture2D> Arkbilde;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Taakebilde;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Kartbilde;
	FSlateBrush Ark, Taakepensel, Kartpensel; FBakke Biter; int32 Nestebit = 0; // Nestebit: hvilken bit som står for tur før snøen kommer eller går
	FVector2f Arkmaal = FVector2f(2048.0f, 2048.0f); // størrelsen på ark.png, lest fra bildet
	// De ferdige figurene fra før folk ble satt sammen av deler. De brukes bare når delene mangler, så arket med dem leses først når noen spør etter en av dem
	const FFigur* Ferdig(const FString& Navn) const;
	mutable TMap<FString, FFigur> Ferdige; mutable bool bFerdigelest = false; mutable FSlateBrush Folkeark; mutable FVector2f Folkemaal = FVector2f(1.0f, 1.0f);
	UPROPERTY(Transient) mutable TObjectPtr<UTexture2D> Folkebilde;
	TMap<FString, FFigur> Figurer, Vinterfigurer; // de siste heter det samme med _v til slutt på arket
	FFigur Bokstaver[256];
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UTexture2D>> Lose;
	TMap<FString, TSharedPtr<FSlateBrush>> Penslene;
	TArray<TUniquePtr<FBunke>> Bunker; int32 Brukt = 0; // i den rekkefølgen de skal tegnes. De tas vare på, så minnet brukes om igjen
	TArray<FLinearColor> Lysnett;
	FSlateRenderTransform Flytting;
	FVector2D Midt = FVector2D::ZeroVector;
	double Skala = 1.0;
};
