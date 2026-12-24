#include "Bergbilde.h"

#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Hash/CityHash.h"

#include "Pensel.h"

using namespace gard;

namespace { constexpr int32 R = bergform::RUTE; }

void FBergbilde::Samle(const FIntRect& Syn, bool bVinter, TFunctionRef<FRute(int32, int32)> Paa, TFunctionRef<bergform::Farge(int32, int32)> Farge, TFunctionRef<void(double, int32)> Inn)
{
	++Bildenr; Laget = 0; Vises.Reset(); TSet<FIntPoint> Sett; TArray<FUtkast> Nye; TArray<FIntVector> Synes; bool bForhand = false;
	for (int32 Y = Syn.Min.Y - LUFT; Y < Syn.Max.Y + LUFT; ++Y) for (int32 X = Syn.Min.X - LUFT; X < Syn.Max.X + LUFT; ++X)
	{
		if (Sett.Contains(FIntPoint(X, Y)) || !Paa(X, Y).Rest) continue;
		// alle rutene som henger sammen med denne, også på skrå
		FUtkast U; TArray<FIntPoint> Ko{FIntPoint(X, Y)}; Sett.Add(Ko[0]); FIntRect Ramme(X, Y, X + 1, Y + 1); FIntPoint Forst = Ko[0];
		for (int32 I = 0; I < Ko.Num(); ++I)
		{
			const FIntPoint Q = Ko[I]; U.Alle.Add(Q); Ramme.Min = FIntPoint(FMath::Min(Ramme.Min.X, Q.X), FMath::Min(Ramme.Min.Y, Q.Y)); Ramme.Max = FIntPoint(FMath::Max(Ramme.Max.X, Q.X + 1), FMath::Max(Ramme.Max.Y, Q.Y + 1)); if (Q.Y < Forst.Y || (Q.Y == Forst.Y && Q.X < Forst.X)) Forst = Q;
			for (int32 J = -1; J < 2; ++J) for (int32 A = -1; A < 2; ++A) if (const FIntPoint N(Q.X + A, Q.Y + J); FMath::Abs(N.X - X) <= REKKE && FMath::Abs(N.Y - Y) <= REKKE && !Sett.Contains(N) && Paa(N.X, N.Y).Rest) { Sett.Add(N); Ko.Add(N); }
		}
		bergform::Ruter& T = U.Ruter; T.x = Ramme.Min.X; T.y = Ramme.Min.Y; T.b = Ramme.Width(); T.h = Ramme.Height(); T.rest.assign(static_cast<size_t>(T.b) * T.h, 0); T.malm = T.rest;
		for (const FIntPoint& Q : U.Alle) { const FRute S = Paa(Q.X, Q.Y); const size_t I = static_cast<size_t>(Q.Y - T.y) * T.b + (Q.X - T.x); T.rest[I] = static_cast<uint8>(S.Rest); T.malm[I] = static_cast<uint8>(S.Malm); }
		U.Farge = Farge(Forst.X, Forst.Y); U.Plass = FIntVector(Forst.X, Forst.Y, bVinter); TArray<int32> Merket{T.x, T.y, T.b, static_cast<int32>(U.Farge)}; for (size_t I = 0; I < T.rest.size(); ++I) Merket.Add(T.rest[I] * 16 + T.malm[I]);
		U.Merke = CityHash64(reinterpret_cast<const char*>(Merket.GetData()), static_cast<uint32>(Merket.Num() * sizeof(int32)));
		const bool bSynes = Ramme.Min.X <= Syn.Max.X && Ramme.Max.X >= Syn.Min.X && Ramme.Min.Y <= Syn.Max.Y + 2 && Ramme.Max.Y >= Syn.Min.Y - 1; if (bSynes) Synes.Add(U.Plass); // berget rager opp over ruten sin
		if (const TUniquePtr<FKnaus>* K = Knauser.Find(U.Plass); K && (*K)->Merke == U.Merke) { (*K)->Brukt = Bildenr; continue; }
		if (!bSynes) { if (bForhand) continue; bForhand = true; } // de utenfor utsnittet tas én om gangen, så bildet aldri hakker når kameraet flyttes
		Nye.Add(MoveTemp(U));
	}
	ParallelFor(Nye.Num(), [&Nye, bVinter](int32 I) { FUtkast& U = Nye[I]; U.Ferdig = bergform::Tegn(U.Ruter, U.Farge, bVinter); }); Laget = Nye.Num();
	for (const FUtkast& U : Nye) { TUniquePtr<FKnaus>& K = Knauser.FindOrAdd(U.Plass); if (!K) K = MakeUnique<FKnaus>(); LagBilde(U, *K); K->Merke = U.Merke; K->Brukt = Bildenr; }
	while (Knauser.Num() > MAKS)
	{
		const FIntVector* Eldst = nullptr; uint32 Alder = 0; for (const auto& [N, K] : Knauser) if (Bildenr - K->Brukt > Alder) { Alder = Bildenr - K->Brukt; Eldst = &N; }
		if (!Eldst) break; const FIntVector N = *Eldst; Knauser.Remove(N);
	}
	for (const FIntVector& N : Synes) if (const TUniquePtr<FKnaus>* K = Knauser.Find(N)) for (int32 I = 0; I < (*K)->Striper.Num(); ++I) { const FStripe& S = (*K)->Striper[I]; Inn((S.Rad + (S.bBerg ? 0.92 : 0.45)) * R, Vises.Add({K->Get(), I})); } // løse steiner ligger under føttene
}

