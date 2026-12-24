#include "Peker.h"
#include "Meny.h"
#include "Tegnehjelp.h"
#include "Utvikler.h"

#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/ICursor.h"
#include "HAL/PlatformApplicationMisc.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 SIDE = 48, ANTALL = static_cast<int32>(EPeker::Antall);
// Spiss er pikselen som treffer, og må være lik SPISS i Verktoy/pekere.js. Hver figur låner plassen til en av pekerne Windows har fra før
struct FPekerslag { EMouseCursor::Type Plass; FIntPoint Spiss; };
const FPekerslag Slagene[ANTALL] = {
	{EMouseCursor::Default, FIntPoint(6, 6)}, {EMouseCursor::Hand, FIntPoint(16, 5)}, {EMouseCursor::CardinalCross, FIntPoint(6, 12)}, {EMouseCursor::Crosshairs, FIntPoint(6, 16)}, {EMouseCursor::EyeDropper, FIntPoint(10, 32)},
	{EMouseCursor::GrabHand, FIntPoint(6, 12)}, {EMouseCursor::SlashedCircle, FIntPoint(21, 21)}, {EMouseCursor::TextEditBeam, FIntPoint(21, 18)}, {EMouseCursor::GrabHandClosed, FIntPoint(21, 19)}};
TSharedPtr<ICursor> Systemet() { return FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetPlatformCursor() : TSharedPtr<ICursor>(); }
}

FPeker::FPeker(ASkog& InSkog) : S(InSkog), Sti(InSkog.Fil(TEXT("pointer.txt")))
{
	if (!S.bTest) Hent();
	const FString Fil = FPaths::ProjectContentDir() / TEXT("Bilder/pekere.png"); FImage B;
	if (!FImageUtils::LoadImage(*Fil, B) || B.SizeX != SIDE * ANTALL || B.SizeY != SIDE) { UE_LOG(LogTemp, Error, TEXT("MANGLER BILDE %s"), *Fil); return; } // da vises den vanlige fra Windows
	B.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB); const TArrayView64<FColor> F = B.AsBGRA8(); Bilder.SetNumUninitialized(SIDE * SIDE * ANTALL);
	for (int32 N = 0; N < ANTALL; ++N) for (int32 Y = 0; Y < SIDE; ++Y) for (int32 X = 0; X < SIDE; ++X) Bilder[(N * SIDE + Y) * SIDE + X] = F[static_cast<int64>(Y) * SIDE * ANTALL + N * SIDE + X];
}
FPeker::~FPeker() { if (const TSharedPtr<ICursor> C = Systemet(); C && Ganger) for (const FPekerslag& F : Slagene) C->SetTypeShape(F.Plass, nullptr); }

void FPeker::Hent() { FString T; bStor = FFileHelper::LoadFileToString(T, *Sti, FFileHelper::EHashOptions::None, FILEREAD_Silent) && T.TrimStartAndEnd() == TEXT("large"); }
void FPeker::Bytt() { bStor = !bStor; FFileHelper::SaveStringToFile(FString(bStor ? TEXT("large") : TEXT("normal")), *Sti); }

void FPeker::Sett(bool bAlle)
{
	const TSharedPtr<ICursor> C = Systemet(); if (!C || !Klar() || !C->IsCreateCursorFromRGBABufferSupported()) return; // uten vindu har Unreal ingen ekte peker
	for (int32 N = 0; N < ANTALL; ++N)
	{
		if (!bAlle && N != static_cast<int32>(Vist)) continue;
		void*& H = Haandtak[Ganger][N];
		if (!H)
		{
			const int32 L = SIDE * Ganger; TArray<FColor> Stor; Stor.SetNumUninitialized(L * L); for (int32 Y = 0; Y < L; ++Y) for (int32 X = 0; X < L; ++X) { const FColor& P = Bilder[(N * SIDE + Y / Ganger) * SIDE + X / Ganger]; Stor[Y * L + X] = FColor(P.B, P.G, P.R, P.A); } // Unreal bytter rød og blå når pekeren lages for Windows, så de byttes her først. Ellers blir gul til turkis
			H = C->CreateCursorFromRGBABuffer(Stor.GetData(), L, L, FVector2D(Slagene[N].Spiss) / SIDE); // spissen oppgis fra 0 til 1
			if (!H) UE_LOG(LogTemp, Error, TEXT("Musepeker %d kunne ikke lages"), N);
		}
		if (H) C->SetTypeShape(Slagene[N].Plass, H);
	}
}

