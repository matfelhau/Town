// Bildet av en by i «Other towns»: et lite utsnitt av stedet slik bygda kjenner det, tegnet med de samme husene, trærne og menneskene som i verdenen.
// Hvor det er plass, regnes ut i Kjerne/Byskjerm.cpp. Er byen utenfor synet, står det slik det så ut sist noen var der.
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double MAAL = 0.34; // hvor stort verdenen vises, mot flaten
constexpr uint32 RAMMEN = 0x3a4a78, BUNN = 0x10182f;
}

void ASkog::TegnBybilde()
{
	FVector2D H, St; const int32 By = Nabotegning.Bildet(H, St); if (By < 0 || By >= static_cast<int32>(Bygd.utland.byer.size())) return;
	const nabo::By& B = Bygd.utland.byer[static_cast<size_t>(By)]; const FIntPoint Torg(B.x + Bygd.HjorneX(), B.y + Bygd.HjorneY()); if (Ukjent(Torg.X, Torg.Y)) return; P->Flate(H - 1.0, St + 2.0, Farge(RAMMEN)); P->Flate(H, St, Farge(BUNN));
	// kameraet stilles slik at den tetteste delen av byen havner i ruten, og alt utenfor kuttes bort
	const double K = P->Vindu.Y / FMath::Max(1.0, Vindu.Y), F = Flateskala() * K, S = F * MAAL; const FVector2D Halv = St * 0.5 / MAAL, Punkt = (H + St * 0.5) * F - P->Vindu * 0.5; FVector2D Sted = (FVector2D(Torg) + 0.5) * R;
	P->Kamera(Sted - Punkt / S, S); Bybilde.Finn(Nabosyn); Sted += Bybilde.Tettest(By, Halv * 2.0 / R) * R; P->Kamera(Sted - Punkt / S, S); P->Kutt(Sted - Halv, Halv * 2.0);

	const auto Land = [this](int32 X, int32 Y) { return Landet(X, Y); }; const auto Strom = [this](int32 X, int32 Y) { return Stromen(X, Y); }; const auto Strand = [this](int32 X, int32 Y) { return Strandbredde(X, Y); }; const auto Lyset = [this](double X, double Y) { return Lys(X, Y); };
	FIntRect Del(0, 0, Bygd.B, Bygd.H); Del.InflateRect(KANT); P->Land(FLand{Land, Strom, Strand}, Del, Lyset, Sno, Tid); Bybilde.Bakke(Nabosyn);
	struct FStaar { double Y; int32 Nr; FIntPoint Tre; }; TArray<FStaar> Q; const FIntRect Rute = P->Synlig();
	Bybilde.Samle(Nabosyn, [&Q](double Y, int32 Nr) { Q.Add({Y, Nr, FIntPoint(0, 0)}); });
	for (int32 Y = Rute.Min.Y; Y < Rute.Max.Y + 5; ++Y) for (int32 X = Rute.Min.X - 2; X < Rute.Max.X + 2; ++X) if (const Ting* T = X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H ? Bygd.Paa(X, Y) : nullptr; T && T->slag == Slag::Tre && !Bybilde.Ryddet(X, Y) && !Ukjent(X, Y)) Q.Add({Trefot(*T).Y, -1, FIntPoint(X, Y)});
	Q.Sort([](const FStaar& A, const FStaar& C) { return A.Y < C.Y; });
	for (const FStaar& A : Q) if (A.Nr >= 0) Bybilde.Tegn(Nabosyn, A.Nr); else { const Ting& T = *Bygd.Paa(A.Tre.X, A.Tre.Y); TegnTre(Trefot(T), T.x * 131 + T.y * 17, Planteart(T.x, T.y), 0.0, 0.0, 1.0f, true); }
	// der ingen har vært, er det tåke her også
	P->Taake([this](int32 X, int32 Y) { float T = 0.0f; for (int32 J = -1; J < 1; ++J) for (int32 I = -1; I < 1; ++I) T += Ukjent(X + I, Y + J) ? 0.25f : 0.0f; return T; }, FMath::Lerp(Daglys, FLinearColor::White, 0.25f));
	P->Slutt(); P->Kamera(P->Vindu * 0.5 / F, F);
}
