// Oversiktskartet: hele det kjente landet på én gang. M åpner og lukker det, og et klikk flytter kameraet dit
#include "Tegnehjelp.h"
#include "Lagring.h"
#include <algorithm>

using namespace gard;
using namespace tegning;

FString ASkog::Bynavnet() const { return !Lagring || Lagring->Naa.by.empty() ? FString() : Ord8(kallenavn::Navn(Lagring->Naa.by, Bygd.rykte.kjent)); }

void ASkog::Aapnekart(bool bAapen)
{
	if (bKart == bAapen) return;
	bKart = bAapen; if (bKart) { Valgt = 0; Kartzoom = 1.0; Kartalt = Kartramme(); LagKartbilde(true); } Lyd->Spill(ELyd::Klikk);
}

namespace
{
constexpr double KARTSTEG = 1.6, NAERMEST = 16.0;             // hvor mye ett hakk på hjulet zoomer, og hvor mange punkter en rute kan bli
constexpr double BUNN = 24.0;                                 // raden med forklaring under kartet
constexpr uint32 UTENJOBB = 0x9aa6cc;                         // prikken til den som ikke har noe å gjøre
struct FTegnrad { EKarttegn Hva; const TCHAR* Bilde; const TCHAR* Navn; double Skala; };
const FTegnrad Tegnrader[] = {{EKarttegn::Hus, TEXT("hus"), TEXT("Homes"), 0.12}, {EKarttegn::Lager, TEXT("lager"), TEXT("Storage"), 0.14}, {EKarttegn::Hytte, TEXT("sankerhytte"), TEXT("Huts"), 0.14}, {EKarttegn::Skole, TEXT("skole"), TEXT("School"), 0.1}, {EKarttegn::Kro, TEXT("kro"), TEXT("Inn"), 0.1}};
const FIntPoint Klynge[] = {{-11, -3}, {12, -6}, {2, -13}, {-15, 10}, {14, 9}, {0, 15}}; // der husene i en annen by står, i punkter fra midten
}

// Alt det kjente landet, med rom til å vokse
FBox2D ASkog::Kartramme() const { FVector2D H, S; Kartflate(H, S); return FKartbilde::Utsnitt(Kjentland, S); }

// Hele landet slik det vises, se Kartbilde.h. Lages når kartet åpnes, og så litt om gangen så lenge det er åpent. Kartet flytter seg ikke når landet vokser. Det nye kommer fram der det ligger
void ASkog::LagKartbilde(bool bNaa)
{
	FVector2D H, S; Kartflate(H, S); if (const FVector2D A = Kartalt.Max - Kartalt.Min; FMath::Abs(A.X * S.Y - A.Y * S.X) > 0.001 * A.X * S.Y) Kartalt = Kartramme(); /* vinduet har fått en annen form */ const FBox2D Syn = Kartmal(); const FIntPoint Str(FMath::RoundToInt32(S.X), FMath::RoundToInt32(S.Y)); const double Rute1 = (Syn.Max.X - Syn.Min.X) / S.X; TArray<FKarthus> Hus;
	for (const auto& Q : {TPair<Slag, EKarttegn>(Slag::Hus, EKarttegn::Hus), {Slag::Lager, EKarttegn::Lager}, {Slag::Sankerhytte, EKarttegn::Hytte}, {Slag::Skogvokterhytte, EKarttegn::Hytte}, {Slag::Skole, EKarttegn::Skole}, {Slag::Kro, EKarttegn::Kro}, {Slag::Baal, EKarttegn::Baal}}) for (const int Id : Bygd.Alle(Q.Key)) { const Ting& T = Bygd.ting.at(Id); Hus.Add({FVector2D(T.x + T.b * 0.5, T.y + T.h), Q.Value}); }
	TArray<FIntRect> Aakre; for (const int Id : Bygd.Alle(Slag::Aaker)) { const Ting& T = Bygd.ting.at(Id); Aakre.Add(FIntRect(T.x, T.y, T.x + T.b, T.y + T.h)); }
	for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()); ++I) if (const nabo::Vet& V = Bygd.utland.vet[I]; V.sett && V.lever) for (int32 K = 0; K < FMath::Clamp(V.folk / 3, 2, static_cast<int32>(UE_ARRAY_COUNT(Klynge))); ++K) Hus.Add({FVector2D(Bygd.utland.byer[I].x + Bygd.HjorneX() + 0.5, Bygd.utland.byer[I].y + Bygd.HjorneY() + 0.5) + FVector2D(Klynge[K]) * Rute1 * (Rute1 > 0.125 ? 1.0 : 2.0), EKarttegn::Hus});
	const auto Paa = [this](int32 X, int32 Y) { return bUkjent && Ukjent(X, Y) ? FLand::UKJENT : Landet(X, Y); }; const auto Slitt = [this](int32 X, int32 Y) { return Tun.Paa(X, Y); };
	const auto Staar = [this](int32 X, int32 Y) { const Ting* T = X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H ? Bygd.Paa(X, Y) : nullptr; return !T ? EKarttegn::Ingen : T->slag == Slag::Tre || T->slag == Slag::Spire ? EKarttegn::Tre : T->slag == Slag::Berg ? EKarttegn::Berg : EKarttegn::Ingen; };
	const auto Lagt = [this](int32 X, int32 Y) { const veinett::Slag* V = Bygd.Veien(X, Y); return !V ? EKartvei::Ingen : *V == veinett::Slag::Bru ? EKartvei::Bru : EKartvei::Vei; }; const auto Lagteruter = [this](TArray<FIntPoint>& A) { for (const auto& Lagtrute : Bygd.veier.lagt) A.Add(FIntPoint(Lagtrute.first.first + Bygd.HjorneX(), Lagtrute.first.second + Bygd.HjorneY())); };
	const FKartland L{Paa, Staar, Slitt, Lagt, Lagteruter, P->Grunnen(), Hus, Aakre, Sno > 0.5}; if (bNaa) Kartbilde.Lag(*P, L, Syn, Str); else Kartbilde.Videre(*P, L, Syn, Str);
}