void FPeker::Steg()
{
	const EPeker Ny = Velg(); FVector2D M; const UGameViewportClient* V = S.GetWorld()->GetGameViewport(); const bool bInneNaa = V && V->GetMousePosition(M);
	// 1 når spillet ikke styrer skaleringen selv, for da forstørrer Windows både bildet og pekeren. Spørres nå og da, for vinduet kan flyttes til en annen skjerm
	if (Teller-- <= 0 && FSlateApplication::IsInitialized()) { Teller = 30; const FVector2D C = FSlateApplication::Get().GetCursorPos(); Skalering = FPlatformApplicationMisc::GetDPIScaleFactorAtPoint(static_cast<float>(C.X), static_cast<float>(C.Y)); }
	const int32 G = Storrelse(Skalering, bStor);
	// Unreal kan ta figurene bort når musa forlater vinduet, så de gis på nytt når den kommer inn igjen
	const bool bAlle = G != Ganger || (bInneNaa && !bInne), bEn = Ny != Vist; bInne = bInneNaa; Vist = Ny; Ganger = G; if (bAlle || bEn) Sett(bAlle);
	S.CurrentMouseCursor = Slagene[static_cast<int32>(Vist)].Plass;
}

bool FPeker::Gaar()
{
	const FIntPoint Q = S.Byggested(S.DraSlag, S.Mus); if (Q == Sistsett && S.DraSlag == Sistslag && S.Bygd.tikk == Sisttikk) return bGikk;
	Sistsett = Q; Sistslag = S.DraSlag; Sisttikk = S.Bygd.tikk; bGikk = false;
	if (S.DraSlag == Slag::Aaker) { for (int32 I = 0; I < 6 && !bGikk; ++I) bGikk = S.Bygd.KanBygge(S.DraSlag, Q.X + I % 3, Q.Y + I / 3); } else bGikk = S.Bygd.KanBygge(S.DraSlag, Q.X, Q.Y);
	return bGikk;
}

// Uten noen valgt gjør et klikk på vann, trær, stein, jorder og tåke ingenting. Er et panel åpent, lukker det første klikket bare panelet
bool FPeker::KanFaa() const { if (!S.Valgt || S.Apent != ASkog::EPanel::Ingen) return false; for (const int32 Id : S.Utvalg()) if (!S.Barn(Id)) return true; return false; }

// Samme rekkefølge som ASkog::Slipp()
bool FPeker::Knapp() const
{
	const FVector2D M = S.Mus, F = S.TilFlate(M); if (S.Nabotegning.Over(S.Nabosyn)) return S.Nabotegning.Pekes();
	if (S.Apent == ASkog::EPanel::Byen) return S.ByfeltUnder(M) >= 0;
	if (S.PanelUnder(M)) return S.Kortkryss().Har(F) || S.JobbUnder(M) >= 0 || S.BarneknappUnder(M) >= 0 || S.FolgUnder(M) || S.KortknappUnder(M) >= 0 || (!S.Mange() && (S.Tallsnarvei().Har(F) || S.Slektsnarvei().Har(F)));
	if (S.HusUnder(M) >= 0 || S.RasjonUnder(M) >= 0 || S.KnappUnder(M) >= 0 || S.MalUnder(M) || S.DagUnder(M) || S.VarerUnder(M) || S.ByggUnder(M) >= 0 || S.VerktoyUnder(M) >= 0 || S.FolkeknappUnder(M) >= 0 || S.TallUnder(M) >= 0 || S.KortUnder(M)) return true;
	if (S.KryssUnder(M) || S.SakUnder(M) >= 0) return true; if (const int32 I = S.NyttUnder(M); I >= 0) return S.Siste.IsValidIndex(S.Siste.Num() - 1 - I) && S.Harmaal(S.Siste.Last(I));
	if (S.Plassen() && S.Plassknapp().Har(F)) return true;
	if (S.HytteknappUnder(M) >= 0) return true; // gruven, smia og krysset
	if (const Ting* T = S.HyttepanelUnder(M) ? S.Hytta() : nullptr; T && T->slag == Slag::Legehytte) for (int32 I = 0; I < static_cast<int32>(S.Bygd.Pasienter(T->id).size()); ++I) if (S.Sengeboks(I).Har(F)) return true;
	if (S.HyttepanelUnder(M)) for (int32 I = 0; I < static_cast<int32>(S.Bygd.Arbeidere(S.Hytte).size()); ++I) if (S.Arbeiderboks(I).Har(F)) return true;
	if (S.KropanelUnder(M) && S.Kryss(S.Kroboks()).Har(F)) return true;
	if (S.AakerpanelUnder(M)) for (int32 I = 0; I <= static_cast<int32>(UE_ARRAY_COUNT(Avlinger)); ++I) if (S.Avlingsboks(I).Har(F)) return true;
	if (S.KropanelUnder(M)) for (int32 I = 0; I < S.Bygd.Kroa(S.Hytte); ++I) if (S.Krogjest(I) && S.Gjesteboks(I).Har(F)) return true;
	if (S.SkolepanelUnder(M))
	{
		if (S.Laererboks().Har(F)) return true; const int32 N = S.bVelgLaerer ? S.Kandidater().Num() : static_cast<int32>(S.Bygd.Elever(S.Hytte).size());
		for (int32 I = 0; I < N; ++I) if ((S.bVelgLaerer ? S.Kandidatboks(I) : S.Elevboks(I)).Har(F)) return true;
	}
	return false;
}

