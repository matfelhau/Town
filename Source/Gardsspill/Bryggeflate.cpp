#include "Bryggeflate.h"
#include "Bryggebilde.h"
#include "Kjerne/Bygd.h"

using namespace gard;

namespace brygga
{
constexpr double RUTA = 32.0;
constexpr int32 LANG = 2;                    // gangen ut fra land, før hodet på tre ruter
constexpr double SEKUNDER = 0.9, SEILER = 7.0; // så lenge det tar å gå ut, og for båten å legge til
constexpr double UTE = 2.6;                  // ruter fra land til der de står
const double PLASSER[] = {-0.1, 0.72, -0.85}; // hvor på hodet de står, i ruter fra midten. Den første tar den beste plassen
constexpr double HALV = 2.8;                 // halve båten, og plassen den trenger ved kaia
FIntPoint Veien(int32 Side) { return Side == Bygd::NORD ? FIntPoint(0, 1) : Side == Bygd::VEST ? FIntPoint(1, 0) : Side == Bygd::OST ? FIntPoint(-1, 0) : FIntPoint(0, -1); }
bool Fisker(const Folk& F) { return F.plan.gjor == Gjor::Arbeid && F.plan.jobb == Jobb::Fiske && F.plan.begynt && F.plan.maal >= 0 && !F.steg; }
FBryggebilde::FBaat Skipet(FVector2D Sted, double Vei, bool bSeiler, double Tid) { FBryggebilde::FBaat B; B.Sted = Sted; B.Vei = Vei; B.Fart = bSeiler ? 1.4 : 0.0; B.Tid = Tid; return B; }
}
using namespace brygga;

FBryggeflate::FEn FBryggeflate::Lag(const Ting& T)
{
	FEn B; B.Id = T.id; const auto [X, Y] = Bygd::Bryggefot(T); B.Fot = FIntPoint(X, Y); B.Vei = Veien(T.mengde); const FIntPoint S = Side(B);
	for (int32 I = 1; I <= LANG; ++I) B.Ruter.Add(B.Fot + B.Vei * I); for (int32 I = -1; I <= 1; ++I) B.Ruter.Add(B.Fot + B.Vei * (LANG + 1) + S * I);
	return B;
}
FVector2D FBryggeflate::Ytterst(const FEn& B) { return (FVector2D(B.Fot + B.Vei * (LANG + 1)) + FVector2D(0.5, 0.5)) * RUTA; }

void FBryggeflate::Stell(const Bygd& G, double Dt)
{
	Alle.Reset(); Planker.Reset(); for (const int Id : G.Alle(Slag::Brygge)) { Alle.Add(Lag(G.ting.at(Id))); Alle.Last().bFerdig = true; }
	for (const int Id : G.Alle(Slag::Tomt)) if (const Ting& T = G.ting.at(Id); T.blir == Slag::Brygge) { FEn B = Lag(T); const double Alt = FMath::Max(1, Bygd::Arbeid(Slag::Brygge)); B.Ruter.SetNum(FMath::Clamp(FMath::FloorToInt32(5.0 * (1.0 - T.arbeid / Alt)), 0, 4)); Alle.Add(MoveTemp(B)); } // én rute om gangen, fra land og ut
	for (const FEn& B : Alle) for (const FIntPoint& Q : B.Ruter) Planker.Add(Q);
	// de som fisker, går ut til hver sin plass, og inn igjen når de er ferdige
	TSet<int32> Her; for (const Folk& F : G.folk) if (Finnes() && Fisker(F) && G.ting.count(F.plan.maal) && G.ting.at(F.plan.maal).slag == Slag::Brygge)
	{
		Her.Add(F.id); if (FGang* Q = Ute.Find(F.id); Q && Q->Id == F.plan.maal) continue;
		int32 Best = -1; for (int32 I = 0; I < UE_ARRAY_COUNT(PLASSER) && Best < 0; ++I) { bool bTatt = false; for (const auto& Q : Ute) bTatt |= Q.Value.Id == F.plan.maal && Q.Value.Plass == I; if (!bTatt) Best = I; }
		FGang Ny; Ny.Id = F.plan.maal; Ny.Plass = FMath::Max(0, Best); Ny.Myk = bSett ? 0.0 : 1.0; Ute.Add(F.id, Ny);
	}
	for (auto I = Ute.CreateIterator(); I; ++I) { const bool bUt = Her.Contains(I->Key); I->Value.Myk = FMath::Clamp(I->Value.Myk + (bUt ? 1.0 : -1.0) * Dt / SEKUNDER, 0.0, 1.0); if (!bUt && I->Value.Myk <= 0.0) I.RemoveCurrent(); }
	// båten: legger til når den kommer, og seiler ut igjen når den er borte fra reglene
	bool bKaien = false; for (const FEn& B : Alle) bKaien |= B.Id == Kai && B.bFerdig; const bool bInne = G.baat.dager > 0 && !G.Alle(Slag::Brygge).empty();
	if (bInne && !bKaien) { Fortoy(G); Inne = bSett ? 0.0 : 1.0; }
	if (Kai) { Inne = FMath::Clamp(Inne + (bInne ? 1.0 : -1.0) * Dt / SEILER, 0.0, 1.0); if (!bInne && Inne <= 0.0) Kai = 0; }
	bSett = true;
}

