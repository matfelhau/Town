// Gruven, smia, vakttårnet, faklene og ulvene på skjermen: hvordan de tegnes, og det som er deres eget i panelet fra Hytteflate.cpp.
// Reglene står i Kjerne/Haandverk.cpp og Kjerne/Vakthold.cpp. Folk deler verktøyet mellom seg selv, så spilleren bestiller bare det bygda skal ha
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 SYNLIGE = 4, FLESTE = 30; constexpr double RUTEH = 46.0, KOE = 220.0, KORAD = 19.0; // rader i køen som vises, og bestillinger det er plass til
const FLinearColor Svak = UPensel::Farge(0x8f9cc4), Daarlig = UPensel::Farge(0xff8a7c), Bra = UPensel::Farge(0x8ff0b4);
FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
FString Stor(const std::string& S) { FString N = Ord(S); return N.Left(1).ToUpper() + N.Mid(1); }
struct FVerktoy { smie::Slag Slag; const TCHAR* Ikon; double Skala; };
const FVerktoy Lages[] = {{smie::Slag::Oks, TEXT("r_oks_jern"), 0.6}, {smie::Slag::Hakke, TEXT("r_hakke_jern"), 0.6}, {smie::Slag::Hammer, TEXT("r_hammer_jern"), 0.6}, {smie::Slag::Ljaa, TEXT("r_ljaa"), 0.55}, {smie::Slag::Spyd, TEXT("r_spyd"), 0.55}, {smie::Slag::Skjold, TEXT("skjold"), 0.7}};
static_assert(UE_ARRAY_COUNT(Lages) == static_cast<int32>(smie::Slag::Antall), "et verktøy mangler i smia");
const Vare Stoffvare[] = {STEIN, JERN, KULL, KRYSTALL}; // samme rekkefølge som smie::Stoff
static_assert(UE_ARRAY_COUNT(Stoffvare) == smie::STOFFER, "et stoff mangler i gruven");
}

// ------------------------------------------------ tegningen i verden
void ASkog::TegnBygning(Slag S, bool bVinter, FVector2D Fot, const FStil& K)
{
	const FFigur& F = P->Finn(Byggbilde(S), bVinter); P->Figur(F, Fot, K); if (S != Slag::Vakttaarn) return;
	// rekkverket og taket er et eget bilde, så vakten kan stå bak det. Det reiser seg sammen med resten
	const FFigur& O = P->Finn(TEXT("taarn_foran"), bVinter); FStil Q = K; Q.Topp = FMath::Min(1.0f, K.Topp * static_cast<float>(F.Storrelse.Y / O.Storrelse.Y)); if (Q.Topp < 1.0f) P->Figur(O, Fot, Q);
}
const Ting* ASkog::Taarnet(const Folk& F) const
{
	if (F.plan.gjor != Gjor::Arbeid || F.plan.jobb != Jobb::Vakt || F.steg || !F.bane.empty()) return nullptr;
	const auto I = Bygd.ting.find(F.plan.maal); return I != Bygd.ting.end() && I->second.slag == Slag::Vakttaarn ? &I->second : nullptr;
}
FVector2D ASkog::Taarnplass(const Ting& T, const Folk& F) const // to vakter står ved siden av hverandre
{
	double X = 0.0; for (const Folk& A : Bygd.folk) if (A.id != F.id && Taarnet(A) == &T) X = A.id < F.id ? 13.0 : -13.0; return FVector2D((T.x + T.b * 0.5) * R + X, (T.y + T.h) * R - 90.0);
}