void ASkog::Kartflate(FVector2D& Hjorne, FVector2D& Storrelse) const { Hjorne = FVector2D(60.0, 62.0); Storrelse = FVector2D(Flatebredde() - 120.0, 540.0 - 130.0 - BUNN); }
FBox2D ASkog::Kartsyn() const { return Kartbilde.Vises(); }
FBox2D ASkog::Kartmal() const
{
	const FBox2D& Alt = Kartalt; const FVector2D Halv = (Alt.Max - Alt.Min) * 0.5 / Kartzoom, A = Alt.Min + Halv, B = Alt.Max - Halv; const FVector2D M(FMath::Clamp(Kartmidt.X, A.X, FMath::Max(A.X, B.X)), FMath::Clamp(Kartmidt.Y, A.Y, FMath::Max(A.Y, B.Y)));
	return FBox2D(M - Halv, M + Halv);
}

// Hjulet zoomer mot det musa peker på, så stedet under den blir stående
void ASkog::Karthjul(int32 Vei)
{
	FVector2D H, S; Kartflate(H, S); const FBox2D For = Kartsyn(); const FVector2D Q = (TilFlate(Mus) - H) / S, D(FMath::Clamp(Q.X, 0.0, 1.0), FMath::Clamp(Q.Y, 0.0, 1.0)), Sted = For.Min + (For.Max - For.Min) * D; if (Vei < 0 && Kartzoom == 1.0) { Kartalt = Kartramme(); LagKartbilde(true); return; } /* et hakk til ut: ta med det som er funnet siden kartet ble åpnet */ const FBox2D Alt = Kartalt;
	double Ny = FMath::Clamp(Kartzoom * (Vei > 0 ? KARTSTEG : 1.0 / KARTSTEG), 1.0, FMath::Max(1.0, (Alt.Max.X - Alt.Min.X) * NAERMEST / S.X)); if (Ny < 1.01) Ny = 1.0; if (Ny == Kartzoom) return;
	Kartzoom = Ny; Kartmidt = Sted + (Alt.Max - Alt.Min) / Ny * (FVector2D(0.5, 0.5) - D); LagKartbilde(true); Kartmidt = (Kartsyn().Min + Kartsyn().Max) * 0.5;
}

