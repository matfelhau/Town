#include "Bakke.h"

#include "Async/ParallelFor.h"
#include "Sendbilde.h"
#include "Hash/CityHash.h"
#include "ImageCore.h"
#include "ImageUtils.h"

namespace
{
constexpr int32 SIDEN = FBakke::PIKSLER, RUTE = SIDEN / FBakke::RUTER; // piksler i en bit og i en rute
constexpr int32 VANNART = FBakke::ARTER - 1, KILDER = 13, SALT = 14; // Biom::Kilder og Biom::Salt, der vannet har egne farger

double Rutetall(int32 X, int32 Y, uint32 Fro) { uint32 H = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + Fro * 2246822519u; H = (H ^ (H >> 13)) * 1274126177u; return ((H ^ (H >> 16)) & 0xffffff) / 16777216.0; }
double Mykstoy(double X, double Y, uint32 Fro)
{
	const int32 A = FMath::FloorToInt32(X), B = FMath::FloorToInt32(Y); const double U = X - A, V = Y - B, I = U * U * (3 - 2 * U), J = V * V * (3 - 2 * V);
	return (Rutetall(A, B, Fro) * (1 - I) + Rutetall(A + 1, B, Fro) * I) * (1 - J) + (Rutetall(A, B + 1, Fro) * (1 - I) + Rutetall(A + 1, B + 1, Fro) * I) * J;
}
// X og Y er i ruter på hele kartet, så mønsteret går i ett fra bit til bit
double Fbm(double X, double Y, uint32 Fro, double Tett) { X *= Tett; Y *= Tett; return Mykstoy(X, Y, Fro) * 0.55 + Mykstoy(X * 2, Y * 2, Fro + 1) * 0.3 + Mykstoy(X * 4, Y * 4, Fro + 2) * 0.15; }
// bredden bølger litt, men bare der det er vann ved siden av land
double Bredde(double W, double X, double Y) { return W > 0.0 && W < 1.0 ? W + (Fbm(X, Y, 211, 1.3) - 0.5) * 0.42 : W; }
FColor Blandet(FColor A, FColor B, double T);
// hvor mye folk har tråkket i et punkt. Hver rute er en rund flekk, og flekkene flyter sammen, så tunet ikke får spisser der én rute stikker ut
double Traakk(const uint8* F, int32 Side, double A, double B)
{
	const int32 I = FMath::Clamp(static_cast<int32>(A), 1, Side - 2), J = FMath::Clamp(static_cast<int32>(B), 1, Side - 2); double Sum = 0.0;
	for (int32 N = -1; N <= 1; ++N) for (int32 M = -1; M <= 1; ++M) if (const uint8 Q = F[(J + N) * Side + I + M]) { const double X = A - I - M - 0.5, Y = B - J - N - 0.5, K = FMath::Max(0.0, 1.0 - (X * X + Y * Y) / 2.25), D = Q / 255.0 * K * K; Sum += D * D * D * D; }
	return FMath::Sqrt(FMath::Sqrt(Sum));
}
// hvor slitt det er i et punkt, med ujevn kant. Over 0.5 er det jord
double Slitasjen(double Mye, double X, double Y) { return Mye * 0.92 + (Fbm(X, Y, 277, 1.1) - 0.5) * 0.52; }
FColor Jorda(double X, double Y, int32 Px, int32 Py, double T, bool bSkygge, bool bVinter, FColor Rundt)
{
	static const FColor Jord[] = {FColor(0x5e, 0x40, 0x30), FColor(0x76, 0x52, 0x3a), FColor(0x8a, 0x62, 0x44), FColor(0x9c, 0x73, 0x50), FColor(0xb0, 0x88, 0x62)}, Sno[] = {FColor(0x9a, 0xb6, 0xd4), FColor(0xae, 0xc6, 0xe0), FColor(0xbc, 0xd2, 0xe8), FColor(0xca, 0xdd, 0xee), FColor(0xda, 0xe8, 0xf4)};
	// store, rolige felter, noen få korn, og en og annen liten stein
	const double Felt = Fbm(X, Y, 281, 0.9), Korn = Rutetall(Px, Py, 283); int32 Trinn = Felt > 0.6 ? 3 : Felt > 0.42 ? 2 : 1; if (Korn > 0.95) Trinn = FMath::Min(4, Trinn + 1); else if (Korn < 0.05) --Trinn; if (bSkygge) Trinn = 0;
	if (!bSkygge) { const int32 Sx = Px >> 1, Sy = Py >> 1; if (Rutetall(Sx, Sy, 285) > 0.992) Trinn = Py & 1 ? 0 : 4; }
	const FColor F = bVinter ? Sno[Trinn] : Jord[Trinn]; return Blandet(F, Rundt, T < 0.6 ? 0.28 : 0.12);
}
// isflakene om vinteren regnes ut fra plassen på hele kartet, så mønsteret aldri gjentas. 0 er vann, 1 er is, 2 er den lyse kanten øverst og 3 er den blå kanten nederst
int32 Isflak(double X, double Y)
{
	const double Mye = Mykstoy(X * 0.07, Y * 0.09, 260) * 0.7 + Mykstoy(X * 0.21, Y * 0.26, 261) * 0.3; if (Mye < 0.4) return 0; // noen steder driver isen sammen, andre steder er vannet åpent
	const double Bx = (Fbm(X, Y, 262, 0.9) - 0.5) * 0.9, By = (Fbm(X, Y, 265, 0.9) - 0.5) * 0.9;
	const auto Paa = [&](double U, double V)
	{
		U = U * 0.72 + Bx; V = V * 0.95 + By; const int32 I = FMath::FloorToInt32(U), J = FMath::FloorToInt32(V); double D1 = 9.0, D2 = 9.0; int32 Ci = 0, Cj = 0;
		for (int32 Q = J - 1; Q <= J + 1; ++Q) for (int32 P = I - 1; P <= I + 1; ++P) { const double Dx = P + 0.1 + Rutetall(P, Q, 51) * 0.8 - U, Dy = Q + 0.1 + Rutetall(P, Q, 52) * 0.8 - V, D = FMath::Sqrt(Dx * Dx + Dy * Dy); if (D < D1) { D2 = D1; D1 = D; Ci = P; Cj = Q; } else D2 = FMath::Min(D2, D); }
		return Rutetall(Ci, Cj, 53) < (Mye - 0.4) * 2.6 && D2 - D1 > 0.1 && D1 < 0.24 + 0.5 * Rutetall(Ci, Cj, 54);
	};
	if (!Paa(X, Y)) return 0; return !Paa(X, Y + 0.13) ? 3 : !Paa(X, Y - 0.07) ? 2 : 1;
}
FColor Blandet(FColor A, FColor B, double T) { const auto En = [T](uint8 P, uint8 Q) { return static_cast<uint8>(P + (Q - P) * T); }; return FColor(En(A.R, B.R), En(A.G, B.G), En(A.B, B.B)); }
}

