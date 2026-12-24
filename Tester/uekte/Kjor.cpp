// Kjører spillet uten Unreal: innholdet i den uekte motoren, og et program som åpner spillet, teller bilder og tar skjermbilder.
// Bygges av Tester/skjerm.sh. Tiden går med faste steg på et sekstidels sekund, så samme prøve gir samme bilder hver gang. Se Dokumenter/Uekte-unreal.md.
#include "Spill.h"
#include "Utvikler.h"

#include "Async/ParallelFor.h"
#include "Components/AudioComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformProcess.h"
#include "Hash/CityHash.h"
#include "ImageUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Misc/SecureHash.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "Sound/SoundWaveProcedural.h"
#include "UnrealClient.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <thread>
#include <zlib.h>

namespace fs = std::filesystem;

namespace
{
constexpr double STEG = 1.0 / 60.0;
int64 BildeNaa = 0;
FString Linje, Rot, Lagret, Foto; FVector2D Vindu(1920.0, 1080.0); double Klokka = 100.0; bool bSlutt = false; int32 Svar = 0;
UWorld* Verden = nullptr; UGameViewportClient* Utsikt = nullptr; APlayerController* Spiller = nullptr; TSharedPtr<SWidget> Flaten;
std::vector<TFunction<void()>>& Ventende() { static std::vector<TFunction<void()>> L; return L; }
std::vector<FOutputDevice*> Lyttere; std::vector<FTickerDelegate> Tikkere;

std::string Smal(const TCHAR* T) { std::string U; for (; *T; ++T) { const uint32 C = uint32(*T); if (C < 0x80) U += char(C); else if (C < 0x800) { U += char(0xC0 | C >> 6); U += char(0x80 | (C & 63)); } else if (C < 0x10000) { U += char(0xE0 | C >> 12); U += char(0x80 | (C >> 6 & 63)); U += char(0x80 | (C & 63)); } else { U += char(0xF0 | C >> 18); U += char(0x80 | (C >> 12 & 63)); U += char(0x80 | (C >> 6 & 63)); U += char(0x80 | (C & 63)); } } return U; }
std::wstring Bred(const char* T, size_t N) { std::wstring U; for (size_t I = 0; I < N;) { const uint8 C = uint8(T[I]); const int M = C < 0x80 ? 0 : C < 0xE0 ? 1 : C < 0xF0 ? 2 : 3; uint32 V = M == 0 ? C : C & (0x3F >> M); for (int K = 1; K <= M && I + size_t(K) < N; ++K) V = V << 6 | (uint8(T[I + size_t(K)]) & 63); U += TCHAR(V); I += size_t(M) + 1; } return U; }
fs::path Sti(const TCHAR* F) { return fs::path(Smal(F)); }
bool Lesfil(const TCHAR* F, std::string& Ut) { std::ifstream I(Sti(F), std::ios::binary); if (!I) return false; std::stringstream S; S << I.rdbuf(); Ut = S.str(); return true; }
// Et ødelagt lagringshode får datoen fra filen. Bruk samme klokke som i et lesbart hode.
bool SettFiltid(const TCHAR* F)
{
	const auto T = FDateTime::UtcNow().GetTicks() - FDateTime::FromUnixTimestamp(0).GetTicks();
	using Tikk = std::chrono::duration<int64, std::ratio<1, 10000000>>;
	const std::chrono::sys_time<Tikk> Tid{Tikk(T)};
	std::error_code E; fs::last_write_time(Sti(F), std::chrono::time_point_cast<fs::file_time_type::duration>(std::chrono::file_clock::from_sys(Tid)), E); return !E;
}
bool Skrivfil(const TCHAR* F, const char* D, size_t N, bool bLeggTil = false) { std::error_code E; fs::create_directories(Sti(F).parent_path(), E); std::ofstream O(Sti(F), std::ios::binary | (bLeggTil ? std::ios::app : std::ios::trunc)); O.write(D, std::streamsize(N)); O.close(); return O && SettFiltid(F); }

// ---- PNG, bare slik bildene i Content er lagret: 8 bit uten linjesprang, med eller uten palett
uint32 Tall32(const uint8* P) { return uint32(P[0]) << 24 | uint32(P[1]) << 16 | uint32(P[2]) << 8 | P[3]; }
bool LesPng(const TCHAR* Navn, FImage& Ut)
{
	std::string F; if (!Lesfil(Navn, F) || F.size() < 33 || F.compare(1, 3, "PNG")) return false;
	const uint8* D = reinterpret_cast<const uint8*>(F.data()); const int32 B = int32(Tall32(D + 16)), H = int32(Tall32(D + 20)); const int Type = D[25]; const size_t K = Type == 0 || Type == 3 ? 1 : Type == 4 ? 2 : Type == 2 ? 3 : 4; if (D[24] != 8 || D[28]) return false;
	std::string Pakket, Palett, Dekning; for (size_t I = 8; I + 12 <= F.size();) { const size_t N = Tall32(D + I); const std::string T = F.substr(I + 4, 4), V = F.substr(I + 8, N); if (T == "IDAT") Pakket += V; else if (T == "PLTE") Palett = V; else if (T == "tRNS") Dekning = V; I += N + 12; }
	const size_t Rad = size_t(B) * K; std::vector<uint8> R((Rad + 1) * size_t(H)); uLongf Lengde = uLongf(R.size()); if (uncompress(R.data(), &Lengde, reinterpret_cast<const Bytef*>(Pakket.data()), uLong(Pakket.size())) != Z_OK || Lengde != R.size()) return false;
	Ut = FImage(B, H, ERawImageFormat::BGRA8); FColor* C = reinterpret_cast<FColor*>(Ut.RawData.GetData()); std::vector<uint8> Over(Rad);
	for (size_t Y = 0; Y < size_t(H); ++Y)
	{
		uint8* L = &R[Y * (Rad + 1)]; const int Filter = *L++;
		for (size_t X = 0; X < Rad; ++X)
		{
			const int V = X >= K ? L[X - K] : 0, O = Over[X], VO = X >= K ? Over[X - K] : 0; int G = 0;
			if (Filter == 1) G = V; else if (Filter == 2) G = O; else if (Filter == 3) G = (V + O) / 2; else if (Filter == 4) { const int P = V + O - VO, A1 = std::abs(P - V), A2 = std::abs(P - O), A3 = std::abs(P - VO); G = A1 <= A2 && A1 <= A3 ? V : A2 <= A3 ? O : VO; }
			L[X] = uint8(L[X] + G);
		}
		std::copy(L, L + Rad, Over.begin());
		for (size_t X = 0; X < size_t(B); ++X) { const uint8* P = L + X * K; FColor& Q = C[Y * size_t(B) + X]; if (Type == 3) { const size_t N = *P; Q = FColor(uint8(Palett[N * 3]), uint8(Palett[N * 3 + 1]), uint8(Palett[N * 3 + 2]), N < Dekning.size() ? uint8(Dekning[N]) : 255); } else if (K <= 2) Q = FColor(P[0], P[0], P[0], K == 2 ? P[1] : 255); else Q = FColor(P[0], P[1], P[2], K == 4 ? P[3] : 255); }
	}
	return true;
}
bool SkrivPng(const TCHAR* Navn, const FColor* C, int32 B, int32 H)
{
	std::vector<uint8> R; R.reserve(size_t(B * 3 + 1) * size_t(H)); for (int32 Y = 0; Y < H; ++Y) { R.push_back(Y ? 2 : 0); for (int32 X = 0; X < B; ++X) { const FColor N = C[Y * B + X], O = Y ? C[(Y - 1) * B + X] : FColor(0, 0, 0); R.push_back(uint8(N.R - O.R)); R.push_back(uint8(N.G - O.G)); R.push_back(uint8(N.B - O.B)); } }
	uLongf Lengde = compressBound(uLong(R.size())); std::string Z(Lengde, 0); if (compress2(reinterpret_cast<Bytef*>(Z.data()), &Lengde, R.data(), uLong(R.size()), 6) != Z_OK) return false; Z.resize(Lengde);
	const auto Be = [](uint32 V) { return std::string{char(V >> 24), char(V >> 16), char(V >> 8), char(V)}; }; const auto Del = [&](const std::string& T, const std::string& V) { const std::string A = T + V; return Be(uint32(V.size())) + A + Be(uint32(crc32(0, reinterpret_cast<const Bytef*>(A.data()), uInt(A.size())))); };
	const std::string Alt = std::string("\x89PNG\r\n\x1a\n") + Del("IHDR", Be(uint32(B)) + Be(uint32(H)) + std::string("\x08\x02\0\0\0", 5)) + Del("IDAT", Z) + Del("IEND", ""); return Skrivfil(Navn, Alt.data(), Alt.size());
}

// ---- skjermkortet: trekanter med bilde og farge. Farger ganges som lys, og legges oppå hverandre som de står på skjermen, slik Slate gjør
struct FTabell { float Lys[256]; uint8 Skjerm[4097]; FTabell() { for (int I = 0; I < 256; ++I) { const double C = I / 255.0; Lys[I] = float(C <= 0.04045 ? C / 12.92 : std::pow((C + 0.055) / 1.055, 2.4)); } for (int I = 0; I <= 4096; ++I) { const double C = I / 4096.0; Skjerm[I] = uint8(255.0 * (C <= 0.0031308 ? C * 12.92 : 1.055 * std::pow(C, 1.0 / 2.4) - 0.055) + 0.5); } } };
const FTabell& Tabell() { static const FTabell T; return T; }
void Trekant(const FSlateVertex& A, const FSlateVertex& B, const FSlateVertex& C, const UTexture2D& T, TArray<FColor>& Ut, int32 Br, int32 Fra, int32 Til)
{
	const double Ax = A.Position.X, Ay = A.Position.Y, Bx = B.Position.X - Ax, By = B.Position.Y - Ay, Cx = C.Position.X - Ax, Cy = C.Position.Y - Ay, Areal = Bx * Cy - By * Cx; if (std::fabs(Areal) < 1e-9) return;
	const FTabell& L = Tabell(); const int32 Tb = T.Innhold.Mips[0].SizeX, Th = T.Innhold.Mips[0].SizeY; const FColor* Bilde = reinterpret_cast<const FColor*>(T.Innhold.Mips[0].BulkData.D.data()); const bool bJevn = T.Filter != TF_Nearest, bGjenta = T.AddressX == TA_Wrap;
	const double Topp = Ay + FMath::Min(0.0, FMath::Min(By, Cy)), Bunn = Ay + FMath::Max(0.0, FMath::Max(By, Cy));
	const int32 Y0 = FMath::Max(Fra, int32(FMath::Clamp(std::ceil(Topp - 0.5), -1e6, 1e6))), Y1 = FMath::Min(Til, int32(FMath::Clamp(std::ceil(Bunn - 0.5), -1e6, 1e6)));
	for (int32 Y = Y0; Y < Y1; ++Y)
	{
		const double Py = Y + 0.5 - Ay; double V = 1e9, H = -1e9; const double P[4][2] = {{0, 0}, {Bx, By}, {Cx, Cy}, {0, 0}};
		for (int I = 0; I < 3; ++I) if ((P[I][1] <= Py) != (P[I + 1][1] <= Py)) { const double X = P[I][0] + (Py - P[I][1]) / (P[I + 1][1] - P[I][1]) * (P[I + 1][0] - P[I][0]); V = FMath::Min(V, X); H = FMath::Max(H, X); }
		const int32 X0 = int32(FMath::Clamp(std::ceil(V + Ax - 0.5), 0.0, double(Br))), X1 = int32(FMath::Clamp(std::ceil(H + Ax - 0.5), 0.0, double(Br)));
		for (int32 X = X0; X < X1; ++X)
		{
			const double Px = X + 0.5 - Ax, Vb = (Px * Cy - Py * Cx) / Areal, Vc = (Bx * Py - By * Px) / Areal, Va = 1.0 - Vb - Vc; const auto Bland = [&](double Q, double R, double S) { return Q * Va + R * Vb + S * Vc; };
			const double U = Bland(A.TexCoords.X, B.TexCoords.X, C.TexCoords.X) * Tb, W = Bland(A.TexCoords.Y, B.TexCoords.Y, C.TexCoords.Y) * Th; float F[4] = {};
			const auto Hent = [&](int32 I, int32 J, float Vekt) { if (Vekt <= 0.0f) return; I = bGjenta ? ((I % Tb) + Tb) % Tb : FMath::Clamp(I, 0, Tb - 1); J = bGjenta ? ((J % Th) + Th) % Th : FMath::Clamp(J, 0, Th - 1); const FColor& Q = Bilde[size_t(J) * size_t(Tb) + size_t(I)]; F[0] += L.Lys[Q.R] * Vekt; F[1] += L.Lys[Q.G] * Vekt; F[2] += L.Lys[Q.B] * Vekt; F[3] += Q.A / 255.0f * Vekt; };
			if (bJevn) { const double Uf = std::floor(U - 0.5), Wf = std::floor(W - 0.5); const float Du = float(U - 0.5 - Uf), Dw = float(W - 0.5 - Wf); const int32 I = int32(Uf), J = int32(Wf); Hent(I, J, (1 - Du) * (1 - Dw)); Hent(I + 1, J, Du * (1 - Dw)); Hent(I, J + 1, (1 - Du) * Dw); Hent(I + 1, J + 1, Du * Dw); } else Hent(int32(std::floor(U)), int32(std::floor(W)), 1.0f);
			const float Dekk = F[3] * float(Bland(A.Color.A, B.Color.A, C.Color.A) / 255.0); if (Dekk <= 0.0005f) continue;
			FColor& Q = Ut[Y * Br + X]; const auto Legg = [&](uint8& Til2, float Tex, uint8 Ca, uint8 Cb, uint8 Cc) { const float Ny = L.Skjerm[FMath::Clamp(int32(Tex * Bland(L.Lys[Ca], L.Lys[Cb], L.Lys[Cc]) * 4096.0), 0, 4096)]; Til2 = uint8(Til2 + (Ny - Til2) * FMath::Min(Dekk, 1.0f) + 0.5f); };
			Legg(Q.R, F[0], A.Color.R, B.Color.R, C.Color.R); Legg(Q.G, F[1], A.Color.G, B.Color.G, C.Color.G); Legg(Q.B, F[2], A.Color.B, B.Color.B, C.Color.B);
		}
	}
}
FSlateWindowElementList Mal(const SWidget& W) { FSlateWindowElementList U; FGeometry G; G.Maal = Vindu; W.OnPaint(FPaintArgs(), G, FSlateRect(), U, 0, FWidgetStyle(), true); return U; }
TArray<FColor> Fremkall(const FSlateWindowElementList& U)
{
	const int32 B = int32(Vindu.X), H = int32(Vindu.Y), N = FMath::Max(1, int32(std::thread::hardware_concurrency())); TArray<FColor> Ut; Ut.Init(FColor(0, 0, 0), B * H); Tabell();
	// hver tråd tar sin stripe av skjermen, og tegner alt i samme rekkefølge
	std::vector<std::thread> T; for (int32 I = 0; I < N; ++I) T.emplace_back([&, I] { for (const FSlateWindowElementList::FDel& D : U.Deler) if (const UTexture2D* Q = Cast<UTexture2D>(D.Bilde)) for (int32 K = 0; K + 2 < D.I.Num(); K += 3) Trekant(D.V[int32(D.I[K])], D.V[int32(D.I[K + 1])], D.V[int32(D.I[K + 2])], *Q, Ut, B, H * I / N, H * (I + 1) / N); });
	for (std::thread& Q : T) Q.join(); return Ut;
}
}

