#pragma once
// Hvordan byen ser ut på trinnet den har nådd: leir, landsby, by eller storby. Reglene står i Kjerne/Bytrinn, og bildene i Plassbilde og Husbilde.
// Når byen når et nytt trinn, skifter plassen rundt bålet med en gang, og husene ett og ett de neste dagene. Det huskes bare her, så etter lasting er alle ferdige.

#include "CoreMinimal.h"
#include "Plassbilde.h"
#include "Kjerne/Bygd.h"


class FBytrinnbilde
{
public:
	/** Kalles hvert bilde. Vann sier om en rute er vann, og Slitt hvor mye folk går der, fra 0 til 255. */
	void Stell(const gard::Bygd& G, double Tid, TFunctionRef<bool(int32, int32)> Vann, TFunctionRef<int32(int32, int32)> Slitt);
	void Nullstill() { *this = FBytrinnbilde(); }
	/** Trinnet et hus er stelt for, til FHusbilde::FNaa. Et hus i en leir som spilleren har valgt utseendet på, er som før trinnene fantes (-1). */
	int32 Huset(const gard::Bygd& G, int32 Id) const;
	/** Bålet som står midt på plassen, eller -1. */
	int32 Baalet() const { return Baal; }
	int32 Trinn() const { return Naa; }
	FVector2D Midt() const { return Sted; }
	/** Er det lagt stein eller jord som plass rundt bålet? I en leir er det bare tråkket, og ved vann er det ikke plass. */
	bool HarBunn() const { return bBunn; }
	bool Dekker(FVector2D S) const { return bBunn && FPlassbilde::Dekker(Sted, S, Naa); }
	/** Tingene det er plass til. De stenger ikke for noen, så de står bare der ingenting annet står, og der folk sjelden går. */
	const TArray<const FPlassbilde::FTing*>& Tingene() const { return Staar; }
	/** Bodene på markedsdagen, og hvor synlige de er fra 0 til 1. Tingene på plassen viker for dem. */
	const TArray<gard::Bygd::Utsalg>& Boder() const { return Marked; }
	float Oppe() const { return Synlig; }
	/** Foten til bordet i en bod. Seilet står bak den som selger. */
	static FVector2D Bordet(const gard::Bygd::Utsalg& U) { return FVector2D(U.x + 0.5, U.y + 0.86) * 32.0; }
	static FVector2D Seilet(const gard::Bygd::Utsalg& U) { return Bordet(U) - FVector2D(0.0, 42.0); }
	static void TegnSeil(UPensel& P, const gard::Bygd::Utsalg& U, const FStil& Stil);
	static void TegnBord(UPensel& P, const gard::Bygd::Utsalg& U, const FStil& Stil);

private:
	int32 Naa = -1, Baal = -1, Skiftet = -1000, Antall = -1, Dag = -1; bool bBunn = false; double Neste = 0.0; FVector2D Sted = FVector2D::ZeroVector; TArray<const FPlassbilde::FTing*> Staar; TArray<gard::Bygd::Utsalg> Marked; float Synlig = 0.0f;
};