bool FBakke::Start(const FString& Mappe)
{
	static const TCHAR* Navn[ARTER] = {TEXT("skog"), TEXT("eng"), TEXT("fjell"), TEXT("myr"), TEXT("lauvskog"), TEXT("kyst"), TEXT("tundra"), TEXT("blomst"), TEXT("kloft"), TEXT("aske"), TEXT("kjempe"), TEXT("orken"), TEXT("regnskog"), TEXT("kilder"), TEXT("salt"), TEXT("vann")}; // samme rekkefølge som Biom
	bool bAlle = true;
	for (int32 V = 0; V < 2; ++V) for (int32 I = 0; I < ARTER; ++I)
	{
		const FString Fil = Mappe / FString::Printf(TEXT("bakke_%s%s.png"), Navn[I], V ? TEXT("_v") : TEXT("")); FImage B;
		if (!FImageUtils::LoadImage(*Fil, B) || B.SizeX != SIDEN || B.SizeY != SIDEN) { UE_LOG(LogTemp, Error, TEXT("MANGLER BILDE %s"), *Fil); Kilde[V][I].Init(FColor(47, 132, 80), SIDEN * SIDEN); Middel[V][I] = FColor(47, 132, 80); bAlle = false; continue; }
		B.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB); Kilde[V][I] = TArray<FColor>(B.AsBGRA8().GetData(), SIDEN * SIDEN);
		uint64 R = 0, G = 0, Bl = 0; for (const FColor& F : Kilde[V][I]) { R += F.R; G += F.G; Bl += F.B; } Middel[V][I] = FColor(static_cast<uint8>(R / (SIDEN * SIDEN)), static_cast<uint8>(G / (SIDEN * SIDEN)), static_cast<uint8>(Bl / (SIDEN * SIDEN)));
	}
	return bAlle;
}

double FBakke::Flekkens(double X, double Y) { return Fbm(X, Y, 310, 0.15) + (Fbm(X, Y, 313, 0.8) - 0.5) * 0.22 - 0.56; }
double FBakke::Stoy(double X, double Y, uint32 Fro) { return Mykstoy(X, Y, Fro); }

double FBakke::Vaat(const FLand& L, double X, double Y)
{
	const int32 I = FMath::FloorToInt32(X - 0.5), J = FMath::FloorToInt32(Y - 0.5); const double A = X - 0.5 - I, B = Y - 0.5 - J; const auto En = [&](int32 P, int32 Q) { return (L.Paa(P, Q) & (FLand::VANN | FLand::VAD)) != 0 ? 1.0 : 0.0; };
	return Bredde((En(I, J) * (1 - A) + En(I + 1, J) * A) * (1 - B) + (En(I, J + 1) * (1 - A) + En(I + 1, J + 1) * A) * B, X, Y);
}

uint8 FBakke::Strand(const FLand& L, int32 X, int32 Y) const
{
	if (const uint8* Fant = Strender.Find(FIntPoint(X, Y))) return *Fant;
	const auto Vaat = [&](int32 A, int32 B) { return (L.Paa(A, B) & FLand::VANN) != 0; }; int32 Svar = 0;
	if (const int32 Bredt = L.Strand(X, Y); Bredt > 0)
	{
		int32 D = 99; for (int32 J = -5; J <= 5; ++J) for (int32 I = -5; I <= 5; ++I) if (I * I + J * J < D && Vaat(X + I, Y + J)) D = I * I + J * J;
		const double Igjen = Bredt / 100.0 + 0.5 - FMath::Sqrt(static_cast<double>(D)); bool bStort = (L.Paa(X, Y) & FLand::BIOM) == 11 || (L.Paa(X, Y) & FLand::BIOM) >= KILDER; // i ørkenen er det grønt rundt alt vann, og rundt varme kilder og saltsjøer egne farger. Ellers: et stort vann har en åpen flate på 9 x 9 ruter i nærheten
		if (Igjen > 0.0) for (int32 J = -9; J <= 9 && !bStort; J += 3) for (int32 I = -9; I <= 9 && !bStort; I += 3) if (I * I + J * J < 100) { bStort = true; for (int32 Q = 0; Q < 9 && bStort; ++Q) bStort = Vaat(X + I + (Q % 3 - 1) * 4, Y + J + (Q / 3 - 1) * 4); }
		if (bStort) Svar = FMath::Clamp(FMath::RoundToInt32(Igjen * 110.0), 1, 255);
	}
	if (Strender.Num() > 40000) Strender.Reset(); return Strender.Add(FIntPoint(X, Y), static_cast<uint8>(Svar));
}