void ASkog::TegnVerksted(const Ting& T, bool bVinter, FVector2D Fot, const FStil& S)
{
	if (T.slag == Slag::Fakkel)
	{
		P->Figur(TEXT("fakkel"), bVinter, Fot, S); if (T.varme <= 0) return;
		FStil G; G.Tone = Farge(0xff9a3c, 0.30f); P->Figur(TEXT("glod"), Fot - FVector2D(0, 46), G); FStil K; K.Skala = FVector2D(1.0, 0.95 + 0.1 * FMath::Sin(Tid * 11.0 + T.id)); P->Figur(FMath::Fmod(Tid * 6.0 + T.id * 0.4, 2.0) < 1.0 ? TEXT("fakkel_ild0") : TEXT("fakkel_ild1"), Fot - FVector2D(0, 38), K); return;
	}
	if (T.slag == Slag::Vakttaarn) { P->Figur(TEXT("taarn"), bVinter, Fot, S); for (const int Id : Bygd.Arbeidere(T.id)) if (const Folk* F = Bygd.Finn(Id); F && Taarnet(*F) == &T) TegnFolk(*F, Vis.FindOrAdd(Id)); P->Figur(TEXT("taarn_foran"), bVinter, Fot, S); return; }
	P->Figur(Byggbilde(T.slag), bVinter, Fot, S);
	if (T.slag == Slag::Smie && Arbeid.Contains(T.id)) P->Figur(FMath::Fmod(Tid * 6.0, 2.0) < 1.0 ? TEXT("smie_ild0") : TEXT("smie_ild1"), Fot);
	// det som ligger der: på vogna ved gruven, og på bordet i smia. Midt på, 12 over fotpunktet
	FStil K = S; K.Skala = FVector2D(0.6, 0.6); int32 N = 0; const double X = T.slag == Slag::Smie ? -46.0 : 35.0;
	for (int32 V = 0; V < VARER; ++V) for (int32 I = 0; I < FMath::Min(4, (T.varer[V] + 3) / 4) && N < 12; ++I, ++N) P->Figur(Varefigur[V], Fot + FVector2D(X + (N % 3 - 1) * 9.0 + (N / 3 % 2 ? 1.5 : -1.5), -12.0 - (N / 3) * 5.5), K);
	if (Bygd.VenterBud(T.id)) Bobler.Add({TEXT("!"), Fot + FVector2D(35, -58), Farge(Rodt), Bygd::Plassen(T.slag)->vare});
}