void FBergbilde::LagBilde(const FUtkast& U, FKnaus& K)
{
	// bare det som er tegnet på, blir med: først hvor i stripene det er, og så legges de under hverandre
	const bergform::Bilde& F = U.Ferdig; int32 Fra = F.b, Til = 0, H = 0; K.Striper.Reset(); K.Ruter = U.Alle;
	for (const bergform::Stripe& S : F.striper)
	{
		int32 Topp = bergform::STRIPE, Bunn = -1; for (int32 Y = 0; Y < bergform::STRIPE; ++Y) for (int32 X = 0; X < F.b; ++X) if (S.piksler[static_cast<size_t>(Y) * F.b + X]) { Topp = FMath::Min(Topp, Y); Bunn = Y; Fra = FMath::Min(Fra, X); Til = FMath::Max(Til, X + 1); }
		if (Bunn < 0) continue;
		K.Striper.Add({S.rad, S.rad * R - bergform::HOYDE + Topp, Bunn - Topp + 1, H + 1, S.berg}); H += Bunn - Topp + 3;
	}
	if (Til <= Fra) { Fra = 0; Til = 1; }
	--Fra; ++Til; K.X = F.x + Fra; K.B = Til - Fra; K.H = FMath::Max(1, H); TArray<FColor> C; C.Init(FColor(0, 0, 0, 0), K.B * K.H); K.Dekt.Init(false, K.B * K.H); int32 Nr = 0;
	for (const bergform::Stripe& S : F.striper)
	{
		if (Nr == K.Striper.Num() || K.Striper[Nr].Rad != S.rad) continue;
		const FStripe& Q = K.Striper[Nr++]; const int32 Topp = Q.Topp - (S.rad * R - bergform::HOYDE);
		for (int32 Y = 0; Y < Q.Hoyde; ++Y) for (int32 X = FMath::Max(0, -Fra); X < K.B && X + Fra < F.b; ++X) if (const uint32 P = S.piksler[static_cast<size_t>(Y + Topp) * F.b + X + Fra]) { const int32 I = (Q.V + Y) * K.B + X; C[I] = FColor(static_cast<uint8>(P >> 16), static_cast<uint8>(P >> 8), static_cast<uint8>(P), 255); K.Dekt[I] = true; }
	}
	// gjennomsiktige piksler låner farge av naboen, som på arket, så kantene ikke får en mørk rand
	for (int32 Y = 1; Y < K.H - 1; ++Y) for (int32 X = 1; X < K.B - 1; ++X) if (const int32 I = Y * K.B + X; !K.Dekt[I]) for (const int32 N : {-1, 1, -K.B, K.B}) if (K.Dekt[I + N]) { C[I] = C[I + N]; C[I].A = 0; break; }
	UTexture2D* T = UTexture2D::CreateTransient(K.B * GANGER, K.H * GANGER, PF_B8G8R8A8); if (!T) { K.Striper.Reset(); return; }
	FTexture2DMipMap& M = T->GetPlatformData()->Mips[0]; FColor* Ut = static_cast<FColor*>(M.BulkData.Lock(LOCK_READ_WRITE)); for (int32 Y = 0; Y < K.H * GANGER; ++Y) for (int32 X = 0; X < K.B * GANGER; ++X) Ut[Y * K.B * GANGER + X] = C[Y / GANGER * K.B + X / GANGER]; M.BulkData.Unlock();
	T->SRGB = true; T->Filter = TF_Bilinear; T->AddressX = T->AddressY = TA_Clamp; T->UpdateResource(); K.Bilde.Reset(T); K.Pensel.SetResourceObject(T); K.Pensel.DrawAs = ESlateBrushDrawType::Image; K.Pensel.ImageSize = FVector2D(K.B, K.H) * GANGER;
}

