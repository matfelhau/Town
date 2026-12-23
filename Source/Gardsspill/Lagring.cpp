#include "Lagring.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"

using namespace gard;
using arkiv::Svar;

namespace
{
struct FMappedisk : arkiv::Disk
{
	explicit FMappedisk(const FString& M) : Mappe(M) { F.CreateDirectoryTree(*Mappe); }
	FString Sti(const std::string& N) const { return Mappe / Ord8(N); }
	virtual bool Les(const std::string& N, std::string& Ut) override { TArray64<uint8> A; if (!FFileHelper::LoadFileToArray(A, *Sti(N), FILEREAD_Silent)) return false; Ut.assign(reinterpret_cast<const char*>(A.GetData()), static_cast<size_t>(A.Num())); return true; }
	virtual bool Skriv(const std::string& N, const std::string& S) override { TUniquePtr<IFileHandle> H(F.OpenWrite(*Sti(N))); return H && H->Write(reinterpret_cast<const uint8*>(S.data()), static_cast<int64>(S.size())) && H->Flush(true); }
	virtual bool Flytt(const std::string& A, const std::string& B) override { return !F.FileExists(*Sti(B)) && F.MoveFile(*Sti(B), *Sti(A)); }
	virtual bool Slett(const std::string& N) override { return !F.FileExists(*Sti(N)) || F.DeleteFile(*Sti(N)); }
	virtual bool Finnes(const std::string& N) override { return F.FileExists(*Sti(N)); }
	virtual std::vector<std::string> Alle() override { TArray<FString> A; IFileManager::Get().FindFiles(A, *(Mappe / TEXT("*.*")), true, false); std::vector<std::string> U; for (const FString& N : A) U.push_back(Ord8(N)); return U; }
	IPlatformFile& F = FPlatformFileManager::Get().GetPlatformFile(); FString Mappe;
};
// GARD6 gir 6
int32 Regler(const std::string& S) { return S.compare(0, 4, "GARD") == 0 ? FCStringAnsi::Atoi(S.substr(4, 4).c_str()) : 0; }
bool Nyere(const std::string& S) { static const int32 Vaar = Regler(Bygd().Lagre()); return Regler(S) > Vaar; }
void Fyll(arkiv::Hode& H, const Bygd& B) { H.dag = B.Dag(); H.aar = B.Aar(); H.tid = static_cast<int>(B.Tid()); H.folk = static_cast<int>(B.folk.size()); }
}

FLagring::FLagring(const FString& InMappe) : Mappe(InMappe), D(MakeShared<FMappedisk>(InMappe)) { NyttSpill(TEXT("My town")); }

std::string FLagring::Nummer() { static int64 Forrige = 0; Forrige = FMath::Max(Forrige + 1, FDateTime::UtcNow().GetTicks() / 10000); return Ord8(FString::Printf(TEXT("%llx"), Forrige)); }
void FLagring::NyttSpill(const FString& By) { Naa = arkiv::Hode(); Naa.by = Ord8(By); Naa.linje = Nummer(); Sist.clear(); }

TArray<FLagret> FLagring::Alle()
{
	TArray<FLagret> Ut; for (const std::string& N : arkiv::Navnene(*D))
	{
		arkiv::Fil F; FLagret L; L.Fil = N; L.Svar = arkiv::Hent(*D, N, F); L.Hode = F.hode; if (L.Kan() && Nyere(F.deler["bygd"])) L.Svar = Svar::Nyere; if (L.Svar == Svar::Mangler) continue;
		if (!L.Hode.naar) L.Hode.naar = IFileManager::Get().GetTimeStamp(*(Mappe / Ord8(N) + TEXT(".town"))).ToUnixTimestamp(); // hodet kunne ikke leses
		Ut.Add(L);
	}
	Ut.StableSort([](const FLagret& A, const FLagret& B) { return A.Hode.naar > B.Hode.naar; }); return Ut;
}

Svar FLagring::Hent(const std::string& Fil, Bygd& Ut)
{
	arkiv::Fil F; const Svar S = arkiv::Hent(*D, Fil, F); if (S != Svar::Hel && S != Svar::Reserve) return S;
	const std::string& T = F.deler["bygd"]; Bygd N; if (Nyere(T)) return Svar::Nyere; if (!N.Last(T)) return Svar::Odelagt;
	std::string Linje = F.hode.linje;
	if (!F.hode.selv)
	{
		// er spillet kommet lenger enn denne lagringen, skal den automatiske lagringen få ligge. Da fortsetter vi på en egen linje
		arkiv::Fil A; const Svar Q = arkiv::Hent(*D, "auto-" + Linje, A); if (Linje.empty() || (Q != Svar::Mangler && !((Q == Svar::Hel || Q == Svar::Reserve) && (A.hode.naar < F.hode.naar || A.deler["bygd"] == T)))) Linje = Nummer();
	}
	Naa = F.hode; Naa.linje = Linje; Sist = T; Sisttall = F.deler["tall"]; Ut = MoveTemp(N); return S;
}

