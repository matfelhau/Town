#include "Kartbilde.h"
#include "Pensel.h"
#include "Kjerne/Kart.h"

using namespace gard;

namespace
{
constexpr double TID = 0.0007;               // sekunder av hvert bilde som går til kartet når det står åpent
constexpr double MINST_RUTER = 78.0;         // bredden på utsnittet når bygda er ny
constexpr double LUFT = 10.0, VEKST = 0.08;  // ruter ukjent land rundt det kjente, og hvor stor del av bredden det minst er. Kartet står stille mens det er åpent, så nytt land skal ha plass
constexpr int32 G = 6;                       // punkter mellom hvert sted der et navn prøves
constexpr int32 NAVN_PLASS = 48;              // punkter et område må ha hver vei for å få navnet sitt på kartet

enum EForm : uint8 { GRAN, LOV, PALME, KAKTUS, DAUD };
struct FArt { const TCHAR* Navn; EForm Form; uint32 Krone, Lys; }; // i samme rekkefølge som Biom
const FArt ARTENE[] = {
	{TEXT("Forest"), GRAN, 0x164a3c, 0x2f7d55}, {TEXT("Meadow"), LOV, 0x2c6a35, 0x5a9c43}, {TEXT("Mountains"), GRAN, 0x2b4a4c, 0x4c7a70}, {TEXT("Bog"), LOV, 0x3c2a5e, 0x7650a0}, {TEXT("Leafy wood"), LOV, 0x9c4a24, 0xdc8636},
	{TEXT("Coast"), PALME, 0x2a6a4a, 0x58a860}, {TEXT("Tundra"), GRAN, 0x335a5c, 0x6a9a94}, {TEXT("Flower grove"), LOV, 0xa04a7c, 0xe58fb4}, {TEXT("Canyon"), KAKTUS, 0x3f6b3c, 0x7ba050}, {TEXT("Ashlands"), DAUD, 0x2c2830, 0x5a525c}, {TEXT("Giant forest"), GRAN, 0x10402c, 0x2a7046}, {TEXT("Desert"), KAKTUS, 0x3f7a4c, 0x86b45c},
	{TEXT("Rainforest"), PALME, 0x0f5a3a, 0x35a058}, {TEXT("Hot springs"), DAUD, 0x6a5a4c, 0xb8a48c}, {TEXT("Salt flats"), DAUD, 0x7a6a68, 0xc4b0a8}};
static_assert(UE_ARRAY_COUNT(ARTENE) == ALLE_BIOMER);

// Tegnene. Tallet er tonen i lista som følger med, og punktum er gjennomsiktig. 0 er alltid omrisset
const TCHAR* const T_GRAN[] = {TEXT("...0..."), TEXT("..020.."), TEXT("..021.."), TEXT(".02210."), TEXT(".01110."), TEXT("0221110"), TEXT("0011100"), TEXT("..000..")};
const TCHAR* const T_LOV[] = {TEXT("..000.."), TEXT(".02210."), TEXT("0222110"), TEXT("0221110"), TEXT("0111110"), TEXT(".00100."), TEXT("...0...")};
const TCHAR* const T_PALME[] = {TEXT(".00.00."), TEXT("0220120"), TEXT("0112110"), TEXT(".00300."), TEXT("...30.."), TEXT("..030..")};
const TCHAR* const T_KAKTUS[] = {TEXT("..00.."), TEXT(".0210."), TEXT("002100"), TEXT("022110"), TEXT(".0210."), TEXT(".0210."), TEXT("..00..")};
const TCHAR* const T_DAUD[] = {TEXT("0...0."), TEXT(".0.0.0"), TEXT("..020."), TEXT("..00.."), TEXT("..00..")};
const TCHAR* const T_SMAA[] = {TEXT(".00."), TEXT("0220"), TEXT("0110"), TEXT(".00.")};
const TCHAR* const T_SMAAGRAN[] = {TEXT("..0.."), TEXT(".020."), TEXT(".021."), TEXT("02110"), TEXT(".000.")};
const TCHAR* const T_BERG[] = {TEXT("...000.."), TEXT("..02210."), TEXT(".0222110"), TEXT("02221110"), TEXT("02111110"), TEXT(".000000.")};
const TCHAR* const T_HUS[] = {TEXT("..000000000.."), TEXT(".0222222220.."), TEXT(".02222222210."), TEXT("0222222222110"), TEXT("0111111111110"), TEXT("0000000000000"), TEXT(".03343543430."), TEXT(".03343543430."), TEXT(".00000000000.")};
const TCHAR* const T_LAGER[] = {TEXT(".0000000000."), TEXT("022222222210"), TEXT("011111111110"), TEXT("000000000000"), TEXT(".0303303030."), TEXT(".0303303030."), TEXT(".0000000000.")};
const TCHAR* const T_BAAL[] = {TEXT("..0.."), TEXT(".020."), TEXT("02320"), TEXT("01310"), TEXT(".000.")};

FColor Tone(uint32 F) { return FColor(static_cast<uint8>(F >> 16), static_cast<uint8>(F >> 8), static_cast<uint8>(F)); }
FColor Gang(FColor C, double M) { const auto K = [M](uint8 V) { return static_cast<uint8>(FMath::Clamp(V * M, 0.0, 255.0)); }; return FColor(K(C.R), K(C.G), K(C.B)); }
FColor Bland(FColor A, FColor B, double V) { const auto K = [V](uint8 C, uint8 D) { return static_cast<uint8>(C + (D - C) * V); }; return FColor(K(A.R, B.R), K(A.G, B.G), K(A.B, B.B)); }
double Terning(int32 X, int32 Y, uint32 Fro) { uint32 H = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + Fro * 2246822519u; H = (H ^ (H >> 13)) * 1274126177u; return ((H ^ (H >> 16)) & 0xffff) / 65536.0; }
}