void ASkog::FlyttUlver(double Dt)
{
	// reglene flytter dem en hel rute om gangen. Her går de jevnt etter
	if (!Bygd.ulver.ute) { Ulvesteder.Reset(); return; }
	for (const ulv::Ulv& U : Bygd.ulver.ulver)
	{
		const FVector2D Dit((U.x + 0.5) * R, (U.y + 0.8) * R); FUlv* V = Ulvesteder.Find(U.id); if (!V || FVector2D::Distance(V->Sted, Dit) > 4.0 * R) { Ulvesteder.Add(U.id, {Dit, FMath::Abs(Dit.X - Hjem().X) > 1.0 && Dit.X > Hjem().X, 0.0}); continue; }
		const FVector2D D = Dit - V->Sted; const double Langt = FMath::Sqrt(D.X * D.X + D.Y * D.Y), Gaar = FMath::Min(Langt, Dt * Fart * 1.3 * R * TIKK / (U.gjor == ulv::Gjor::Flykter ? ulv::FLUKT : ulv::GANG)); if (Langt < 0.5) continue;
		V->Sted += D * (Gaar / Langt); V->Skritt += Gaar; if (FMath::Abs(D.X) > 1.0) V->bSpeil = D.X < 0.0;
	}
}
void ASkog::TegnUlv(const ulv::Ulv& U, bool bForan)
{
	const FUlv* V = Ulvesteder.Find(U.id); if (!V || U.gjor == ulv::Gjor::Borte) return;
	const FVector2D Fot = V->Sted; const bool bDod = U.gjor == ulv::Gjor::Dod, bGaar = FVector2D::Distance(Fot, FVector2D((U.x + 0.5) * R, (U.y + 0.8) * R)) > 1.0, bRedd = U.gjor == ulv::Gjor::Flykter; constexpr double Str = 0.66;
	FStil S; S.bSpeil = V->bSpeil; S.Skala = FVector2D(Str, Str); S.Tone = FMath::Lerp(Lys(Fot.X, Fot.Y), FLinearColor::White, 0.45f);
	if (!Bygd.ulver.varslet && !bDod) S.Tone = FLinearColor(S.Tone.R * 0.35f, S.Tone.G * 0.35f, S.Tone.B * 0.45f, 0.55f); // før noen har sett dem, er det nesten bare øyne i mørket
	else if (!bForan) { FStil K; K.Skala = FVector2D(0.8, 0.5); K.Tone = FLinearColor(1, 1, 1, 0.4f); P->Figur(TEXT("skygge"), Fot, K); }
	const int32 Gang = static_cast<int32>(V->Skritt / 13.0) % 4, Sprang = static_cast<int32>(V->Skritt / 22.0) % 2; const TCHAR* Bilde = TEXT("ulv");
	if (bDod) Bilde = TEXT("ulv_d");
	else if (bGaar && U.baerer > 0) Bilde = Sprang ? TEXT("ulv_b1") : TEXT("ulv_b0"); // med mat i kjeften
	else if (bGaar && bRedd) Bilde = Sprang ? TEXT("ulv_f1") : TEXT("ulv_f0");
	else if (bGaar && U.gjor == ulv::Gjor::Jakter) Bilde = Sprang ? TEXT("ulv_j1") : TEXT("ulv_j0");
	else if (bGaar) Bilde = Gang == 0 ? TEXT("ulv_1") : Gang == 2 ? TEXT("ulv_2") : TEXT("ulv");
	else if (U.gjor == ulv::Gjor::Eter) Bilde = TEXT("ulv_e");
	else if (U.gjor == ulv::Gjor::Jakter) Bilde = TEXT("ulv_bit");
	else if (bRedd) Bilde = TEXT("ulv_r");
	if (!bForan) { P->Figur(Bilde, Fot, S); return; }
	// oppå alt annet: svakt gjennom trærne og med et rødt omriss, som røverne. Ellers går de i ett med mørket
	FStil I = S; I.Tone.A = 0.55f; P->Figur(Bilde, Fot, I); const FString Omriss = FString(Bilde) + TEXT("_k"); if (!P->Finnes(Omriss)) return;
	S.Tone = Farge(0xff6a50); for (const FVector2D& D : {FVector2D(-0.6, 0), FVector2D(0.6, 0), FVector2D(0, -0.6), FVector2D(0, 0.6)}) P->Figur(*Omriss, Fot + D, S);
}
void ASkog::TegnUlveoyne() // de lyser mellom trærne til noen har sett dem. Etterpå synes ulvene gjennom trærne
{
	if (!Bygd.ulver.ute) return; if (Bygd.ulver.varslet) { for (const ulv::Ulv& U : Bygd.ulver.ulver) if (U.gjor != ulv::Gjor::Dod && Sikt(U.x, U.y) == ESikt::Synlig) TegnUlv(U, true); return; }
	for (const ulv::Ulv& U : Bygd.ulver.ulver) if (const FUlv* V = Ulvesteder.Find(U.id); V && U.gjor != ulv::Gjor::Dod && U.gjor != ulv::Gjor::Borte && Sikt(U.x, U.y) == ESikt::Synlig && FMath::Fmod(Tid + U.id * 1.3, 4.1) > 0.15)
	{
		const FVector2D Oye = V->Sted + FVector2D(V->bSpeil ? -16.5 : 16.5, -24.0); FStil K; K.Skala = FVector2D(0.18, 0.18); K.Tone = Farge(0xffd84a, 0.5f); P->Figur(TEXT("glod"), Oye, K); FStil O; O.bSpeil = V->bSpeil; P->Figur(TEXT("ulv_oyne"), Oye, O);
	}
}

const TArray<int32>& ASkog::Morkmaten() const // maten ulvene kan nå. Det er mye å regne ut, så det gjøres to ganger i sekundet
{
	if (FMath::Abs(Tid - Morktid) > 0.5) { Morktid = Tid; Morkmat.Reset(); for (const int Id : Bygd.Utsatt()) Morkmat.Add(Id); } return Morkmat;
}

