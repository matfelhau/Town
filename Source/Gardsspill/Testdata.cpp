#include "Testdata.h"
#include "Kjerne/Bymaal.h"

#include "DynamicRHI.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "Kjerne/Juks.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "RenderTimer.h"

using namespace gard;

// Fanger feilmeldinger fra motoren. Den pakkede utgaven skriver ingen logg, så der kommer det ingen
class FFeillogg : public FOutputDevice
{
public:
	FFeillogg() { if (GLog) GLog->AddOutputDevice(this); }
	virtual ~FFeillogg() override { if (GLog) GLog->RemoveOutputDevice(this); }
	virtual void Serialize(const TCHAR* T, ELogVerbosity::Type V, const FName& K) override { if ((V & ELogVerbosity::VerbosityMask) > ELogVerbosity::Error) return; FScopeLock L(&Laas); if (Linjer.Num() < 50) Linjer.Add(K.ToString() + TEXT(": ") + T); }
	virtual bool CanBeUsedOnAnyThread() const override { return true; }
	TArray<FString> Hent() { FScopeLock L(&Laas); TArray<FString> U = MoveTemp(Linjer); Linjer.Reset(); return U; }
private:
	FCriticalSection Laas; TArray<FString> Linjer;
};

namespace
{
constexpr int32 MELLOM = DOGN / 6; // tikk mellom hver rad
FString Ren(FString T) { T.ReplaceInline(TEXT("\""), TEXT("'")); T.ReplaceInline(TEXT("\r"), TEXT("")); T.ReplaceInline(TEXT("\n"), TEXT(" ")); return TEXT("\"") + T.Left(300) + TEXT("\""); }
FString Ord(const std::string& T) { return UTF8_TO_TCHAR(T.c_str()); }
const TCHAR* Aarstidnavn(const Bygd& G) { static const TCHAR* N[] = {TEXT("spring"), TEXT("summer"), TEXT("autumn"), TEXT("winter")}; return N[static_cast<int32>(G.Tid())]; }
}

void FMaaler::Nytt()
{
	const auto Ms = [](uint32 C) { return static_cast<float>(FPlatformTime::ToMilliseconds(C)); };
	Siste.Ms = FApp::GetDeltaTime() * 1000.0; for (int32 I = 0; I < DELER; ++I) { Siste.Del[I] = Del[I]; Del[I] = 0.0; }
	Siste.Spilltraad = Ms(GGameThreadTime); Siste.Tegnetraad = Ms(GRenderThreadTime); Siste.Kort = Ms(RHIGetGPUFrameCycles());
	if (Bilder.Num() < HUSK) Bilder.Add(Siste); else Bilder[Plass] = Siste;
	Plass = (Plass + 1) % HUSK;
}
FMaaler::FSum FMaaler::Regn(const TArray<FBilde>& B)
{
	FSum U; U.Antall = B.Num(); if (B.IsEmpty()) return U;
	constexpr int32 TALL = sizeof(FBilde) / sizeof(float); double S[TALL] = {}; float* V = &U.Verst.Ms; TArray<float> Tid; Tid.Reserve(B.Num());
	for (const FBilde& X : B) { const float* T = &X.Ms; for (int32 I = 0; I < TALL; ++I) { S[I] += T[I]; V[I] = FMath::Max(V[I], T[I]); } Tid.Add(X.Ms); }
	for (int32 I = 0; I < TALL; ++I) (&U.Snitt.Ms)[I] = S[I] / B.Num();
	Tid.Sort(TGreater<float>()); const int32 N = FMath::Max(1, B.Num() / 100); for (int32 I = 0; I < N; ++I) U.Tregeste += Tid[I] / N;
	return U;
}
double FMaaler::Minne() { return FPlatformMemory::GetStats().UsedPhysical / 1048576.0; }