const FSlateBrush* FBakke::Bit(const FLand& L, int32 Bx, int32 By, bool bVinter, bool bVent)
{
	// utsnittet av reglene under biten. Utenfor kartet fortsetter det som ligger ytterst
	FUtsnitt U; FMemory::Memzero(U.Sand, sizeof(U.Sand)); bool bKjent = false; for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X)
	{
		const uint8 Q = L.Paa(Bx * RUTER - RAND + X, By * RUTER - RAND + Y); const int32 I = Y * SIDE + X; bKjent |= !(Q & FLand::UKJENT);
		U.Vad[I] = (Q & FLand::VAD) != 0; U.Vann[I] = (Q & (FLand::VANN | FLand::VAD)) != 0; U.Biom[I] = FMath::Min<uint8>(Q & FLand::BIOM, VANNART - 1); U.Slitt[I] = Slitt ? Slitt(Bx * RUTER - RAND + X, By * RUTER - RAND + Y) : 0;
	}
	if (!bKjent) return nullptr;
	for (int32 Y = 0; Y < VIDT; ++Y) for (int32 X = 0; X < VIDT; ++X) U.Rundt[Y * VIDT + X] = (L.Paa(Bx * RUTER - 15 + X * 3, By * RUTER - 15 + Y * 3) & (FLand::VANN | FLand::VAD)) != 0; // grovt, så en innsjø som dukker opp ved siden av, også gir ny bit
	// merket sier om landet er det samme som sist, så nytt land og en ny bygd alltid gir ny bakke
	const uint64 Merke = CityHash64(reinterpret_cast<const char*>(&U), offsetof(FUtsnitt, Slitt)), Slittmerke = CityHash64(reinterpret_cast<const char*>(U.Slitt), sizeof(U.Slitt)); const FIntVector Plass(Bx, By, bVinter); TUniquePtr<FBit>* Fant = Biter.Find(Plass);
	// stiene endrer seg hver morgen, og da i mange biter samtidig. Er bare de endret, står den gamle biten til det er dens tur, én i hvert bilde, så spillet ikke hakker
	if (Fant && (*Fant)->Merke == Merke && ((*Fant)->Slittmerke == Slittmerke || Laget > 0)) { (*Fant)->Brukt = Bildenr; return &(*Fant)->Pensel; }
	if (bVent && Laget > 0) return nullptr;
	Strender.Reset(); for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X) U.Sand[Y * SIDE + X] = Strand(L, Bx * RUTER - RAND + X, By * RUTER - RAND + Y);
	++Laget; TUniquePtr<FBit> Ny; if (Fant) Ny = MoveTemp(*Fant);
	else if (Biter.Num() >= MAKS)
	{
		// den som ikke har vært i bruk på lengst, blir til den nye
		const FIntVector* Eldst = nullptr; uint32 Alder = 0; for (const auto& [K, B] : Biter) if (Bildenr - B->Brukt > Alder) { Alder = Bildenr - B->Brukt; Eldst = &K; }
		if (Eldst) { const FIntVector K = *Eldst; Ny = MoveTemp(Biter[K]); Biter.Remove(K); }
	}
	if (!Ny)
	{
		Ny = MakeUnique<FBit>(); UTexture2D* T = UTexture2D::CreateTransient(SIDEN, SIDEN, PF_B8G8R8A8); if (!T) return nullptr;
		T->SRGB = true; T->Filter = TF_Bilinear; T->AddressX = T->AddressY = TA_Clamp; SendBilde(T); Ny->Bilde.Reset(T); Ny->Pensel.SetResourceObject(T); Ny->Pensel.DrawAs = ESlateBrushDrawType::Image; Ny->Pensel.ImageSize = FVector2D(SIDEN, SIDEN);
	}
	FColor* Data = static_cast<FColor*>(FMemory::Malloc(SIDEN * SIDEN * sizeof(FColor))); Sett(U, Bx, By, bVinter, Data, Ny->Vann); if (!Ny->Vann.IsEmpty()) Vannet(U, L, Bx, By, Ny->Vann); Ny->Vanntid = Ny->Nestetid = -1; Ny->Neste.Empty();
	if (Ny->Vann.IsEmpty() && Ny->Vannbilde) { Ny->Vannpensel.SetResourceObject(nullptr); Ny->Vannbilde.Reset(); } // en bit som er blitt tørr, trenger ikke bildet av vannet
	Ny->Bilde->UpdateTextureRegions(0, 1, new FUpdateTextureRegion2D(0, 0, 0, 0, SIDEN, SIDEN), SIDEN * sizeof(FColor), sizeof(FColor), reinterpret_cast<uint8*>(Data), [](uint8* D, const FUpdateTextureRegion2D* Q) { FMemory::Free(D); delete Q; });
	Ny->Merke = Merke; Ny->Slittmerke = Slittmerke; Ny->Brukt = Bildenr; return &Biter.Add(Plass, MoveTemp(Ny))->Pensel;
}