// ------------------------------------------------ panelet
FVector2D ASkog::Hyttemaal(const Ting& T) const { return Bygd::Tallene(T.slag, 1) ? Oppmaal(T) : T.slag == Slag::Brygge ? Bryggemaal() : T.slag == Slag::Legehytte ? Legemaal() : T.slag == Slag::Smie ? FVector2D(304.0, 326.0) : T.slag == Slag::Gruvehus ? FVector2D(300.0, 176.0) : FVector2D(204.0, 130.0); }
FString ASkog::Hyttelinje(const Ting& T, FLinearColor& Tone) const // linjen under navnet
{
	Tone = Farge(Krem);
	if (T.slag == Slag::Gruvehus) { const auto G = Bygd.gruver.find(T.id); if (G == Bygd.gruver.end() || !G->second.dybde) return TEXT("Not dug yet"); return FString::Printf(TEXT("%d of %d levels deep. %s"), G->second.dybde, smie::DYPEST, *Ord(smie::Jernnavn(G->second.jern))); }
	if (T.slag == Slag::Smie) { int32 N = 0; for (const smie::Redskap& V : Bygd.verksted.ting) N += V.eier >= 0; return N ? FString::Printf(TEXT("%d %s in use. People share them out"), N, N == 1 ? TEXT("tool") : TEXT("tools")) : FString(TEXT("Good tools make work go faster")); }
	if (T.slag == Slag::Legehytte) return Legelinje(T, Tone);
	if (T.slag == Slag::Brygge) { if (Bygd.Rives(T.id)) { Tone = Farge(0xff8a7c); return TEXT("Waiting for a builder to remove it"); } return TEXT("Fish bite better out here"); }
	if (T.slag == Slag::Vakttaarn) { const int32 N = Morkmaten().Num(); Tone = N ? Farge(Gull) : Bra; return !N ? FString(TEXT("Wolves can't reach the food")) : N == 1 ? FString(TEXT("Food lies dark in 1 place")) : FString::Printf(TEXT("Food lies dark in %d places"), N); }
	return Skogtekst(T.slag, T.x, T.y, Tone);
}
double ASkog::Komaks() const { return FMath::Max(0, static_cast<int32>(Bygd.verksted.ko.size()) - SYNLIGE); }
TArray<ASkog::FTallsted> ASkog::Hytteknapper() const
{
	TArray<FTallsted> Ut; const Ting* T = Hytta(); if (!T) return Ut; const FBoks Alt = Hytteboks(); const FVector2D H = Alt.Sted; Ut.Add({HYTTELUKK, Kryss(Alt)});
	if (T->slag == Slag::Gruvehus) for (int32 I = 0; I < smie::STOFFER; ++I) Ut.Add({ONSKET + I, {H + FVector2D(9.0 + I * 71.0, 112.0), FVector2D(69.0, 26.0)}});
	if (T->slag == Slag::Brygge) Ut.Append(Bryggeknapper(*T));
	if (T->slag != Slag::Smie) return Ut;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Lages); ++I) Ut.Add({SMIDD + I, {H + FVector2D(9.0 + I % 3 * 96.0, 106.0 + I / 3 * (RUTEH + 3.0)), FVector2D(94.0, RUTEH)}});
	const int32 Forst = FMath::Clamp(FMath::FloorToInt32(Korull), 0, static_cast<int32>(Komaks())); for (int32 I = 0; I < FMath::Min(SYNLIGE, static_cast<int32>(Bygd.verksted.ko.size())); ++I) Ut.Add({KOEN + Forst + I, {H + FVector2D(Alt.Str.X - 34.0, KOE + I * KORAD), FVector2D(18.0, 18.0)}});
	return Ut;
}
int32 ASkog::HytteknappUnder(FVector2D Skjerm) const { const FVector2D F = TilFlate(Skjerm); if (HyttepanelUnder(Skjerm)) for (const FTallsted& K : Hytteknapper()) if (K.Boks.Har(F)) return K.Nr; return -1; }
void ASkog::Hytteknapp(int32 Nr)
{
	bool bGikk = true; if (Nr == HYTTELUKK) { VelgHytte(0); return; }
	if (Nr >= KOEN) { bGikk = Bygd.Avbestill(Nr - KOEN); Korull = FMath::Min(Korull, Komaks()); }
	else if (Nr >= SMIDD) { bGikk = Bygd.verksted.ko.size() < static_cast<size_t>(FLESTE) && Bygd.Bestill({smie::Bestilling::Smi, Lages[Nr - SMIDD].Slag, -1, -1}); if (bGikk) Korull = Komaks(); }
	else if (Nr < ONSKET) { if (Bryggeknapp(Nr)) { if (Nr != BAATBYTT && !Bygd.Folkene(selvstyre::Omraade::Bygging)) Lyd->Spill(ELyd::Klikk); } else Lyd->Spill(ELyd::Feil); return; }
	else { const auto G = Bygd.gruver.find(Hytte); const int32 Ny = Nr - ONSKET; bGikk = Bygd.OnskeGruve(Hytte, G != Bygd.gruver.end() && G->second.onske == Ny ? -1 : Ny); } // et klikk til tar ønsket bort
	Lyd->Spill(bGikk ? ELyd::Klikk : ELyd::Feil);
}
bool ASkog::Hyttehjul(int32 Vei) { const Ting* T = Hytta(); if (!T || T->slag != Slag::Smie || !HyttepanelUnder(Mus)) return false; Korull = FMath::Clamp(Korull + Vei, 0.0, Komaks()); return true; }

