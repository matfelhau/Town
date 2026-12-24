// En liten etterligning av det spillet bruker fra Unreal, så skjermkoden kan kompileres uten motoren. Se Dokumenter/Uekte-unreal.md.
// Alt er skrevet for hånd etter hvordan spillet bruker det. Ikke lim inn noe fra motoren: repoet er offentlig, og koden der er ikke vår.
// Tester/uekte.js deler filen i én fil per overskrift. En fil som mangler en #include, skal feile her også.
//@ CoreMinimal.h
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

using int8 = signed char; using int16 = short; using int32 = int; using int64 = long long; using uint8 = unsigned char; using uint16 = unsigned short; using uint32 = unsigned int; using uint64 = unsigned long long;
using TCHAR = wchar_t; using ANSICHAR = char; using UTF8CHAR = char; using SIZE_T = size_t;
#define TEXT(x) L##x
#define UE_BUILD_SHIPPING 0
#define WITH_EDITOR 0
#define INDEX_NONE (-1)
#define MIN_int32 (-2147483647 - 1)
#define MAX_int32 2147483647
#define MAX_uint32 0xffffffffu
#define UE_DOUBLE_PI (3.141592653589793238462643383279502884)
#define UE_PI (3.1415926535897932f)
#define UE_SMALL_NUMBER (1.e-8f)
#define UE_KINDA_SMALL_NUMBER (1.e-4f)
#define UE_ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define check(x) ((void)(x))
#define ensure(x) (!!(x))
#define UCLASS(...)
#define USTRUCT(...)
#define UENUM(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define GARD_LIM2(a, b) a##b
#define GARD_LIM(a, b) GARD_LIM2(a, b)
#define GENERATED_BODY(...) GARD_LIM(GARD_FIL, __LINE__) // lages av uekte.js: Super, ThisClass og StaticClass

template <class T> constexpr std::remove_reference_t<T>&& MoveTemp(T&& V) { static_assert(std::is_lvalue_reference_v<T>, "MoveTemp på noe som alt er midlertidig"); static_assert(!std::is_const_v<std::remove_reference_t<T>>, "MoveTemp på noe som er const"); return static_cast<std::remove_reference_t<T>&&>(V); }
template <class T> constexpr T&& Forward(std::remove_reference_t<T>& V) { return static_cast<T&&>(V); }
template <class T> void Swap(T& A, T& B) { T C = MoveTemp(A); A = MoveTemp(B); B = MoveTemp(C); }

// ---- formater: Unreal sjekker dem mens det kompileres, og nekter for eksempel en FString uten stjerne til %s
namespace uekte
{
enum class Slags { Heltall, Langt, Desimal, Tekst, Peker, Galt };
template <class T> constexpr Slags Slag()
{
	using D = std::decay_t<T>;
	if constexpr (std::is_same_v<D, const TCHAR*> || std::is_same_v<D, TCHAR*>) return Slags::Tekst;
	else if constexpr (std::is_enum_v<D> || std::is_integral_v<D>) return sizeof(D) > 4 ? Slags::Langt : Slags::Heltall;
	else if constexpr (std::is_floating_point_v<D>) return Slags::Desimal;
	else if constexpr (std::is_pointer_v<D>) return Slags::Peker;
	else return Slags::Galt;
}
void Formatet_passer_ikke_med_verdiene(); // ikke constexpr, så et kall hit stopper kompileringen
constexpr bool Passer(const TCHAR* F, const Slags* S, int N)
{
	int I = 0; const auto Neste = [&](Slags A, Slags B) { return I < N && (S[I] == A || S[I] == B) ? (++I, true) : false; };
	for (; *F; ++F)
	{
		if (*F != L'%') continue;
		if (*++F == L'%') continue;
		while (*F == L'-' || *F == L'+' || *F == L' ' || *F == L'#' || *F == L'0') ++F;
		if (*F == L'*') { if (!Neste(Slags::Heltall, Slags::Heltall)) return false; ++F; }
		while (*F >= L'0' && *F <= L'9') ++F;
		if (*F == L'.') { ++F; if (*F == L'*') { if (!Neste(Slags::Heltall, Slags::Heltall)) return false; ++F; } while (*F >= L'0' && *F <= L'9') ++F; }
		int Lang = 0; while (*F == L'l') { ++Lang; ++F; }
		switch (*F)
		{
		case L'd': case L'i': case L'u': case L'x': case L'X': case L'o': if (!Neste(Lang == 2 ? Slags::Langt : Slags::Heltall, Lang == 2 ? Slags::Langt : Slags::Heltall)) return false; break;
		case L'c': if (!Neste(Slags::Heltall, Slags::Heltall)) return false; break;
		case L'f': case L'g': case L'e': case L'F': case L'G': case L'E': if (!Neste(Slags::Desimal, Slags::Desimal)) return false; break;
		case L's': if (!Neste(Slags::Tekst, Slags::Tekst)) return false; break;
		case L'p': if (!Neste(Slags::Peker, Slags::Tekst)) return false; break;
		default: return false;
		}
	}
	return I == N;
}
template <class... A> struct Format
{
	const TCHAR* T;
	template <size_t N> consteval Format(const TCHAR (&L)[N]) : T(L) { const Slags S[] = {Slag<A>()..., Slags::Galt}; if (!Passer(L, S, int(sizeof...(A)))) Formatet_passer_ikke_med_verdiene(); }
};
}