FTestdata::FTestdata(const FString& InMappe) : Mappe(InMappe), Feil(MakeUnique<FFeillogg>()), Start(FPlatformTime::Seconds())
{
	Filstart = Mappe / FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H%M%S")); Maalfil = Filstart + TEXT("_samples.csv"); Hendelsesfil = Filstart + TEXT("_events.csv"); Dagfil = Filstart + TEXT("_days.csv");
	Maal = TEXT("seconds,mode,town,step,day,year,season,day_percent,speed,people,children,couples,houses,beds,storages,fields,sites,hungry,starving,cold,food_avg,food_min,map_width,map_height,things,memory_mb,frames,frame_ms_avg,frame_ms_slowest_1pct,frame_ms_worst,rules_ms_avg,rules_ms_worst,changes_ms_avg,changes_ms_worst,draw_world_ms_avg,draw_world_ms_worst,draw_ui_ms_avg,draw_ui_ms_worst,dev_tool_ms_avg,game_thread_ms_avg,draw_thread_ms_avg,gpu_ms_avg");
	static const TCHAR* V[] = {TEXT("wood"), TEXT("stone"), TEXT("fish"), TEXT("vegetables"), TEXT("berries")}; const auto Vn = [](int32 I) { return I < static_cast<int32>(UE_ARRAY_COUNT(V)) ? FString(V[I]) : FString::Printf(TEXT("goods%d"), I + 1); };
	for (int32 I = 0; I < VARER; ++I) Maal += FString::Printf(TEXT(",%s_stored,%s_made,%s_used"), *Vn(I), *Vn(I), *Vn(I));
	for (int32 J = 1; J < ANDRE; ++J) { const FString N = Ord(Bygd::Tekst(static_cast<Jobb>(J))).ToLower(); Maal += FString::Printf(TEXT(",has_job_%s,time_%s"), *N, *N); }
	Maal += TEXT(",time_moving_goods_or_walking,time_sleep,time_eat,time_idle,time_play\n"); Hendelser = TEXT("seconds,mode,town,step,day,season,event,who,details\n");
	Dager = TEXT("seconds,mode,town,day,year,season,full_day,day_steps,night_from,season_days,paused_s,speed1_s,speed4_s,other_speed_s,choices,choice_gap_avg_s,choice_gap_longest_s,adults,children,free_beds,idle_pct,idle_reasons,hungry_most,hungry_pct,hungry_longest_steps,cold_most,cold_pct,cold_longest_steps,goal");
	for (int32 I = 0; I < VARER; ++I) Dager += FString::Printf(TEXT(",%s_made,%s_used,%s_stored"), *Vn(I), *Vn(I), *Vn(I));
	for (int32 J = 0; J < ANDRE; ++J) Dager += TEXT(",adults_") + (J ? Ord(Bygd::Tekst(static_cast<Jobb>(J))).ToLower() : FString(TEXT("no_job"))); Dager += TEXT("\n");
}
FString FTestdata::Versjon()
{
	// pakkeskriptet legger versjon.txt ved siden av innholdet. Fra prosjektmappen leses den rett fra git
	FString T; const auto Les = [&T](const FString& F) { T.Reset(); const bool bOk = FFileHelper::LoadFileToString(T, *F, FFileHelper::EHashOptions::None, FILEREAD_Silent); T.TrimStartAndEndInline(); return bOk; };
	if (Les(FPaths::ProjectDir() / TEXT("versjon.txt"))) return T;
	if (!Les(FPaths::ProjectDir() / TEXT(".git/HEAD"))) return TEXT("unknown");
	FString Gren; if (T.Split(TEXT("ref: "), nullptr, &Gren)) return Les(FPaths::ProjectDir() / TEXT(".git") / Gren) ? T.Left(7) + TEXT(" ") + FPaths::GetCleanFilename(Gren) : TEXT("unknown ") + Gren;
	return T.Left(7);
}
FTestdata::~FTestdata() = default;