void ASkog::TegnGruvepanel(const Ting& T, FVector2D H)
{
	const Arbeidsplass& A = *Bygd::Plassen(T.slag); const auto G = Bygd.gruver.find(T.id); const int32 Onske = G == Bygd.gruver.end() ? -1 : G->second.onske, Over = HytteknappUnder(Mus), N = Bygd.Fylt(T); const bool bFull = Bygd.VenterBud(T.id); const double Br = Hyttemaal(T).X;
	P->Tekst(FString::Printf(TEXT("%d of %d"), N, A.rom), H + FVector2D(10, 72), bFull ? Daarlig : Farge(Krem)); P->Tekst(FString::Printf(TEXT("Wood for torches: %d"), T.varer[VED]), H + FVector2D(Br - 10, 72), T.varer[VED] ? Svak : Daarlig, 1.0, 1.0);
	P->Flate(H + FVector2D(10, 85), FVector2D(Br - 20, 3), Farge(0x3a4a78)); P->Flate(H + FVector2D(10, 85), FVector2D((Br - 20) * FMath::Clamp(static_cast<double>(N) / A.rom, 0.0, 1.0), 3), Farge(bFull ? Rodt : Gront));
	FString Leter = TEXT("What should they look for?"); for (const FVareslag& V : Varer) if (Onske >= 0 && V.Vare == Stoffvare[Onske]) Leter = TEXT("Looking for ") + FString(V.Navn).ToLower() + TEXT(" first"); P->Tekst(Leter, H + FVector2D(10, 98), Svak);
	for (const FTallsted& K : Hytteknapper()) if (K.Nr >= ONSKET && K.Nr < SMIDD)
	{
		const int32 I = K.Nr - ONSKET; const bool bPaa = I == Onske; P->Panel(K.Boks.Sted, K.Boks.Str, bPaa ? Farge(Gull) : Farge(Over == K.Nr ? 0x3a4f86 : Panelfarge), 0.0);
		Ikon(Varefigur[Stoffvare[I]], K.Boks.Sted + FVector2D(13, 13), 0.7); for (const FVareslag& V : Varer) if (V.Vare == Stoffvare[I]) P->Tekst(V.Navn, K.Boks.Sted + FVector2D(24, 4), bPaa ? Farge(Morkt) : Farge(Krem), 1.0, 0.0, !bPaa); P->Tekst(FString::FromInt(T.varer[Stoffvare[I]]), K.Boks.Sted + FVector2D(24, 14), bPaa ? Farge(Morkt) : Svak, 1.0, 0.0, !bPaa);
	}
}