// ---- tekst, tid og filer
const TCHAR* FCString::Stristr(const TCHAR* A, const TCHAR* B) { const FString F(A); const int32 I = F.Find(B); return I == INDEX_NONE ? nullptr : A + I; }
FTCHARToUTF8::FTCHARToUTF8(const TCHAR* C) : T(Smal(C)) {}
FUTF8ToTCHAR::FUTF8ToTCHAR(const ANSICHAR* C) : T(Bred(C, std::strlen(C))) {}
FColor FLinearColor::ToFColor(bool bSrgb) const { const auto F = [bSrgb](float V) { V = FMath::Clamp(V, 0.0f, 1.0f); return uint8((bSrgb ? (V <= 0.0031308f ? V * 12.92f : 1.055f * std::pow(V, 1.0f / 2.4f) - 0.055f) : V) * 255.999f); }; return FColor(F(R), F(G), F(B), uint8(FMath::Clamp(A, 0.0f, 1.0f) * 255.999f)); }
// Hvert blikk på klokka koster 20 mikrosekunder. Da tar ting tid, og det som skal holde på til tiden er ute, blir ferdig, men likt hver gang
double FPlatformTime::Seconds() { return Klokka += 2e-5; }
uint32 FPlatformTime::Cycles() { return uint32(Seconds() * 1e6); }
float FPlatformTime::ToMilliseconds(uint32 C) { return float(C) / 1000.0f; }
double FApp::GetDeltaTime() { return STEG; }
uint32 GRenderThreadTime = 0, GGameThreadTime = 0, GRHIThreadTime = 0; uint32 RHIGetGPUFrameCycles(uint32) { return 0; }
FPlatformMemoryStats FPlatformMemory::GetStats() { FPlatformMemoryStats M{}; M.UsedPhysical = 500u << 20; return M; } // ikke målt
void FPlatformMisc::RequestExitWithStatus(bool, uint8 Kode) { bSlutt = true; Svar = Kode; }
void FPlatformProcess::ExploreFolder(const TCHAR*) {}
void FPlatformProcess::Sleep(float S) { std::this_thread::sleep_for(std::chrono::duration<float>(S)); }
void UKismetSystemLibrary::QuitGame(const UObject*, APlayerController*, EQuitPreference::Type, bool) { bSlutt = true; }