EPeker FPeker::Velg()
{
	const FVector2D M = S.Mus; if (S.Start > 0.0 || M.X < 0.0) return EPeker::Pil;
	if (S.bMeny) return S.Meny && S.Meny->Pekes() ? EPeker::Haand : EPeker::Pil;
	if (S.Dra == ASkog::EDra::Ingen && S.MeldingUnder(M)) return EPeker::Haand; // går dit, eller tar beskjeden bort
	if (S.bKart) { FVector2D H, B; S.Kartflate(H, B); return ASkog::FBoks{H, B}.Har(S.TilFlate(M)) ? EPeker::Haand : EPeker::Pil; }
	if (S.Dra == ASkog::EDra::Kart || S.Dra == ASkog::EDra::Tre) return EPeker::Grep;
	if (S.Dra == ASkog::EDra::Velg) return EPeker::Pil;
	static const EPeker Verktoyet[] = {EPeker::Pil, EPeker::Pil, EPeker::Oks, EPeker::Hakke, EPeker::Hammer, EPeker::Hammer, EPeker::Hammer, EPeker::Hammer, EPeker::Kryss}; // i samme rekkefølge som EVerktoy
	if (S.Dra == ASkog::EDra::Omraade) return Verktoyet[static_cast<int32>(S.Verktoy)];
	if (S.Utvikler && S.Utvikler->Over(M) && !S.PanelUnder(M)) return S.Utvikler->Pekes() ? EPeker::Haand : EPeker::Pil;
	if (S.PaaFlate(M)) return Knapp() ? EPeker::Haand : EPeker::Pil;
	if (S.Verktoy != ASkog::EVerktoy::Ingen) return Verktoyet[static_cast<int32>(S.Verktoy)];
	if (S.Dra == ASkog::EDra::Bygg) return Gaar() ? EPeker::Hammer : EPeker::Kryss;
	if (S.HusfeltUnder(M) != husbygg::Del::Ingen) return EPeker::Hammer; // et rom eller en etasje huset kan få
	if (S.FolkUnder(M)) return EPeker::Haand;
	const FIntPoint Her = S.Rute(S.TilVerden(M)); if (Her.X < 0 || Her.Y < 0 || Her.X >= S.Bygd.B || Her.Y >= S.Bygd.H) return EPeker::Pil;
	const bool bKan = KanFaa(); if (!S.Bygd.Kjent(Her.X, Her.Y)) return bKan ? EPeker::Kikkert : EPeker::Pil; // før Maalrute, så et tre i tåken ikke røpes
	if (const int32 H = S.HytteUnder(M))
	{
		// er det plass til en til, gir klikket jobben, og ellers åpner det panelet
		const Ting& T = S.Bygd.ting.at(H); const Arbeidsplass* A = Bygd::Plassen(T.slag); if (!bKan || !A || static_cast<int32>(S.Bygd.Arbeidere(H).size()) >= A->folk) return EPeker::Haand;
		return T.slag == Slag::Gruvehus ? EPeker::Hakke : T.slag == Slag::Smie ? EPeker::Hammer : T.slag == Slag::Brygge ? EPeker::Stang : EPeker::Haand;
	}
	if (byskjerm::Ark Side = byskjerm::Ark::Lukket; !S.Valgt && !S.Nabotegning.Apent()) if (int32 By = -1; S.ByUnder(Her, Side, By)) return EPeker::Haand; // en by, eller de som er på besøk
	const FIntPoint Q = S.Maalrute(M); if (const Ting* T = S.Bygd.Paa(Q.X, Q.Y); T && (T->slag == Slag::Hus || T->slag == Slag::Tomt) && !S.Valgt) return EPeker::Haand; // et klikk åpner huset eller byggeplassen når ingen er valgt
	if (!bKan) return EPeker::Pil; // figurene for arbeid lover at et klikk gir jobben
	switch (S.Bygd.JobbPaa(Q.X, Q.Y))
	{
	case Jobb::Ingen: return EPeker::Pil;
	case Jobb::Hogg: return EPeker::Oks;
	case Jobb::Gruve: return EPeker::Hakke;
	case Jobb::Fiske: return EPeker::Stang;
	case Jobb::Utforsk: return EPeker::Kikkert;
	default: return EPeker::Haand; // jorder, lagre og byggeplasser
	}
}