FBox2D FKartbilde::Utsnitt(const FIntRect& Kjent, FVector2D Ramme)
{
	const FVector2D Midt = FVector2D(Kjent.Min + Kjent.Max) * 0.5; const double Luft = FMath::Max(LUFT, VEKST * FMath::Max(Kjent.Width(), Kjent.Height())), B = FMath::Max3(MINST_RUTER, Kjent.Width() + 2.0 * Luft, (Kjent.Height() + 2.0 * Luft) * Ramme.X / Ramme.Y); const FVector2D Halv(B * 0.5, B * 0.5 * Ramme.Y / Ramme.X);
	return FBox2D(Midt - Halv, Midt + Halv);
}

void FKartbilde::Start(const FBox2D& Utsnitt_, FIntPoint Str)
{
	Syn = Utsnitt_; Storrelse = Str; Punkt = Str.X / (Syn.Max.X - Syn.Min.X); Slag.SetNumUninitialized(Str.X * Str.Y); Farger.SetNumUninitialized(Str.X * Str.Y); Rad = 0;
}

FIntPoint FKartbilde::Punktet(FVector2D V) const { return FIntPoint(FMath::FloorToInt32((V.X - Syn.Min.X) * Punkt), FMath::FloorToInt32((V.Y - Syn.Min.Y) * Punkt)); }

bool FKartbilde::Kjent(FIntPoint Rute) const { const FIntPoint F = Punktet(FVector2D(Rute) + 0.5); return F.X >= 0 && F.Y >= 0 && F.X < Storrelse.X && F.Y < Storrelse.Y && !(Slag[F.Y * Storrelse.X + F.X] & FLand::UKJENT); }

void FKartbilde::Lag(UPensel& P, const FKartland& L, const FBox2D& Utsnitt_, FIntPoint Str)
{
	Start(Utsnitt_, Str); while (!Ett(P, L)) {}
}

void FKartbilde::Videre(UPensel& P, const FKartland& L, const FBox2D& Utsnitt_, FIntPoint Str)
{
	if (Str != Storrelse) { Lag(P, L, Utsnitt_, Str); return; }
	if (Rad < 0) Start(Utsnitt_, Str); // landet kan ha vokst siden sist
	const double Slutt = FPlatformTime::Seconds() + TID; while (!Ett(P, L) && FPlatformTime::Seconds() < Slutt) {}
}

