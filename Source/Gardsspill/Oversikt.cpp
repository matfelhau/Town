// Oversiktskartet: hele det kjente landet på én gang. M åpner og lukker det, og et klikk flytter kameraet dit
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

void ASkog::Aapnekart(bool bAapen)
{
	if (bKart == bAapen) return;
	bKart = bAapen; if (bKart) { Valgt = 0; LagKartbilde(); } Lyd->Spill(ELyd::Klikk);
}

// Ett punkt for hver rute på et lite kart, og for flere ruter når landet er stort. Regnes ut når kartet åpnes, og så en gang i sekundet
void ASkog::LagKartbilde()
{
	Karttid = Tid; const FIntRect K = Kjentland; const int32 Grov = FMath::Max3(1, FMath::DivideAndRoundUp(K.Width(), 480), FMath::DivideAndRoundUp(K.Height(), 320)), B = FMath::DivideAndRoundUp(K.Width(), Grov), H = FMath::DivideAndRoundUp(K.Height(), Grov);
	const bool bV = Sno > 0.5; const FBakke& G = P->Grunnen(); TArray<FColor> F; F.SetNumUninitialized(B * H);
	const auto Morkere = [](FColor C, double M) { return FColor(static_cast<uint8>(C.R * M), static_cast<uint8>(C.G * M), static_cast<uint8>(C.B * M)); };
	const auto Blandet = [](FColor C, FColor D, double V) { return FColor(static_cast<uint8>(C.R + (D.R - C.R) * V), static_cast<uint8>(C.G + (D.G - C.G) * V), static_cast<uint8>(C.B + (D.B - C.B) * V)); };
	for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; X < B; ++X)
	{
		const int32 A = FMath::Min(K.Min.X + X * Grov + Grov / 2, K.Max.X - 1), C = FMath::Min(K.Min.Y + Y * Grov + Grov / 2, K.Max.Y - 1); const uint8 N = Landet(A, C); FColor Q;
		if (N & FLand::UKJENT) Q = FColor(0x22, 0x2e, 0x50);
		else if (N & FLand::VANN) Q = G.Farge(FBakke::ARTER - 1, bV);
		else if (N & FLand::VAD) Q = FColor(0x7f, 0xb4, 0xb8);
		else
		{
			Q = G.Farge(N & FLand::BIOM, bV); const Ting* T = Bygd.Paa(A, C);
			if (T) Q = T->slag == Slag::Tre || T->slag == Slag::Spire ? Morkere(Q, bV ? 0.82 : 0.66) : T->slag == Slag::Berg ? Blandet(Q, FColor(0xb4, 0xbc, 0xc8), 0.45) : T->slag == Slag::Aaker ? FColor(0x7a, 0x50, 0x3c) : Q;
		}
		F[Y * B + X] = Q; F[Y * B + X].A = 255;
	}
	P->SettKart(F, B, H);
}

void ASkog::Kartflate(FVector2D& Hjorne, FVector2D& Storrelse) const
{
	const FVector2D L(Kjentland.Size()), Rom(Flatebredde() - 120.0, 540.0 - 130.0); Storrelse = L * FMath::Min(Rom.X / L.X, Rom.Y / L.Y); Hjorne = FVector2D((Flatebredde() - Storrelse.X) * 0.5, 62.0 + (Rom.Y - Storrelse.Y) * 0.5);
}