namespace { constexpr int64 SEKUND = 10000000, UNIX = 62135596800; std::tm Deler(int64 T) { const std::time_t S = std::time_t(T / SEKUND - UNIX); std::tm R{}; gmtime_r(&S, &R); return R; } }
FTimespan FTimespan::FromDays(double D) { return {int64(D * 86400.0 * double(SEKUND))}; }
FDateTime FDateTime::UtcNow()
{
	// Vent i selvtesten følger bildene. To lagringer med ett sekund imellom skal også få ulike tider på raske maskiner.
	static const int64 Start = UNIX * SEKUND + std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count() * SEKUND;
	return FDateTime(Start + int64(BildeNaa * STEG * SEKUND));
}
FDateTime FDateTime::Now() { return UtcNow(); }
FDateTime FDateTime::FromUnixTimestamp(int64 S) { return FDateTime((S + UNIX) * SEKUND); }
int64 FDateTime::ToUnixTimestamp() const { return T / SEKUND - UNIX; }
int32 FDateTime::GetYear() const { return Deler(T).tm_year + 1900; }
int32 FDateTime::GetMonth() const { return Deler(T).tm_mon + 1; }
int32 FDateTime::GetDay() const { return Deler(T).tm_mday; }
int32 FDateTime::GetHour() const { return Deler(T).tm_hour; }
int32 FDateTime::GetMinute() const { return Deler(T).tm_min; }
FDateTime FDateTime::GetDate() const { return FDateTime(T - T % (86400 * SEKUND)); }
FString FDateTime::ToString(const TCHAR* F) const { const std::tm R = Deler(T); char U[256]; return std::strftime(U, sizeof(U), Smal(F).c_str(), &R) ? FString(UTF8_TO_TCHAR(U)) : FString(); }
FTimespan FDateTime::operator-(const FDateTime& O) const { return {T - O.T}; }
FDateTime FDateTime::operator-(const FTimespan& O) const { return FDateTime(T - O.T); }
FDateTime FDateTime::operator+(const FTimespan& O) const { return FDateTime(T + O.T); }