void ASkog::TegnKart()
{
	if (!bKart || bMeny) return;
	LagKartbilde(false);
	FVector2D H, S; Kartflate(H, S); const FBox2D Syn = Kartsyn(); const FVector2D Forst = Syn.Min * R; const double M = S.X / ((Syn.Max.X - Syn.Min.X) * R);
	P->Flate(FVector2D::ZeroVector, FVector2D(Flatebredde(), 540.0), FLinearColor(0.02f, 0.03f, 0.08f, 0.55f)); const FBoks Ramma{H - FVector2D(10, 30), S + FVector2D(20, 40 + BUNN)}; P->Panel(Ramma.Sted, Ramma.Str, Farge(Morkt, 0.94f), 2.0); P->Kart(H, S); Paneltopp(Ramma, TEXT("Map"), Farge(Gull), TEXT("Click to go there. Scroll to zoom"), TEXT("M"), 40.0);
	const auto Til = [&](FVector2D V) { return H + (V - Forst) * M; }; const auto Inne = [&](FVector2D Q, double Kant) { return Q.X >= H.X + Kant && Q.Y >= H.Y + Kant && Q.X <= H.X + S.X - Kant && Q.Y <= H.Y + S.Y - Kant; }; const auto Prikk = [&](FVector2D V, double Str, uint32 Tone) { const FVector2D Q = Til(V); if (!Inne(Q, 4.0)) return; P->Flate(Q - FVector2D(Str * 0.5 + 1.0), FVector2D(Str + 2.0), Farge(Morkt)); P->Flate(Q - FVector2D(Str * 0.5), FVector2D(Str), Farge(Tone)); };
	for (const FKartbilde::FNavn& N : Kartbilde.Navnene()) P->Tekst(N.Tekst, H + N.Sted - FVector2D(0, 7), Farge(Krem, 0.85f), 1.0, 0.5);
	for (const int Id : Bygd.Alle(Slag::Sted)) { const Ting& T = Bygd.ting.at(Id); Prikk(FVector2D(T.x + T.b * 0.5, T.y + T.h * 0.5) * R, 5.0, 0xb48cff); }
	const auto Tonen = [](const Folk& F) { return F.jobb == Jobb::Ingen ? UTENJOBB : Jobbfarge[static_cast<int32>(F.jobb)]; };
	for (const Folk& F : Bygd.folk) if (const FVis* V = Vis.Find(F.id)) Prikk(V->Sted, 3.0, Tonen(F));
	for (const Folk& F : Bygd.folk) if (F.jobb == Jobb::Utforsk && F.gaaDit && Kjentland.Contains(FIntPoint(F.ox, F.oy))) Prikk((FVector2D(F.ox, F.oy) + 0.5) * R, 4.0, Rodt); // dit spilleren sendte noen
	// en prikket vei til byene noen herfra har vært i, tegnet bak husene deres
	for (int32 I = 0; I < static_cast<int32>(Bygd.utland.byer.size()); ++I) if (Bygd.utland.vet[I].sett) { const FVector2D A = Til(Hjem()), B = Til(FVector2D(Bygd.utland.byer[I].x + Bygd.HjorneX() + 0.5, Bygd.utland.byer[I].y + Bygd.HjorneY() + 0.5) * R), V = B - A; const double L = V.Size(); for (double D = 26.0; D < L - 26.0; D += 9.0) { const FVector2D Q = A + V * (D / L) + FVector2D(-V.Y, V.X) / L * FMath::Sin(D / L * UE_DOUBLE_PI) * FMath::Min(24.0, L * 0.06); if (Inne(Q, 4.0)) P->Flate(Q, FVector2D(4.0, 2.0), Farge(Krem, 0.42f)); } }
	// navnet på bygda, over husene. De andre byene holder seg unna både det og husene
	const FString Navn1 = Bynavnet(); TArray<FBox2D> Eget; FVector2D N = Til(Hjem());
	if (!Navn1.IsEmpty()) { double Topp = N.Y; for (const Slag Q : {Slag::Hus, Slag::Lager}) for (const int Id : Bygd.Alle(Q)) { const Ting& T = Bygd.ting.at(Id); const FVector2D F = Til(FVector2D(T.x + T.b * 0.5, T.y + T.h) * R); if (FMath::Abs(F.X - N.X) < 60.0) Topp = FMath::Min(Topp, F.Y); } N.Y = Topp - (M * R > 8.0 ? 36.0 : 28.0); const double B = P->Bredde(Navn1) + 10.0; if (Inne(N, 16.0) && N.X > H.X + B * 0.5 && N.X < H.X + S.X - B * 0.5) Eget.Add(FBox2D(N - FVector2D(B * 0.5, 1), FVector2D(N.X + B * 0.5, FMath::Max(N.Y + 14.0, Til(Hjem()).Y + 4.0)))); }
	Kartby = Nabotegning.Kart(Nabosyn, H, S, Eget, [&](double X, double Y) { return Til(FVector2D(X, Y) * R); });
	if (Eget.Num()) { P->Flate(Eget[0].Min, FVector2D(Eget[0].Max.X - Eget[0].Min.X, 15), Farge(Morkt, 0.8f)); P->Tekst(Navn1, N, Farge(Gull), 1.0, 0.5); }
	// rammen viser det kameraet ser nå
	const FVector2D Halv = Vindu * 0.5 / Zoom; FVector2D A = Til(Kamera - Halv), B = Til(Kamera + Halv); A = FVector2D(FMath::Clamp(A.X, H.X, H.X + S.X), FMath::Clamp(A.Y, H.Y, H.Y + S.Y)); B = FVector2D(FMath::Clamp(B.X, H.X, H.X + S.X), FMath::Clamp(B.Y, H.Y, H.Y + S.Y)); const FLinearColor F = Farge(Krem);
	P->Flate(A, FVector2D(B.X - A.X, 1.5), F); P->Flate(FVector2D(A.X, B.Y - 1.5), FVector2D(B.X - A.X, 1.5), F); P->Flate(A, FVector2D(1.5, B.Y - A.Y), F); P->Flate(FVector2D(B.X - 1.5, A.Y), FVector2D(1.5, B.Y - A.Y), F);
	// forklaringen: bare det som finnes på kartet nå
	FVector2D T = H + FVector2D(2, S.Y + 10); const auto Post = [&](const FString& Ord, uint32 Tone, const FTegnrad* Tegn) { if (Tegn) { Ikon(Tegn->Bilde, T + FVector2D(8, 7), Tegn->Skala); T.X += 20; } else { P->Flate(T + FVector2D(0, 4), FVector2D(6, 6), Farge(Tone)); T.X += 11; } P->Tekst(Ord, T, Farge(Krem)); T.X += P->Bredde(Ord) + 18.0; };
	for (const FTegnrad& Q : Tegnrader) if (Q.Hva == EKarttegn::Hus ? !Bygd.Alle(Slag::Hus).empty() : Q.Hva == EKarttegn::Lager ? !Bygd.Alle(Slag::Lager).empty() : Q.Hva == EKarttegn::Skole ? !Bygd.Alle(Slag::Skole).empty() : Q.Hva == EKarttegn::Kro ? !Bygd.Alle(Slag::Kro).empty() : !Bygd.Alle(Slag::Sankerhytte).empty() || !Bygd.Alle(Slag::Skogvokterhytte).empty()) Post(Q.Navn, 0, &Q);
	for (int32 G = 0; G < static_cast<int32>(UE_ARRAY_COUNT(Grupper)); ++G) if (Bygd.folk.end() != std::find_if(Bygd.folk.begin(), Bygd.folk.end(), [G](const Folk& Q) { const FYrke* Y = Yrke(Q.jobb); return Y && Y->Gruppe == G; })) Post(Gruppenavn(G), Grupper[G].Farge, nullptr);
	if (Bygd.folk.end() != std::find_if(Bygd.folk.begin(), Bygd.folk.end(), [](const Folk& Q) { return Q.jobb == Jobb::Ingen; })) Post(TEXT("Not working"), UTENJOBB, nullptr);
}

// Et klikk på kartet flytter kameraet, og et klikk utenfor lukker det. Verden bak skal aldri få klikket
bool ASkog::KlikkKart()
{
	if (!bKart) return false;
	if (Kartby >= 0) { ApneByer(byskjerm::Ark::Byer, Kartby); return true; }
	FVector2D H, S; Kartflate(H, S); const FVector2D Q = TilFlate(Mus) - H; if (Q.X >= 0.0 && Q.Y >= 0.0 && Q.X <= S.X && Q.Y <= S.Y) { const FBox2D Syn = Kartsyn(); Kameramal = (Syn.Min + Q / S * (Syn.Max - Syn.Min)) * R; }
	Aapnekart(false); return true;
}