void FTestdata::Tell(const Bygd& G, int32 Tikk)
{
	const bool bDag = !G.Natt(); int32 Sultne = 0, Kalde = 0; if (!Dogn.Nr) { Dogn.Nr = Bygdnr; Dogn.Dag = G.Dag(); Dogn.Aar = G.Aar(); Dogn.Aarstid = Aarstidnavn(G); for (int32 V = 0; V < VARER; ++V) { Dogn.Laget[V] = G.laget[V]; Dogn.Brukt[V] = G.brukt[V]; } }
	Dogn.Tikk += Tikk;
	for (const Folk& F : G.folk)
	{
		if (!F.barn && bDag) { Dogn.Dagtikk += Tikk; if (F.plan.gjor == Gjor::Ingenting) { Dogn.Ledig += Tikk; Dogn.Grunner.FindOrAdd(static_cast<int32>(F.grunn)) += Tikk; } }
		FIntPoint& L = Lider.FindOrAdd(F.id); const bool bS = F.sult < tall::SULT_SPISER, bK = F.kald(); L.X = bS ? L.X + Tikk : 0; L.Y = bK ? L.Y + Tikk : 0; Sultne += bS; Kalde += bK;
		Dogn.Folketikk += Tikk; Dogn.SultTikk += bS ? Tikk : 0; Dogn.KaldTikk += bK ? Tikk : 0; Dogn.SultLengst = FMath::Max(Dogn.SultLengst, L.X); Dogn.KaldLengst = FMath::Max(Dogn.KaldLengst, L.Y);
		const Gjor D = F.plan.gjor; const int32 S = D == Gjor::Arbeid ? static_cast<int32>(F.plan.jobb) : D == Gjor::Sov ? SOVER : D == Gjor::Spis ? SPISER : D == Gjor::Ingenting ? F.barn ? LEKER : LEDIG : ANDRE;
		Brukt[S] += Tikk; Tikktid += Tikk;
	}
	Dogn.SultFlest = FMath::Max(Dogn.SultFlest, Sultne); Dogn.KaldFlest = FMath::Max(Dogn.KaldFlest, Kalde); if (G.Dag() != Dogn.Dag) Dag(G, Dogn.Tikk >= DOGN - 50);
}

void FTestdata::Tikket(const Bygd& G)
{
	if (!bPaa) return;
	Tell(G, 1); Sisttikk = G.tikk; if (Sistrad < 0 || G.tikk / MELLOM != Sistrad / MELLOM) { const double Fra = FPlatformTime::Seconds(); Rad(G); Egentid += FPlatformTime::Seconds() - Fra; }
}

