// Folk som settes sammen av løse deler, og plassene deres nederst på bildearket. Selve sammensettingen står i Kjerne/Drakt.cpp
#include "Pensel.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace gard;

namespace
{
constexpr int32 PLASSB = 56, PLASSH = 80, PLASSRADER = 10, NYE = 6; // én plass har rom for den bredeste figuren med omriss, og luft rundt. 730 plasser holder til 200 folk som går, arbeider og prater. Aldri flere enn NYE i ett bilde når det finnes noe annet å vise
const FIntPoint FOT(28, 73); // der føttene står i plassen
}

std::shared_ptr<const katalog::Katalog> UPensel::LesFolk()
{
	TArray<uint8> Raa, Data; const FString Mappe = FPaths::ProjectContentDir() / TEXT("Bilder"); const auto Deler = std::make_shared<katalog::Katalog>();
	const bool bLest = FFileHelper::LoadFileToArray(Raa, *(Mappe / TEXT("folk.txt"))) && FFileHelper::LoadFileToArray(Data, *(Mappe / TEXT("deler.bin")));
	if (!bLest || !Deler->Les(std::string(reinterpret_cast<const char*>(Raa.GetData()), static_cast<size_t>(Raa.Num()))) || !Lager.Les(Data.GetData(), static_cast<size_t>(Data.Num())))
	{
		UE_LOG(LogTemp, Error, TEXT("MANGLER BILDE folk.txt eller deler.bin")); return nullptr;
	}
	const int32 Kolonner = FMath::FloorToInt(Arkmaal.X / PLASSB); Klipp.SetNum(Kolonner * PLASSRADER); return Deler;
}

FString UPensel::Person(const drakt::Drakt& Drakt)
{
	const FString Nokkel = UTF8_TO_TCHAR(Drakt.Nokkel().c_str()); const int32* Nr = Draktnr.Find(Nokkel);
	const int32 N = Nr ? *Nr : Drakter.Add(Drakt); if (!Nr) Draktnr.Add(Nokkel, N);
	return FString::Printf(TEXT("@%d%s"), N, Drakt.kropp == 'c' ? TEXT("c") : TEXT(""));
}

const FFigur* UPensel::SettSammen(const FString& Navn) const
{
	if (!Navn.StartsWith(TEXT("f_@")) || Klipp.IsEmpty()) return nullptr;
	if (const int32* I = Klippnr.Find(Navn)) { Klipp[*I].Vist = Runde; return &Klipp[*I].Figur; }
	const int32 Nr = FCString::Atoi(*Navn.Mid(3)); if (Nr < 0 || Nr >= Drakter.Num()) return nullptr;
	int32 Plass = 0; for (int32 I = 1; I < Klipp.Num(); ++I) if (Klipp[I].Vist < Klipp[Plass].Vist) Plass = I;
	const bool bOmriss = Navn.EndsWith(TEXT("_k"));
	if (Nye >= NYE || Klipp[Plass].Vist == Runde) // da står personen rolig ett bilde til, så ingen bilder tar lang tid å tegne
	{
		int32 Strek = 0; const FString Rolig = Navn.Mid(3).FindChar('_', Strek) ? Navn.Left(3 + Strek) + (bOmriss ? TEXT("_k") : TEXT("")) : Navn;
		if (const int32* I = Klippnr.Find(Rolig)) { Klipp[*I].Vist = Runde; return &Klipp[*I].Figur; }
		if (Klipp[Plass].Vist == Runde) return nullptr; // alt er i bruk i dette bildet
	}
	++Nye;

	const drakt::Drakt& D = Drakter[Nr]; const bool bBarn = D.kropp == 'c'; int32 Slutt = 0; FString Endelse; if (Navn.Mid(3).FindChar('_', Slutt)) Endelse = Navn.Mid(3 + Slutt); if (bOmriss) Endelse = Endelse.LeftChop(2);
	drakt::Bilde B = Lager.Tegn(D, drakt::FraEndelse(TCHAR_TO_UTF8(*Endelse))); if (bOmriss) B = Lager.Omriss(B);
	TArray<FColor> Ut; Ut.Init(FColor(0, 0, 0, 0), PLASSB * PLASSH);
	for (int32 Y = 0; Y < B.h; ++Y) for (int32 X = 0; X < B.b; ++X)
	{
		const int32 I = X + FOT.X - B.fotx, J = Y + FOT.Y - B.foty; const uint8* P = &B.rgba[static_cast<size_t>((Y * B.b + X) * 4)];
		if (P[3] && I >= 0 && J >= 0 && I < PLASSB && J < PLASSH) Ut[J * PLASSB + I] = FColor(P[0], P[1], P[2], 255);
	}
	// gjennomsiktige piksler låner farge av naboen, som på resten av arket
	const TArray<FColor> For = Ut; for (int32 J = 1; J < PLASSH - 1; ++J) for (int32 I = 1; I < PLASSB - 1; ++I) if (!For[J * PLASSB + I].A) for (const int32 N : {-1, 1, -PLASSB, PLASSB}) if (const FColor& Q = For[J * PLASSB + I + N]; Q.A) { Ut[J * PLASSB + I] = FColor(Q.R, Q.G, Q.B, 0); break; }

	const int32 Kolonner = Klipp.Num() / PLASSRADER; const FIntPoint H(Plass % Kolonner * PLASSB, Arkbunn + Plass / Kolonner * PLASSH); LastOpp(H, FIntPoint(PLASSB, PLASSH), Ut);
	// samme høyde og fot som de ferdige bildene, for portrettene klipper etter dem. Omrisset er én piksel større på hver kant
	const int32 Mer = drakt::Lengde(D), Fot = (bBarn ? 58 : 71) + Mer, Kant = bOmriss ? 1 : 0; FKlipp& K = Klipp[Plass]; if (K.Vist >= 0) Klippnr.Remove(K.Navn);
	K = {Navn, {FVector2f(H.X, H.Y + FOT.Y - Fot - Kant), FVector2f(PLASSB, (bBarn ? 60 : 76) + Mer + 2 * Kant), FVector2f(FOT.X, Fot + Kant)}, Runde}; Klippnr.Add(Navn, Plass);
	return &K.Figur;
}
