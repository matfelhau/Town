// Farger og småting som Spill.cpp, Flate.cpp og Verden.cpp deler
#pragma once

#include "Spill.h"

namespace tegning
{
inline double Slump(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
inline FLinearColor Farge(uint32 F, float A = 1.0f) { return UPensel::Farge(F, A); }
inline FLinearColor Gang(const FLinearColor& A, const FLinearColor& B) { return FLinearColor(A.R * B.R, A.G * B.G, A.B * B.B, A.A * B.A); }
inline FLinearColor Klar(FLinearColor F, float A) { F.A = A; return F; }
constexpr uint32 Morkt = 0x18213f, Panelfarge = 0x2b3d68, Gull = 0xffc83d, Rodt = 0xf4554a, Gront = 0x3fbf7a, Blaatt = 0x3f9be8, Krem = 0xfff6dc;
inline const gard::Slag Verktoy[] = {gard::Slag::Aaker, gard::Slag::Lager, gard::Slag::Hus}; // knappene nederst til høyre
inline const TCHAR* const Verktoynavn[] = {TEXT("Field"), TEXT("Storage"), TEXT("House")};
inline const TCHAR* const Varefigur[] = {TEXT("i_0"), TEXT("i_1"), TEXT("i_2"), TEXT("i_3"), TEXT("i_4")};
inline const uint32 Jobbfarge[] = {0x6b7a9e, 0xd8762c, 0x7d8ca8, 0x3f9be8, 0x3fbf7a, 0xe0a92c, 0xb04cae, 0xd8475a, 0x2f8f5b};
constexpr int32 KALDT = gard::VARER, FROST = KALDT + 1, HJERTE = KALDT + 2; // ikoner i boblene ved siden av varene
constexpr double Startlengde = 15.0;
// Tiden på dagen, uansett hvor lang dagen er: 0 om morgenen, 1400 når natten kommer og 1800 når den er over
inline double Klokke(double Tikk) { const double T = FMath::Fmod(Tikk, static_cast<double>(gard::DOGN)); return T < gard::NATT ? T * 1400.0 / gard::NATT : 1400.0 + (T - gard::NATT) * 400.0 / (gard::DOGN - gard::NATT); }
}