void FBergbilde::Tegn(UPensel& P, int32 Nr, TFunctionRef<FLinearColor(double, double)> Lys) const
{
	const FKnaus& K = *Vises[Nr].Knaus; const FStripe& S = K.Striper[Vises[Nr].Stripe];
	if (S.bBerg) for (int32 X = K.X / R - 1; X <= (K.X + K.B) / R + 1; ++X) if (K.Ruter.Contains(FIntPoint(X, S.Rad)) && (!K.Ruter.Contains(FIntPoint(X + 1, S.Rad)) || !K.Ruter.Contains(FIntPoint(X, S.Rad + 1)))) { FStil G; G.Skala = FVector2D(1.15, 1.05); G.Tone = FLinearColor(1, 1, 1, 0.34f); P.Figur(TEXT("skygge"), FVector2D(X * R + R * 0.75, (S.Rad + 1) * R - 6.0), G); }
	// lyset tas i hver rutekant, så det går jevnt over hele berget
	for (int32 X = K.X; X < K.X + K.B;)
	{
		const int32 Til = FMath::Min(K.X + K.B, (FMath::FloorToInt32(static_cast<double>(X) / R) + 1) * R); const double Y0 = S.Rad * R, Y1 = Y0 + R;
		const FLinearColor Tone[4] = {Lys(X, Y0), Lys(Til, Y0), Lys(Til, Y1), Lys(X, Y1)};
		P.Utsnitt(K.Pensel, FVector2D(X, S.Topp), FVector2D(Til - X, S.Hoyde), FVector2D(static_cast<double>(X - K.X) / K.B, static_cast<double>(S.V) / K.H), FVector2D(static_cast<double>(Til - K.X) / K.B, static_cast<double>(S.V + S.Hoyde) / K.H), Tone); X = Til;
	}
}

bool FBergbilde::Treff(FVector2D Sted, FIntPoint& Ut) const
{
	const int32 X = FMath::FloorToInt32(Sted.X), Y = FMath::FloorToInt32(Sted.Y); int32 Fremst = MIN_int32;
	for (const FVises& Q : Vises)
	{
		const FKnaus& K = *Q.Knaus; const FStripe& S = K.Striper[Q.Stripe]; if (!S.bBerg || S.Rad <= Fremst || X < K.X || X >= K.X + K.B || Y < S.Topp || Y >= S.Topp + S.Hoyde || !K.Dekt[(S.V + Y - S.Topp) * K.B + X - K.X]) continue;
		const int32 Her = FMath::FloorToInt32(Sted.X / R), Ved = Sted.X - Her * R < R * 0.5 ? -1 : 1; for (const int32 A : {0, Ved, -Ved}) if (const FIntPoint N(Her + A, S.Rad); K.Ruter.Contains(N)) { Fremst = S.Rad; Ut = N; break; }
	}
	return Fremst != MIN_int32;
}
