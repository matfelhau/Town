// Gravene i bygda: de står der reglene har lagt dem, familien legger en krans det første året, og et klikk viser livet til den som ligger der
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 KRANS = 4 * AARSDAGER; // så mange dager etterpå ligger kransen der
const TCHAR* const STEINER[] = {TEXT("grav0"), TEXT("grav1"), TEXT("grav2")};
bool Naer(const Folk& F, const familie::Person& D) { return F.mor == D.id || F.far == D.id || F.partner == D.id || D.mor == F.id || D.far == F.id || D.partner == F.id; }
}

FVector2D ASkog::Gravfot(int32 I) const { const livslop::Grav& G = Bygd.graver[I]; return FVector2D((G.x + 0.5) * R, (G.y + 0.9) * R); }
bool ASkog::Gravsynlig(int32 I) const { const livslop::Grav& G = Bygd.graver[I]; return Bygd.Kjent(G.x, G.y) && !Bygd.Paa(G.x, G.y); } // er det bygd der siden, eller har et tre vokst opp, synes den ikke

void ASkog::TegnGrav(int32 I)
{
	const livslop::Grav& G = Bygd.graver[I]; const FVector2D Fot = Gravfot(I); FStil S; S.Tone = Lys(Fot.X, Fot.Y); P->Figur(STEINER[G.hvem.id % 3], Sno > 0.3, Fot, S);
	if (Bygd.Dag() - G.dag < KRANS && std::any_of(Bygd.folk.begin(), Bygd.folk.end(), [&G](const Folk& F) { return Naer(F, G.hvem); })) P->Figur(TEXT("gravkrans"), Fot, S);
}

int32 ASkog::GravUnder(FVector2D Skjerm) const
{
	if (Start > 0.0 || bMeny || bKart || Valgt || Dra != EDra::Ingen || Skjerm.X < 0.0 || PaaFlate(Skjerm) || FolkUnder(Skjerm)) return -1;
	const FVector2D M = TilVerden(Skjerm); for (int32 I = static_cast<int32>(Bygd.graver.size()) - 1; I >= 0; --I) if (const FVector2D D = M - Gravfot(I); FMath::Abs(D.X) < 15.0 && D.Y < 4.0 && D.Y > -36.0 && Gravsynlig(I)) return I;
	return -1;
}

void ASkog::Gravboks(int32 I)
{
	const livslop::Grav& G = Bygd.graver[I]; const FString Alt1 = UTF8_TO_TCHAR(livslop::Tekst(G).c_str()), N = UTF8_TO_TCHAR(G.hvem.navn.c_str()); Peketone = Farge(Krem); Peketittel = N; Pekelinjer.Reset();
	const FString Om = Alt1.StartsWith(N + TEXT(" ")) ? Alt1.Mid(N.Len() + 1) : Alt1; Pekelinjer.Add({TEXT("gravkrans"), 0.8, Om.Left(1).ToUpper() + Om.Mid(1)}); if (Tall.bok.Finn(G.hvem.id)) Pekelinjer.Add({TEXT("hjerte"), 1.0, TEXT("Click to read the life story")});
}

bool ASkog::Gravklikk()
{
	const int32 I = GravUnder(Mus); if (I < 0 || GravUnder(Trykket) != I) return false;
	const int32 Id = Bygd.graver[I].hvem.id; if (!Tall.bok.Finn(Id)) return false;
	bPersontall = false; Apne(EPanel::Tall); Tallfane = Tallside = 0; Tallknapp(PERSONEN + Id); bHistorie = true; return true;
}