// ------------------------------------------------ selvtest
void FPeker::LagTest()
{
	const auto Steg1 = [this](TFunction<void()> F) { S.Steg.Add([F] { F(); return true; }); };
	// peker på det første av slaget som musa kan nå, med kameraet over, og sier hva pekeren ble
	const auto Paa = [this](TFunctionRef<bool(int32, int32)> Er)
	{
		const FIntPoint C = S.Rute(S.Hjem()); S.Dra = ASkog::EDra::Ingen; S.Valgt = 0; S.Apent = ASkog::EPanel::Ingen; S.Mus = S.Vindu * 0.5;
		for (int32 D = 1; D < 90; ++D) for (int32 Y = C.Y - D; Y <= C.Y + D; ++Y) for (int32 X = C.X - D; X <= C.X + D; X += FMath::Abs(Y - C.Y) == D ? 1 : 2 * D)
			if (X >= 0 && Y >= 0 && X < S.Bygd.B && Y < S.Bygd.H && Er(X, Y)) { S.Kamera = S.Kameramal = (FVector2D(X, Y) + 0.5) * S.R; if (!S.PaaFlate(S.Mus) && !S.FolkUnder(S.Mus) && S.Maalrute(S.Mus) == FIntPoint(X, Y)) return true; }
		return false;
	};
	const auto Er = [this](Slag Hva) { return [this, Hva](int32 X, int32 Y) { const Ting* T = S.Bygd.Paa(X, Y); return S.Bygd.Kjent(X, Y) && T && T->slag == Hva; }; };
	Steg1([=, this]
	{
		const FVector2D Kam = S.Kamera, Mal = S.Kameramal, Mus = S.Mus; const int32 Valgt = S.Valgt; const auto Apent = S.Apent; const auto Dra = S.Dra; const auto DraSlag = S.DraSlag; const double Start = S.Start; const bool bMeny = S.bMeny, bKart = S.bKart; S.Start = 0.0; S.bMeny = S.bKart = false;
		const auto Sjekk = [this](const TCHAR* Navn, bool bFant, EPeker Vil) { const EPeker Ble = Velg(); S.Sjekk(*FString::Printf(TEXT("musepekeren %s"), Navn), bFant && Ble == Vil); if (!bFant || Ble != Vil) UE_LOG(LogTemp, Error, TEXT("fant %d, ble %d"), bFant ? 1 : 0, static_cast<int32>(Ble)); };
		S.Sjekk(TEXT("musepekerne er lest"), Klar()); bool bLaget = true; for (void* H : Haandtak[Ganger]) bLaget &= H != nullptr; if (Systemet() && Systemet()->IsCreateCursorFromRGBABufferSupported()) S.Sjekk(TEXT("Windows tok imot alle musepekerne"), bLaget); else UE_LOG(LogTemp, Display, TEXT("SELVTEST TALL musepekerne er ikke prøvd i Windows, for spillet går uten vindu"));
		S.Sjekk(TEXT("musepekeren følger skaleringen i Windows"), Storrelse(1.0, false) == 1 && Storrelse(1.5, false) == 1 && Storrelse(2.0, false) == 2 && Storrelse(3.0, false) == 3 && Storrelse(1.0, true) == 2 && Storrelse(2.0, true) == 3 && Ganger == Storrelse(Skalering, bStor));
		bool bTreffer = Klar(); for (int32 N = 0; bTreffer && N < ANTALL; ++N) bTreffer = Bilder[(N * SIDE + Slagene[N].Spiss.Y) * SIDE + Slagene[N].Spiss.X].A == 255; S.Sjekk(TEXT("musepekeren har spissen på figuren"), bTreffer);
		int32 Voksen = 0, Barnet = 0; for (const Folk& F : S.Bygd.folk) (F.barn ? Barnet : Voksen) = F.id;
		// arbeidet vises bare når en voksen er valgt, for ellers gjør klikket ingenting
		const auto Arbeid = [&](TFunctionRef<bool(int32, int32)> Hvor, EPeker Vil)
		{
			const bool bFant = Paa(Hvor), bPil = Velg() == EPeker::Pil; S.Valgt = Voksen; const bool bFlate = S.PaaFlate(S.Mus); const EPeker Ble = Velg(); S.Apent = ASkog::EPanel::Varer; const bool bPanel = S.PaaFlate(S.Mus) || Velg() == EPeker::Pil; S.Apent = ASkog::EPanel::Ingen;
			S.Valgt = Barnet; const bool bBarn = !Barnet || S.PaaFlate(S.Mus) || Velg() == EPeker::Pil; S.Valgt = 0;
			S.Sjekk(*FString::Printf(TEXT("musepekeren er %s bare når en voksen er valgt"), Vil == EPeker::Oks ? TEXT("øks over et tre") : Vil == EPeker::Hakke ? TEXT("hakke over berg") : Vil == EPeker::Stang ? TEXT("fiskestang over vann") : TEXT("kikkert i tåken")), bFant && bPil && Voksen && !bFlate && Ble == Vil && bPanel && bBarn);
		};
		Arbeid(Er(Slag::Tre), EPeker::Oks); Arbeid(Er(Slag::Berg), EPeker::Hakke);
		Arbeid([this](int32 X, int32 Y) { return S.Bygd.Kjent(X, Y) && S.Bygd.Vann(X, Y); }, EPeker::Stang);
		if (S.Bygd.Vokser()) Arbeid([this](int32 X, int32 Y) { return !S.Bygd.Kjent(X, Y); }, EPeker::Kikkert);
		Sjekk(TEXT("er pil over gress"), Paa([this](int32 X, int32 Y) { return S.Bygd.Kjent(X, Y) && S.Bygd.JobbPaa(X, Y) == Jobb::Ingen && !S.Bygd.Paa(X, Y); }), EPeker::Pil);
		const auto Kan = [this](bool b) { return [this, b](int32 X, int32 Y) { return S.Bygd.Kjent(X, Y) && S.Bygd.KanBygge(Slag::Hus, X, Y) == b && (b || S.Bygd.Vann(X, Y)); }; };
		for (const bool b : {true, false}) { const bool bFant = Paa(Kan(b)); S.DraSlag = Slag::Hus; int BB, HH; Bygd::Storrelse(Slag::Hus, BB, HH); S.Mus = S.Vindu * 0.5 + (FVector2D(BB, HH) * 0.5 - 0.5) * S.R * S.Zoom; S.Dra = ASkog::EDra::Bygg; Sjekk(b ? TEXT("er hammer der huset kan stå") : TEXT("er kryss i vannet"), bFant, b ? EPeker::Hammer : EPeker::Kryss); }
		if (!S.Bygd.Alle(Slag::Hus).empty()) Sjekk(TEXT("er hånd over et hus"), Paa([this](int32 X, int32 Y) { const Ting* T = S.Bygd.Paa(X, Y); return T && T->slag == Slag::Hus && T->x == X && T->y == Y; }), EPeker::Haand);
		S.Dra = ASkog::EDra::Kart; Sjekk(TEXT("griper når kartet dras"), true, EPeker::Grep); S.Dra = ASkog::EDra::Ingen;
		S.Mus = (S.Fartsted(1) + 6.0) * S.Flateskala(); Sjekk(TEXT("er hånd over en knapp"), true, EPeker::Haand);
		bool bFolk = false; for (const Folk& F : S.Bygd.folk) if (const ASkog::FVis* V = S.Vis.Find(F.id); V && !bFolk) { S.Kamera = S.Kameramal = V->Sted - FVector2D(0, 20); S.Mus = S.Vindu * 0.5; bFolk = !S.PaaFlate(S.Mus) && S.FolkUnder(S.Mus) != 0; } Sjekk(TEXT("er hånd over en person"), bFolk, EPeker::Haand);
		S.Kamera = Kam; S.Kameramal = Mal; S.Mus = Mus; S.Valgt = Valgt; S.Apent = Apent; S.Dra = Dra; S.DraSlag = DraSlag; S.Start = Start; S.bMeny = bMeny; S.bKart = bKart;
	});
}