void ASkog::TegnSmiepanel(const Ting& T, FVector2D H)
{
	const double Br = Hyttemaal(T).X; const int32 Over = HytteknappUnder(Mus); const smie::Smie& V = Bygd.verksted; double X = H.X + 10.0;
	const auto Har = [&](const TCHAR* Bilde, const TCHAR* Navn, int32 N) { Ikon(Bilde, FVector2D(X + 7, H.Y + 77), 0.65); const FString O = FString::Printf(TEXT("%s %d"), Navn, N); P->Tekst(O, FVector2D(X + 17, H.Y + 73), N ? Farge(Krem) : Svak); X += 17.0 + P->Bredde(O) + 9.0; };
	Har(Varefigur[JERN], TEXT("Iron"), T.varer[JERN]); Har(Varefigur[KULL], TEXT("Coal"), T.varer[KULL]); Har(Varefigur[VED], TEXT("Wood"), T.varer[VED]); Har(TEXT("i_hestesko"), TEXT("Scrap"), V.skrap);
	P->Tekst(TEXT("Click to order one more"), H + FVector2D(10, 92), Svak); const int32 Jern = Bygd.Antall(JERN) + T.varer[JERN] + V.skrap;
	for (const FTallsted& K : Hytteknapper())
	{
		if (K.Nr >= SMIDD && K.Nr < KOEN)
		{
			const FVerktoy& L = Lages[K.Nr - SMIDD]; const smie::Oppskrift& O = smie::Lages(L.Slag); const FVector2D S = K.Boks.Sted; P->Panel(S, K.Boks.Str, Farge(Over == K.Nr ? 0x3a4f86 : Panelfarge), 0.0); int32 N = 0; for (const smie::Redskap& Q : V.ting) N += Q.slag == L.Slag && !Q.Brukket();
			Ikon(L.Ikon, S + FVector2D(16, 23), L.Skala); P->Tekst(Stor(O.navn), S + FVector2D(33, 5), Farge(Krem)); const bool bUtenKull = O.kull && !Bygd.Antall(KULL) && !T.varer[KULL];
			Ikon(Varefigur[JERN], S + FVector2D(38, 24), 0.55); P->Tekst(FString::FromInt(O.jern), S + FVector2D(46, 20), Jern >= O.jern ? Farge(Krem) : Daarlig); if (O.kull) { Ikon(Varefigur[KULL], S + FVector2D(60, 24), 0.55); P->Tekst(TEXT("1"), S + FVector2D(68, 20), bUtenKull ? Daarlig : Farge(Krem)); }
			P->Tekst(FString::Printf(TEXT("%d made"), N), S + FVector2D(33, 33), Svak);
		}
	}
	const int32 N = static_cast<int32>(V.ko.size()), Forst = FMath::Clamp(FMath::FloorToInt32(Korull), 0, static_cast<int32>(Komaks()));
	P->Tekst(N ? FString::Printf(TEXT("Ordered: %d"), N) : FString(TEXT("Nothing ordered. The smith makes what people need most")), H + FVector2D(10, KOE - 13), Svak);
	for (int32 I = Forst; I < FMath::Min(N, Forst + SYNLIGE); ++I)
	{
		const smie::Bestilling& B = V.ko[I]; const smie::Redskap* Q = V.Finn(B.redskap); const FVector2D S = H + FVector2D(9, KOE + (I - Forst) * KORAD); const FVerktoy& L = Lages[static_cast<int32>(Q ? Q->slag : B.slag)]; const FString Hva = Q ? Ord(smie::Navn(*Q)) : Ord(smie::Lages(B.slag).navn), Til = Navn(B.til >= 0 ? B.til : Q ? Q->eier : -1);
		P->Panel(S, FVector2D(Br - 24, 18), Farge(Panelfarge, 0.7f), 0.0); Ikon(L.Ikon, S + FVector2D(11, 9), L.Skala * 0.5);
		P->Tekst((B.hva == smie::Bestilling::Lapp ? TEXT("Mend: ") : B.hva == smie::Bestilling::Slip ? TEXT("Sharpen: ") : B.hva == smie::Bestilling::Smelt ? TEXT("Melt down: ") : TEXT("Make: ")) + Hva + (Til.IsEmpty() ? FString() : TEXT(", ") + Til), S + FVector2D(24, 4), Farge(Krem));
		const FBoks K{H + FVector2D(Br - 34.0, KOE + (I - Forst) * KORAD), FVector2D(18, 18)}; P->Tekst(TEXT("x"), K.Sted + FVector2D(9, 4), Over == KOEN + I ? Daarlig : Farge(Krem), 1.0, 0.5);
	}
	if (N > SYNLIGE) { const double Ho = SYNLIGE * KORAD - 1.0; P->Flate(H + FVector2D(Br - 12, KOE), FVector2D(3, Ho), Farge(0x3a4a78)); P->Flate(H + FVector2D(Br - 12, KOE + Ho * Forst / N), FVector2D(3, Ho * SYNLIGE / N), Farge(Krem)); }
}
