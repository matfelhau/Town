#pragma once
// Bryggene på kartet: plankene, folkene som går ut på dem, og handelsbåten som legger til. Reglene står i Kjerne/Brygge.cpp, og ingenting her lagres.
// I reglene står fiskerne på land der brygga begynner. Her går de ut til hver sin plass ytterst. Bildene tegnes av Bryggebilde.*, og panelet av Bryggepanel.cpp

#include "CoreMinimal.h"

class UPensel;
struct FStil;
namespace gard { class Bygd; struct Folk; struct Ting; }

class FBryggeflate
{
public:
	/** Kalles hvert bilde. Dt er tiden i spillet, 0 når det står stille. */
	void Stell(const gard::Bygd& G, double Dt);
	void Nullstill() { *this = FBryggeflate(); }
	bool Finnes() const { return Alle.Num() > 0; }
	/** Er det planker i ruten? */
	bool Paa(int32 X, int32 Y) const { return Planker.Contains(FIntPoint(X, Y)); }
	/** Inntil brygga, eller på den. Tre ruter foran, for siv er høyt og skal ikke stå foran den som fisker. */
	bool Ved(int32 X, int32 Y) const { for (int32 J = -3; J <= 1; ++J) for (int32 I = -1; I <= 1; ++I) if (Paa(X + I, Y + J)) return true; return false; }
	/** Så langt ut på brygga personen skal tegnes, i ruter fra der reglene har hen. */
	FVector2D Utpaa(const gard::Folk& F) const;
	/** Dekket og kantene på alle bryggene, også de som bygges. Tegnes på vannet, før alt som sorteres. */
	void TegnDekk(UPensel& P, bool bVinter, TFunctionRef<FLinearColor(double, double)> Lys) const;
	/** Lyktene og kassene ytterst, med foten i verden. Sorteres sammen med folkene. */
	struct FTing { FVector2D Fot; const TCHAR* Navn; };
	TArray<FTing> Tingene() const;
	/** Der lyktene lyser. */
	TArray<FVector2D> Lykter() const;

	/** Handelsbåten, når den ligger her, kommer eller drar. Tegnes i to deler: vannet rundt den, og båten sortert etter foten. */
	bool Baat() const { return Kai != 0; }
	bool Seiler() const { return Kai && Inne < 1.0; }
	FVector2D Baatsted() const;
	void TegnKjolvann(UPensel& P, double Tid) const;
	void TegnBaat(UPensel& P, double Tid, const FLinearColor& Lys) const;

	/** Brygga der den ville kommet, eller som et lite bilde i byggemenyen. Side er gard::Bygd::Side, og 0 når den ikke kan stå der. */
	static void TegnOmriss(UPensel& P, int32 X, int32 Y, int32 Side, const FStil& Stil);
	static void TegnIkon(UPensel& P, FVector2D Midt, double Skala);

private:
	struct FEn { int32 Id = 0; FIntPoint Fot = FIntPoint(0, 0), Vei = FIntPoint(0, 1); bool bFerdig = false; TArray<FIntPoint> Ruter; /* gangen først, så hodet */ };
	struct FGang { int32 Id = 0, Plass = 0; double Myk = 0.0; };
	static FEn Lag(const gard::Ting& T); static FVector2D Ytterst(const FEn& B); static FIntPoint Side(const FEn& B) { return B.Vei.Y ? FIntPoint(1, 0) : FIntPoint(0, 1); }
	void Fortoy(const gard::Bygd& G); // finner hvor båten skal ligge
	TArray<FEn> Alle; TSet<FIntPoint> Planker; TMap<int32, FGang> Ute; // Ute: folk som er på en brygge
	int32 Kai = 0, Fra = 0; FVector2D Baatplass = FVector2D::ZeroVector; double Lang = 0.0, Inne = 0.0; // brygga båten ligger ved, siden den kommer fra, og hvor langt den seiler
	bool bSett = false; // det første bildet etter lasting: da ligger båten der den lå
};