void ASkog::TegnKart()
{
	if (!bKart || bMeny) return;
	if (Tid - Karttid > 1.0) LagKartbilde();
	FVector2D H, S; Kartflate(H, S); const FVector2D Forst = FVector2D(Kjentland.Min) * R; const double M = S.X / (Kjentland.Width() * R);
	P->Flate(FVector2D::ZeroVector, FVector2D(Flatebredde(), 540.0), FLinearColor(0.02f, 0.03f, 0.08f, 0.55f)); const FBoks Ramma{H - FVector2D(10, 30), S + FVector2D(20, 40)}; P->Panel(Ramma.Sted, Ramma.Str, Farge(Morkt, 0.94f), 2.0); P->Kart(H, S); Paneltopp(Ramma, TEXT("Map"), Farge(Gull), TEXT("Click to go there. H goes home"), TEXT("M"), 40.0);
	const auto Til = [&](FVector2D V) { return H + (V - Forst) * M; }; const auto Prikk = [&](FVector2D V, double Str, uint32 Tone) { const FVector2D Q = Til(V); P->Flate(Q - FVector2D(Str * 0.5 + 1.0), FVector2D(Str + 2.0), Farge(Morkt)); P->Flate(Q - FVector2D(Str * 0.5), FVector2D(Str), Farge(Tone)); };
	for (const Slag Hva : {Slag::Lager, Slag::Hus, Slag::Skole, Slag::Baal}) for (const int Id : Bygd.Alle(Hva)) { const Ting& T = Bygd.ting.at(Id); Prikk(FVector2D(T.x + T.b * 0.5, T.y + T.h * 0.5) * R, Hva == Slag::Baal ? 5.0 : 4.0, Hva == Slag::Hus ? 0xe0563c : Hva == Slag::Skole ? 0x4f80bd : Hva == Slag::Lager ? 0xc58a4a : Gull); }
	for (const int Id : Bygd.Alle(Slag::Sted)) { const Ting& T = Bygd.ting.at(Id); Prikk(FVector2D(T.x + T.b * 0.5, T.y + T.h * 0.5) * R, 5.0, 0xb48cff); }
	for (const Folk& F : Bygd.folk) if (const FVis* V = Vis.Find(F.id)) Prikk(V->Sted, 3.0, 0xffffff);
	for (const Folk& F : Bygd.folk) if (F.jobb == Jobb::Utforsk && F.gaaDit && Kjentland.Contains(FIntPoint(F.ox, F.oy))) Prikk((FVector2D(F.ox, F.oy) + 0.5) * R, 4.0, Rodt); // dit spilleren sendte noen
	Kartby = Nabotegning.Kart(Nabosyn, H, S, [&](double X, double Y) { return Til(FVector2D(X, Y) * R); });
	// rammen viser det kameraet ser nå
	const FVector2D Halv = Vindu * 0.5 / Zoom; FVector2D A = Til(Kamera - Halv), B = Til(Kamera + Halv); A = FVector2D(FMath::Clamp(A.X, H.X, H.X + S.X), FMath::Clamp(A.Y, H.Y, H.Y + S.Y)); B = FVector2D(FMath::Clamp(B.X, H.X, H.X + S.X), FMath::Clamp(B.Y, H.Y, H.Y + S.Y)); const FLinearColor F = Farge(Krem);
	P->Flate(A, FVector2D(B.X - A.X, 1.5), F); P->Flate(FVector2D(A.X, B.Y - 1.5), FVector2D(B.X - A.X, 1.5), F); P->Flate(A, FVector2D(1.5, B.Y - A.Y), F); P->Flate(FVector2D(B.X - 1.5, A.Y), FVector2D(1.5, B.Y - A.Y), F);
}

// Et klikk på kartet flytter kameraet, og et klikk utenfor lukker det. Verden bak skal aldri få klikket
bool ASkog::KlikkKart()
{
	if (!bKart) return false;
	if (Kartby >= 0) { ApneByer(byskjerm::Ark::Byer, Kartby); return true; }
	FVector2D H, S; Kartflate(H, S); const FVector2D Q = TilFlate(Mus) - H; if (Q.X >= 0.0 && Q.Y >= 0.0 && Q.X <= S.X && Q.Y <= S.Y) Kameramal = (FVector2D(Kjentland.Min) + Q / S * FVector2D(Kjentland.Size())) * R;
	Aapnekart(false); return true;
}
