// Selvtesten ser på skjermen: feiler hvis trær, knapper, bakke eller vann ikke blir tegnet, selv om reglene er i orden. Ligger i den vanlige selvtesten, se Selvtest.cpp
#include "Spill.h"
#include "Tegnehjelp.h"
#include "Meny.h"

#include "Framework/Application/SlateApplication.h"

using namespace gard;
using namespace tegning;

namespace
{
struct FSkjermbilde { TArray<FColor> F; int32 B = 0, H = 0; };

FSkjermbilde Fotografer(const TSharedPtr<SWidget>& Lerret)
{
	FSkjermbilde U; FIntVector M(0, 0, 0); if (!Lerret || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().TakeScreenshot(Lerret.ToSharedRef(), U.F, M) || U.F.Num() < M.X * M.Y) return FSkjermbilde();
	U.B = M.X; U.H = M.Y; return U;
}

// kaller Gjor for hver piksel i boksen, og svarer hvor mange det var
int32 Hver(const FSkjermbilde& A, FVector2D Fra, FVector2D Str, TFunctionRef<void(int32)> Gjor)
{
	int32 N = 0; for (int32 Y = FMath::Max(0, FMath::FloorToInt(Fra.Y)); Y < FMath::Min<double>(A.H, Fra.Y + Str.Y); ++Y) for (int32 X = FMath::Max(0, FMath::FloorToInt(Fra.X)); X < FMath::Min<double>(A.B, Fra.X + Str.X); ++X) { Gjor(Y * A.B + X); ++N; } return N;
}

// hvor stor del av boksen som er tydelig ulik i de to bildene. Skogbunnen blir litt lysere når et tre er borte, og det skal ikke telle
double Ulikt(const FSkjermbilde& A, const FSkjermbilde& C, FVector2D Fra, FVector2D Str)
{
	if (!A.B || A.B != C.B || A.H != C.H) return 0.0;
	int32 Ulike = 0; const int32 N = Hver(A, Fra, Str, [&](int32 I) { const FColor &P = A.F[I], &Q = C.F[I]; Ulike += FMath::Abs(P.R - Q.R) + FMath::Abs(P.G - Q.G) + FMath::Abs(P.B - Q.B) > 60; }); const double D = N ? static_cast<double>(Ulike) / N : 0.0; UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL syn: %.2f av boksen er ulik"), D); return D;
}

// et bilde som mangler, er én flate farge. Farge: hvor mye blått det er mer enn rødt i snitt
int32 Farger(const FSkjermbilde& A, FVector2D Fra, FVector2D Str, double& Blaa)
{
	TSet<uint32> Sett; int64 Sum = 0; const int32 N = Hver(A, Fra, Str, [&](int32 I) { const FColor& P = A.F[I]; Sett.Add(P.R << 16 | P.G << 8 | P.B); Sum += P.B - P.R; }); Blaa = N ? static_cast<double>(Sum) / N : 0.0; UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL syn: %d farger, %.0f mer blått enn rødt"), Sett.Num(), Blaa); return Sett.Num();
}
}

void ASkog::LagSyntest()
{
	struct FMinne { FSkjermbilde Alt, Verden; std::string Bygda; FVector2D Vannet = FVector2D(0, 0); FIntPoint Tre = FIntPoint(0, 0); int32 Fart = 1; }; TSharedRef<FMinne> H = MakeShared<FMinne>();
	const auto Foto = [this] { Meny->bFoto = true; FSkjermbilde U = Fotografer(Lerret); Meny->bFoto = false; return U; };
	const auto Fra = [this](FVector2D Fot, FVector2D Str) { return (Fot * R - Kamera) * Zoom + Vindu * 0.5 - FVector2D(Str.X * 0.5, Str.Y) * R * Zoom; }; // hjørnet på en boks som står på foten, i piksler. Målene er i ruter
	const FVector2D Trestr(1.2, 2.0), Flekk(2.0, 2.0);
	Steg.Add([=, this] { H->Fart = Fart; Fart = 0; Zoommal = UTSIKT; Kameramal = Hjem(); Mus = FVector2D(Vindu.X * 0.5, 4); return Stegtid > 1.5; });
	// det samme utsnittet med og uten knapper, og så uten det nærmeste treet. Det som skal synes, må gjøre bildene ulike
	Steg.Add([=, this]
	{
		H->Alt = Fotografer(Lerret); H->Verden = Foto(); const FBoks K = Byggknapp(); const double S = Flateskala(); Sjekk(TEXT("knappene synes på skjermen"), Ulikt(H->Alt, H->Verden, K.Sted * S, K.Str * S) > 0.15);
		double D = 1e9; for (const auto& [Id, T] : Bygd.ting) if (T.slag == Slag::Tre) if (const double A = FVector2D::Distance(FVector2D(T.x, T.y), FVector2D(Rute(Hjem())))) if (A < D) { D = A; H->Tre = FIntPoint(T.x, T.y); }
		H->Bygda = Bygd.Lagre(); std::erase_if(Bygd.ting, [&](const auto& Q) { return Q.second.slag == Slag::Tre && Q.second.x == H->Tre.X && Q.second.y == H->Tre.Y; }); Sjekk(TEXT("bygda uten treet lastes"), Bygd.Last(Bygd.Lagre())); return true;
	});
	Steg.Add([this] { return Stegtid > 0.5; });
	Steg.Add([=, this]
	{
		const FSkjermbilde Uten = Foto(); Sjekk(TEXT("trærne synes på skjermen"), Ulikt(H->Verden, Uten, Fra(FVector2D(H->Tre.X + 0.5, H->Tre.Y + 0.7), Trestr), Trestr * R * Zoom) > 0.25);
		double Blaa; Sjekk(TEXT("bakken synes på skjermen"), Farger(Uten, Fra(FVector2D(H->Tre.X + 0.5, H->Tre.Y + 1.0), Flekk), Flekk * R * Zoom, Blaa) >= 8); Sjekk(TEXT("bygda med treet lastes igjen"), Bygd.Last(H->Bygda));
		// nærmeste sted med vann på alle kanter
		const FIntPoint C = Rute(Hjem()); double D = 1e9; for (int32 Y = C.Y - 60; Y < C.Y + 60; ++Y) for (int32 X = C.X - 60; X < C.X + 60; ++X) { bool bVann = true; for (int32 I = -1; I < 2; ++I) for (int32 J = -1; J < 2; ++J) bVann &= Bygd.Vann(X + I, Y + J); if (const double A = FVector2D::Distance(FVector2D(X, Y), FVector2D(C)); bVann && A < D) { D = A; H->Vannet = FVector2D(X + 0.5, Y + 0.5); } }
		Sjekk(TEXT("det er vann i nærheten"), D < 1e8); Kameramal = H->Vannet * R; return true;
	});
	Steg.Add([this] { return Stegtid > 1.5; });
	Steg.Add([=, this]
	{
		double Blaa; const int32 N = Farger(Foto(), Fra(H->Vannet + FVector2D(0, 1), Flekk), Flekk * R * Zoom, Blaa); Sjekk(TEXT("vannet synes på skjermen"), N >= 8 && Blaa > 15);
		Fart = H->Fart; Kameramal = Hjem(); return true;
	});
	Steg.Add([this] { return Stegtid > 1.0; });
}
