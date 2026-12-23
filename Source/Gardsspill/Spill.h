#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"

#include "Kjerne/Bygd.h"
#include "Lyd.h"
#include "Pensel.h"

#include "Spill.generated.h"

class SWidget;

/** Skogen: viser bygda, og lar spilleren dra folk til oppgaver og bygninger ut på bakken. */
UCLASS()
class ASkog : public APlayerController
{
	GENERATED_BODY()

public:
	ASkog();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Grunn) override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	int32 Tegn(const FGeometry& Plass, FSlateWindowElementList& Ut, int32 Lag);

private:
	static constexpr double R = 32.0; // piksler per rute
	static constexpr double FS = 0.7, HS = 1.12, UTSIKT = 1.75; // størrelsen på folk og hus, og hvor nært kameraet er til vanlig
	struct FVis { FVector2D Sted; bool bSpeil = false; double Hopp = 0.0, Sprett = 0.0; int32 Antall = 0; FString Figur; double Vaakn = 0.0; bool bSov = false; };
	struct FBoble { FString Ord; FVector2D Over; FLinearColor Tone; int32 Ikon = -1; };
	struct FFnugg { FVector2D Sted, Fart; double Liv, Alt, Vri, Tyngde, Storrelse; FLinearColor Tone; const TCHAR* Figur; };
	struct FFall { FVector2D Sted; int32 Fro; double Tid, Vei; };
	struct FOppsprett { FVector2D Sted; FString Tekst; int32 Vare; double Tid; };
	enum class EDra : uint8 { Ingen, Folk, Bygg, Kart };

	void NyttSpill();
	void Lagre();
	void Oppdater(double Dt);
	void SeEtterEndringer();
	void Trykk(); void Slipp(); void Knapp(int32 Nr);
	FVector2D TilVerden(FVector2D Skjerm) const { return (Skjerm - Vindu * 0.5) / Zoom + Kamera; }
	FVector2D TilFlate(FVector2D Skjerm) const { return Skjerm / Flateskala(); }
	double Flateskala() const { return FMath::Max(0.5, Vindu.Y / 540.0); }
	FIntPoint Rute(FVector2D Verden) const { return FIntPoint(FMath::FloorToInt(Verden.X / R), FMath::FloorToInt(Verden.Y / R)); }
	// Alt på flaten står i ett rutenett: samme marg, samme høyde og samme mellomrom
	static constexpr double MARG = 12.0, KB = 40.0, KH = 44.0, MELLOM = 4.0, TOPP = 24.0, KNAPP = 20.0;
	double Flatebredde() const { return Vindu.X / Flateskala(); }
	FVector2D Kortsted(int32 I) const { return FVector2D(MARG + I * (KB + MELLOM), 540.0 - MARG - KH); }
	FVector2D Verktoysted(int32 I) const { return FVector2D(Flatebredde() - MARG - 3 * KB - 2 * MELLOM + I * (KB + MELLOM), 540.0 - MARG - KH); }
	FVector2D Fartsted(int32 I) const { return FVector2D(Flatebredde() - MARG - 4.0 - (3 - I) * KNAPP, MARG); }
	int32 FolkUnder(FVector2D Skjerm) const;
	int32 KortUnder(FVector2D Skjerm) const;
	int32 VerktoyUnder(FVector2D Skjerm) const;
	int32 KnappUnder(FVector2D Skjerm) const;
	FIntPoint Byggested(gard::Slag S, FVector2D Skjerm) const;
	FLinearColor Lys(double X, double Y) const; // dagslys, skygge under trærne og skinn fra bål og vinduer
	double Skygge(double X, double Y) const;
	void Stov(FVector2D Sted, const TCHAR* Figur, int32 Antall, FLinearColor Tone, double Fart, double Tyngde);
	void TegnTre(FVector2D Fot, int32 Fro, double Rist, double Vinkel, float Dekning, bool bSkygge);
	void TegnFolk(const gard::Folk& F, FVis& V);
	void TegnTing(const gard::Ting& T);
	void TegnVerden(); void TegnFlate(); void TegnStart();
	void Boble(const FString& Ord, FVector2D Over, FLinearColor Tone, int32 Ikon = -1);
	FString Mal(int32& Ferdig, int32& Trengs) const;

	// Selvtest, se Selvtest.cpp
	void LagTest(); void KjorTest(double Dt); void Sjekk(const TCHAR* Navn, bool bOk); void Bilde(const TCHAR* Navn);
	TArray<TFunction<bool()>> Steg; int32 Stegnr = 0, Feil = 0; double Stegtid = 0.0, Testpause = 0.0; bool bTest = false; FString Bildemappe; TArray<double> Bildetid;

	gard::Bygd Bygd;
	TMap<int32, FVis> Vis;
	TMap<int32, int32> Sist; // hva hver ting var i forrige bilde
	TArray<FBoble> Bobler; TSet<FString> Brukt; // Brukt: alle figurbilder som har vært vist, for selvtesten
	TArray<FFnugg> Fnugg; TArray<FFall> Fall; TArray<FOppsprett> Oppsprett;
	TArray<float> Skyggekart, Skyggemal;
	struct FLampe { FVector2D Sted; double Radius; float Styrke; }; TArray<FLampe> Lamper;
	FVector2D Vindu = FVector2D(1280.0, 720.0), Mus = FVector2D(-1.0, -1.0), Trykket = FVector2D::ZeroVector, Kamera = FVector2D::ZeroVector, Kameramal = FVector2D::ZeroVector, Dragsted = FVector2D::ZeroVector, Dragfart = FVector2D::ZeroVector;
	double Zoom = 2.0, Zoommal = 2.0, Tid = 0.0, Rest = 0.0, Start = 0.0, Malpop = 0.0; int32 Fart = 1, Malnr = 0, Dagvist = 1;
	EDra Dra = EDra::Ingen; int32 DraFolk = 0; gard::Slag DraSlag = gard::Slag::Hus; bool bNede = false, bMeny = false;
	TSharedPtr<SWidget> Lerret;
	UPROPERTY(Transient) TObjectPtr<UPensel> P;
	UPROPERTY(Transient) TObjectPtr<ULyd> Lyd;
};

UCLASS()
class ASkogModus : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASkogModus();
};