bool FLagring::Skriv(const std::string& Fil, const FString& Navn, bool bSelv, const Bygd& B, const std::string& S)
{
	arkiv::Fil F; F.hode = Naa; F.hode.navn = Ord8(Navn); F.hode.selv = bSelv; F.hode.naar = FDateTime::UtcNow().ToUnixTimestamp(); Fyll(F.hode, B); F.deler["bygd"] = S; if (Tall) F.deler["tall"] = Tall();
	if (!arkiv::Lagre(*D, Fil, F)) return false;
	Sist = S; Fillagret = Fil; return true;
}
bool FLagring::Selv(const Bygd& B) { const std::string S = B.Lagre(); return S == Sist || Skriv(Autofil(), Ord8(Naa.by), true, B, S); }
bool FLagring::Lagre(const std::string& Fil, const FString& Navn, const Bygd& B) { return Skriv(Fil.empty() ? "save-" + Nummer() : Fil, Navn, false, B, B.Lagre()); }
bool FLagring::Slett(const std::string& Fil) { const bool bOk = arkiv::Slett(*D, Fil); if (bOk) IFileManager::Get().Delete(*Bildefil(Fil), false, false, true); return bOk; }
std::string FLagring::Lesauto() { arkiv::Fil F; const Svar S = arkiv::Hent(*D, Autofil(), F); return S == Svar::Hel ? F.deler["bygd"] : std::string(); }

int32 FLagring::HentGamle(const FString& Fra)
{
	// hver gammel fil hentes én gang, også om den siden blir slettet i listen. Endres den av en eldre utgave av spillet, er den en ny lagring
	const FString Husk = Mappe / TEXT("imported.txt"); TArray<FString> Kjent; FFileHelper::LoadFileToStringArray(Kjent, *Husk); const int32 For = Kjent.Num(); int32 Antall = 0;
	TArray<TPair<FString, FString>> Filer = {{TEXT("skogen.txt"), TEXT("My town")}, {TEXT("skogen_bytte.txt"), TEXT("Older town")}, {TEXT("skogen_forrige.txt"), TEXT("Older town")}}; for (int32 I = 2; I <= 5; ++I) Filer.Add({FString::Printf(TEXT("skogen_forrige_%d.txt"), I), FString::Printf(TEXT("Older town %d"), I)});
	for (const auto& [Navn, By] : Filer)
	{
		FString T; if (!FFileHelper::LoadFileToString(T, *(Fra / Navn), FFileHelper::EHashOptions::None, FILEREAD_Silent)) continue;
		const FString Merke = FMD5::HashAnsiString(*T).Left(16); if (Kjent.Contains(Merke)) continue;
		const std::string S = Ord8(T); Bygd B; if (!B.Last(S)) { Varsel = Nyere(S) ? TEXT("An old town was made by a newer version. It is kept on disk") : TEXT("An old town could not be opened. It is kept on disk"); continue; }
		arkiv::Fil F; F.hode.navn = F.hode.by = Ord8(By); F.hode.linje = Ord8(TEXT("old-") + Merke); F.hode.naar = IFileManager::Get().GetTimeStamp(*(Fra / Navn)).ToUnixTimestamp(); Fyll(F.hode, B); F.deler["bygd"] = S;
		if (arkiv::Lagre(*D, Ord8(TEXT("save-old-") + Merke), F)) { Kjent.Add(Merke); ++Antall; } else Varsel = TEXT("An old town could not be copied. It is kept on disk");
	}
	if (Kjent.Num() > For) FFileHelper::SaveStringArrayToFile(Kjent, *Husk);
	return Antall;
}

FString FLagring::Naar(int64 Tid)
{
	const FDateTime Naa = FDateTime::Now(), T = FDateTime::FromUnixTimestamp(Tid) + (Naa - FDateTime::UtcNow()); const FString Kl = T.ToString(TEXT("%H:%M"));
	if (T.GetDate() == Naa.GetDate()) return TEXT("Today, ") + Kl; if (T.GetDate() == Naa.GetDate() - FTimespan::FromDays(1)) return TEXT("Yesterday, ") + Kl;
	static const TCHAR* M[] = {TEXT("Jan"), TEXT("Feb"), TEXT("Mar"), TEXT("Apr"), TEXT("May"), TEXT("Jun"), TEXT("Jul"), TEXT("Aug"), TEXT("Sep"), TEXT("Oct"), TEXT("Nov"), TEXT("Dec")};
	return FString::Printf(TEXT("%d %s %d, "), T.GetDay(), M[T.GetMonth() - 1], T.GetYear()) + Kl;
}