// Først landet rad for rad, så fargene, tegnene og navnene, og til slutt byttes bildet. Ingen av delene tar lang tid alene, uansett hvor mye land som er kjent
bool FKartbilde::Ett(UPensel& P, const FKartland& L)
{
	const int32 H = Storrelse.Y, Tegn = FMath::DivideAndRoundUp(H, Tegnrute().Y), Navner = H / G; int32 I = Rad++;
	if (I < H) { Land(L, I); return false; }
	if ((I -= H) < H) { Farg(L, I); return false; }
	if ((I -= H) == 0) { Veiene(L); Tegnstart(L); return false; }
	if ((I -= 1) < Tegn) { Tegnrad(L, I); return false; }
	if ((I -= Tegn) == 0) { Tegnhus(L, MAX_int32); Navnstart(); return false; }
	if ((I -= 1) < Navner) { Navnrad(I); return false; }
	Navnslutt(); P.SettKart(Farger, Storrelse.X, Storrelse.Y); Vist = Syn; Rad = -1; return true;
}

// Hva slags land hvert punkt er. Grensene bølger litt, så rutene ikke synes
void FKartbilde::Land(const FKartland& L, int32 Y)
{
	const double Sving = FMath::Clamp((Punkt - 1.5) / 3.0, 0.0, 1.0);
	for (int32 X = 0; X < Storrelse.X; ++X)
	{
		const double Fx = Syn.Min.X + (X + 0.5) / Punkt, Fy = Syn.Min.Y + (Y + 0.5) / Punkt;
		const double Dx = Sving * ((FBakke::Stoy(Fx * 0.55, Fy * 0.55, 611) - 0.5) * 1.3 + (Terning(X, Y, 3) - 0.5) * 0.12), Dy = Sving * ((FBakke::Stoy(Fx * 0.55, Fy * 0.55, 612) - 0.5) * 1.3 + (Terning(X, Y, 4) - 0.5) * 0.12);
		const uint8 N = L.Paa(FMath::FloorToInt32(Fx + Dx), FMath::FloorToInt32(Fy + Dy)); Slag[Y * Storrelse.X + X] = N & FLand::UKJENT ? FLand::UKJENT : N;
	}
}