const FSlateBrush* FBakke::Vann(int32 Bx, int32 By, bool bVinter, double Tid)
{
	TUniquePtr<FBit>* Fant = Biter.Find(FIntVector(Bx, By, bVinter)); if (!Fant || (*Fant)->Vann.IsEmpty()) return nullptr;
	FBit& B = **Fant; const int64 Nr = static_cast<int64>(Tid * BILDER); constexpr int32 S = FVannbilde::SIDE; ++Tegnet;
	const auto Lag = [&](int64 T) { B.Neste.SetNumUninitialized(S * S); Vannmonster.Tegn(B.Vann, Bx * S, By * S, T / BILDER, bVinter, B.Neste.GetData()); B.Nestetid = T; };
	if (B.Vanntid == Nr) { if (B.Nestetid != Nr + 1 && Forhaand <= Vaate / 3) { ++Forhaand; Lag(Nr + 1); } return &B.Vannpensel; }
	if (!B.Vannbilde)
	{
		UTexture2D* T = UTexture2D::CreateTransient(S, S, PF_B8G8R8A8); if (!T) return nullptr;
		T->SRGB = true; T->Filter = TF_Nearest; T->AddressX = T->AddressY = TA_Clamp; SendBilde(T); B.Vannbilde.Reset(T); B.Vannpensel.SetResourceObject(T); B.Vannpensel.DrawAs = ESlateBrushDrawType::Image; B.Vannpensel.ImageSize = FVector2D(S, S);
	}
	if (B.Nestetid != Nr) Lag(Nr); B.Vanntid = Nr; B.Nestetid = -1; TArray<FColor>* Data = new TArray<FColor>(MoveTemp(B.Neste)); // skjermkortet får selve bildet, så det ikke ligger igjen for biter ingen ser
	B.Vannbilde->UpdateTextureRegions(0, 1, new FUpdateTextureRegion2D(0, 0, 0, 0, S, S), S * sizeof(FColor), sizeof(FColor), reinterpret_cast<uint8*>(Data->GetData()), [Data](uint8*, const FUpdateTextureRegion2D* Q) { delete Data; delete Q; });
	return &B.Vannpensel;
}

// Hvor vannet i en bit renner, og hvor fort. Pikslene kommer fra Sett, som alt vet hvor grunt det er
void FBakke::Vannet(const FUtsnitt& U, const FLand& L, int32 Bx, int32 By, TArray<FVannpiksel>& Vann) const
{
	// vannet et stykke rundt biten. Summen av alt over og til venstre for et punkt gjør at et kvadrat kan telles med fire oppslag
	constexpr int32 M = RUTER + 1, A9 = RUTER + 2 * LANGT, S9 = A9 + 1; int32 Sum[S9 * S9] = {}; for (int32 Y = 0; Y < A9; ++Y) for (int32 X = 0; X < A9; ++X) Sum[(Y + 1) * S9 + X + 1] = Sum[Y * S9 + X + 1] + Sum[(Y + 1) * S9 + X] - Sum[Y * S9 + X] + ((L.Paa(Bx * RUTER - LANGT + X, By * RUTER - LANGT + Y) & (FLand::VANN | FLand::VAD)) != 0);
	const auto Telt = [&](int32 X, int32 Y) { X += LANGT - 4; Y += LANGT - 4; return Sum[(Y + 8) * S9 + X + 8] - Sum[Y * S9 + X + 8] - Sum[(Y + 8) * S9 + X] + Sum[Y * S9 + X]; }; // vann i de 8 x 8 rutene rundt et hjørne
	FVector2f Vei[M * M]; float Vidt[M * M]; // i hvert rutehjørne: strømmen, og hvor bredt vannet er
	for (int32 Y = 0; Y < M; ++Y) for (int32 X = 0; X < M; ++X)
	{
		// er det en stor, åpen flate i nærheten, står dette i en innsjø, og der renner det ikke
		int32 Mest = 0; for (int32 J = -5; J <= 5; ++J) for (int32 I = -5; I <= 5; ++I) if (I * I + J * J < 28) Mest = FMath::Max(Mest, Telt(X + I, Y + J));
		const int32 Antall = Telt(X, Y); Vidt[Y * M + X] = Antall / 64.0f; Vei[Y * M + X] = Antall ? FVector2f(L.Strom(Bx * RUTER + X, By * RUTER + Y)) * (Mest >= 63 ? 0.0f : 1.0f) : FVector2f::ZeroVector;
	}
	// ruter til nærmeste land, høyst 3, målt fra midten av hver rute
	float Land[SIDE * SIDE]; for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X)
	{
		int32 D = U.Vann[Y * SIDE + X] ? 9 : 0; if (D) for (int32 J = -2; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) if (const int32 A = X + I, B = Y + J; A >= 0 && B >= 0 && A < SIDE && B < SIDE && !U.Vann[B * SIDE + A]) D = FMath::Min(D, I * I + J * J);
		Land[Y * SIDE + X] = FMath::Sqrt(static_cast<float>(D));
	}
	ParallelFor(FMath::DivideAndRoundUp(Vann.Num(), 2048), [&](int32 Del) { for (int32 N = Del * 2048; N < FMath::Min(Vann.Num(), (Del + 1) * 2048); ++N)
	{
		FVannpiksel& P = Vann[N]; const float A = ((P.Plass & 255) + 0.5f) / 16.0f, B = ((P.Plass >> 8) + 0.5f) / 16.0f; const int32 I = static_cast<int32>(A), J = static_cast<int32>(B); const float X = A - I, Y = B - J;
		const auto Hjorner = [&](const auto* F, int32 Bredde, int32 I2, int32 J2, float X2, float Y2) { const auto* Q = F + J2 * Bredde + I2; return (Q[0] * (1 - X2) + Q[1] * X2) * (1 - Y2) + (Q[Bredde] * (1 - X2) + Q[Bredde + 1] * X2) * Y2; };
		const FVector2f V = Hjorner(Vei, M, I, J, X, Y); const float Bredt = Hjorner(Vidt, M, I, J, X, Y), Fart = V.Size(), Dryss = static_cast<float>(Mykstoy((Bx * RUTER + A) * 0.9, (By * RUTER + B) * 0.9, 241)) - 0.5f;
		const float Lx = A + RAND - 0.5f, Ly = B + RAND - 0.5f; const int32 Li = static_cast<int32>(Lx), Lj = static_cast<int32>(Ly); const float Ut = Hjorner(Land, SIDE, Li, Lj, Lx - Li, Ly - Lj);
		const bool bElv = Fart > 0.5f + Dryss * 0.3f, bHav = !bElv && U.Biom[static_cast<int32>(B + RAND) * SIDE + static_cast<int32>(A + RAND)] == 5; // 5 er kysten
		P.Slag = bElv ? Bredt + Dryss * 0.12f < 0.42f ? FVannbilde::Stryk : FVannbilde::Elv : bHav ? FVannbilde::Hav : FVannbilde::Stille;
		if (bElv) { const float W = FMath::Atan2(V.Y, V.X) / static_cast<float>(UE_DOUBLE_PI) * 8.0f + 16.0f; const int32 D = static_cast<int32>(W); P.Retning = D & 15; P.Blanding = static_cast<uint8>((W - D) * 255.0f); }
		else { P.Retning = 0; P.Blanding = 0; }
		P.Bolge = static_cast<uint8>(FMath::Clamp((Ut - 0.5f) * 16.0f, 0.0f, 255.0f)); P.Lys = static_cast<uint8>(FMath::Clamp(P.Lys + (P.Slag == FVannbilde::Stryk ? 22.0f : 8.0f) - Ut * 11.0f, 0.0f, 255.0f));
	} });
}