// Ved siden av hodet på brygga, der det er mest vann, så den ikke skjuler dem som fisker. Den kommer fra den kanten der det er åpent lengst
void FBryggeflate::Fortoy(const Bygd& G)
{
	const FEn* B = nullptr; for (const FEn& Q : Alle) if (Q.bFerdig) { B = &Q; break; } if (!B) return; Kai = B->Id;
	const auto Vaatt = [&](FVector2D V) { const int32 X = FMath::FloorToInt32(V.X), Y = FMath::FloorToInt32(V.Y); return G.Vann(X, Y) && !G.Vad(X, Y) && !Paa(X, Y) && !G.Veien(X, Y); };
	const FVector2D Hode = Ytterst(*B) / RUTA; const double Bort = (B->Vei.Y ? 1.5 : 0.5) + HALV; TArray<FVector2D> Kan; if (B->Vei.Y) Kan = {Hode + FVector2D(Bort, 0.3), Hode + FVector2D(-Bort, 0.3), Hode + FVector2D(0, B->Vei.Y * 2.0)}; else Kan = {Hode + FVector2D(B->Vei.X * Bort, 0.4), Hode + FVector2D(0, 3.0), Hode + FVector2D(0, -2.4)};
	int32 Mest = -1; for (const FVector2D& V : Kan)
	{
		int32 N = 0; for (int32 I = -2; I <= 2; ++I) for (int32 J = -1; J <= 0; ++J) N += Vaatt(V + FVector2D(I, J)); if (N <= Mest) continue; Mest = N; Baatplass = V * RUTA; int32 Aapent[2] = {};
		for (int32 D = 0; D < 2; ++D) for (int32 I = 3; I < 13 && Vaatt(V + FVector2D(D ? -I : I, 0)); ++I) ++Aapent[D];
		Fra = Aapent[1] > Aapent[0] ? -1 : 1; Lang = Aapent[Fra < 0] * RUTA;
	}
}

FVector2D FBryggeflate::Utpaa(const Folk& F) const
{
	const FGang* Q = Ute.Find(F.id); if (!Q) return FVector2D::ZeroVector;
	for (const FEn& B : Alle) if (B.Id == Q->Id) return FVector2D(B.Vei) * (UTE * Q->Myk) + FVector2D(Side(B)) * (PLASSER[Q->Plass] * FMath::Clamp(Q->Myk * 2.5 - 1.5, 0.0, 1.0)); // rett ut først, og så til siden
	return FVector2D::ZeroVector;
}

TArray<FBryggeflate::FTing> FBryggeflate::Tingene() const
{
	TArray<FTing> Ut; for (const FEn& B : Alle) if (B.bFerdig) { const FVector2D Y = Ytterst(B), S(Side(B)); Ut.Add({Y + S * 40.0 + FVector2D(B.Vei.X * 6.0, 10.0), TEXT("brygge_lykt")}); if (B.Vei.Y) Ut.Add({Y - S * 32.0 + FVector2D(-4.0, -4.0), TEXT("fiskekasse")}); } // på en brygge mot øst eller vest ville kassen stått foran folk
	return Ut;
}
TArray<FVector2D> FBryggeflate::Lykter() const { TArray<FVector2D> Ut; for (const FTing& T : Tingene()) if (FCString::Strcmp(T.Navn, TEXT("brygge_lykt")) == 0) Ut.Add(T.Fot - FVector2D(0, 24)); return Ut; }