const TCHAR* FCommandLine::Get() { return *Linje; }
bool FParse::Param(const TCHAR* L, const TCHAR* N) { TArray<FString> D; FString(L).ParseIntoArrayWS(D); return D.Contains(FString(TEXT("-")) + N); }
bool FParse::Value(const TCHAR* L, const TCHAR* N, FString& Ut, bool bStopp) { const TCHAR* P = FCString::Stristr(L, N); if (!P) return false; P += FCString::Strlen(N); Ut.Reset(); while (*P && !FChar::IsWhitespace(*P) && !(bStopp && *P == L',')) Ut += *P++; return true; }
FString FPaths::ProjectDir() { return Rot + TEXT("/"); }
FString FPaths::ProjectContentDir() { return Rot + TEXT("/Content/"); }
FString FPaths::ProjectSavedDir() { return Lagret + TEXT("/"); }
FString FPaths::ConvertRelativePathToFull(const FString& P) { return P; }
FString FPaths::GetBaseFilename(const FString& P, bool bUtenMappe) { const fs::path F = Sti(*P); return UTF8_TO_TCHAR((bUtenMappe ? F.stem() : F.parent_path() / F.stem()).generic_string().c_str()); }
FString FPaths::GetCleanFilename(const FString& P) { return UTF8_TO_TCHAR(Sti(*P).filename().string().c_str()); }
FString FPaths::GetPath(const FString& P) { return UTF8_TO_TCHAR(Sti(*P).parent_path().string().c_str()); }
bool FPaths::FileExists(const FString& P) { std::error_code E; return fs::is_regular_file(Sti(*P), E); }

IFileManager& IFileManager::Get() { static IFileManager M; return M; }
bool IFileManager::FileExists(const TCHAR* F) { return FPaths::FileExists(F); }
int64 IFileManager::FileSize(const TCHAR* F) { std::error_code E; const auto N = fs::file_size(Sti(F), E); return E ? -1 : int64(N); }
FDateTime IFileManager::GetTimeStamp(const TCHAR* F) { std::error_code E; const auto T = fs::last_write_time(Sti(F), E); return E ? FDateTime() : FDateTime(UNIX * SEKUND + std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::file_clock::to_sys(T).time_since_epoch()).count() / 100); }
bool IFileManager::Delete(const TCHAR* F, bool bMaaFinnes, bool, bool) { std::error_code E; return fs::remove(Sti(F), E) || (!bMaaFinnes && !E); }
bool IFileManager::DeleteDirectory(const TCHAR* F, bool bMaaFinnes, bool bHele) { std::error_code E; const bool b = bHele ? fs::remove_all(Sti(F), E) > 0 : fs::remove(Sti(F), E); return b || (!bMaaFinnes && !E); }
bool IFileManager::MakeDirectory(const TCHAR* F, bool bHele) { std::error_code E; if (bHele) fs::create_directories(Sti(F), E); else fs::create_directory(Sti(F), E); return !E; }
uint32 IFileManager::Copy(const TCHAR* Til, const TCHAR* Fra, bool, bool) { std::error_code E; fs::create_directories(Sti(Til).parent_path(), E); return fs::copy_file(Sti(Fra), Sti(Til), fs::copy_options::overwrite_existing, E) && SettFiltid(Til) ? 0u : 1u; }
void IFileManager::FindFiles(TArray<FString>& Ut, const TCHAR* S, bool bFiler, bool bMapper) { std::error_code E; const fs::path P = Sti(S); const std::string M = P.filename().string(), Type = M == "*.*" || M == "*" ? "" : M.substr(M.find('*') + 1); for (const auto& D : fs::directory_iterator(P.parent_path(), E)) { const std::string N = D.path().filename().string(); if ((D.is_directory() ? bMapper : bFiler) && N.size() >= Type.size() && N.compare(N.size() - Type.size(), Type.size(), Type) == 0) Ut.Add(UTF8_TO_TCHAR(N.c_str())); } }