void FKartbilde::Farg(const FKartland& L, int32 Y)
{
	const int32 B = Storrelse.X, H = Storrelse.Y; const auto Er = [&](int32 X, int32 Q) { return Slag[FMath::Clamp(Q, 0, H - 1) * B + FMath::Clamp(X, 0, B - 1)]; };
	const auto Nabo = [&](int32 X, int32 D, uint8 Maske, bool bHar) { for (const FIntPoint V : {FIntPoint(D, 0), FIntPoint(-D, 0), FIntPoint(0, D), FIntPoint(0, -D)}) if (((Er(X + V.X, Y + V.Y) & Maske) != 0) == bHar) return true; return false; };
	const FColor Hav = L.Bakke.Farge(FBakke::ARTER - 1, false), Jord = L.bVinter ? FColor(0x9a, 0xa4, 0xc0) : FColor(0xb8, 0x94, 0x62);
	for (int32 X = 0; X < B; ++X)
	{
		const uint8 N = Er(X, Y); FColor Q; const double Fx = Syn.Min.X + (X + 0.5) / Punkt, Fy = Syn.Min.Y + (Y + 0.5) / Punkt;
		if (N & FLand::UKJENT)
		{
			// ukjent land er mørkt, med lange, rolige drag i tre toner. Litt lysere helt inntil det kjente
			const double S = FBakke::Stoy(X * 0.012 + Y * 0.01, Y * 0.075, 620) + (Terning(X, Y, 5) - 0.5) * 0.05; Q = Tone(S > 0.62 ? 0x24315a : S > 0.44 ? 0x212d54 : 0x1e294e);
			if (Nabo(X, 1, FLand::UKJENT, false)) Q = Tone(0x121a36); else if (Nabo(X, 3, FLand::UKJENT, false)) Q = Bland(Q, Tone(0x3a4c7c), 0.45);
		}
		else if (N & (FLand::VANN | FLand::VAD))
		{
			constexpr uint8 Vaatt = FLand::VANN | FLand::VAD | FLand::UKJENT; const bool bDrag = Y % 6 == 0 && FMath::Frac((X + Terning(Y, 1, 7) * 40.0) / 21.0) < 0.16 && Terning(X / 21, Y, 8) < 0.7;
			if (N & FLand::VAD) Q = Bland(Hav, Tone(0xc8d8b0), 0.45); else Q = Nabo(X, 3, Vaatt, false) ? Bland(Hav, Tone(0x7cc4e0), 0.42) : bDrag ? Bland(Hav, FColor::White, 0.38) : Hav;
			if (Nabo(X, 1, Vaatt, false)) Q = L.bVinter ? Tone(0xf4f8ff) : Tone(0xf0e2b6); // strandlinjen
			else if (L.bVinter && FBakke::Stoy(Fx * 0.6, Fy * 0.6, 630) > 0.66) Q = Tone(0xc4d6ee); // isflak
		}
		else
		{
			const double S = FBakke::Stoy(Fx * 0.28, Fy * 0.34, 640) * 0.7 + Terning(X, Y, 9) * 0.3; Q = L.Bakke.Farge(N & FLand::BIOM, L.bVinter); Q = Gang(Q, S > 0.60 ? 1.07 : S < 0.38 ? 0.92 : 1.0);
			// bare de tydelige stiene, og med myke kanter, så de ser ut som streker på et kart og ikke ruter
			const int32 I = FMath::FloorToInt32(Fx - 0.5), J = FMath::FloorToInt32(Fy - 0.5); const double Au = Fx - 0.5 - I, Bu = Fy - 0.5 - J; const auto V = [&](int32 P, int32 R) { const int32 W = L.Slitt(P, R); return W > 165 ? static_cast<double>(W) : 0.0; };
			const double Slitt = (V(I, J) * (1.0 - Au) + V(I + 1, J) * Au) * (1.0 - Bu) + (V(I, J + 1) * (1.0 - Au) + V(I + 1, J + 1) * Au) * Bu;
			if (Slitt > 115.0 + 90.0 * (FBakke::Stoy(Fx * 1.6, Fy * 1.6, 650) - 0.5)) Q = Bland(Q, Jord, Slitt > 205.0 ? 0.78 : 0.6);
			if (Nabo(X, 1, FLand::UKJENT, true)) Q = Gang(Q, 0.62);
		}
		Q.A = 255; Farger[Y * B + X] = Q;
	}
}

void FKartbilde::Stempel(const TCHAR* const* Rader, int32 Hoyde, FIntPoint Fot, const FColor* Toner)
{
	const int32 Z = Forstorr, Bredde = FCString::Strlen(Rader[0]) * Z; Hoyde *= Z;
	for (int32 J = 0; J < Hoyde; ++J) for (int32 I = 0; I < Bredde; ++I)
	{
		const TCHAR C = Rader[J / Z][I / Z]; const int32 X = Fot.X - Bredde / 2 + I, Y = Fot.Y - Hoyde + 1 + J; if (C == TEXT('.') || X < 0 || Y < 0 || X >= Storrelse.X || Y >= Storrelse.Y) continue;
		FColor& Q = Farger[Y * Storrelse.X + X]; Q = Toner[C - TEXT('0')]; Q.A = 255;
	}
}