// Setter sammen en bit. Alt på land går i ruter på 2 x 2 piksler, som i bakke.js. Vannet er finere
void FBakke::Sett(const FUtsnitt& U, int32 Bx, int32 By, bool bVinter, FColor* Ut, TArray<FVannpiksel>& Vann) const
{
	Vann.Reset();
	bool bVaat = false, bVad = false, bSand = false, bSlitt = false, bEtt = true; for (int32 I = 0; I < SIDE * SIDE; ++I) { bVad |= U.Vad[I] != 0; bSand |= U.Sand[I] != 0; bSlitt |= U.Slitt[I] != 0; bVaat |= U.Vann[I] != 0; bEtt &= U.Biom[I] == U.Biom[0]; }
	// ved vadestedene er bakken tråkket opp, mest helt inntil
	uint8 Tramp[SIDE * SIDE] = {}; if (bVad) for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X)
	{
		int32 D = 99; for (int32 J = FMath::Max(0, Y - 2); J <= FMath::Min(SIDE - 1, Y + 2); ++J) for (int32 I = FMath::Max(0, X - 2); I <= FMath::Min(SIDE - 1, X + 2); ++I) if (U.Vad[J * SIDE + I]) D = FMath::Min(D, (I - X) * (I - X) + (J - Y) * (J - Y));
		Tramp[Y * SIDE + X] = D <= 1 ? 235 : D == 2 ? 190 : D <= 4 ? 130 : 0;
	}
	const TArray<FColor>* K = Kilde[bVinter]; if (bEtt && !bVaat && !bSand && !bSlitt && U.Biom[0] < KILDER) { FMemory::Memcpy(Ut, K[U.Biom[0]].GetData(), SIDEN * SIDEN * sizeof(FColor)); return; }
	static const FColor Vaatsand[] = {FColor(0xb8, 0x98, 0x62), FColor(0xcc, 0xa8, 0x6a), FColor(0xda, 0xb6, 0x74)}, Bredd[] = {FColor(0x7f, 0x57, 0x3a), FColor(0x9a, 0x6f, 0x4a), FColor(0xb4, 0x87, 0x5a), FColor(0xca, 0xa2, 0x70)}, Snostrand[] = {FColor(0xa1, 0xbe, 0xdf), FColor(0xb2, 0xcc, 0xe6), FColor(0xc4, 0xda, 0xee)}, Stein[] = {FColor(0x4b, 0x51, 0x60), FColor(0x80, 0x88, 0x93), FColor(0xa3, 0xab, 0xae)};
	// mellom midten av fire ruter, fra 0 til 1. A og B er ruter regnet fra hjørnet av utsnittet
	const auto Myk = [](const uint8* F, double A, double B) { A = FMath::Clamp(A - 0.5, 0.0, SIDE - 1.001); B = FMath::Clamp(B - 0.5, 0.0, SIDE - 1.001); const int32 I = static_cast<int32>(A), J = static_cast<int32>(B); const double X = A - I, Y = B - J; const uint8* Q = F + J * SIDE + I; return (Q[0] * (1 - X) + Q[1] * X) * (1 - Y) + (Q[SIDE] * (1 - X) + Q[SIDE + 1] * X) * Y; };
	// hvor mye det er av hvert landskap rundt hver rute, 0 til 255. Nærmest teller mest
	int32 Antall = 0; uint8 Arter[ARTER]; TArray<uint8> Deler; if (!bEtt) { bool bFins[ARTER] = {}; for (const uint8 Q : U.Biom) bFins[Q] = true; for (int32 I = 0; I < ARTER; ++I) if (bFins[I]) Arter[Antall++] = static_cast<uint8>(I); }
	Deler.SetNumZeroed(Antall * SIDE * SIDE); const uint8* Del[ARTER] = {}; for (int32 N = 0; N < Antall; ++N)
	{
		constexpr int32 V = 5; int32 Rad[SIDE * SIDE]; const auto Kant = [](int32 I) { return FMath::Clamp(I, 0, SIDE - 1); }; uint8* D = Deler.GetData() + N * SIDE * SIDE; Del[N] = D;
		for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X) { int32 Sum = 0; for (int32 Q = -V; Q <= V; ++Q) Sum += U.Biom[Y * SIDE + Kant(X + Q)] == Arter[N] ? V + 1 - FMath::Abs(Q) : 0; Rad[Y * SIDE + X] = Sum; }
		for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X) { int32 Sum = 0; for (int32 Q = -V; Q <= V; ++Q) Sum += Rad[Kant(Y + Q) * SIDE + X] * (V + 1 - FMath::Abs(Q)); D[Y * SIDE + X] = static_cast<uint8>(Sum * 255 / 1296); }
	}
	TArray<FVannpiksel> Alle; if (bVaat) Alle.SetNumZeroed(FVannbilde::SIDE * FVannbilde::SIDE); static_assert(FVannbilde::SIDE == SIDEN / 2);
	const auto Bredden = [&](double A, double B) { return U.Biom[FMath::FloorToInt32(B + RAND) * SIDE + FMath::FloorToInt32(A + RAND)] == 11 ? 4 : 5; }; // rundt vannet i ørkenen er det grønt som i løvskogen, ellers sand
	// varme kilder: vannet har farge etter hvor dypt det er, fra oransje ytterst til blått i midten, og bakken rundt er oransje av alger. Saltsjøen er rosa, med en hvit kant av salt. Dyp er ruter til land, høyst 3
	const uint8* Farget[2] = {}; for (int32 N = 0; N < Antall; ++N) if (Arter[N] == KILDER || Arter[N] == SALT) Farget[Arter[N] - KILDER] = Del[N]; const int32 Bare = bEtt ? U.Biom[0] - KILDER : -1; const bool bFarget = Farget[0] || Farget[1] || Bare == 0 || Bare == 1;
	const auto Fargen = [&](double A, double B, double X, double Y) { if (Bare == 0 || Bare == 1) return Bare; for (int32 N = 0; N < 2; ++N) if (Farget[N] && Myk(Farget[N], A + RAND, B + RAND) / 255.0 + (Fbm(X, Y, 292, 0.8) - 0.5) * 0.4 > 0.5) return N; return -1; }; // 0 er kildelandet, 1 er saltsletta, og -1 er alt annet
	uint8 Dyp[SIDE * SIDE] = {}; if (bFarget && bVaat) for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X) if (U.Vann[Y * SIDE + X]) { double D = 3.0; for (int32 J = FMath::Max(0, Y - 3); J <= FMath::Min(SIDE - 1, Y + 3); ++J) for (int32 I = FMath::Max(0, X - 3); I <= FMath::Min(SIDE - 1, X + 3); ++I) if (!U.Vann[J * SIDE + I]) D = FMath::Min(D, FMath::Sqrt(static_cast<double>((I - X) * (I - X) + (J - Y) * (J - Y)))); Dyp[Y * SIDE + X] = static_cast<uint8>(D * 80.0); }
	static const FColor Rand[2][4] = {{FColor(0xb8, 0x5c, 0x20), FColor(0xd6, 0x80, 0x2c), FColor(0xe8, 0xa0, 0x40), FColor(0xf2, 0xbe, 0x62)}, {FColor(0xe4, 0xb0, 0xc8), FColor(0xf0, 0xcc, 0xdc), FColor(0xf8, 0xe4, 0xee), FColor(0xff, 0xff, 0xff)}},
		Ringer[2][8] = {{FColor(0xe0, 0x90, 0x34), FColor(0xf6, 0xd4, 0x74), FColor(0xc4, 0xec, 0x90), FColor(0x7c, 0xe4, 0xcc), FColor(0x3c, 0xbc, 0xcc), FColor(0x1e, 0x8c, 0xb8), FColor(0x12, 0x62, 0xa0), FColor(0x0e, 0x50, 0x90)}, {FColor(0xff, 0xff, 0xff), FColor(0xff, 0xf4, 0xf4), FColor(0xfc, 0xdc, 0xdc), FColor(0xf8, 0xc8, 0xd0), FColor(0xf4, 0xb4, 0xc4), FColor(0xec, 0x9c, 0xb8), FColor(0xe4, 0x88, 0xac), FColor(0xda, 0x78, 0xa4)}}, Blink[2] = {FColor(0xe8, 0xff, 0xfa), FColor(0xff, 0xf0, 0xf0)};
	ParallelFor(SIDEN / 2, [&](int32 J)
	{
		for (int32 I = 0; I < SIDEN / 2; ++I)
		{
			const double A = (I + 0.5) * 2 / RUTE, B = (J + 0.5) * 2 / RUTE, X = Bx * RUTER + A, Y = By * RUTER + B; const int32 Px = Bx * (SIDEN / 2) + I, Py = By * (SIDEN / 2) + J; const double Dryss = Rutetall(Px, Py, 9);
			const double Sand = bSand ? Myk(U.Sand, A + RAND, B + RAND) / 255.0 + (Fbm(X, Y, 243, 0.7) - 0.5) * 0.5 + (Dryss - 0.5) * 0.08 : 0.0;
			const double W = bVaat ? Myk(U.Vann, A + RAND, B + RAND) : 0.0, V = Bredde(W, X, Y); int32 Art = VANNART, Til = -1; bool bFast = false; FColor F(ForceInit);
			if (V < 0.5)
			{
				const int32 Fa = bFarget && (V > 0.18 || Sand > 0.3) ? Fargen(A, B, X, Y) : -1;
				if (Fa >= 0 && (V > 0.2 + 0.06 * (Dryss - 0.5) || Sand + (Dryss - 0.5) * 0.12 > 0.42)) { bFast = true; F = Fa && V < 0.27 ? FColor(0xc6, 0xb2, 0xcc) : Rand[Fa][Fa && V > 0.38 ? 3 : FMath::Clamp(FMath::FloorToInt32((Fbm(X, Y, 294, 1.4) - 0.5) * 4.0 + (Fa ? 1.6 : 2.3) - V * (Fa ? 0.0 : 2.0) + (Dryss - 0.5) * 0.7), 0, 3)]; }
				else if (V > 0.46) { bFast = true; F = bVinter ? FColor(0xd4, 0xeb, 0xf2) : FColor(0x5f, 0xb3, 0xc4); } // skum langs bredden
				else if (V > 0.18 + 0.06 * (Dryss - 0.5)) { bFast = true; if (Sand > 0.4 && !bVinter && Bredden(A, B) == 5) F = Vaatsand[V > 0.36 ? 0 : V > 0.27 + 0.04 * Dryss ? 1 : 2]; else { const int32 T = FMath::FloorToInt32((V - 0.18) / 0.28 * 2.2 + Dryss * 1.3); F = bVinter ? Snostrand[FMath::Clamp(T, 0, 2)] : Bredd[FMath::Clamp(T, 0, 3)]; } }
				else if (Sand > 0.5) Art = Bredden(A, B); // kysten har sand
				else if (bEtt) Art = U.Biom[0];
				else
				{
					// landskapene går over i hverandre over ti ruter: først flekker av det neste, så like mye av hvert, og til slutt flekker av det forrige. Rundt flekkene er fargen midt imellom
					double Best = -9.0, Nest = -9.0; int32 Andre = 0; for (int32 N = 0; N < Antall; ++N) { const double Mye = Myk(Del[N], A + RAND, B + RAND) / 255.0; if (Mye <= 0.0) continue; const int32 C = Arter[N]; const double T = Mye + ((Fbm(X, Y, 201 + C * 7, 0.42) - 0.5) * 2.3 + (Fbm(X, Y, 301 + C * 7, 1.7) - 0.5) * 0.9) * FMath::Min(1.0, 5.0 * Mye * (1.0 - Mye)) + (Rutetall(Px, Py, 61 + C) - 0.5) * 0.08; if (T > Best) { Nest = Best; Andre = Art; Best = T; Art = C; } else if (T > Nest) { Nest = T; Andre = C; } }
					if (Best - Nest < 0.2) Til = Andre;
				}
			}
			if (!bFast && Art < VANNART && Sand > 0.32 && Sand < 0.5) Til = Bredden(A, B); // stranden går over i gresset
			// vadested: klart, grunt vann over grus, med store steiner å gå på. På land fører en opptråkket sti ned til det
			const double G = bVad && !(bFast && V > 0.42) ? Myk(U.Vad, A + RAND, B + RAND) + (Fbm(X, Y, 231, 1.2) - 0.5) * 0.24 : 0.0; double Grunt = 0.0;
			if (Art == VANNART && !bFast && G > 0.2)
			{
				Grunt = FMath::Clamp(FMath::FloorToInt32((G - 0.3) * 5.0 + Dryss) / 3.0, 0.0, 1.0); const int32 Sx = FMath::FloorToInt32(X * 0.85), Sy = FMath::FloorToInt32(Y * 1.1);
				if (G > 0.2) { const double Dx = X * 0.85 - Sx - 0.32 - 0.36 * Rutetall(Sx, Sy, 31), Dy = Y * 1.1 - Sy - 0.38 - 0.24 * Rutetall(Sx, Sy, 32), Str = 0.17 + 0.2 * Rutetall(Sx, Sy, 33), E = FMath::Sqrt(Dx * Dx + Dy * Dy) / Str; if (Rutetall(Sx, Sy, 34) < 0.7 && E < 1.0 && Myk(U.Vad, A + RAND - Dx / 0.85, B + RAND - Dy / 1.1) > 0.6) { bFast = true; F = E > 0.8 || Dy > Str * 0.55 ? Stein[0] : Dy < -Str * 0.2 ? Stein[2] : Stein[1]; if (bVinter && E <= 0.78 && Dy < Str * 0.3) F = FColor(0xea, 0xf4, 0xfa); } }
			}
			else if (bVad && V < 0.42) if (const double T = Myk(Tramp, A + RAND, B + RAND) / 255.0 + (Fbm(X, Y, 233, 1.6) - 0.5) * 0.5 + (Dryss - 0.5) * 0.22; T > 0.5) { const int32 Fa = bFarget ? Fargen(A, B, X, Y) : -1; bFast = true; F = Fa == 1 ? (Dryss > 0.75 ? FColor(0xc6, 0xb2, 0xcc) : FColor(0xdc, 0xce, 0xdc)) : Fa == 0 ? (Dryss > 0.75 ? FColor(0xb4, 0x98, 0x70) : FColor(0xcc, 0xb2, 0x88)) : bVinter ? Snostrand[Dryss > 0.6] : Bredd[T > 0.62 ? 2 + (Dryss > 0.8) : 1 + (Dryss > 0.6)]; }
			// slitt bakke: først flekker av jord i gresset, så en sti, og til slutt bar jord. Kanten øverst ligger i skygge, for stien er tråkket litt ned
			if (bSlitt && !bFast && Art < VANNART && V < 0.3) if (const double Mye = Traakk(U.Slitt, SIDE, A + RAND, B + RAND); Mye > 0.1)
			{
				const double T = Slitasjen(Mye, X, Y) + (Dryss - 0.5) * 0.05;
				if (T > 0.5) { bFast = true; F = Jorda(X, Y, Px, Py, T, Slitasjen(Traakk(U.Slitt, SIDE, A + RAND, B + RAND - 0.14), X, Y - 0.14) < 0.5, bVinter, Middel[bVinter][Art]); }
				else if (T > 0.455) { bFast = true; F = Blandet(K[Art][J * 2 * SIDEN + I * 2], bVinter ? FColor(0x8f, 0xac, 0xce) : FColor(0x12, 0x2c, 0x22), bVinter ? 0.4 : 0.42); } // en mørk kant, så gresset står litt høyere enn jorda
				else if (T > 0.41 && Rutetall(Px, Py >> 1, 287) > 0.5) { bFast = true; F = Blandet(K[Art][J * 2 * SIDEN + I * 2], bVinter ? FColor(0xf6, 0xfa, 0xff) : FColor(0xa8, 0xc8, 0x4c), 0.3); } // og lyse strå over kanten
			}
			if (const int32 Fa = bFarget && Art == VANNART && !bFast ? Fargen(A, B, X, Y) : -1; Fa >= 0)
			{
				const double D = Myk(Dyp, A + RAND, B + RAND) / 80.0 + (Fbm(X, Y, 296, 0.9) - 0.5) * 0.5 + (Dryss - 0.5) * 0.05; static const double Grense[] = {0.56, 0.68, 0.82, 1.05, 1.5, 2.0, 2.5}; int32 Q = 0; while (Q < 7 && D > Grense[Q]) ++Q;
				bFast = true; F = Blandet(Ringer[Fa][Q], FColor(0xe0, 0xd0, 0xb0), Grunt * 0.35); if (Q > 2 && Fbm(X * 0.5, Y * 2.4, 298, 1.3) > 0.7 - 0.04 * Fa) F = Blandet(F, Blink[Fa], Fa ? 0.6 : 0.35); // blanke striper
			}
			const double Grus = Rutetall(Px >> 1, Py >> 1, 41); const FColor Bunn = bVinter ? FColor(0x7f, 0xa4, 0xc4) : Grus > 0.93 ? FColor(0xb4, 0xb4, 0x90) : Grus > 0.87 ? FColor(0x3c, 0x78, 0x90) : Grus > 0.5 ? FColor(0x62, 0xa4, 0xa4) : FColor(0x54, 0x98, 0xa4);
			// ved bredden er vannet grunt og lyst, og blir dypere i to drysset trinn
			const double Lyst = Art == VANNART && !bFast && Grunt <= 0.0 && V < 1.0 ? FMath::Clamp(FMath::FloorToInt32((0.95 - V) * 5.5 + Dryss * 0.9), 0, 2) * 0.17 : 0.0;
			if (bVinter && Art == VANNART && !bFast && Grunt <= 0.0 && V >= 0.8) if (const int32 Is = Isflak(X, Y)) { bFast = true; F = Is == 3 ? FColor(0x7d, 0xb0, 0xcc) : Is == 2 ? FColor(0xf4, 0xfc, 0xfc) : Fbm(X, Y, 268, 1.1) + (Dryss - 0.5) * 0.06 > 0.56 ? FColor(0xc6, 0xe2, 0xee) : FColor(0xdc, 0xf0, 0xf6); }
			// det som renner, tegnes oppå av Vann. Isflakene ligger stille
			if (Art == VANNART && !bFast && K[VANNART][J * 2 * SIDEN + I * 2].R < 150)
			{
				FVannpiksel& P = Alle[J * (SIDEN / 2) + I]; P.Plass = static_cast<uint16>(J * 256 + I); P.Kant = static_cast<uint8>(V >= 1.0 ? 255 : FMath::Clamp((V - 0.46) * 64.0, 0.0, 254.0)); P.Lys = static_cast<uint8>(84.0 + FMath::Max(0.0, 0.95 - V) * 120.0); P.Slag = 1; P.Klart = static_cast<uint8>(Grunt * 255.0);
			}
			// øyer av gress i kalken, og alger på saltet
			const double Fl = bFarget && !bFast && (Art == KILDER || Art == SALT) ? Flekkens(X, Y) + (Dryss - 0.5) * 0.012 : -1.0; if (Fl > 0.0 && !(bVinter && Art == SALT)) for (int32 Q = 0; Q < 4; ++Q)
			{
				const int32 P = (J * 2 + Q / 2) * SIDEN + I * 2 + Q % 2; Ut[P] = Art == SALT ? Blandet(K[SALT][P], Fl > 0.09 ? FColor(0xdc, 0x84, 0xac) : FColor(0xf0, 0xac, 0xc4), 0.72) : Fl < 0.014 ? Blandet(K[KILDER][P], FColor(0x94, 0x86, 0x60), 0.6) : bVinter ? K[4][P] : Blandet(K[4][P], Fl > 0.09 ? FColor(0x4c, 0x68, 0x40) : FColor(0x74, 0x88, 0x4a), 0.62); Ut[P].A = 255;
			}
			else for (int32 Q = 0; Q < 4; ++Q) { const int32 P = (J * 2 + Q / 2) * SIDEN + I * 2 + Q % 2; Ut[P] = bFast ? F : Grunt > 0.0 ? Blandet(K[VANNART][P], Bunn, Grunt) : Lyst > 0.0 ? Blandet(K[VANNART][P], bVinter ? Snostrand[1] : FColor(0x74, 0xc0, 0xbc), Lyst) : Til >= 0 ? Blandet(K[Art][P], K[Til][P], 0.5) : K[Art][P]; Ut[P].A = 255; }
		}
	});
	if (bVaat) { int32 Fuktige = 0; for (const FVannpiksel& P : Alle) Fuktige += P.Slag; Vann.Reserve(Fuktige); for (const FVannpiksel& P : Alle) if (P.Slag) Vann.Add(P); }
}