namespace
{
struct FHandtak : IFileHandle { std::fstream F; explicit FHandtak(const TCHAR* N, std::ios::openmode M) : F(Sti(N), M | std::ios::binary) {} virtual int64 Size() override { F.seekg(0, std::ios::end); return int64(F.tellg()); } virtual bool Read(uint8* D, int64 N) override { return bool(F.read(reinterpret_cast<char*>(D), N)); } virtual bool Write(const uint8* D, int64 N) override { return bool(F.write(reinterpret_cast<const char*>(D), N)); } virtual bool Flush(const bool) override { return bool(F.flush()); } };
struct FDisk : IPlatformFile
{
	virtual bool FileExists(const TCHAR* F) override { return FPaths::FileExists(F); } virtual bool DeleteFile(const TCHAR* F) override { std::error_code E; return fs::remove(Sti(F), E); } virtual bool MoveFile(const TCHAR* Til, const TCHAR* Fra) override { std::error_code E; fs::rename(Sti(Fra), Sti(Til), E); return !E; } virtual bool CreateDirectoryTree(const TCHAR* F) override { std::error_code E; fs::create_directories(Sti(F), E); return !E; }
	static IFileHandle* Ta(const TCHAR* F, std::ios::openmode M) { FHandtak* H = new FHandtak(F, M); if (H->F) return H; delete H; return nullptr; } virtual IFileHandle* OpenRead(const TCHAR* F, bool) override { return Ta(F, std::ios::in); } virtual IFileHandle* OpenWrite(const TCHAR* F, bool bLeggTil, bool) override { return Ta(F, std::ios::out | (bLeggTil ? std::ios::app : std::ios::trunc)); }
};
}
FPlatformFileManager& FPlatformFileManager::Get() { static FPlatformFileManager M; return M; }
IPlatformFile& FPlatformFileManager::GetPlatformFile() { static FDisk D; return D; }
bool FFileHelper::LoadFileToArray(TArray<uint8>& Ut, const TCHAR* F, uint32) { std::string S; if (!Lesfil(F, S)) return false; Ut = TArray<uint8>(reinterpret_cast<const uint8*>(S.data()), int32(S.size())); return true; }
bool FFileHelper::LoadFileToArray(TArray64<uint8>& Ut, const TCHAR* F, uint32) { std::string S; if (!Lesfil(F, S)) return false; Ut = TArray64<uint8>(reinterpret_cast<const uint8*>(S.data()), int64(S.size())); return true; }
bool FFileHelper::LoadFileToString(FString& Ut, const TCHAR* F, EHashOptions, uint32) { std::string S; if (!Lesfil(F, S)) return false; if (S.compare(0, 3, "\xEF\xBB\xBF") == 0) S.erase(0, 3); Ut = Bred(S.data(), S.size()).c_str(); return true; }
bool FFileHelper::LoadFileToStringArray(TArray<FString>& Ut, const TCHAR* F) { FString S; if (!LoadFileToString(S, F)) return false; S.ParseIntoArrayLines(Ut, false); if (!Ut.IsEmpty() && Ut.Last().IsEmpty()) Ut.Pop(); return true; }
bool FFileHelper::SaveArrayToFile(TArrayView<const uint8> A, const TCHAR* F, IFileManager*, uint32) { return Skrivfil(F, reinterpret_cast<const char*>(A.GetData()), size_t(A.Num())); }
bool FFileHelper::SaveStringToFile(const FString& T, const TCHAR* F, EEncodingOptions, IFileManager*, uint32 Flagg) { const std::string S = Smal(*T); return Skrivfil(F, S.data(), S.size(), (Flagg & FILEWRITE_Append) != 0); }
bool FFileHelper::SaveStringArrayToFile(const TArray<FString>& T, const TCHAR* F, EEncodingOptions E, IFileManager* M, uint32 Flagg) { FString S; for (const FString& L : T) S += L + TEXT("\n"); return SaveStringToFile(S, F, E, M, Flagg); }
uint64 CityHash64(const char* D, uint32 N) { uint64 H = 14695981039346656037ull; for (uint32 I = 0; I < N; ++I) H = (H ^ uint8(D[I])) * 1099511628211ull; return H; } // et annet merke enn i Unreal, men like entydig
FString FMD5::HashAnsiString(const TCHAR* T) { const std::string S = Smal(T); return FString::Printf(TEXT("%016llx%016llx"), CityHash64(S.data(), uint32(S.size())), CityHash64((S + "x").data(), uint32(S.size()) + 1)); } // ikke ekte MD5
namespace { std::recursive_mutex Laasen; }
FScopeLock::FScopeLock(FCriticalSection*) { Laasen.lock(); }
FScopeLock::~FScopeLock() { Laasen.unlock(); }
void ParallelFor(int32 N, TFunctionRef<void(int32)> F, EParallelForFlags) { for (int32 I = 0; I < N; ++I) F(I); }

// ---- logg, og det som venter på at motoren er i gang
namespace { FOutputDeviceRedirector& Loggen() { static FOutputDeviceRedirector L; return L; } }
FOutputDeviceRedirector* GLog = &Loggen();
void FOutputDeviceRedirector::AddOutputDevice(FOutputDevice* D) { Lyttere.push_back(D); }
void FOutputDeviceRedirector::RemoveOutputDevice(FOutputDevice* D) { std::erase(Lyttere, D); }
void FOutputDeviceRedirector::Serialize(const TCHAR* T, ELogVerbosity::Type V, const FName& K) { std::printf("%s%s\n", V <= ELogVerbosity::Error ? "Error: " : V == ELogVerbosity::Warning ? "Warning: " : "", Smal(T).c_str()); std::fflush(stdout); for (FOutputDevice* D : std::vector<FOutputDevice*>(Lyttere)) D->Serialize(T, V, K); }
void uekte::Skrivlogg(ELogVerbosity::Type V, const FString& T) { Loggen().Serialize(*T, V, FName(TEXT("LogTemp"))); }
FDelayedAutoRegisterHelper::FDelayedAutoRegisterHelper(EDelayedRegisterRunPhase, TFunction<void()> K) { Ventende().push_back(K); }
FTickerDelegate FTickerDelegate::CreateStatic(bool (*F)(float)) { FTickerDelegate D; D.F = F; return D; }
FTSTicker& FTSTicker::GetCoreTicker() { static FTSTicker T; return T; }
FTSTicker::FDelegateHandle FTSTicker::AddTicker(const FTickerDelegate& D, float) { Tikkere.push_back(D); return {}; }
IConsoleManager& IConsoleManager::Get() { static IConsoleManager M; return M; }
IConsoleVariable* IConsoleManager::FindConsoleVariable(const TCHAR*, bool) const { return nullptr; }
void IConsoleVariable::Set(int32, EConsoleVariableFlags) {}