// Steinveier og bruer er sammenhengende streker med mørk kant, fra midten av en rute til midten av den neste
void FKartbilde::Veiene(const FKartland& L)
{
	struct FStrek { FVector2D Fra, Til; bool bBru; }; TArray<FStrek> Alle; constexpr FIntPoint NABOER[] = {{1, 0}, {0, 1}, {1, 1}, {-1, 1}};
	const auto Er = [&L](int32 X, int32 Y) { return L.Paa(X, Y) & FLand::UKJENT ? EKartvei::Ingen : L.Lagt(X, Y); }; const auto Til = [this](int32 X, int32 Y) { return (FVector2D(X + 0.5, Y + 0.5) - Syn.Min) * Punkt; };
	TArray<FIntPoint> Ruter; L.Lagteruter(Ruter); const FBox2D Rundt(Syn.Min - FVector2D(2.0, 2.0), Syn.Max + FVector2D(1.0, 1.0));
	for (const FIntPoint P : Ruter)
	{
		if (P.X < Rundt.Min.X || P.Y < Rundt.Min.Y || P.X > Rundt.Max.X || P.Y > Rundt.Max.Y) continue;
		const int32 X = P.X, Y = P.Y; const EKartvei Her = Er(X, Y); if (Her == EKartvei::Ingen) continue; Alle.Add({Til(X, Y), Til(X, Y), Her == EKartvei::Bru});
		for (const FIntPoint D : NABOER)
		{
			const EKartvei Der = Er(X + D.X, Y + D.Y); if (Der == EKartvei::Ingen || (D.X && D.Y && (Er(X + D.X, Y) != EKartvei::Ingen || Er(X, Y + D.Y) != EKartvei::Ingen))) continue; // ikke på skrå der veien går rundt hjørnet
			Alle.Add({Til(X, Y), Til(X + D.X, Y + D.Y), Her == EKartvei::Bru || Der == EKartvei::Bru});
		}
	}
	Streker = Alle.Num(); const double Halv = FMath::Clamp(Punkt * 0.2, 0.8, 4.0); const FColor Kant = Tone(0x2a2c3c), Stein = Tone(L.bVinter ? 0xa3abc0 : 0xc9c4b8), Tre = Tone(0xb87840), Sprekk = Tone(0x7c4a28);
	for (const bool bFyll : {false, true}) for (const FStrek& S : Alle)
	{
		const double H = Halv + (bFyll ? 0.0 : 1.0); const FVector2D D = S.Til - S.Fra; const double Lang = D.SizeSquared();
		for (int32 Y = FMath::Max(0, FMath::FloorToInt32(FMath::Min(S.Fra.Y, S.Til.Y) - H)); Y < FMath::Min(Storrelse.Y, FMath::CeilToInt32(FMath::Max(S.Fra.Y, S.Til.Y) + H)); ++Y) for (int32 X = FMath::Max(0, FMath::FloorToInt32(FMath::Min(S.Fra.X, S.Til.X) - H)); X < FMath::Min(Storrelse.X, FMath::CeilToInt32(FMath::Max(S.Fra.X, S.Til.X) + H)); ++X)
		{
			const FVector2D Q = FVector2D(X + 0.5, Y + 0.5) - S.Fra; const double T = Lang > 0.0 ? FMath::Clamp((Q.X * D.X + Q.Y * D.Y) / Lang, 0.0, 1.0) : 0.0; if ((Q - D * T).SizeSquared() > H * H) continue;
			FColor& F = Farger[Y * Storrelse.X + X]; F = !bFyll ? Kant : !S.bBru ? Stein : (FMath::Abs(D.X) >= FMath::Abs(D.Y) ? X : Y) % 3 == 0 ? Sprekk : Tre; F.A = 255;
		}
	}
}

// Trær og berg står for flere av dem i landet når det er langt ut, så det er like luftig uansett hvor mye kartet viser
FIntPoint FKartbilde::Tegnrute() const { const int32 Z = Punkt < 8.0 ? 1 : 2; return Punkt < 3.0 ? FIntPoint(5, 4) : FIntPoint(9 * Z, 7 * Z); }

void FKartbilde::Tegnstart(const FKartland& L)
{
	Forstorr = Punkt < 8.0 ? 1 : 2; /* tegnene blir dobbelt så store når man er tett på */
	// jordene ligger flatt, under alt annet
	for (const FIntRect& T : L.Aakre) for (int32 Y = T.Min.Y; Y < T.Max.Y; ++Y) for (int32 X = T.Min.X; X < T.Max.X; ++X)
	{
		const FIntPoint A = Punktet(FVector2D(X, Y)), C = Punktet(FVector2D(X + 1, Y + 1)); for (int32 J = FMath::Max(0, A.Y); J < FMath::Min(C.Y, Storrelse.Y); ++J) for (int32 I = FMath::Max(0, A.X); I < FMath::Min(C.X, Storrelse.X); ++I) { FColor& Q = Farger[J * Storrelse.X + I]; Q = Tone(J % 3 == 0 ? 0x4c2f2c : I % 4 == 1 && J % 3 == 1 ? 0x6fa04c : 0x7a5040); Q.A = 255; }
	}
	Husene.Reset(); Nestehus = 0; for (const FKarthus& Q : L.Hus) Husene.Add({Punktet(Q.Fot), Q.Hva, 0}); Husene.StableSort([](const FStaar& A, const FStaar& C) { return A.Fot.Y < C.Fot.Y; });
}

