// Småting sidene i byoversikten deler (Byflate.cpp og Raadsflate.cpp)
#pragma once

#include "Tegnehjelp.h"

namespace bytegn
{
using namespace tegning;
inline void Pil(UPensel& P, FVector2D H, const FLinearColor& C) { for (int32 I = 0; I < 4; ++I) P.Flate(H + FVector2D(I, I), FVector2D(1, 7 - 2 * I), C); }
inline void Krystall(UPensel& P, FVector2D M, const FLinearColor& C) { for (int32 I = -4; I <= 4; ++I) P.Flate(M + FVector2D(I, -4 + FMath::Abs(I)), FVector2D(1, 9 - 2 * FMath::Abs(I)), I < 0 ? C : Gang(C, FLinearColor(0.75f, 0.75f, 0.8f))); }
inline FString Kutt(UPensel& P, FString S, double Rom) { if (P.Bredde(S) <= Rom) return S; while (S.Len() && P.Bredde(S + TEXT("...")) > Rom) S.LeftChopInline(1); return S.TrimStartAndEnd() + TEXT("..."); }
inline void Brutt(UPensel& P, const FString& S, FVector2D H, double Rom, int32 Hoyst, const FLinearColor& C) // brutt mellom ordene, og høyst så mange linjer
{
	TArray<FString> Ordene, L; S.ParseIntoArray(Ordene, TEXT(" ")); for (const FString& O : Ordene) { const FString Ny = L.Num() ? L.Last() + TEXT(" ") + O : O; if (L.Num() && P.Bredde(Ny) <= Rom) L.Last() = Ny; else L.Add(O); }
	for (int32 I = 0; I < FMath::Min(Hoyst, L.Num()); ++I) P.Tekst(I == Hoyst - 1 && L.Num() > Hoyst ? Kutt(P, L[I] + TEXT(" ") + L[I + 1], Rom) : L[I], H + FVector2D(0, 13.0 * I), C);
}
}