void FTestdata::Bilde(const Bygd& G, const FMaaler::FBilde& B, const TCHAR* InModus, int32 InFart)
{
	const double Fra = FPlatformTime::Seconds(); if (!bPaa) { for (const FString& L : Feil->Hent()) (void)L; Sisttikk = -1; return; }
	const bool bNy = Modus != InModus || (Sisttikk >= 0 && G.tikk < Sisttikk); if (bNy && Sisttikk >= 0) NyBygd(); // ny skog, forrige bygd eller en lastet kopi
	Modus = InModus; Fart = InFart; if (Sisttikk < 0) { Sistrad = -1; Forrige.Reset(); }
	// en ny bygd: lagringen slik den var da målingen begynte, så den samme dalen kan spilles om igjen
	if (Sisttikk < 0) { Dogn = FDogn(); Lider.Reset(); Sistmaal = G.maalnr; Sistvalg = 0.0; bAvvik = false; const FString Fil = FString::Printf(TEXT("%s_town%d.txt"), *Filstart, Bygdnr); FFileHelper::SaveStringToFile(Ord(G.Lagre()), *Fil); Skriv(G, TEXT("start"), FString(), FString::Printf(TEXT("version %s; map %d x %d; day_steps %d; night_from %d; season_days %d; steps_per_second %d; saved as %s"), *Versjon(), G.B, G.H, DOGN, NATT, AARSDAGER, TIKK, *FPaths::GetCleanFilename(Fil))); }
	Dogn.Fart[Fart == 0 ? 0 : Fart == 1 ? 1 : Fart == 4 ? 2 : 3] += B.Ms * 0.001;
	for (; Sistmaal < FMath::Min(G.maalnr, gard::bymaal::FORST); ++Sistmaal) Skriv(G, TEXT("goal"), FString(), FString::Printf(TEXT("goal %d reached"), Sistmaal + 1)); Sistmaal = G.maalnr;
	if (const int32 N = G.tikk - Sisttikk; Sisttikk >= 0 && N > 0 && N <= 400) Tell(G, N); // et hopp i tid er ikke spilt
	Sisttikk = G.tikk; if (Bilder.Num() < 20000) Bilder.Add(B); // står spillet på pause lenge, holder de første
	static const TCHAR* Navn[] = {TEXT("couple"), TEXT("born"), TEXT("grown_up"), TEXT("arrived"), TEXT("left"), TEXT("winter"), TEXT("spring"), TEXT("froze"), TEXT("starving"), TEXT("new_land")};
	for (const Hendelse& H : G.hendelser)
	{
		const int32 I = static_cast<int32>(H.slag); FString Mer;
		// reglene sier ikke hvorfor noen drar, så det leses av hvordan personen hadde det rett før
		if (H.slag == Hendelse::Dro) if (const FForrige* A = Forrige.Find(H.folk)) Mer = A->bBarn ? TEXT("with a parent") : A->Sultet >= tall::SULT_DRAR - 400 ? TEXT("hunger") : A->Kulde >= tall::KULDE_DRAR ? TEXT("cold") : TEXT("unknown");
		Skriv(G, I < static_cast<int32>(UE_ARRAY_COUNT(Navn)) ? FString(Navn[I]) : FString::Printf(TEXT("event%d"), I), Ord(H.navn), Mer);
	}
	for (const Folk& F : G.folk) if (const FForrige* A = Forrige.Find(F.id); A && A->Jobb != F.jobb) Valgte(G, TEXT("job"), Ord(F.navn), Ord(Bygd::Tekst(A->Jobb)) + TEXT(" to ") + Ord(Bygd::Tekst(F.jobb)));
	Forrige.Reset(); for (const Folk& F : G.folk) Forrige.Add(F.id, {F.sultet, F.kulde + (F.frost >= tall::KALD_NATT ? 1 : 0), F.barn, F.jobb});
	for (const FString& L : Feil->Hent()) Skriv(G, TEXT("error"), FString(), L);
	if (Sistrad < 0 || G.tikk / MELLOM != Sistrad / MELLOM) Rad(G);
	Tom(false); Egentid += FPlatformTime::Seconds() - Fra;
}

void FTestdata::Valgte(const Bygd& G, const FString& Slag1, const FString& Hvem, const FString& Mer)
{
	if (!bPaa) return;
	const double Naa = FPlatformTime::Seconds(), Siden = Sistvalg > 0.0 ? Naa - Sistvalg : 0.0; Sistvalg = Naa; ++Dogn.Valg; Dogn.Mellom += Siden; Dogn.Lengst = FMath::Max(Dogn.Lengst, Siden); Skriv(G, Slag1, Hvem, Mer);
}