// Husene som står lenger bak enn Til
void FKartbilde::Tegnhus(const FKartland& L, int32 Til) { for (; Nestehus < Husene.Num() && Husene[Nestehus].Fot.Y < Til; ++Nestehus) Sett(Husene[Nestehus], L.bVinter); }

// Ingen rad med trær når ned i den neste, så alt settes bakfra selv om det tas en rad om gangen
void FKartbilde::Tegnrad(const FKartland& L, int32 J)
{
	const FIntPoint C = Tegnrute(); TArray<FStaar> Alle;
	for (int32 I = 0; I * C.X < Storrelse.X; ++I)
	{
		const FIntPoint F(FMath::FloorToInt32((I + 0.25 + 0.5 * Terning(I, J, 21) + (J % 2) * 0.5) * C.X), FMath::FloorToInt32((J + 0.3 + 0.6 * Terning(I, J, 22)) * C.Y)); if (F.X >= Storrelse.X || F.Y >= Storrelse.Y) continue;
		const uint8 N = Slag[F.Y * Storrelse.X + F.X]; if (N & (FLand::UKJENT | FLand::VANN | FLand::VAD)) continue;
		const EKarttegn H = L.Staar(FMath::FloorToInt32(Syn.Min.X + (F.X + 0.5) / Punkt), FMath::FloorToInt32(Syn.Min.Y + (F.Y + 0.5) / Punkt)); if (H != EKarttegn::Tre && H != EKarttegn::Berg) continue;
		if (Husene.ContainsByPredicate([&](const FStaar& Q) { const FIntPoint D = Q.Fot - F; return FMath::Abs(D.X) < 10 * Forstorr && D.Y > -4 * Forstorr && D.Y < 13 * Forstorr; })) continue; // husene skal synes
		Alle.Add({F, H, FMath::Min(N & FLand::BIOM, ALLE_BIOMER - 1)});
	}
	Alle.StableSort([](const FStaar& A, const FStaar& B) { return A.Fot.Y < B.Fot.Y; }); for (const FStaar& A : Alle) { Tegnhus(L, A.Fot.Y); Sett(A, L.bVinter); }
}