// ---- bilder
FImage::FImage(int32 X, int32 Y, ERawImageFormat::Type F, EGammaSpace G) : SizeX(X), SizeY(Y), NumSlices(1), Format(F), GammaSpace(G) { RawData.SetNumZeroed(int64(X) * Y * 4); }
void FImage::ChangeFormat(ERawImageFormat::Type, EGammaSpace) {}
TArrayView64<FColor> FImage::AsBGRA8() { return TArrayView64<FColor>(reinterpret_cast<FColor*>(RawData.GetData()), int64(SizeX) * SizeY); }
void FImageCore::ResizeImage(const FImageView& Fra, const FImageView& Til) { const FImage &A = *Fra.I, &B = *Til.I; const FColor* K = reinterpret_cast<const FColor*>(A.RawData.GetData()); FColor* U = const_cast<FColor*>(reinterpret_cast<const FColor*>(B.RawData.GetData())); for (int32 Y = 0; Y < B.SizeY; ++Y) for (int32 X = 0; X < B.SizeX; ++X) U[Y * B.SizeX + X] = K[int64(Y) * A.SizeY / B.SizeY * A.SizeX + int64(X) * A.SizeX / B.SizeX]; }
bool FImageUtils::LoadImage(const TCHAR* F, FImage& Ut) { return LesPng(F, Ut); }
bool FImageUtils::SaveImageByExtension(const TCHAR* F, const FImageView& I, int32) { return SkrivPng(F, reinterpret_cast<const FColor*>(I.I->RawData.GetData()), I.I->SizeX, I.I->SizeY); }
void UTexture::UpdateResource() {}
UTexture2D* UTexture2D::CreateTransient(int32 B, int32 H, EPixelFormat, const FName) { UTexture2D* T = new UTexture2D(); T->Filter = TF_Default; T->Innhold.Mips.SetNum(1); FTexture2DMipMap& M = T->Innhold.Mips[0]; M.SizeX = B; M.SizeY = H; M.BulkData.D.resize(size_t(B) * size_t(H) * 4); return T; }
FTexturePlatformData* UTexture2D::GetPlatformData() { return &Innhold; }
int32 UTexture2D::GetSizeX() const { return Innhold.Mips[0].SizeX; }
int32 UTexture2D::GetSizeY() const { return Innhold.Mips[0].SizeY; }
void UTexture2D::UpdateTextureRegions(int32, uint32 Antall, const FUpdateTextureRegion2D* R, uint32 Rad, uint32 Punkt, uint8* D, TFunction<void(uint8*, const FUpdateTextureRegion2D*)> Rydd)
{
	FTexture2DMipMap& M = Innhold.Mips[0]; for (uint32 I = 0; I < Antall; ++I)
	{
		const FUpdateTextureRegion2D& Q = R[I]; if (int64(Q.DestX) + Q.Width > M.SizeX || int64(Q.DestY) + Q.Height > M.SizeY) { UE_LOG(LogTemp, Error, TEXT("UpdateTextureRegions utenfor bildet")); continue; }
		for (uint32 Y = 0; Y < Q.Height; ++Y) std::memcpy(&M.BulkData.D[(size_t(Q.DestY + Y) * size_t(M.SizeX) + Q.DestX) * 4], D + size_t(uint32(Q.SrcY) + Y) * Rad + size_t(Q.SrcX) * Punkt, size_t(Q.Width) * Punkt);
	}
	if (Rydd) Rydd(D, R);
}
FDeprecateSlateVector2D FGeometry::GetLocalSize() const { return Maal; }
const FSlateRenderTransform& FGeometry::GetAccumulatedRenderTransform() const { static const FSlateRenderTransform T; return T; }
void FSlateDrawElement::MakeCustomVerts(FSlateWindowElementList& Ut, uint32, const FSlateResourceHandle& H, const TArray<FSlateVertex>& V, const TArray<SlateIndex>& I, ISlateUpdatableInstanceBuffer*, uint32, uint32, ESlateDrawEffect) { Ut.Deler.push_back({H.Bilde, V, I}); }
FSlateResourceHandle FSlateRenderer::GetResourceHandle(const FSlateBrush& B) { return {B.GetResourceObject()}; }
bool FSlateApplication::IsInitialized() { return true; }
FSlateApplication& FSlateApplication::Get() { static FSlateApplication A; return A; }
// Pekeren tegnes av Windows og er aldri med på et skjermbilde. Med -Peker tegnes den på bildene likevel, der spillet mener musa er
struct FPekerbilde { TArray<FColor> F; int32 B, H; FIntPoint Spiss; }; const FPekerbilde* Pekere[EMouseCursor::TotalCursorCount] = {};
void ICursor::SetTypeShape(EMouseCursor::Type Slag, void* H) { Pekere[Slag] = static_cast<const FPekerbilde*>(H); }
void* ICursor::CreateCursorFromRGBABuffer(const FColor* P, int32 B, int32 H, FVector2D S) { return new FPekerbilde{TArray<FColor>(P, B * H), B, H, FIntPoint(FMath::RoundToInt(S.X * B), FMath::RoundToInt(S.Y * H))}; }
TSharedPtr<ICursor> FSlateApplication::GetPlatformCursor() const { static const TSharedPtr<ICursor> C = MakeShared<ICursor>(); return C; }
template <auto M> struct TNokkel { friend auto Musfelt() { return M; } }; auto Musfelt(); template struct TNokkel<&ASkog::Mus>; // feltet er privat i spillet
void MedPeker(TArray<FColor>& Ut, FVector2D Mus, EMouseCursor::Type Slag)
{
	const FPekerbilde* Q = Pekere[Slag]; if (!Q) return; const FIntPoint A = FIntPoint(int32(Mus.X), int32(Mus.Y)) - Q->Spiss;
	for (int32 Y = 0; Y < Q->H; ++Y) for (int32 X = 0; X < Q->B; ++X) if (const FColor C = Q->F[Y * Q->B + X]; C.A > 127 && A.X + X >= 0 && A.Y + Y >= 0 && A.X + X < int32(Vindu.X) && A.Y + Y < int32(Vindu.Y)) Ut[(A.Y + Y) * int32(Vindu.X) + A.X + X] = C;
}
FSlateRenderer* FSlateApplication::GetRenderer() const { static FSlateRenderer R; return &R; }
bool FSlateApplication::TakeScreenshot(const TSharedRef<SWidget>& W, TArray<FColor>& Ut, FIntVector& Maal) { Ut = Fremkall(Mal(*W)); Maal = FIntVector(int32(Vindu.X), int32(Vindu.Y), 0); return true; }
void FScreenshotRequest::RequestScreenshot(const FString& F, bool, bool, bool) { Foto = F; }
const EVisibility EVisibility::Visible, EVisibility::HitTestInvisible;
void SWidget::SetVisibility(EVisibility) {}
void SWidget::ForceVolatile(bool) {}