void FTestdata::Dag(const Bygd& G, bool bHel)
{
	// varer skal aldri forsvinne eller dobles. Sies fra om én gang per bygd
	for (int32 V = 0; V < VARER && !bAvvik; ++V) if (const long long A = Juks::Avvik(G, static_cast<Vare>(V))) { bAvvik = true; Varsel = FString::Printf(TEXT("Goods do not add up: %+lld of goods %d"), A, V + 1); Skriv(G, TEXT("error"), FString(), Varsel); }
	const FDogn& D = Dogn; const auto Pst = [](long long A, long long B) { return B ? 100.0 * A / B : 0.0; }; int32 Jobber[ANDRE] = {}, Barn = 0, Hus = 0; for (const Folk& F : G.folk) if (F.barn) ++Barn; else if (F.jobb < Jobb::Antall) ++Jobber[static_cast<int32>(F.jobb)];
	Hus = static_cast<int32>(G.Alle(Slag::Hus).size());
	const int32 N = static_cast<int32>(G.folk.size()); FString Hvorfor; TMap<int32, long long> Grunner = D.Grunner; Grunner.ValueSort(TGreater<long long>()); for (const auto& [Nr, A] : Grunner) { const FString T = Ord(Bygd::Tekst(static_cast<Grunn>(Nr))); Hvorfor += FString::Printf(TEXT("%s%s %.0f%%"), Hvorfor.IsEmpty() ? TEXT("") : TEXT("; "), T.IsEmpty() ? TEXT("Free time") : *T, Pst(A, D.Ledig)); }
	Dager += FString::Printf(TEXT("%.1f,%s,%d,%d,%d,%s,%d,%d,%d,%d"), FPlatformTime::Seconds() - Start, *Modus, Bygdnr, D.Dag, D.Aar, *D.Aarstid, bHel ? 1 : 0, DOGN, NATT, AARSDAGER);
	Dager += FString::Printf(TEXT(",%.1f,%.1f,%.1f,%.1f,%d,%.1f,%.1f"), D.Fart[0], D.Fart[1], D.Fart[2], D.Fart[3], D.Valg, D.Valg ? D.Mellom / D.Valg : 0.0, D.Lengst);
	Dager += FString::Printf(TEXT(",%d,%d,%d,%.1f,%s"), N - Barn, Barn, FMath::Max(0, G.Sengene() - N), Pst(D.Ledig, D.Dagtikk), *Ren(Hvorfor));
	Dager += FString::Printf(TEXT(",%d,%.1f,%d,%d,%.1f,%d,%d"), D.SultFlest, Pst(D.SultTikk, D.Folketikk), D.SultLengst, D.KaldFlest, Pst(D.KaldTikk, D.Folketikk), D.KaldLengst, G.maalnr);
	for (int32 V = 0; V < VARER; ++V) Dager += FString::Printf(TEXT(",%lld,%lld,%d"), G.laget[V] - D.Laget[V], G.brukt[V] - D.Brukt[V], G.Antall(static_cast<Vare>(V)));
	for (const int32 J : Jobber) Dager += FString::Printf(TEXT(",%d"), J); Dager += TEXT("\n"); Dogn = FDogn();
}