// ---- regning. Som i Unreal kan Max, Min og Clamp blande float med double, og heltall med fortegn, men ikke int32 med uint32 eller heltall med desimaltall
namespace uekte { template <class T> concept Desimal = std::is_floating_point_v<T>; template <class T> concept Hel = std::is_integral_v<T> && std::is_signed_v<T>; template <class A, class B> concept Blandes = !std::is_same_v<A, B> && ((Desimal<A> && Desimal<B>) || (Hel<A> && Hel<B>)); }
struct FMath
{
	template <class T> static constexpr T Max(T A, T B) { return A < B ? B : A; }
	template <class A, class B> requires uekte::Blandes<A, B> static constexpr auto Max(A X, B Y) { using C = std::common_type_t<A, B>; return Max<C>(C(X), C(Y)); }
	template <class T> static constexpr T Min(T A, T B) { return B < A ? B : A; }
	template <class A, class B> requires uekte::Blandes<A, B> static constexpr auto Min(A X, B Y) { using C = std::common_type_t<A, B>; return Min<C>(C(X), C(Y)); }
	template <class T> static constexpr T Max3(T A, T B, T C) { return Max(Max(A, B), C); }
	template <class T> static constexpr T Min3(T A, T B, T C) { return Min(Min(A, B), C); }
	template <class T> static constexpr T Clamp(T V, T A, T B) { return Max(Min(V, B), A); }
	template <class A, class B, class C> requires ((uekte::Desimal<A> && uekte::Desimal<B> && uekte::Desimal<C>) || (uekte::Hel<A> && uekte::Hel<B> && uekte::Hel<C>)) && (!std::is_same_v<A, B> || !std::is_same_v<B, C>)
	static constexpr auto Clamp(A V, B Fra, C Til) { using D = std::common_type_t<A, B, C>; return Clamp<D>(D(V), D(Fra), D(Til)); }
	template <class T> static constexpr T Abs(T V) { return V < T(0) ? T(-V) : V; }
	template <class T> static constexpr T Square(T V) { return V * V; }
	template <class T> static constexpr T Sign(T V) { return V > T(0) ? T(1) : V < T(0) ? T(-1) : T(0); }
	template <class T> static constexpr T DivideAndRoundUp(T A, T B) { return (A + B - 1) / B; }
	template <class T> static constexpr T DivideAndRoundDown(T A, T B) { return A / B; }
	template <class T, class U> static constexpr T Lerp(const T& A, const T& B, const U& K) { return T(A + (B - A) * K); }
	template <class T> static constexpr auto DegreesToRadians(T V) { return V * (T(UE_DOUBLE_PI) / T(180)); }
	template <class T> static constexpr auto RadiansToDegrees(T V) { return V * (T(180) / T(UE_DOUBLE_PI)); }
#define GARD_ENKEL(Navn, Std) static float Navn(float V) { return std::Std(V); } static double Navn(double V) { return std::Std(V); }
	GARD_ENKEL(Sin, sin) GARD_ENKEL(Cos, cos) GARD_ENKEL(Tan, tan) GARD_ENKEL(Asin, asin) GARD_ENKEL(Acos, acos) GARD_ENKEL(Atan, atan) GARD_ENKEL(Exp, exp) GARD_ENKEL(Loge, log) GARD_ENKEL(Sqrt, sqrt)
#undef GARD_ENKEL
	static float Atan2(float A, float B) { return std::atan2(A, B); } static double Atan2(double A, double B) { return std::atan2(A, B); }
	static float Pow(float A, float B) { return std::pow(A, B); } static double Pow(double A, double B) { return std::pow(A, B); }
	static float LogX(float G, float V) { return std::log(V) / std::log(G); } static double LogX(double G, double V) { return std::log(V) / std::log(G); }
	static float Fmod(float A, float B) { return std::fmod(A, B); } static double Fmod(double A, double B) { return std::fmod(A, B); }
	static double Fmod(double A, float B) { return Fmod(A, double(B)); } static double Fmod(float A, double B) { return Fmod(double(A), B); }
	static float Frac(float V) { return V - std::floor(V); } static double Frac(double V) { return V - std::floor(V); }
	static void SinCos(double* S, double* C, double V) { *S = std::sin(V); *C = std::cos(V); } static void SinCos(float* S, float* C, float V) { *S = std::sin(V); *C = std::cos(V); }
	static double FloorToDouble(double V) { return std::floor(V); } static double CeilToDouble(double V) { return std::ceil(V); } static double RoundToDouble(double V) { return std::floor(V + 0.5); }
	static float FloorToFloat(float V) { return std::floor(V); } static float CeilToFloat(float V) { return std::ceil(V); } static float RoundToFloat(float V) { return std::floor(V + 0.5f); }
	static int32 FloorToInt32(double V) { return int32(std::floor(V)); } static int32 CeilToInt32(double V) { return int32(std::ceil(V)); } static int32 RoundToInt32(double V) { return int32(std::floor(V + 0.5)); }
	static int32 FloorToInt32(float V) { return int32(std::floor(V)); } static int32 CeilToInt32(float V) { return int32(std::ceil(V)); } static int32 RoundToInt32(float V) { return int32(std::floor(V + 0.5f)); }
	// uten 32 til slutt svarer de med int64 når de får double, slik at en int32 med krøllparentes ikke går
	static int32 FloorToInt(float V) { return FloorToInt32(V); } static int64 FloorToInt(double V) { return int64(std::floor(V)); }
	static int32 CeilToInt(float V) { return CeilToInt32(V); } static int64 CeilToInt(double V) { return int64(std::ceil(V)); }
	static int32 RoundToInt(float V) { return RoundToInt32(V); } static int64 RoundToInt(double V) { return int64(std::floor(V + 0.5)); }
	static int32 TruncToInt(float V) { return int32(V); } static int64 TruncToInt(double V) { return int64(V); }
	static float FRand() { return float(std::rand()) / float(RAND_MAX); } static bool RandBool() { return FRand() < 0.5f; }
	static float FRandRange(float A, float B) { return A + (B - A) * FRand(); } static double FRandRange(double A, double B) { return A + (B - A) * double(FRand()); }
	static int32 RandHelper(int32 N) { return N > 0 ? std::rand() % N : 0; } static int32 RandRange(int32 A, int32 B) { return A + RandHelper(B - A + 1); } static int64 RandRange(int64 A, int64 B) { return A + std::rand() % (B - A + 1); }
	static bool IsNearlyEqual(float A, float B, float E = UE_SMALL_NUMBER) { return Abs(A - B) <= E; } static bool IsNearlyEqual(double A, double B, double E = 1e-8) { return Abs(A - B) <= E; }
	static bool IsNearlyZero(float A, float E = UE_SMALL_NUMBER) { return Abs(A) <= E; } static bool IsNearlyZero(double A, double E = 1e-8) { return Abs(A) <= E; }
	template <class T> static T SmoothStep(T A, T B, T X) { const T K = Clamp((X - A) / (B - A), T(0), T(1)); return K * K * (T(3) - T(2) * K); }
	static float FInterpTo(float A, float B, float Dt, float V) { return A + (B - A) * Clamp(Dt * V, 0.0f, 1.0f); } static double FInterpTo(double A, double B, double Dt, double V) { return A + (B - A) * Clamp(Dt * V, 0.0, 1.0); }
	static float FInterpConstantTo(float A, float B, float Dt, float V) { return A + Clamp(B - A, -Dt * V, Dt * V); } static double FInterpConstantTo(double A, double B, double Dt, double V) { return A + Clamp(B - A, -Dt * V, Dt * V); }
};