// ---- verden, spilleren og vinduet
#define GARD_TAST(N) const FKey EKeys::N(TEXT(#N));
GARD_TAST(LeftMouseButton) GARD_TAST(RightMouseButton) GARD_TAST(MiddleMouseButton) GARD_TAST(MouseScrollUp) GARD_TAST(MouseScrollDown) GARD_TAST(BackSpace) GARD_TAST(Tab) GARD_TAST(Enter) GARD_TAST(Escape) GARD_TAST(SpaceBar) GARD_TAST(PageUp) GARD_TAST(PageDown) GARD_TAST(End) GARD_TAST(Home) GARD_TAST(Left) GARD_TAST(Up) GARD_TAST(Right) GARD_TAST(Down) GARD_TAST(Insert) GARD_TAST(Delete)
GARD_TAST(Zero) GARD_TAST(One) GARD_TAST(Two) GARD_TAST(Three) GARD_TAST(Four) GARD_TAST(Five) GARD_TAST(Six) GARD_TAST(Seven) GARD_TAST(Eight) GARD_TAST(Nine) GARD_TAST(A) GARD_TAST(B) GARD_TAST(C) GARD_TAST(D) GARD_TAST(E) GARD_TAST(F) GARD_TAST(G) GARD_TAST(H) GARD_TAST(I) GARD_TAST(J) GARD_TAST(K) GARD_TAST(L) GARD_TAST(M) GARD_TAST(N) GARD_TAST(O) GARD_TAST(P) GARD_TAST(Q) GARD_TAST(R) GARD_TAST(S) GARD_TAST(T) GARD_TAST(U) GARD_TAST(V) GARD_TAST(W) GARD_TAST(X) GARD_TAST(Y) GARD_TAST(Z)
GARD_TAST(F1) GARD_TAST(F2) GARD_TAST(F3) GARD_TAST(F4) GARD_TAST(F5) GARD_TAST(F6) GARD_TAST(F7) GARD_TAST(F8) GARD_TAST(F9) GARD_TAST(F10) GARD_TAST(F11) GARD_TAST(F12) GARD_TAST(LeftShift) GARD_TAST(RightShift) GARD_TAST(LeftControl) GARD_TAST(RightControl) GARD_TAST(LeftAlt) GARD_TAST(RightAlt) GARD_TAST(Comma) GARD_TAST(Period) GARD_TAST(Add) GARD_TAST(Subtract)
FInputKeyEventArgs FInputKeyEventArgs::CreateSimulated(const FKey& K, EInputEvent E, float Mengde, int32) { FInputKeyEventArgs A; A.Key = K; A.Event = E; A.AmountDepressed = Mengde; return A; }
UWorld* UObject::GetWorld() const { return Verden; }
UObject* UObject::GetOuter() const { return Eier; }
UGameViewportClient* UWorld::GetGameViewport() const { return Utsikt; }
APlayerController* UWorld::GetFirstPlayerController() const { return Spiller; }
FAudioDevice* UWorld::GetAudioDeviceRaw() const { static int32 Kort; return reinterpret_cast<FAudioDevice*>(&Kort); }
bool UWorld::IsGameWorld() const { return true; }
UWorld* FWorldContext::World() const { return Verden; }
UEngine* GEngine = new UEngine();
const std::vector<FWorldContext>& UEngine::GetWorldContexts() const { static const std::vector<FWorldContext> C(1); return C; }
UClass* AActor::StaticClass() { return UObject::StaticClass(); }
UClass* APlayerController::StaticClass() { return UObject::StaticClass(); }
UClass* AGameModeBase::StaticClass() { return UObject::StaticClass(); }
UClass* UActorComponent::StaticClass() { return UObject::StaticClass(); }
UClass* UGameViewportClient::StaticClass() { return UObject::StaticClass(); }
void AActor::BeginPlay() {}
void AActor::EndPlay(const EEndPlayReason::Type) {}
void AActor::Tick(float) {}
void AGameModeBase::StartPlay() {}
void APlayerController::PlayerTick(float) {}
bool APlayerController::InputKey(const FInputKeyEventArgs&) { return false; }
bool APlayerController::IsInputKeyDown(FKey) const { return false; }
void APlayerController::SetInputMode(const FInputModeGameAndUI&) {}
FInputModeGameAndUI& FInputModeGameAndUI::SetHideCursorDuringCapture(bool) { return *this; }
AActor* UActorComponent::GetOwner() const { return Cast<AActor>(GetOuter()); }
void UActorComponent::RegisterComponent() {}
bool UGameViewportClient::InputChar(FViewport*, int32, TCHAR) { return false; }
void UGameViewportClient::GetViewportSize(FVector2D& Ut) const { Ut = Vindu; }
bool UGameViewportClient::GetMousePosition(FVector2D&) const { return false; }
void UGameViewportClient::AddViewportWidgetContent(TSharedRef<SWidget> W, const int32) { Flaten = W; }
void UGameViewportClient::RemoveViewportWidgetContent(TSharedRef<SWidget>) { Flaten.Reset(); }
UGameUserSettings* UGameUserSettings::GetGameUserSettings() { return nullptr; }
EWindowMode::Type UGameUserSettings::GetFullscreenMode() const { return EWindowMode::Windowed; }
void UGameUserSettings::SetFullscreenMode(EWindowMode::Type) {}
void UGameUserSettings::SetScreenResolution(FIntPoint) {}
FIntPoint UGameUserSettings::GetDesktopResolution() const { return {1920, 1080}; }
void UGameUserSettings::ApplyResolutionSettings(bool) {}
void UGameUserSettings::ConfirmVideoMode() {}
void UGameUserSettings::SaveSettings() {}
// Lyden spilles ikke, men køene tømmes i takt med tiden. Med -Lydfil=<fil.wav> skrives alt som ville vært hørt, i to kanaler
namespace { FString Lydfil; std::vector<float> Opptak; double Lydstart = 0.0; constexpr int32 OPPTAK = 44100; }
void UAudioComponent::SetSound(USoundBase*) {}
void UAudioComponent::Play(float) {}
bool UAudioComponent::IsPlaying() const { return true; }
void USoundWave::SetSampleRate(uint32 V) { Takt = V; }
void USoundWaveProcedural::QueueAudio(const uint8* D, const int32 N)
{
	const int32 Antall = N / 2 / NumChannels; Slutt = FMath::Max(Slutt, Klokka); const int64 Fra = int64((Slutt - Lydstart) * OPPTAK); Slutt += double(Antall) / Takt; if (Lydfil.IsEmpty()) return;
	const int64 Ut = int64(double(Antall) * OPPTAK / Takt); if (int64(Opptak.size()) < (Fra + Ut) * 2) Opptak.resize(size_t(Fra + Ut) * 2); const int16* P = reinterpret_cast<const int16*>(D);
	for (int64 I = 0; I < Ut; ++I) { const int64 J = I * Takt / OPPTAK * NumChannels; Opptak[size_t(Fra + I) * 2] += P[J] / 32768.0f; Opptak[size_t(Fra + I) * 2 + 1] += P[J + NumChannels - 1] / 32768.0f; }
}
void USoundWaveProcedural::ResetAudio() { Slutt = 0.0; }
int32 USoundWaveProcedural::GetAvailableAudioByteCount() { return Slutt > Klokka ? int32((Slutt - Klokka) * Takt) * 2 * NumChannels : 0; }
namespace
{
void SkrivWav()
{
	std::string T; const auto Le = [&](uint32 V, int B) { for (int I = 0; I < B; ++I) T += char(V >> (8 * I)); }; const uint32 N = uint32(Opptak.size() * 2);
	T += "RIFF"; Le(36 + N, 4); T += "WAVEfmt "; Le(16, 4); Le(1, 2); Le(2, 2); Le(OPPTAK, 4); Le(OPPTAK * 4, 4); Le(4, 2); Le(16, 2); T += "data"; Le(N, 4); for (const float V : Opptak) Le(uint32(uint16(int16(FMath::Clamp(V, -1.0f, 1.0f) * 32767.0f))), 2); Skrivfil(*Lydfil, T.data(), T.size());
}
}

