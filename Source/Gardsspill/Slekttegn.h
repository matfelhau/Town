// Farger, mål og små merker som slektstreet (Slektflate.cpp) og livshistorien (Livsflate.cpp) deler
#pragma once

#include "Tegnehjelp.h"
#include <string_view>

namespace slekttegn
{
using namespace gard; using namespace gard::slekt; using namespace tegning;
inline constexpr double KORTB = 52.0, KORTH = 65.0, RADH = 79.0, FJES = 46.0, FLATEX = 128.0, FLATEY = 124.0, SIDEKANT = 20.0; // målene i vanlig zoom. FLATEX er bredden på navnene på leddene, og FLATEY toppen av den første raden
inline constexpr double Treskala[] = {0.5, 0.75, 1.0, 1.5, 2.0}; inline constexpr int32 VANLIG = 2; // hjulet går ett hakk om gangen
inline constexpr uint32 Bunnen = 0x1f2a4e, Kortbunn = 0x33467a, Kortborte = 0x2a3252, Kortkant = 0x10142c, Kortstrek = 0x5a668c, Radfarge = 0x202b4f, Stamme = 0xe8c050, Ille = 0xff8a7c;
inline const FLinearColor Svak = Farge(0x8f9cc4);
inline constexpr uint32 Grenfarge[] = {0xf09a4a, 0x4da6ee, 0xb58af0, 0x3fc9a0, 0xf0788a}; // én for hver gren av slekten
inline uint32 Grenen(int32 G) { return G ? Grenfarge[(G - 1) % UE_ARRAY_COUNT(Grenfarge)] : Stamme; }

struct FToppnavn { TArray<FString> Linjer; double Str; }; FToppnavn Toppnavn(const UPensel& P, const FString& N, double Rom); // navnet på byen øverst i krøniken, se Kronikeflate.cpp

// Små merker, tegnet piksel for piksel. X er omrisset, a hovedfargen og b den andre
struct FSmaamerke { const char* Rad[9]; uint32 X, A, B; };
inline const FSmaamerke Dodsmerke = {{"..XXX..", "..XaX..", "XXXaXXX", "XaaaaaX", "XXXaXXX", "..XaX..", "..XaX..", "..XaX..", "..XXX.."}, 0x10142a, 0xb4bfd2, 0}, Dratt = {{"...XX...", "...XaX..", "XXXXaaX.", "XaaaaaaX", "XXXXaaX.", "...XaX..", "...XX..."}, 0x10142a, 0xd8a878, 0};
inline const FSmaamerke Mestermerke = {{"....X....", "...XaX...", "XXXXaXXXX", "XaaaaaaaX", ".XaaaaaX.", "..XaaaX..", ".XaaXaaX.", ".XaXXXaX.", ".XX...XX."}, 0x2a1a10, 0xffd24a, 0}, Husmerke = {{"....X....", "...XaX...", "..XaaaX..", ".XaaaaaX.", "XXaaaaaXX", ".XabbbaX.", ".XabXbaX.", ".XabXbaX.", ".XXXXXXX."}, 0x2a1a10, 0xe8c050, 0x8a5a2c};
inline const FSmaamerke Fodtmerke = {{"....XX...", "..XXbXX..", ".XaabaaX.", "XaaaaaaaX", "XaXaaaXaX", "XaXaaaXaX", "XaaaaaaaX", ".XaXXXaX.", "..XXXXX.."}, 0x2a1a14, 0xf2c08c, 0x8a5a2c}, Uvennmerke = {{"XXX...XXX", "XaaX.XaaX", ".XaaXaaX.", "..XaaaX..", "..XaaaX..", ".XaaXaaX.", "XaaX.XaaX", "XXX...XXX"}, 0x1a1024, 0xe0545c, 0}, Jobbmerke = {{"..XXXX...", ".XaaaaXX.", "XaaaaaabX", ".XXaabXX.", "..XbbX...", "..XbbX...", "..XbbX...", "..XbbX...", "..XXXX..."}, 0x10142a, 0xb4bfd2, 0xb07c44};
inline const FSmaamerke Funnmerke = {{"XXXXX....", "XaaaaXXX.", "XaaaaaaaX", "XaaaaaaaX", "XXXXaaaaX", "Xb..XXXX.", "Xb.......", "Xb.......", "XX......."}, 0x10142a, 0x58c8b0, 0xb07c44}, Hjertemerke = {{".XX.XX.", "XbaXaaX", "XaaaaaX", "XaaaaaX", ".XaaaX.", "..XaX..", "...X..."}, 0x1a1024, 0xf0566c, 0xffb0b8}, Vennmerke = {{".XX.XX.", "XaaXaaX", "XaaaaaX", "XaaaaaX", ".XaaaX.", "..XaX..", "...X..."}, 0x10142a, 0x5fc98a, 0}, Hevnmerke = {{".......XX", "......XaX", ".....XaX.", "....XaX..", ".X.XaX...", "XbXaX....", ".XbX.....", "XbXbX....", ".X.X....."}, 0x1a1024, 0xe8ecf4, 0xd8404c};
inline const FSmaamerke* Merkefor(int32 Slag) // tegnet foran en linje i livshistorien, eller tomt
{
	using person::Minne; switch (Slag)
	{
	case Minne::Fodt: case Minne::Barn: return &Fodtmerke; case Minne::Par: return &Hjertemerke; case Minne::Venn: case Minne::Forsont: case Minne::Meglet: return &Vennmerke; case Minne::Uvenn: case Minne::Fiende: return &Uvennmerke;
	case Linje::Jobb: case Linje::Laget: case Linje::Felt: case Linje::Plantet: case Linje::Levert: return &Jobbmerke; case Linje::Land: return &Funnmerke; case Minne::Mester: case Minne::Talent: return &Mestermerke;
	case Minne::Dode: case Minne::Dod: return &Dodsmerke; case Minne::Mistet: case Linje::Dro: return &Dratt; case Minne::Drepte: case Minne::Sverget: case Minne::Hevnet: return &Hevnmerke; case Minne::Kom: return &Husmerke; default: return nullptr;
	}
}
// det som kan stå på et våpenskjold, i samme rekkefølge som Skjold::Tegnet
inline const FSmaamerke Skjoldmerker[] =
{
	{{".........", "...XXX..X", ".XXaaaXXa", "XaXaaaaaa", "XaaaabaXa", ".XXaaaXXa", "...XXX..X"}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"...XXX...", "..XaaaX..", ".XaaaaaX.", ".XaaabaX.", "XaabaaaaX", "XaaaaabaX", ".XXXbXXX.", "...XbX...", "...XXX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"..XXXXX..", ".XaaaabX.", "XaaaaabX.", "XaaaXXbX.", ".XXX.XbX.", ".....XbX.", ".....XbX.", ".....XbX.", ".....XXX."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"XXXXXXXXX", "XaaaaaaaX", "XaaaaaaaX", "XXXXbXXXX", "...XbX...", "...XbX...", "...XbX...", "...XbX...", "...XXX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"....X....", ".X.XaX.X.", "XaXXaXXaX", ".XaXbXaX.", "XaXXbXXaX", ".XaXbXaX.", "..XXbXX..", "...XbX...", "...XXX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"...XaX...", ".XX.X.XX.", ".XXaaaXX.", "X.aabaa.X", "aXabbbaXa", "X.aabaa.X", ".XXaaaXX.", ".XX.X.XX.", "...XaX..."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"..XXXX...", ".XaaX....", "XaaX.....", "XaaX.....", "XaaaX..XX", "XaaaaXXaX", ".XaaaaaX.", "..XXaXX..", "....X...."}, 0x10142a, 0xfff0c8, 0xd8b878},
	{{"....X....", "...XaX...", "...XaX...", "..XaaaX..", ".XXabaXX.", ".XabbbaX.", "XabbbbbaX", "XbbbbbbbX", "XXXXXXXXX"}, 0x10142a, 0xfff0c8, 0xd8b878},
};
static_assert(UE_ARRAY_COUNT(Skjoldmerker) == Skjold::TEGN); static_assert(Dynasti::KORT == 100);
inline constexpr uint32 Skjoldfarge[] = {0xa03a4c, 0x2f66a0, 0x2f8058, 0x7e4aa6, 0xb07a24, 0x1f8a94, 0x262b40, 0xb8552e}; static_assert(UE_ARRAY_COUNT(Skjoldfarge) == Skjold::FARGER);
inline void Tegnmerke(UPensel& P, const FSmaamerke& M, FVector2D Midt, double St = 1.0)
{
	int32 H = 0, B = 0; for (const char* Rad : M.Rad) if (Rad) { ++H; B = FMath::Max(B, static_cast<int32>(std::string_view(Rad).size())); }
	const FVector2D S(FMath::RoundToDouble(Midt.X - B * St * 0.5), FMath::RoundToDouble(Midt.Y - H * St * 0.5));
	for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; M.Rad[Y][X];) { const char C = M.Rad[Y][X]; int32 L = 1; while (M.Rad[Y][X + L] == C) ++L; if (C != '.') P.Flate(S + FVector2D(X, Y) * St, FVector2D(L, 1) * St, Farge(C == 'X' ? M.X : C == 'a' ? M.A : M.B)); X += L; }
}


// Pergamentet livshistorien og krøniken står på: lyst på midten, mørkere og mer slitt mot kantene, med korn som alltid er det samme
inline constexpr uint32 Blekk = 0x3a2a26, Blekksvak = 0x7d684e, Blekkrod = 0x9c3830, Blekkstrek = 0x4a352c, Tidsfarge[] = {0x4a7a3c, 0x96701c, 0xa85428, 0x4a6a94};
inline const TCHAR* const Tidsnavn[] = {TEXT("Spring"), TEXT("Summer"), TEXT("Autumn"), TEXT("Winter")};
inline void Pergament(UPensel& P, FVector2D H, FVector2D St)
{
	P.Flate(H + FVector2D(-1, 3), St + FVector2D(2, 0), Farge(0x0a0e1e, 0.6f)); P.Flate(H, St, Farge(0x8a7450)); P.Flate(H + FVector2D(1, 1), St - FVector2D(2, 2), Farge(0xd2be94));
	for (int32 I = 0; I < 260; ++I) { const FVector2D S(Slump(I, 1) * (St.X - 16.0) + 4.0, Slump(I, 2) * (St.Y - 8.0) + 3.0); P.Flate(H + FVector2D(FMath::RoundToDouble(S.X), FMath::RoundToDouble(S.Y)), FVector2D(1.0 + FMath::FloorToDouble(Slump(I, 3) * 8.0), 1), Farge(I % 2 ? 0xe6d6b0 : 0xb49c70, 0.28f)); }
	for (int32 I = 0; I < 12; ++I) { const double D = 1.0 + I; const FLinearColor C = Farge(0x6e5530, 0.24f * static_cast<float>(FMath::Exp(-I / 4.5))); const FVector2D S = H + FVector2D(D, D), B = St - FVector2D(D, D) * 2.0; P.Flate(S, FVector2D(B.X, 1), C); P.Flate(S + FVector2D(0, B.Y - 1.0), FVector2D(B.X, 1), C); P.Flate(S + FVector2D(0, 1), FVector2D(1, B.Y - 2.0), C); P.Flate(S + FVector2D(B.X - 1.0, 1), FVector2D(1, B.Y - 2.0), C); }
}
inline void Blekkors(UPensel& P, FVector2D Midt) { P.Flate(Midt + FVector2D(-1, -6), FVector2D(1.5, 12), Farge(Blekkstrek)); P.Flate(Midt + FVector2D(-4, -3), FVector2D(7.5, 1.5), Farge(Blekkstrek)); }

inline FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
inline FString Dager(int32 N) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? TEXT("day") : TEXT("days")); }
inline FString Alderen(int32 N) { const int32 A = N / (4 * AARSDAGER); return A < 1 ? Dager(N) : FString::Printf(TEXT("%d %s"), A, A == 1 ? TEXT("year") : TEXT("years")); } // en på under et år er så mange dager
}
