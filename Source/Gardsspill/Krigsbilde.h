// Et angrep på kartet, slik det ser ut: angripere med fakkel og våpen, folk som bærer bort tyvegods, de som slåss, slukker, hjelper og flykter, og de sårede.
// Leser gard::herjing::Slag og endrer det aldri. Kroppene er de vanlige folkene, og alt de holder, legges oppå. Ingenting lagres.
// Nøkternt: ikke noe blod. Barn og gamle vises aldri såret eller truffet, de er bare borte. Husene tegnes av Husbilde, med Brann() og bBrutt.
#pragma once

#include "CoreMinimal.h"
#include "Kjerne/Herjing.h"

class UPensel;

struct FKrigsbilde
{
	struct FNaa // det tegningen trenger å vite om dette bildet
	{
		UPensel* P = nullptr; const gard::herjing::Slag* Slag = nullptr;
		FIntPoint Hjorne = FIntPoint(0, 0);  // ruten på skjermens kart der rute 0, 0 i slaget er
		double Tid = 0.0, Dt = 0.0;          // Dt følger farten på spillet, og er 0 når det står stille
		bool bUte = false;                   // bygda angriper en by: da er det de som bor der, som er fienden på bildet
		bool bVinter = false, bGrovt = false; // bGrovt: kameraet er langt unna, så småtingene sløyfes
		FLinearColor Deres = FLinearColor(0.88f, 0.25f, 0.2f), Vaar = FLinearColor(0.35f, 0.56f, 0.88f); // på skjold og fane, folkelag::Merke for de som angriper
		TFunction<FLinearColor(double, double)> Lys;                  // ASkog::Lys
		TFunction<FString(const gard::herjing::Kar&)> Figur;          // navnet på figuren uten «f_» og endelse, som FVis::Figur. Skjoldet tegnes her, så kle dem uten skjold på ryggen
		TFunction<const TCHAR*(const gard::herjing::Kar&)> Vapen;     // et bilde fra r_, eller nullptr for å la tegningen velge. Kan utelates
	};
	struct FLampe { FVector2D Sted; double Styrke; }; // lys fra ild, til ASkog::Lys

	void Steg(const FNaa& N);                         // én gang hvert bilde, før hendelsene tømmes
	void Samle(TFunctionRef<void(double Y, int32 Nr)> Legg) const;
	void Tegn(const FNaa& N, int32 Nr);
	void Over(const FNaa& N) const;                   // merker over hodet og støv, etter at alt som står, er tegnet
	void Omriss(const FNaa& N, TFunctionRef<bool(FVector2D)> Bak) const; // de som er bak et hus: rødt for fienden og kremgult for våre
	static bool Tett(const TArray<FVector2D>& Andre, FVector2D Sted) { return Andre.ContainsByPredicate([Sted](const FVector2D& Q) { return FMath::Abs(Q.X - Sted.X) < 20.0 && FMath::Abs(Q.Y - Sted.Y) < 26.0; }); } // ville omrisset ligget oppå et annet?
	void Lamper(TArray<FLampe>& Ut) const;
	void Nullstill() { Folk.Reset(); Hauger.Reset(); Stov.Reset(); Ild.Reset(); Sistetikk = -1; }
	static int32 Brann(const gard::herjing::Hus& H);  // 0 til 3, til FHusbilde::FNaa

private:
	struct FVis { int32 Nr = 0; FVector2D Sted = FVector2D::ZeroVector; double Hopp = 0.0, Hogg = -9.0, Rist = -9.0, Falt = 0.0; int32 Vent = 0, Liv = 100; bool bSpeil = false, bGaar = false, bSett = false, bFane = false; gard::herjing::Stand Stand = gard::herjing::Stand::Oppe; };
	struct FStov { FVector2D Sted; double Fra; int32 Slag; }; // 0 støv, 1 gnister, 2 damp
	void Person(const FNaa& N, const FVis& V, const gard::herjing::Kar& K);
	void Liggende(const FNaa& N, const FVis& V, const gard::herjing::Kar& K, const FLinearColor& L);
	const TCHAR* Vapenet(const FNaa& N, const FVis& V, const gard::herjing::Kar& K, bool& bSkjold) const;
	static bool Skjult(const gard::herjing::Kar& K);
	static int32 Hornblaaser(const gard::herjing::Slag& S); // den som varsler bygda de første sekundene, eller -1

	TMap<int32, FVis> Folk;
	TArray<FVector2D> Hauger; TArray<int32> Haugstr; TArray<FStov> Stov; TArray<FLampe> Ild; int32 Sistetikk = -1; bool bIld = false;
};
