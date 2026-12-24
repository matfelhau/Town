// Livet i naturen: småfugler, sommerfugler, fisk, ender, frosker, rev og pinnsvin, løv, fotspor, snømenn og nordlys.
// Bare pynt. Det leser reglene, men endrer dem aldri, og ingenting lagres: hvor dyrene er, regnes ut fra stedet og Tid.
#pragma once

#include "CoreMinimal.h"
#include "Lyd.h"
#include "Pensel.h"
#include "Kjerne/Bygd.h"

struct FNatur
{
	struct FNoen { int32 Id; FVector2D Sted; bool bBarn = false; }; // en person, eller et hus med føttene midt foran. bBarn: det bor barn i huset
	struct FSyn // det naturen får vite om bygda i dette bildet
	{
		FVector2D Midt, Halv; // utsnittet av verden
		double Tid, Klokke, Sno; int32 Dag; gard::Aarstid Aarstid;
		const TArray<FNoen>& Folk; const TArray<FNoen>& Hus;
		TFunctionRef<uint8(int32, int32)> Land;          // se FLand
		TFunctionRef<FVector2D(int32, int32)> Strom;     // hvilken vei elven renner, eller 0
		TFunctionRef<bool(int32, int32)> Ser;            // ser noen ruten akkurat nå?
		TFunctionRef<bool(int32, int32)> Ledig;          // kan noen gå der?
		TFunctionRef<bool(int32, int32)> Tre;            // står det et tre der?
		TFunctionRef<FLinearColor(double, double)> Lys;
	};
	struct FStykke { FVector2D Sted; double Y; const FFigur* Figur; FStil Stil; }; // Y: hvor langt fram det står, for sorteringen
	struct FLaat { int32 Id; ELyd Lyd; FVector2D Sted; }; // Sted er i verden. Id er 0 for det som høres én gang, akkurat nå. De andre er dyr som er der, og ULyd::Dyr bestemmer når de sier noe
	TArray<FLaat> Laater;
	TArray<FStykke> Flatt, Staar, Luft; // på bakken og vannet, sortert mellom trær og folk, og over alt annet

	void Steg(const UPensel& P, const FSyn& S);
	static void Tegn(UPensel& P, const FStykke& F) { P.Figur(*F.Figur, F.Sted, F.Stil); }
	static void Tegn(UPensel& P, const TArray<FStykke>& Alle) { for (const FStykke& F : Alle) Tegn(P, F); }

private:
	struct FSpor { FVector2D Sted; double Vinkel, Fra; };
	static constexpr int32 SPOR = 220, MEST = 90; // så mange fotspor huskes, og så mange dyr og blad vises på en gang
	TArray<FFigur> Bilder; TMap<int32, double> Skremt; TMap<int32, FVector2D> Sist; TArray<FSpor> Spor; int32 Neste = 0; double Lov = -1.0, Forrige = 0.0; // Lov: hvor mye løv som har falt
};