// Kjor <rot av repoet> <mappe til lagring> <valgene til spillet>. Svarer 0 når selvtesten er grønn, som spillet selv
int main(int N, char** V)
{
	if (N < 3) { std::fprintf(stderr, "Bruk: Kjor <rot> <mappe> [valg som i Unreal]\n"); return 2; }
	Rot = UTF8_TO_TCHAR(V[1]); Lagret = UTF8_TO_TCHAR(V[2]); for (int I = 3; I < N; ++I) Linje += FString(TEXT(" ")) + UTF8_TO_TCHAR(V[I]);
	FString T; if (FParse::Value(*Linje, TEXT("ResX="), T)) Vindu.X = FCString::Atoi(*T); if (FParse::Value(*Linje, TEXT("ResY="), T)) Vindu.Y = FCString::Atoi(*T);
	const bool bPeker = FParse::Param(*Linje, TEXT("Peker")); Lydstart = Klokka; FParse::Value(*Linje, TEXT("Lydfil="), Lydfil); double Maks = 1800.0; if (FParse::Value(*Linje, TEXT("Maks="), T)) Maks = FCString::Atod(*T);
	Verden = new UWorld(); Utsikt = new USkogvindu(); ASkog* S = new ASkog(); Spiller = S; for (const TFunction<void()>& F : Ventende()) F();
	S->BeginPlay();
	for (int64 Bilde = 0; !bSlutt; ++Bilde)
	{
		BildeNaa = Bilde;
		if (Bilde * STEG > Maks) { std::printf("Error: selvtesten ble ikke ferdig på %.0f sekunder i spillet\n", Maks); Svar = 3; break; }
		Klokka += STEG; std::erase_if(Tikkere, [](const FTickerDelegate& D) { return !D.F(float(STEG)); }); S->PlayerTick(float(STEG)); if (!Flaten) continue;
		const FSlateWindowElementList U = Mal(*Flaten.Get()); if (Foto.IsEmpty()) continue;
		TArray<FColor> F = Fremkall(U); if (bPeker) MedPeker(F, S->*Musfelt(), S->CurrentMouseCursor);
		if (!SkrivPng(*Foto, F.GetData(), int32(Vindu.X), int32(Vindu.Y))) { UE_LOG(LogTemp, Error, TEXT("Fikk ikke skrevet bildet %s"), *Foto); Svar = 4; } Foto.Reset();
	}
	S->EndPlay(EEndPlayReason::Quit); if (!Lydfil.IsEmpty()) SkrivWav(); std::fflush(stdout); std::_Exit(Svar);
}