void FTestdata::Rad(const Bygd& G)
{
	Sistrad = G.tikk; int32 Barn = 0, Par = 0, Sultne = 0, Tomme = 0, Kalde = 0, Minst = tall::METT; int64 Sum = 0; int32 Jobber[ANDRE] = {}, Hus = 0, Lagre = 0, Jorder = 0, Tomter = 0;
	for (const Folk& F : G.folk) { Barn += F.barn; Par += F.partner > F.id; Sultne += F.sult < tall::SULT_SPISER; Tomme += F.sult == 0; Kalde += F.kald(); Minst = FMath::Min(Minst, F.sult); Sum += F.sult; if (F.jobb < Jobb::Antall) ++Jobber[static_cast<int32>(F.jobb)]; }
	const auto Tell1 = [&G](Slag H) { return static_cast<int32>(G.Alle(H).size()); }; Hus = Tell1(Slag::Hus); Lagre = Tell1(Slag::Lager); Jorder = Tell1(Slag::Aaker); Tomter = Tell1(Slag::Tomt);
	const int32 N = static_cast<int32>(G.folk.size()); const auto Andel = [this](int32 S) { return Tikktid ? 100.0 * Brukt[S] / Tikktid : 0.0; };
	Maal += FString::Printf(TEXT("%.1f,%s,%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d"), FPlatformTime::Seconds() - Start, *Modus, Bygdnr, G.tikk, G.Dag(), G.Aar(), Aarstidnavn(G), G.tikk % DOGN * 100 / DOGN, Fart, N, Barn, Par, Hus, G.Sengene(), Lagre, Jorder, Tomter);
	Maal += FString::Printf(TEXT(",%d,%d,%d,%d,%d,%d,%d,%d,%.0f"), Sultne, Tomme, Kalde, static_cast<int32>(N ? Sum * 100 / N / tall::METT : 0), N ? Minst * 100 / tall::METT : 0, G.B, G.H, static_cast<int32>(G.ting.size()), FMaaler::Minne());
	// spilles tiden fort, kommer det flere rader i samme bilde. Da står målingene tomme i alle unntatt den første
	if (const FMaaler::FSum M = FMaaler::Regn(Bilder); M.Antall)
	{
		Maal += FString::Printf(TEXT(",%d,%.2f,%.2f,%.2f"), M.Antall, M.Snitt.Ms, M.Tregeste, M.Verst.Ms);
		for (int32 I = 0; I < static_cast<int32>(EDel::Verktoy); ++I) Maal += FString::Printf(TEXT(",%.3f,%.3f"), M.Snitt.Del[I], M.Verst.Del[I]);
		Maal += FString::Printf(TEXT(",%.3f,%.2f,%.2f,%.2f"), M.Snitt.Del[static_cast<int32>(EDel::Verktoy)], M.Snitt.Spilltraad, M.Snitt.Tegnetraad, M.Snitt.Kort);
	}
	else Maal += TEXT(",0,,,,,,,,,,,,,,,");
	for (int32 V = 0; V < VARER; ++V) Maal += FString::Printf(TEXT(",%d,%lld,%lld"), G.Antall(static_cast<Vare>(V)), G.laget[V], G.brukt[V]);
	for (int32 J = 1; J < ANDRE; ++J) Maal += FString::Printf(TEXT(",%d,%.1f"), Jobber[J], Andel(J));
	for (const int32 S : {static_cast<int32>(ANDRE), static_cast<int32>(SOVER), static_cast<int32>(SPISER), static_cast<int32>(LEDIG), static_cast<int32>(LEKER)}) Maal += FString::Printf(TEXT(",%.1f"), Andel(S));
	Maal += TEXT("\n"); FMemory::Memzero(Brukt); Tikktid = 0; Bilder.Reset();
}

void FTestdata::Skriv(const Bygd& G, const FString& Slag1, const FString& Hvem, const FString& Mer)
{
	if (bPaa) Hendelser += FString::Printf(TEXT("%.1f,%s,%d,%d,%d,%s,%s,%s,%s\n"), FPlatformTime::Seconds() - Start, *Modus, Bygdnr, G.tikk, G.Dag(), Aarstidnavn(G), *Slag1, *Ren(Hvem), *Ren(Mer));
}

void FTestdata::Tom(bool bNaa)
{
	const double Naa = FPlatformTime::Seconds(); if ((!bNaa && Naa - Sistskrevet < 1.0) || (Maal.IsEmpty() && Hendelser.IsEmpty() && Dager.IsEmpty())) return;
	Sistskrevet = Naa; const auto Ut = [](FString& T, const FString& Fil) { if (!T.IsEmpty()) FFileHelper::SaveStringToFile(T, *Fil, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append | FILEWRITE_AllowRead); T.Reset(); };
	Ut(Maal, Maalfil); Ut(Hendelser, Hendelsesfil); Ut(Dager, Dagfil);
}

void FTestdata::Slutt(const Bygd& G)
{
	if (bSlutt) return;
	bSlutt = true; const double Alt = FPlatformTime::Seconds() - Start; if (bPaa && Sisttikk >= 0) { Rad(G); if (Dogn.Tikk) Dag(G, false); }
	Skriv(G, TEXT("end"), FString(), FString::Printf(TEXT("recording took %.3f%% of the time"), Alt > 0.0 ? Egentid * 100.0 / Alt : 0.0)); Tom(true);
}