void FBryggeflate::TegnDekk(UPensel& P, bool bVinter, TFunctionRef<FLinearColor(double, double)> Lys) const
{
	for (const FEn& B : Alle)
	{
		const auto Er = [&](int32 X, int32 Y) { return Paa(X, Y) || FIntPoint(X, Y) == B.Fot; };
		for (int32 Gang = 0; Gang < 2; ++Gang) for (int32 I = 0; I < B.Ruter.Num(); ++I)
		{
			const FIntPoint Q = B.Ruter[I]; const bool bStaaende = (I >= LANG) == (B.Vei.Y != 0); FStil S; S.Tone = Lys((Q.X + 0.5) * RUTA, (Q.Y + 0.5) * RUTA);
			if (!Gang) FBryggebilde::Dekk(P, Q.X, Q.Y, bStaaende, bVinter, S); else FBryggebilde::Kant(P, Q.X, Q.Y, FBryggebilde::Maske(Q.X, Q.Y, Er), bStaaende, bVinter, S);
		}
	}
}

void FBryggeflate::TegnOmriss(UPensel& P, int32 X, int32 Y, int32 Side1, const FStil& Stil)
{
	Ting T; T.x = X; T.y = Y; T.mengde = Side1 ? Side1 : static_cast<int32>(Bygd::NORD); const FEn B = Lag(T); const auto Er = [&](int32 A, int32 C) { return B.Ruter.Contains(FIntPoint(A, C)) || FIntPoint(A, C) == B.Fot; };
	for (int32 Gang = 0; Gang < 2; ++Gang) for (int32 I = 0; I < B.Ruter.Num(); ++I) { const FIntPoint Q = B.Ruter[I]; const bool bStaaende = (I >= LANG) == (B.Vei.Y != 0); if (!Gang) FBryggebilde::Dekk(P, Q.X, Q.Y, bStaaende, false, Stil); else FBryggebilde::Kant(P, Q.X, Q.Y, FBryggebilde::Maske(Q.X, Q.Y, Er), bStaaende, false, Stil); }
}

void FBryggeflate::TegnIkon(UPensel& P, FVector2D Midt, double Skala)
{
	FStil S; S.Skala = FVector2D(Skala, Skala); const auto Ved = [&](const TCHAR* Navn, double X, double Y) { P.Figur(Navn, Midt + FVector2D(X, Y) * Skala, S); };
	Ved(TEXT("brygge_l0"), 0, -32); Ved(TEXT("brygge_l1"), 0, 0); Ved(TEXT("brygge_vest"), 0, -32); Ved(TEXT("brygge_ost"), 0, -32);
	const TCHAR* const Hode[] = {TEXT("brygge_s0"), TEXT("brygge_s1"), TEXT("brygge_s2")}; for (int32 I = 0; I < 3; ++I) Ved(Hode[I], (I - 1) * 32.0, 0); for (int32 I = 0; I < 3; ++I) Ved(TEXT("brygge_sor"), (I - 1) * 32.0, 0); Ved(TEXT("brygge_vest"), -32, 0); Ved(TEXT("brygge_ost"), 32, 0); Ved(TEXT("brygge_lykt"), 36, 10); Ved(TEXT("fiskekasse"), -30, 4);
}

// ------------------------------------------------ handelsbåten
FVector2D FBryggeflate::Baatsted() const { const double Igjen = (1.0 - Inne) * (1.0 - Inne); return Baatplass + FVector2D(Fra * Lang * Igjen, 0.0); }
void FBryggeflate::TegnKjolvann(UPensel& P, double Tid) const { if (Kai && Inne > 0.15) FBryggebilde::Kjolvann(P, Skipet(Baatsted(), Fra > 0 ? 180.0 : 0.0, Seiler(), Tid), true); }
void FBryggeflate::TegnBaat(UPensel& P, double Tid, const FLinearColor& Lys) const
{
	if (!Kai) return; const FBryggebilde::FBaat B = Skipet(Baatsted(), Fra > 0 ? 180.0 : 0.0, Seiler(), Tid); FStil S; S.Tone = Lys; S.Tone.A *= static_cast<float>(FMath::Clamp(Inne * 6.0, 0.0, 1.0)); // kommer til syne ytterst, som ut av disen
	FBryggebilde::HandelBak(P, B, S); FBryggebilde::HandelFrem(P, B, S);
}