void FKartbilde::Sett(const FStaar& A, bool bVinter)
{
	const bool bSmaa = Punkt < 3.0; const FColor Kant = Tone(0x141a34), Sno = Tone(0xeef4ff);
#define STEMPLE(T, ...) { const FColor F[] = {Kant, __VA_ARGS__}; Stempel(T, UE_ARRAY_COUNT(T), A.Fot, F); }
	switch (A.Hva)
	{
	case EKarttegn::Tre: { const FArt& K = ARTENE[A.Art]; const FColor M = Tone(K.Krone), S = bVinter && K.Form != KAKTUS ? Sno : Tone(K.Lys), O = Gang(M, 0.45); const FColor F[] = {O, M, S, Tone(0x7a5236)};
		if (bSmaa && K.Form == GRAN) Stempel(T_SMAAGRAN, UE_ARRAY_COUNT(T_SMAAGRAN), A.Fot, F); else if (bSmaa) Stempel(T_SMAA, UE_ARRAY_COUNT(T_SMAA), A.Fot, F); else if (K.Form == GRAN) Stempel(T_GRAN, UE_ARRAY_COUNT(T_GRAN), A.Fot, F); else if (K.Form == LOV) Stempel(T_LOV, UE_ARRAY_COUNT(T_LOV), A.Fot, F); else if (K.Form == PALME) Stempel(T_PALME, UE_ARRAY_COUNT(T_PALME), A.Fot, F); else if (K.Form == KAKTUS) Stempel(T_KAKTUS, UE_ARRAY_COUNT(T_KAKTUS), A.Fot, F); else Stempel(T_DAUD, UE_ARRAY_COUNT(T_DAUD), A.Fot, F); break; }
	case EKarttegn::Berg: if (bSmaa) { const FColor F[] = {Tone(0x39415c), Tone(0x7c86a4), bVinter ? Sno : Tone(0xb8c2d8)}; Stempel(T_SMAA, UE_ARRAY_COUNT(T_SMAA), A.Fot, F); } else { const FColor F[] = {Tone(0x2a3150), Tone(0x6e7898), bVinter ? Sno : Tone(0xb4bed6)}; Stempel(T_BERG, UE_ARRAY_COUNT(T_BERG), A.Fot, F); } break;
	case EKarttegn::Hus: STEMPLE(T_HUS, Tone(0xa8392e), bVinter ? Sno : Tone(0xe0563c), Tone(0xf0dcb0), Tone(0xffc83d), Tone(0x5a3428)) break;
	case EKarttegn::Hytte: STEMPLE(T_HUS, Tone(0x2f6a48), bVinter ? Sno : Tone(0x4d9a5c), Tone(0xb88858), Tone(0xffc83d), Tone(0x5a3428)) break;
	case EKarttegn::Skole: STEMPLE(T_HUS, Tone(0x33588c), bVinter ? Sno : Tone(0x4f80bd), Tone(0xf0dcb0), Tone(0xffc83d), Tone(0x5a3428)) break;
	case EKarttegn::Kro: STEMPLE(T_HUS, Tone(0x8a5f24), bVinter ? Sno : Tone(0xd9a441), Tone(0xf0dcb0), Tone(0xffc83d), Tone(0x2a8450)) break;
	case EKarttegn::Lager: STEMPLE(T_LAGER, Tone(0xa87a34), bVinter ? Sno : Tone(0xdcb050), Tone(0x8a5a38)) break;
	case EKarttegn::Baal: STEMPLE(T_BAAL, Tone(0xe0563c), Tone(0xff9a3c), Tone(0xffe07a)) break;
	default: break;
	}
#undef STEMPLE
}

// Navnet står der den største ledige firkanten av samme land er, og bare når det er plass til det
void FKartbilde::Navnstart() { Side.Init(0, (Storrelse.X / G) * (Storrelse.Y / G)); Best.Init(0, ALLE_BIOMER); Midt.Init(FVector2D::ZeroVector, ALLE_BIOMER); }

void FKartbilde::Navnrad(int32 Y)
{
	const int32 B = Storrelse.X / G; for (int32 X = 0; X < B; ++X)
	{
		const uint8 N = Slag[(Y * G + G / 2) * Storrelse.X + X * G + G / 2]; if (N & (FLand::UKJENT | FLand::VANN | FLand::VAD) || (N & FLand::BIOM) >= ALLE_BIOMER) continue;
		const FVector2D Her = FVector2D(X + 0.5, Y + 0.5) * G; if (Husene.ContainsByPredicate([&](const FStaar& Q) { return FMath::Abs(Q.Fot.X - Her.X) < 22.0 && FMath::Abs(Q.Fot.Y - 8.0 - Her.Y) < 22.0; })) continue; // navnet skal ikke stå oppå husene
		const auto Samme = [&](int32 I, int32 J) { return I >= 0 && J >= 0 && (Slag[(J * G + G / 2) * Storrelse.X + I * G + G / 2] & ~FLand::VAD) == N ? Side[J * B + I] : 0; };
		const int32 S = Side[Y * B + X] = 1 + FMath::Min3(Samme(X - 1, Y), Samme(X, Y - 1), Samme(X - 1, Y - 1)); if (const int32 A = N & FLand::BIOM; S > Best[A]) { Best[A] = S; Midt[A] = FVector2D(X + 1 - S * 0.5, Y + 1 - S * 0.5) * G; }
	}
}

void FKartbilde::Navnslutt() { Navn.Reset(); for (int32 A = 0; A < ALLE_BIOMER; ++A) if (Best[A] * G >= NAVN_PLASS) Navn.Add({Midt[A], ARTENE[A].Navn}); }