// ---- punkter og farger. X, Y og Z er double, bortsett fra i typene som slutter på 2f
struct FIntPoint
{
	int32 X, Y; constexpr FIntPoint() : X(0), Y(0) {} constexpr FIntPoint(int32 InX, int32 InY) : X(InX), Y(InY) {}
	bool operator==(const FIntPoint& O) const { return X == O.X && Y == O.Y; }
	FIntPoint operator+(const FIntPoint& O) const { return {X + O.X, Y + O.Y}; } FIntPoint operator-(const FIntPoint& O) const { return {X - O.X, Y - O.Y}; } FIntPoint operator*(int32 K) const { return {X * K, Y * K}; } FIntPoint operator/(int32 K) const { return {X / K, Y / K}; }
};
struct FIntVector { int32 X, Y, Z; constexpr FIntVector() : X(0), Y(0), Z(0) {} constexpr FIntVector(int32 InX, int32 InY, int32 InZ) : X(InX), Y(InY), Z(InZ) {} bool operator==(const FIntVector& O) const { return X == O.X && Y == O.Y && Z == O.Z; } };
struct FIntRect
{
	FIntPoint Min, Max; FIntRect() {} FIntRect(FIntPoint A, FIntPoint B) : Min(A), Max(B) {} FIntRect(int32 X0, int32 Y0, int32 X1, int32 Y1) : Min(X0, Y0), Max(X1, Y1) {}
	bool operator==(const FIntRect& O) const { return Min == O.Min && Max == O.Max; }
	int32 Width() const { return Max.X - Min.X; } int32 Height() const { return Max.Y - Min.Y; } FIntPoint Size() const { return Max - Min; } int32 Area() const { return Width() * Height(); } bool IsEmpty() const { return Width() == 0 && Height() == 0; }
	void Clip(const FIntRect& R) { Min.X = FMath::Max(Min.X, R.Min.X); Min.Y = FMath::Max(Min.Y, R.Min.Y); Max.X = FMath::Max(Min.X, FMath::Min(Max.X, R.Max.X)); Max.Y = FMath::Max(Min.Y, FMath::Min(Max.Y, R.Max.Y)); }
	void InflateRect(int32 N) { Min = Min - FIntPoint(N, N); Max = Max + FIntPoint(N, N); } bool Contains(FIntPoint P) const { return P.X >= Min.X && P.X < Max.X && P.Y >= Min.Y && P.Y < Max.Y; }
	void Include(FIntPoint P) { Min = {FMath::Min(Min.X, P.X), FMath::Min(Min.Y, P.Y)}; Max = {FMath::Max(Max.X, P.X), FMath::Max(Max.Y, P.Y)}; }
};
template <class T> struct TVector2
{
	T X, Y; constexpr TVector2() : X(0), Y(0) {} constexpr TVector2(T InX, T InY) : X(InX), Y(InY) {} constexpr explicit TVector2(T F) : X(F), Y(F) {} TVector2(const FIntPoint& P) : X(T(P.X)), Y(T(P.Y)) {}
	template <class U> requires (!std::is_same_v<T, U>) constexpr explicit TVector2(const TVector2<U>& O) : X(T(O.X)), Y(T(O.Y)) {}
	static const TVector2 ZeroVector, UnitVector;
	TVector2 operator+(const TVector2& O) const { return {X + O.X, Y + O.Y}; } TVector2 operator-(const TVector2& O) const { return {X - O.X, Y - O.Y}; } TVector2 operator*(const TVector2& O) const { return {X * O.X, Y * O.Y}; } TVector2 operator/(const TVector2& O) const { return {X / O.X, Y / O.Y}; }
	TVector2 operator+(T K) const { return {X + K, Y + K}; } TVector2 operator-(T K) const { return {X - K, Y - K}; } TVector2 operator*(T K) const { return {X * K, Y * K}; } TVector2 operator/(T K) const { return {X / K, Y / K}; } TVector2 operator-() const { return {-X, -Y}; } T operator|(const TVector2& O) const { return X * O.X + Y * O.Y; }
	TVector2& operator+=(const TVector2& O) { X += O.X; Y += O.Y; return *this; } TVector2& operator-=(const TVector2& O) { X -= O.X; Y -= O.Y; return *this; } TVector2& operator*=(const TVector2& O) { X *= O.X; Y *= O.Y; return *this; } TVector2& operator*=(T K) { X *= K; Y *= K; return *this; } TVector2& operator/=(T K) { X /= K; Y /= K; return *this; }
	bool operator==(const TVector2& O) const { return X == O.X && Y == O.Y; }
	T Size() const { return std::sqrt(X * X + Y * Y); } T Length() const { return Size(); } T SizeSquared() const { return X * X + Y * Y; } bool IsZero() const { return X == 0 && Y == 0; } bool Equals(const TVector2& O, T E = T(1e-4)) const { return FMath::Abs(X - O.X) <= E && FMath::Abs(Y - O.Y) <= E; }
	TVector2 GetSafeNormal() const { const T L = Size(); return L > T(1e-8) ? *this / L : TVector2(); } FIntPoint IntPoint() const { return {FMath::RoundToInt32(X), FMath::RoundToInt32(Y)}; }
	static T Distance(const TVector2& A, const TVector2& B) { return (A - B).Size(); } static T DistSquared(const TVector2& A, const TVector2& B) { return (A - B).SizeSquared(); } static T DotProduct(const TVector2& A, const TVector2& B) { return A.X * B.X + A.Y * B.Y; }
};
template <class T> inline const TVector2<T> TVector2<T>::ZeroVector{}; template <class T> inline const TVector2<T> TVector2<T>::UnitVector{1, 1};
template <class T> TVector2<T> operator*(std::type_identity_t<T> K, const TVector2<T>& V) { return V * K; }
using FVector2f = TVector2<float>; using FVector2D = TVector2<double>;
struct FBox2D { FVector2D Min, Max; FBox2D() = default; FBox2D(const FVector2D& A, const FVector2D& B) : Min(A), Max(B) {} bool Intersect(const FBox2D& O) const { return !(Min.X > O.Max.X || O.Min.X > Max.X || Min.Y > O.Max.Y || O.Min.Y > Max.Y); } FVector2D GetSize() const { return Max - Min; } };
struct FRotator { double Pitch, Yaw, Roll; FRotator() : Pitch(0), Yaw(0), Roll(0) {} FRotator(double P, double Y, double R) : Pitch(P), Yaw(Y), Roll(R) {} static const FRotator ZeroRotator; };
struct FVector
{
	double X, Y, Z; constexpr FVector() : X(0), Y(0), Z(0) {} constexpr FVector(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {} constexpr explicit FVector(double F) : X(F), Y(F), Z(F) {}
	static const FVector ZeroVector, UpVector, ForwardVector, RightVector, OneVector;
	FVector operator+(const FVector& O) const { return {X + O.X, Y + O.Y, Z + O.Z}; } FVector operator-(const FVector& O) const { return {X - O.X, Y - O.Y, Z - O.Z}; } FVector operator*(double K) const { return {X * K, Y * K, Z * K}; } FVector operator/(double K) const { return {X / K, Y / K, Z / K}; } FVector operator-() const { return {-X, -Y, -Z}; }
	FVector& operator+=(const FVector& O) { X += O.X; Y += O.Y; Z += O.Z; return *this; }
	double Size() const { return std::sqrt(X * X + Y * Y + Z * Z); } FVector GetSafeNormal() const { const double L = Size(); return L > 1e-8 ? *this / L : FVector(); } FRotator Rotation() const;
	static double Dist(const FVector& A, const FVector& B) { return (A - B).Size(); } static double DotProduct(const FVector& A, const FVector& B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; } static FVector CrossProduct(const FVector& A, const FVector& B) { return {A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X}; }
};
struct FVector4 { double X, Y, Z, W; FVector4(double InX = 0, double InY = 0, double InZ = 0, double InW = 1) : X(InX), Y(InY), Z(InZ), W(InW) {} };
enum EForceInit { ForceInit, ForceInitToZero };
struct FColor
{
	uint8 B, G, R, A; FColor() {} constexpr explicit FColor(EForceInit) : B(0), G(0), R(0), A(0) {} constexpr FColor(uint8 InR, uint8 InG, uint8 InB, uint8 InA = 255) : B(InB), G(InG), R(InR), A(InA) {} constexpr explicit FColor(uint32 C) : B(uint8(C)), G(uint8(C >> 8)), R(uint8(C >> 16)), A(uint8(C >> 24)) {}
	bool operator==(const FColor& O) const { return R == O.R && G == O.G && B == O.B && A == O.A; } static const FColor White, Black, Red, Green, Transparent;
};
struct FLinearColor
{
	float R, G, B, A; FLinearColor() {} constexpr FLinearColor(float InR, float InG, float InB, float InA = 1.0f) : R(InR), G(InG), B(InB), A(InA) {} FLinearColor(const FColor& C);
	static const FLinearColor White, Black, Transparent, Red, Green;
	FLinearColor operator+(const FLinearColor& O) const { return {R + O.R, G + O.G, B + O.B, A + O.A}; } FLinearColor operator-(const FLinearColor& O) const { return {R - O.R, G - O.G, B - O.B, A - O.A}; } FLinearColor operator*(const FLinearColor& O) const { return {R * O.R, G * O.G, B * O.B, A * O.A}; }
	FLinearColor operator*(float K) const { return {R * K, G * K, B * K, A * K}; } FLinearColor operator/(float K) const { return *this * (1.0f / K); } FLinearColor& operator+=(const FLinearColor& O) { return *this = *this + O; } FLinearColor& operator*=(const FLinearColor& O) { return *this = *this * O; } FLinearColor& operator*=(float K) { return *this = *this * K; }
	bool operator==(const FLinearColor& O) const { return R == O.R && G == O.G && B == O.B && A == O.A; } bool Equals(const FLinearColor& O, float E = UE_KINDA_SMALL_NUMBER) const { return FMath::Abs(R - O.R) < E && FMath::Abs(G - O.G) < E && FMath::Abs(B - O.B) < E && FMath::Abs(A - O.A) < E; }
	FLinearColor GetClamped(float F = 0.0f, float T = 1.0f) const { return {FMath::Clamp(R, F, T), FMath::Clamp(G, F, T), FMath::Clamp(B, F, T), FMath::Clamp(A, F, T)}; } FLinearColor CopyWithNewOpacity(float O) const { return {R, G, B, O}; }
	FColor ToFColor(bool bSrgb) const; FColor ToFColorSRGB() const { return ToFColor(true); } FColor QuantizeRound() const;
};
inline const FColor FColor::White(255, 255, 255), FColor::Black(0, 0, 0), FColor::Red(255, 0, 0), FColor::Green(0, 255, 0), FColor::Transparent(0, 0, 0, 0);
inline const FLinearColor FLinearColor::White(1, 1, 1), FLinearColor::Black(0, 0, 0), FLinearColor::Transparent(0, 0, 0, 0), FLinearColor::Red(1, 0, 0), FLinearColor::Green(0, 1, 0);

// ---- nøkler i TMap og TSet må ha GetTypeHash
template <class T> requires std::is_integral_v<T> || std::is_enum_v<T> uint32 GetTypeHash(T V) { return uint32(V) * 2654435761u; }
template <class T> uint32 GetTypeHash(T* V) { return uint32(size_t(V) >> 4); }
inline uint32 HashCombine(uint32 A, uint32 B) { return A ^ (B + 0x9e3779b9u + (A << 6) + (A >> 2)); }
inline uint32 GetTypeHash(const FIntPoint& P) { return HashCombine(GetTypeHash(P.X), GetTypeHash(P.Y)); } inline uint32 GetTypeHash(const FIntVector& P) { return HashCombine(HashCombine(GetTypeHash(P.X), GetTypeHash(P.Y)), GetTypeHash(P.Z)); }
namespace uekte { struct Hash { template <class K> size_t operator()(const K& V) const { return GetTypeHash(V); } }; struct Lik { template <class A, class B> bool operator()(const A& X, const B& Y) const { return X == Y; } }; }

// ---- lister
template <int N> struct TInlineAllocator {}; struct FDefaultAllocator {};
enum class EAllowShrinking : uint8 { No, Yes, Default = Yes }; // om minnet kan gis tilbake. Her gjør det ingen forskjell
template <class T, class S> class TArrayView_
{
	T* D = nullptr; S N = 0;
public:
	TArrayView_() {} TArrayView_(T* P, S Antall) : D(P), N(Antall) {} template <class L> requires requires(L& V) { V.GetData(); V.Num(); } TArrayView_(L&& V) : D(V.GetData()), N(S(V.Num())) {} template <size_t A> TArrayView_(T (&P)[A]) : D(P), N(S(A)) {}
	T* GetData() const { return D; } S Num() const { return N; } bool IsEmpty() const { return N == 0; } bool IsValidIndex(S I) const { return I >= 0 && I < N; } T& operator[](S I) const { return D[I]; } T* begin() const { return D; } T* end() const { return D + N; }
};
template <class T> using TArrayView = TArrayView_<T, int32>; template <class T> using TConstArrayView = TArrayView_<const T, int32>; template <class T> using TArrayView64 = TArrayView_<T, int64>;
template <class T, class S> class TArray_
{
	struct Celle { T V; }; std::vector<Celle> L; // i en celle, så en liste av bool ikke blir pakket
	static_assert(sizeof(Celle) == sizeof(T));
public:
	using ElementType = T; using SizeType = S;
	TArray_() {} TArray_(std::initializer_list<T> I) { Append(I); } TArray_(const T* P, S N) { Append(P, N); } template <class U> requires requires(const U& V) { V.GetData(); V.Num(); } explicit TArray_(const U& V) { Append(V.GetData(), S(V.Num())); }
	TArray_(const TArray_&) = default; TArray_(TArray_&&) = default; TArray_& operator=(const TArray_&) = default; TArray_& operator=(TArray_&&) = default; TArray_& operator=(std::initializer_list<T> I) { L.clear(); Append(I); return *this; }
	S Num() const { return S(L.size()); } S Max() const { return S(L.capacity()); } bool IsEmpty() const { return L.empty(); } bool IsValidIndex(S I) const { return I >= 0 && I < Num(); } T* GetData() { return reinterpret_cast<T*>(L.data()); } const T* GetData() const { return reinterpret_cast<const T*>(L.data()); }
	T& operator[](S I) { return L[size_t(I)].V; } const T& operator[](S I) const { return L[size_t(I)].V; } T& Last(S I = 0) { return L[L.size() - 1 - size_t(I)].V; } const T& Last(S I = 0) const { return L[L.size() - 1 - size_t(I)].V; } T& Top() { return Last(); }
	T* begin() { return GetData(); } T* end() { return GetData() + Num(); } const T* begin() const { return GetData(); } const T* end() const { return GetData() + Num(); }
	S Add(const T& V) { L.push_back(Celle{V}); return Num() - 1; } S Add(T&& V) { L.push_back(Celle{std::move(V)}); return Num() - 1; } T& Add_GetRef(const T& V) { return (*this)[Add(V)]; } T& Add_GetRef(T&& V) { return (*this)[Add(std::move(V))]; }
	template <class... A> S Emplace(A&&... V) { L.push_back(Celle{T(std::forward<A>(V)...)}); return Num() - 1; } template <class... A> T& Emplace_GetRef(A&&... V) { return (*this)[Emplace(std::forward<A>(V)...)]; } T& AddDefaulted_GetRef() { return (*this)[AddDefaulted()]; } S AddUnique(const T& V) { const S I = Find(V); return I == S(-1) ? Add(V) : I; }
	S AddDefaulted(S N = 1) { const S F = Num(); for (S I = 0; I < N; ++I) L.push_back(Celle{T()}); return F; } S AddZeroed(S N = 1) { return AddDefaulted(N); } S AddUninitialized(S N = 1) { return AddDefaulted(N); }
	void Append(std::initializer_list<T> I) { for (const T& V : I) Add(V); } void Append(const T* P, S N) { for (S I = 0; I < N; ++I) Add(P[I]); } void Append(const TArray_& O) { Append(O.GetData(), O.Num()); }
	S Insert(const T& V, S I) { L.insert(L.begin() + I, Celle{V}); return I; } S Insert(T&& V, S I) { L.insert(L.begin() + I, Celle{std::move(V)}); return I; }
	void Init(const T& V, S N) { L.assign(size_t(N), Celle{V}); } void Reset(S = 0) { L.clear(); } void Empty(S = 0) { L.clear(); } void Reserve(S N) { L.reserve(size_t(N)); }
	void SetNum(S N, EAllowShrinking = EAllowShrinking::Yes) { L.resize(size_t(N)); } void SetNumZeroed(S N) { L.resize(size_t(N)); } void SetNumUninitialized(S N) { L.resize(size_t(N)); }
	void RemoveAt(S I, S N = 1, EAllowShrinking = EAllowShrinking::Yes) { L.erase(L.begin() + I, L.begin() + I + N); } void RemoveAtSwap(S I, EAllowShrinking = EAllowShrinking::Yes) { std::swap(L[size_t(I)], L.back()); L.pop_back(); } T Pop(EAllowShrinking = EAllowShrinking::Yes) { T V = std::move(Last()); L.pop_back(); return V; }
	S Remove(const T& V) { return RemoveAll([&](const T& O) { return O == V; }); } S RemoveSingle(const T& V) { const S I = Find(V); if (I == S(-1)) return 0; RemoveAt(I); return 1; }
	template <class P> S RemoveAll(P Hva) { const S F = Num(); std::erase_if(L, [&](const Celle& C) { return Hva(C.V); }); return F - Num(); } template <class P> S RemoveAllSwap(P Hva) { return RemoveAll(Hva); }
	S Find(const T& V) const { for (S I = 0; I < Num(); ++I) if ((*this)[I] == V) return I; return S(-1); } bool Find(const T& V, S& I) const { return (I = Find(V)) != S(-1); } template <class K> S IndexOfByKey(const K& V) const { for (S I = 0; I < Num(); ++I) if ((*this)[I] == V) return I; return S(-1); } template <class K> bool Contains(const K& V) const { return IndexOfByKey(V) != S(-1); }
	template <class P> S IndexOfByPredicate(P Hva) const { for (S I = 0; I < Num(); ++I) if (Hva((*this)[I])) return I; return S(-1); } template <class P> bool ContainsByPredicate(P Hva) const { return IndexOfByPredicate(Hva) != S(-1); }
	template <class P> T* FindByPredicate(P Hva) { const S I = IndexOfByPredicate(Hva); return I == S(-1) ? nullptr : &(*this)[I]; } template <class P> const T* FindByPredicate(P Hva) const { const S I = IndexOfByPredicate(Hva); return I == S(-1) ? nullptr : &(*this)[I]; } template <class P> TArray_ FilterByPredicate(P Hva) const { TArray_ U; for (const T& V : *this) if (Hva(V)) U.Add(V); return U; }
	void Sort() { std::sort(begin(), end()); } template <class P> void Sort(P Foran) { std::sort(L.begin(), L.end(), [&](const Celle& A, const Celle& B) { return Foran(A.V, B.V); }); } template <class P> void StableSort(P Foran) { std::stable_sort(L.begin(), L.end(), [&](const Celle& A, const Celle& B) { return Foran(A.V, B.V); }); }
	bool operator==(const TArray_& O) const { return Num() == O.Num() && std::equal(begin(), end(), O.begin()); }
};
template <class T, class A = FDefaultAllocator> class TArray : public TArray_<T, int32> { public: using TArray_<T, int32>::TArray_; using TArray_<T, int32>::operator=; TArray() {} };
template <class T> class TArray64 : public TArray_<T, int64> { public: using TArray_<T, int64>::TArray_; TArray64() {} };
template <class T = void> struct TLess { template <class A> bool operator()(const A& X, const A& Y) const { return X < Y; } }; template <class T = void> struct TGreater { template <class A> bool operator()(const A& X, const A& Y) const { return Y < X; } };
template <class K, class V> struct TPair { K Key; V Value; TPair() : Key(), Value() {} TPair(const K& A, const V& B) : Key(A), Value(B) {} TPair(K&& A, V&& B) : Key(std::move(A)), Value(std::move(B)) {} };

template <class K, class V> class TMap
{
	using Par = TPair<K, V>; std::vector<Par> L; std::unordered_map<K, int32, uekte::Hash, uekte::Lik> Nr;
	void Bort(int32 I) { Nr.erase(L[size_t(I)].Key); if (size_t(I) + 1 < L.size()) { L[size_t(I)] = std::move(L.back()); Nr[L[size_t(I)].Key] = I; } L.pop_back(); }
	void Paa_nytt() { Nr.clear(); for (size_t I = 0; I < L.size(); ++I) Nr[L[I].Key] = int32(I); }
public:
	TMap() {} TMap(std::initializer_list<TPair<K, V>> I) { for (const Par& P : I) Add(P.Key, P.Value); } TMap(TMap&&) = default; TMap& operator=(TMap&&) = default; TMap(const TMap& O) requires std::is_copy_constructible_v<V> : L(O.L), Nr(O.Nr) {} TMap& operator=(const TMap& O) requires std::is_copy_constructible_v<V> { L = O.L; Nr = O.Nr; return *this; }
	int32 Num() const { return int32(L.size()); } bool IsEmpty() const { return L.empty(); } void Reset() { L.clear(); Nr.clear(); } void Empty(int32 = 0) { Reset(); } void Reserve(int32 N) { L.reserve(size_t(N)); }
	V* Find(const K& N) { const auto I = Nr.find(N); return I == Nr.end() ? nullptr : &L[size_t(I->second)].Value; } const V* Find(const K& N) const { return const_cast<TMap*>(this)->Find(N); } bool Contains(const K& N) const { return Nr.count(N) != 0; }
	V& FindOrAdd(const K& N) { if (V* F = Find(N)) return *F; Nr[N] = Num(); L.emplace_back(); L.back().Key = N; return L.back().Value; } V FindRef(const K& N) const { const V* F = Find(N); return F ? *F : V(); } V& FindChecked(const K& N) { return *Find(N); } const V& FindChecked(const K& N) const { return *Find(N); } V& operator[](const K& N) { return FindChecked(N); } const V& operator[](const K& N) const { return FindChecked(N); }
	V& Add(const K& N, const V& Verdi) { return FindOrAdd(N) = Verdi; } V& Add(const K& N, V&& Verdi) { return FindOrAdd(N) = std::move(Verdi); } V& Add(const K& N) { return FindOrAdd(N) = V(); } template <class... A> V& Emplace(const K& N, A&&... Verdi) { return FindOrAdd(N) = V(std::forward<A>(Verdi)...); }
	int32 Remove(const K& N) { const auto I = Nr.find(N); if (I == Nr.end()) return 0; Bort(I->second); return 1; } template <class T, class A> int32 GetKeys(TArray<T, A>& Ut) const { Ut.Reset(); for (const Par& P : L) Ut.Add(P.Key); return Ut.Num(); }
	template <class P> void ValueSort(P Foran) { std::stable_sort(L.begin(), L.end(), [&](const Par& A, const Par& B) { return Foran(A.Value, B.Value); }); Paa_nytt(); } template <class P> void KeySort(P Foran) { std::stable_sort(L.begin(), L.end(), [&](const Par& A, const Par& B) { return Foran(A.Key, B.Key); }); Paa_nytt(); }
	Par* begin() { return L.data(); } Par* end() { return L.data() + L.size(); } const Par* begin() const { return L.data(); } const Par* end() const { return L.data() + L.size(); }
	struct TIterator { TMap& M; int32 I; bool bBort = false; explicit operator bool() const { return I < M.Num(); } void operator++() { if (!bBort) ++I; bBort = false; } const K& Key() const { return M.L[size_t(I)].Key; } V& Value() const { return M.L[size_t(I)].Value; } Par& operator*() const { return M.L[size_t(I)]; } Par* operator->() const { return &M.L[size_t(I)]; } void RemoveCurrent() { M.Bort(I); bBort = true; } }; TIterator CreateIterator() { return {*this, 0}; }
};
template <class K> class TSet
{
	TMap<K, uint8> M;
public:
	TSet() {} TSet(std::initializer_list<K> I) { for (const K& V : I) Add(V); } int32 Num() const { return M.Num(); } bool IsEmpty() const { return M.IsEmpty(); } void Reset() { M.Reset(); } void Empty(int32 = 0) { M.Reset(); } void Reserve(int32 N) { M.Reserve(N); }
	void Add(const K& V, bool* bFantes = nullptr) { if (bFantes) *bFantes = M.Contains(V); M.Add(V); } bool Contains(const K& V) const { return M.Contains(V); } int32 Remove(const K& V) { return M.Remove(V); } void Append(const TSet& O) { for (const K& V : O) Add(V); } void Append(const TArray<K>& O) { for (const K& V : O) Add(V); }
	struct TConstIterator { const TPair<K, uint8>* P; const K& operator*() const { return P->Key; } void operator++() { ++P; } bool operator!=(const TConstIterator& O) const { return P != O.P; } }; TConstIterator begin() const { return {M.begin()}; } TConstIterator end() const { return {M.end()}; }
	struct TIterator { typename TMap<K, uint8>::TIterator I; explicit operator bool() const { return bool(I); } void operator++() { ++I; } const K& operator*() const { return I.Key(); } void RemoveCurrent() { I.RemoveCurrent(); } }; TIterator CreateIterator() { return {M.CreateIterator()}; }
};

// ---- pekere og funksjoner
template <class F> class TFunction : public std::function<F> { public: using std::function<F>::function; TFunction() {} };
template <class F> class TFunctionRef; template <class R, class... A> class TFunctionRef<R(A...)>
{
	void* Hva; R (*Kall)(void*, A...);
public:
	template <class F> requires (!std::is_same_v<std::decay_t<F>, TFunctionRef>) && std::is_invocable_r_v<R, F&, A...> TFunctionRef(F&& Fn) : Hva(const_cast<void*>(static_cast<const void*>(&Fn))), Kall([](void* H, A... V) -> R { return (*static_cast<std::remove_reference_t<F>*>(H))(std::forward<A>(V)...); }) {}
	R operator()(A... V) const { return Kall(Hva, std::forward<A>(V)...); }
};
template <class T> class TSharedRef; template <class T> class TWeakPtr;
template <class E> class TEnumAsByte { uint8 V = 0; public: TEnumAsByte() {} TEnumAsByte(E I) : V(static_cast<uint8>(I)) {} operator E() const { return static_cast<E>(V); } E GetValue() const { return static_cast<E>(V); } };
template <class T> class TSharedPtr
{
	template <class U> friend class TSharedPtr; template <class U> friend class TSharedRef; template <class U> friend class TWeakPtr; std::shared_ptr<T> P;
public:
	TSharedPtr() {} TSharedPtr(std::nullptr_t) {} explicit TSharedPtr(T* V) : P(V) {} template <class U> requires std::is_convertible_v<U*, T*> TSharedPtr(const TSharedPtr<U>& O) : P(O.P) {} template <class U> requires std::is_convertible_v<U*, T*> TSharedPtr(const TSharedRef<U>& O) : P(O.P) {}
	T* Get() const { return P.get(); } T* operator->() const { return P.get(); } std::add_lvalue_reference_t<T> operator*() const { return *P; } explicit operator bool() const { return P != nullptr; } bool IsValid() const { return P != nullptr; } void Reset() { P.reset(); } TSharedRef<T> ToSharedRef() const { return TSharedRef<T>(P); } bool operator==(const TSharedPtr& O) const { return P == O.P; } bool operator==(std::nullptr_t) const { return !P; }
};
template <class T> class TSharedRef
{
	template <class U> friend class TSharedPtr; template <class U> friend class TSharedRef; template <class U> friend class TWeakPtr; std::shared_ptr<T> P; explicit TSharedRef(const std::shared_ptr<T>& V) : P(V) {}
public:
	explicit TSharedRef(T* V) : P(V) {} template <class U> requires std::is_convertible_v<U*, T*> TSharedRef(const TSharedRef<U>& O) : P(O.P) {} T& Get() const { return *P; } T* operator->() const { return P.get(); } T& operator*() const { return *P; }
};
template <class T> class TWeakPtr { std::weak_ptr<T> P; public: TWeakPtr() {} TWeakPtr(const TSharedPtr<T>& O) : P(O.P) {} TWeakPtr(const TSharedRef<T>& O) : P(O.P) {} bool IsValid() const { return !P.expired(); } };
template <class T, class... A> TSharedRef<T> MakeShared(A&&... V) { return TSharedRef<T>(new T(std::forward<A>(V)...)); }
template <class T> class TUniquePtr
{
	template <class U> friend class TUniquePtr; std::unique_ptr<T> P;
public:
	TUniquePtr() {} TUniquePtr(std::nullptr_t) {} explicit TUniquePtr(T* V) : P(V) {} TUniquePtr(TUniquePtr&&) = default; TUniquePtr& operator=(TUniquePtr&&) = default; template <class U> requires std::is_convertible_v<U*, T*> TUniquePtr(TUniquePtr<U>&& O) : P(std::move(O.P)) {} TUniquePtr(const TUniquePtr&) = delete; TUniquePtr& operator=(const TUniquePtr&) = delete;
	T* Get() const { return P.get(); } T* operator->() const { return P.get(); } T& operator*() const { return *P; } explicit operator bool() const { return P != nullptr; } bool IsValid() const { return P != nullptr; } void Reset(T* V = nullptr) { P.reset(V); } T* Release() { return P.release(); }
};
template <class T, class... A> TUniquePtr<T> MakeUnique(A&&... V) { return TUniquePtr<T>(new T(std::forward<A>(V)...)); }

// ---- tekst. Sammenligning med == skiller ikke mellom store og små bokstaver, som i Unreal
namespace ESearchCase { enum Type { CaseSensitive, IgnoreCase }; }
struct FCString
{
	static int32 Strlen(const TCHAR* A) { return int32(std::wcslen(A)); } static int32 Strcmp(const TCHAR* A, const TCHAR* B) { return std::wcscmp(A, B); } static int32 Strncmp(const TCHAR* A, const TCHAR* B, SIZE_T N) { return std::wcsncmp(A, B, N); }
	static int32 Stricmp(const TCHAR* A, const TCHAR* B) { for (; *A && std::towlower(wint_t(*A)) == std::towlower(wint_t(*B)); ++A) ++B; return int32(std::towlower(wint_t(*A))) - int32(std::towlower(wint_t(*B))); }
	static const TCHAR* Strstr(const TCHAR* A, const TCHAR* B) { return std::wcsstr(A, B); } static const TCHAR* Stristr(const TCHAR* A, const TCHAR* B); static int32 Atoi(const TCHAR* A) { return int32(std::wcstol(A, nullptr, 10)); } static int64 Atoi64(const TCHAR* A) { return std::wcstoll(A, nullptr, 10); } static float Atof(const TCHAR* A) { return std::wcstof(A, nullptr); } static double Atod(const TCHAR* A) { return std::wcstod(A, nullptr); }
};
struct FCStringAnsi { static int32 Atoi(const ANSICHAR* A) { return std::atoi(A); } static int32 Strlen(const ANSICHAR* A) { return int32(std::strlen(A)); } static int32 Strcmp(const ANSICHAR* A, const ANSICHAR* B) { return std::strcmp(A, B); } };
struct FChar { static bool IsDigit(TCHAR C) { return C >= L'0' && C <= L'9'; } static bool IsWhitespace(TCHAR C) { return std::iswspace(wint_t(C)) != 0; } static bool IsAlpha(TCHAR C) { return std::iswalpha(wint_t(C)) != 0; } static bool IsAlnum(TCHAR C) { return std::iswalnum(wint_t(C)) != 0; } static bool IsPrint(TCHAR C) { return std::iswprint(wint_t(C)) != 0; } static TCHAR ToUpper(TCHAR C) { return TCHAR(std::towupper(wint_t(C))); } static TCHAR ToLower(TCHAR C) { return TCHAR(std::towlower(wint_t(C))); } };
class FString
{
	std::wstring S;
public:
	FString() {} FString(const TCHAR* C) : S(C ? C : L"") {} explicit FString(const ANSICHAR* C) { for (; C && *C; ++C) S += TCHAR(uint8(*C)); } FString(int32 N, const TCHAR* C) : S(C, size_t(N)) {} FString(const FString&) = default; FString(FString&&) = default; FString& operator=(const FString&) = default; FString& operator=(FString&&) = default; FString& operator=(const TCHAR* C) { S = C; return *this; }
	const TCHAR* operator*() const { return S.c_str(); } int32 Len() const { return int32(S.size()); } bool IsEmpty() const { return S.empty(); } void Reset(int32 = 0) { S.clear(); } void Empty(int32 = 0) { S.clear(); } bool IsValidIndex(int32 I) const { return I >= 0 && I < Len(); } TCHAR& operator[](int32 I) { return S[size_t(I)]; } const TCHAR& operator[](int32 I) const { return S[size_t(I)]; } TCHAR* begin() { return S.data(); } TCHAR* end() { return S.data() + S.size(); } const TCHAR* begin() const { return S.data(); } const TCHAR* end() const { return S.data() + S.size(); }
	FString& operator+=(const FString& O) { S += O.S; return *this; } FString& operator+=(const TCHAR* C) { S += C; return *this; } FString& operator+=(TCHAR C) { S += C; return *this; } FString& AppendChar(TCHAR C) { S += C; return *this; } FString& Append(const FString& O) { return *this += O; }
	friend FString operator+(const FString& A, const FString& B) { FString R(A); R += B; return R; } friend FString operator+(const FString& A, const TCHAR* B) { FString R(A); R += B; return R; } friend FString operator+(const TCHAR* A, const FString& B) { FString R(A); R += B; return R; } friend FString operator+(const FString& A, TCHAR B) { FString R(A); R += B; return R; } FString operator/(const FString& B) const { FString R(*this); if (R.Len() && R.S.back() != L'/' && !(B.Len() && B.S[0] == L'/')) R += TEXT("/"); return R + B; } FString operator/(const TCHAR* B) const { return *this / FString(B); }
	bool Equals(const FString& O, ESearchCase::Type C = ESearchCase::CaseSensitive) const { return C == ESearchCase::CaseSensitive ? S == O.S : FCString::Stricmp(**this, *O) == 0; } friend bool operator==(const FString& A, const FString& B) { return A.Equals(B, ESearchCase::IgnoreCase); } friend bool operator==(const FString& A, const TCHAR* B) { return FCString::Stricmp(*A, B) == 0; } friend bool operator<(const FString& A, const FString& B) { return FCString::Stricmp(*A, *B) < 0; } friend bool operator>(const FString& A, const FString& B) { return B < A; }
	FString Left(int32 N) const { return Mid(0, N); } FString Right(int32 N) const { return Mid(FMath::Max(0, Len() - N)); } FString Mid(int32 F, int32 N = MAX_int32) const { FString R; if (F < Len() && N > 0) R.S = S.substr(size_t(F), size_t(N)); return R; } FString LeftChop(int32 N) const { return Left(Len() - N); } FString RightChop(int32 N) const { return Mid(N); } void LeftChopInline(int32 N) { *this = LeftChop(N); } void RemoveAt(int32 I, int32 N = 1) { S.erase(size_t(I), size_t(N)); }
	FString ToLower() const { FString R(*this); for (TCHAR& C : R.S) C = FChar::ToLower(C); return R; } FString ToUpper() const { FString R(*this); for (TCHAR& C : R.S) C = FChar::ToUpper(C); return R; } void TrimStartAndEndInline() { size_t A = 0, B = S.size(); while (A < B && FChar::IsWhitespace(S[A])) ++A; while (B > A && FChar::IsWhitespace(S[B - 1])) --B; S = S.substr(A, B - A); } FString TrimStartAndEnd() const { FString R(*this); R.TrimStartAndEndInline(); return R; }
	bool StartsWith(const FString& O, ESearchCase::Type C = ESearchCase::IgnoreCase) const { return Len() >= O.Len() && Left(O.Len()).Equals(O, C); } bool EndsWith(const FString& O, ESearchCase::Type C = ESearchCase::IgnoreCase) const { return Len() >= O.Len() && Right(O.Len()).Equals(O, C); } int32 Find(const FString& O, ESearchCase::Type C = ESearchCase::IgnoreCase) const { for (int32 I = 0; I + O.Len() <= Len(); ++I) if (Mid(I, O.Len()).Equals(O, C)) return I; return INDEX_NONE; } bool Contains(const FString& O, ESearchCase::Type C = ESearchCase::IgnoreCase) const { return Find(O, C) != INDEX_NONE; } bool FindChar(TCHAR C, int32& I) const { const size_t F = S.find(C); I = F == std::wstring::npos ? INDEX_NONE : int32(F); return I != INDEX_NONE; }
	bool Split(const FString& Paa, FString* A, FString* B) const { const int32 I = Find(Paa); if (I == INDEX_NONE) return false; const FString V = Left(I), H = Mid(I + Paa.Len()); if (A) *A = V; if (B) *B = H; return true; } int32 ReplaceInline(const TCHAR* Fra, const TCHAR* Til, ESearchCase::Type C = ESearchCase::IgnoreCase) { const FString F(Fra); FString R; int32 N = 0; for (int32 I = 0; I < Len();) if (Mid(I, F.Len()).Equals(F, C)) { R += Til; I += F.Len(); ++N; } else R += S[size_t(I++)]; *this = R; return N; } FString Replace(const TCHAR* Fra, const TCHAR* Til) const { FString R(*this); R.ReplaceInline(Fra, Til); return R; }
	int32 ParseIntoArray(TArray<FString>& Ut, const TCHAR* Skille, bool bHoppTomme = true) const { Ut.Reset(); FString Igjen(*this), A, B; while (Igjen.Split(Skille, &A, &B)) { if (!bHoppTomme || !A.IsEmpty()) Ut.Add(A); Igjen = B; } if (!bHoppTomme || !Igjen.IsEmpty()) Ut.Add(Igjen); return Ut.Num(); } int32 ParseIntoArrayWS(TArray<FString>& Ut) const { Ut.Reset(); FString D; for (TCHAR C : S) if (!FChar::IsWhitespace(C)) D += C; else if (!D.IsEmpty()) { Ut.Add(D); D.Reset(); } if (!D.IsEmpty()) Ut.Add(D); return Ut.Num(); } int32 ParseIntoArrayLines(TArray<FString>& Ut, bool bHoppTomme = true) const { return Replace(TEXT("\r"), TEXT("")).ParseIntoArray(Ut, TEXT("\n"), bHoppTomme); }
	bool IsNumeric() const { bool bTall = false; for (size_t I = 0; I < S.size(); ++I) { if (FChar::IsDigit(S[I])) bTall = true; else if (S[I] != L'.' && !(I == 0 && (S[I] == L'-' || S[I] == L'+'))) return false; } return bTall; } static FString FromInt(int32 N) { return FString(std::to_wstring(N).c_str()); } static FString Chr(TCHAR C) { return FString(1, &C); } static FString Join(const TArray<FString>& L, const TCHAR* Skille) { FString R; for (int32 I = 0; I < L.Num(); ++I) { if (I) R += Skille; R += L[I]; } return R; }
	template <class... A> static FString Printf(uekte::Format<std::type_identity_t<A>...> F, A... V) { return Lag(F.T, V...); }
	static FString Lag(const TCHAR* Mal, ...) { std::wstring G; const TCHAR* F = Mal; for (; *F; ++F) { G += *F; if (*F == L'%' && F[1] == L'%') { G += *++F; continue; } if (*F != L'%') continue; for (++F; std::wcschr(L"-+ #0123456789.*l", *F); ++F) G += *F; if (*F == L's') G += L'l'; G += *F; } std::vector<TCHAR> T(8192); va_list L; va_start(L, Mal); const int N = std::vswprintf(T.data(), T.size(), G.c_str(), L); va_end(L); return N < 0 ? FString() : FString(T.data()); }
};
inline uint32 GetTypeHash(const FString& S) { uint32 H = 5381; for (TCHAR C : S) H = H * 33 + uint32(FChar::ToLower(C)); return H; }
struct FName { FName() {} FName(const TCHAR* N) : T(N) {} explicit FName(const FString& N) : T(N) {} FString ToString() const { return T; } bool operator==(const FName& O) const { return T == O.T; } private: FString T; };
inline uint32 GetTypeHash(const FName& N) { return GetTypeHash(N.ToString()); }
inline const FName NAME_None;
struct FTCHARToUTF8 { explicit FTCHARToUTF8(const TCHAR* C); const ANSICHAR* Get() const { return T.c_str(); } int32 Length() const { return int32(T.size()); } private: std::string T; };
struct FUTF8ToTCHAR { explicit FUTF8ToTCHAR(const ANSICHAR* C); const TCHAR* Get() const { return T.c_str(); } int32 Length() const { return int32(T.size()); } private: std::wstring T; };
#define TCHAR_TO_UTF8(x) (FTCHARToUTF8(static_cast<const TCHAR*>(x)).Get())
#define UTF8_TO_TCHAR(x) (FUTF8ToTCHAR(static_cast<const ANSICHAR*>(x)).Get())
#define TCHAR_TO_ANSI(x) TCHAR_TO_UTF8(x)
#define ANSI_TO_TCHAR(x) UTF8_TO_TCHAR(x)

namespace ELogVerbosity { enum Type : uint8 { NoLogging = 0, Fatal, Error, Warning, Display, Log, Verbose, VeryVerbose, All = VeryVerbose, VerbosityMask = 0xf }; }
struct FLogKategori {}; inline FLogKategori LogTemp;
namespace uekte { void Skrivlogg(ELogVerbosity::Type V, const FString& T); template <class... A> void Logg(FLogKategori&, ELogVerbosity::Type V, Format<std::type_identity_t<A>...> F, A... D) { Skrivlogg(V, FString::Lag(F.T, D...)); } }
#define UE_LOG(Kategori, Viktighet, ...) uekte::Logg(Kategori, ELogVerbosity::Viktighet, __VA_ARGS__)
#define DEFINE_LOG_CATEGORY_STATIC(Navn, A, B) static FLogKategori Navn

struct FMemory { static void* Malloc(SIZE_T N, uint32 Kant = 0) { (void)Kant; return std::malloc(N); } static void Free(void* A) { std::free(A); } static void* Memcpy(void* A, const void* B, SIZE_T N) { return std::memcpy(A, B, N); } static void* Memset(void* A, uint8 V, SIZE_T N) { return std::memset(A, V, N); } static void* Memzero(void* A, SIZE_T N) { return std::memset(A, 0, N); } static int32 Memcmp(const void* A, const void* B, SIZE_T N) { return std::memcmp(A, B, N); } template <class T> static void Memzero(T& V) { std::memset(&V, 0, sizeof(T)); } };
struct FPlatformMisc { static void RequestExit(bool bMed); static void RequestExitWithStatus(bool bMed, uint8 Kode); };
struct FTimespan { int64 T = 0; int64 GetTicks() const { return T; } static FTimespan FromDays(double D); static FTimespan FromSeconds(double S); double GetTotalSeconds() const; };
struct FDateTime
{
	explicit FDateTime(int64 InT = 0) : T(InT) {} FDateTime(int32 Aar, int32 Maaned, int32 Dag, int32 Time = 0, int32 Minutt = 0, int32 Sekund = 0, int32 Ms = 0); static FDateTime Now(); static FDateTime UtcNow(); static FDateTime FromUnixTimestamp(int64 S); int64 ToUnixTimestamp() const; int64 GetTicks() const { return T; }
	int32 GetYear() const; int32 GetMonth() const; int32 GetDay() const; int32 GetHour() const; int32 GetMinute() const; int32 GetSecond() const; FDateTime GetDate() const; FString ToString() const; FString ToString(const TCHAR* F) const; FTimespan operator-(const FDateTime& O) const; FDateTime operator-(const FTimespan& O) const; FDateTime operator+(const FTimespan& O) const; bool operator==(const FDateTime& O) const { return T == O.T; } bool operator<(const FDateTime& O) const { return T < O.T; } bool operator>(const FDateTime& O) const { return T > O.T; }
private: int64 T;
};
struct FCriticalSection { void Lock(); void Unlock(); };
class FArchive { public: virtual ~FArchive() {} virtual void Serialize(void* V, int64 N); virtual int64 Tell(); virtual int64 TotalSize(); virtual void Seek(int64 P); bool AtEnd(); bool IsError() const; bool IsLoading() const; bool Close(); template <class T> requires std::is_arithmetic_v<T> friend FArchive& operator<<(FArchive& A, T& V) { A.Serialize(&V, sizeof(V)); return A; } friend FArchive& operator<<(FArchive& A, FString& S); };

// ---- objekter
class UClass; class UObject; class UWorld; class AActor;
template <class T> class TSubclassOf { UClass* K = nullptr; public: TSubclassOf() {} TSubclassOf(UClass* C) : K(C) {} operator UClass*() const { return K; } UClass* operator*() const { return K; } };
template <class T> class TObjectPtr
{
	T* P = nullptr;
public:
	TObjectPtr() {} TObjectPtr(std::nullptr_t) {} template <class U> requires std::is_convertible_v<U*, T*> TObjectPtr(U* V) : P(V) {} template <class U> requires std::is_convertible_v<U*, T*> TObjectPtr(const TObjectPtr<U>& O) : P(O.Get()) {}
	T* Get() const { return P; } T* operator->() const { return P; } T& operator*() const { return *P; } operator T*() const { return P; } explicit operator bool() const { return P != nullptr; } bool operator!() const { return P == nullptr; }
};
template <class T> class TWeakObjectPtr { T* P = nullptr; public: TWeakObjectPtr() {} TWeakObjectPtr(T* V) : P(V) {} TWeakObjectPtr(const TObjectPtr<T>& V) : P(V.Get()) {} T* Get() const { return P; } bool IsValid() const { return P != nullptr; } T* operator->() const { return P; } void Reset() { P = nullptr; } explicit operator bool() const { return P != nullptr; } };
#include "HAL/PlatformTime.h"
//@ UObject/Object.h
#include "CoreMinimal.h"
class UObject
{
public:
	virtual ~UObject() {} static void* operator new(size_t N) { return std::calloc(1, N); } static void operator delete(void* P) { std::free(P); } // Unreal nuller også ut nye objekter
	 virtual void PostInitProperties() {} virtual void BeginDestroy() {} virtual void PostLoad() {} virtual UWorld* GetWorld() const; UClass* GetClass() const; UObject* GetOuter() const; FName GetFName() const; FString GetName() const; void MarkPackageDirty() const; bool SaveConfig(); static UClass* StaticClass();
	template <class T> T* CreateDefaultSubobject(FName Navn, bool bTransient = false) { static_assert(std::is_base_of_v<UObject, T>, "bare for UObject"); (void)Navn; (void)bTransient; T* Ny = new T(); Ny->Eier = this; return Ny; }
	UObject* Eier; // GetOuter
};
class UClass : public UObject {};
inline UClass* UObject::StaticClass() { static UClass K; return &K; }
enum EObjectFlags { RF_NoFlags = 0, RF_Public = 1, RF_Standalone = 2, RF_Transient = 0x40 };
template <class T> T* NewObject(UObject* Eier) { static_assert(std::is_base_of_v<UObject, T>, "bare for UObject"); T* Ny = new T(); Ny->Eier = Eier; return Ny; }
template <class T> T* NewObject(UObject* Eier, UClass* Klasse, FName Navn = NAME_None, EObjectFlags F = RF_NoFlags);
template <class T> T* LoadObject(UObject* Eier, const TCHAR* Navn);
template <class T, class U> T* Cast(U* V) 
#ifdef _MSC_VER
{ return static_cast<T*>(V); } // bare kompilert der, og uten RTTI som i Unreal
#else
{ return dynamic_cast<T*>(V); }
#endif
bool IsValid(const UObject* V);
//@ UObject/StrongObjectPtr.h
#include "UObject/Object.h"
template <class T> class TStrongObjectPtr { T* P = nullptr; public: TStrongObjectPtr() {} explicit TStrongObjectPtr(T* V) : P(V) {} void Reset(T* V = nullptr) { P = V; } T* Get() const { return P; } T* operator->() const { return P; } bool IsValid() const { return P != nullptr; } explicit operator bool() const { return P != nullptr; } };
