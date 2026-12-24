// Klassene fra selve motoren, bare med det spillet bruker. De fleste er bare navn og typer, uten innhold. Se Kjerne.h og Dokumenter/Uekte-unreal.md.
//@ Misc/Paths.h
#include "CoreMinimal.h"
struct FPaths { static FString ProjectDir(); static FString ProjectContentDir(); static FString ProjectSavedDir(); static FString ConvertRelativePathToFull(const FString& P); static FString GetCleanFilename(const FString& P); static FString GetBaseFilename(const FString& P, bool bUtenMappe = true); static FString GetPath(const FString& P); static FString GetExtension(const FString& P, bool bMedPunktum = false); static bool FileExists(const FString& P); static bool DirectoryExists(const FString& P); };
//@ HAL/FileManager.h
#include "CoreMinimal.h"
enum EFileWrite { FILEWRITE_None = 0, FILEWRITE_NoFail = 1, FILEWRITE_NoReplaceExisting = 2, FILEWRITE_EvenIfReadOnly = 4, FILEWRITE_Append = 8, FILEWRITE_AllowRead = 16, FILEWRITE_Silent = 32 };
enum EFileRead { FILEREAD_None = 0, FILEREAD_NoFail = 1, FILEREAD_Silent = 2, FILEREAD_AllowWrite = 8 };
class IFileManager
{
public:
	static IFileManager& Get(); bool FileExists(const TCHAR* F); bool DirectoryExists(const TCHAR* F); int64 FileSize(const TCHAR* F); FDateTime GetTimeStamp(const TCHAR* F); bool Delete(const TCHAR* F, bool bMaaFinnes = false, bool bSkrivevernet = false, bool bStille = false); bool DeleteDirectory(const TCHAR* F, bool bMaaFinnes = false, bool bHele = false); bool MakeDirectory(const TCHAR* F, bool bHele = false);
	uint32 Copy(const TCHAR* Til, const TCHAR* Fra, bool bErstatt = true, bool bSkrivevernet = false); bool Move(const TCHAR* Til, const TCHAR* Fra, bool bErstatt = true); void FindFiles(TArray<FString>& Ut, const TCHAR* Sti, bool bFiler, bool bMapper); void FindFiles(TArray<FString>& Ut, const TCHAR* Mappe, const TCHAR* Type = nullptr); void FindFilesRecursive(TArray<FString>& Ut, const TCHAR* Start, const TCHAR* Navn, bool bFiler, bool bMapper, bool bTomFoerst = true);
};
//@ Misc/FileHelper.h
#include "CoreMinimal.h"
#include "HAL/FileManager.h"
struct FFileHelper
{
	enum class EHashOptions : uint8 { None = 0, EnableVerify = 1, ErrorMissingHash = 2 }; enum class EEncodingOptions { AutoDetect, ForceAnsi, ForceUnicode, ForceUTF8, ForceUTF8WithoutBOM };
	static bool LoadFileToArray(TArray<uint8>& Ut, const TCHAR* F, uint32 Flagg = 0); static bool LoadFileToArray(TArray64<uint8>& Ut, const TCHAR* F, uint32 Flagg = 0); static bool LoadFileToString(FString& Ut, const TCHAR* F, EHashOptions H = EHashOptions::None, uint32 Flagg = 0); static bool LoadFileToStringArray(TArray<FString>& Ut, const TCHAR* F);
	static bool SaveArrayToFile(TArrayView<const uint8> A, const TCHAR* F, IFileManager* M = &IFileManager::Get(), uint32 Flagg = 0); static bool SaveStringToFile(const FString& T, const TCHAR* F, EEncodingOptions E = EEncodingOptions::AutoDetect, IFileManager* M = &IFileManager::Get(), uint32 Flagg = 0); static bool SaveStringArrayToFile(const TArray<FString>& T, const TCHAR* F, EEncodingOptions E = EEncodingOptions::AutoDetect, IFileManager* M = &IFileManager::Get(), uint32 Flagg = 0);
};
//@ HAL/PlatformFileManager.h
#include "CoreMinimal.h"
class IFileHandle { public: virtual ~IFileHandle() {} virtual int64 Size() = 0; virtual bool Read(uint8* Til, int64 N) = 0; virtual bool Write(const uint8* Fra, int64 N) = 0; virtual bool Flush(const bool bHelt = false) = 0; };
class IPlatformFile { public: virtual ~IPlatformFile() {} virtual bool FileExists(const TCHAR* F) = 0; virtual bool DeleteFile(const TCHAR* F) = 0; virtual bool MoveFile(const TCHAR* Til, const TCHAR* Fra) = 0; virtual IFileHandle* OpenRead(const TCHAR* F, bool bSkriv = false) = 0; virtual IFileHandle* OpenWrite(const TCHAR* F, bool bLeggTil = false, bool bLes = false) = 0; virtual bool CreateDirectoryTree(const TCHAR* F) = 0; };
class FPlatformFileManager { public: static FPlatformFileManager& Get(); IPlatformFile& GetPlatformFile(); };
//@ HAL/PlatformTime.h
#include "CoreMinimal.h"
struct FPlatformTime { static double Seconds(); static uint32 Cycles(); static uint64 Cycles64(); static float ToMilliseconds(uint32 C); static double GetSecondsPerCycle(); };
//@ HAL/PlatformMemory.h
#include "CoreMinimal.h"
struct FPlatformMemoryStats { uint64 TotalPhysical, AvailablePhysical, UsedPhysical, PeakUsedPhysical, UsedVirtual; };
struct FPlatformMemory { static FPlatformMemoryStats GetStats(); };
//@ HAL/PlatformProcess.h
#include "CoreMinimal.h"
struct FPlatformProcess { static void ExploreFolder(const TCHAR* F); static void Sleep(float S); static void LaunchURL(const TCHAR* U, const TCHAR* P, FString* Feil); };
//@ HAL/IConsoleManager.h
#include "CoreMinimal.h"
enum EConsoleVariableFlags { ECVF_Default = 0, ECVF_SetByCode = 0x0b000000 };
class IConsoleVariable { public: void Set(int32 V, EConsoleVariableFlags F = ECVF_SetByCode); void Set(float V, EConsoleVariableFlags F = ECVF_SetByCode); void Set(const TCHAR* V, EConsoleVariableFlags F = ECVF_SetByCode); int32 GetInt() const; float GetFloat() const; };
class IConsoleManager { public: static IConsoleManager& Get(); IConsoleVariable* FindConsoleVariable(const TCHAR* N, bool bSpor = true) const; };
//@ Misc/CommandLine.h
#include "CoreMinimal.h"
struct FCommandLine { static const TCHAR* Get(); };
//@ Misc/Parse.h
#include "CoreMinimal.h"
struct FParse { static bool Param(const TCHAR* L, const TCHAR* N); static bool Value(const TCHAR* L, const TCHAR* N, FString& Ut, bool bStoppVedSkille = true); static bool Value(const TCHAR* L, const TCHAR* N, int32& Ut); static bool Value(const TCHAR* L, const TCHAR* N, float& Ut); };
//@ Misc/App.h
#include "CoreMinimal.h"
struct FApp { static double GetDeltaTime(); static double GetCurrentTime(); static const TCHAR* GetBuildVersion(); static const TCHAR* GetProjectName(); };
//@ Misc/ScopeLock.h
#include "CoreMinimal.h"
class FScopeLock { public: explicit FScopeLock(FCriticalSection* L); ~FScopeLock(); FScopeLock(const FScopeLock&) = delete; FScopeLock& operator=(const FScopeLock&) = delete; };
//@ Misc/SecureHash.h
#include "CoreMinimal.h"
struct FMD5 { static FString HashAnsiString(const TCHAR* T); static FString HashBytes(const uint8* D, uint64 N); };
//@ Misc/OutputDevice.h
#include "CoreMinimal.h"
class FOutputDevice { public: virtual ~FOutputDevice() {} virtual void Serialize(const TCHAR* T, ELogVerbosity::Type V, const FName& K) = 0; virtual bool CanBeUsedOnAnyThread() const { return false; } virtual void Flush() {} };
//@ Misc/OutputDeviceRedirector.h
#include "Misc/OutputDevice.h"
class FOutputDeviceRedirector : public FOutputDevice { public: void AddOutputDevice(FOutputDevice* D); void RemoveOutputDevice(FOutputDevice* D); virtual void Serialize(const TCHAR* T, ELogVerbosity::Type V, const FName& K) override; };
extern FOutputDeviceRedirector* GLog;
//@ Misc/DelayedAutoRegister.h
#include "CoreMinimal.h"
enum class EDelayedRegisterRunPhase : uint8 { StartOfEnginePreInit, PostEngineInit, EndOfEngineInit };
struct FDelayedAutoRegisterHelper { FDelayedAutoRegisterHelper(EDelayedRegisterRunPhase F, TFunction<void()> K); };
//@ Hash/CityHash.h
#include "CoreMinimal.h"
uint32 CityHash32(const char* D, uint32 N); uint64 CityHash64(const char* D, uint32 N);
//@ Async/Async.h
#include "CoreMinimal.h"
enum class EAsyncExecution { TaskGraph, TaskGraphMainThread, Thread, ThreadIfForkSafe, ThreadPool };
// jobben gjøres med en gang, så prøvene går likt hver gang
template <class T> class TFuture { public: TFuture() = default; TFuture(TFuture&&) = default; TFuture& operator=(TFuture&&) = default; TFuture(const TFuture&) = delete; bool IsReady() const { return true; } bool IsValid() const { return bGyldig; } void Wait() const {} T Get() const; bool bGyldig = false; };
template <class F> auto Async(EAsyncExecution, F&& Fn, TFunction<void()> Etter = TFunction<void()>()) -> TFuture<decltype(Fn())> { static_assert(std::is_void_v<decltype(Fn())>); Fn(); if (Etter) Etter(); TFuture<decltype(Fn())> Ut; Ut.bGyldig = true; return Ut; }
//@ Async/ParallelFor.h
#include "CoreMinimal.h"
enum class EParallelForFlags { None = 0, ForceSingleThread = 1, Unbalanced = 2 };
void ParallelFor(int32 N, TFunctionRef<void(int32)> F, EParallelForFlags Flagg = EParallelForFlags::None);
//@ Containers/Ticker.h
#include "CoreMinimal.h"
class FTickerDelegate { public: static FTickerDelegate CreateStatic(bool (*F)(float)); static FTickerDelegate CreateLambda(TFunction<bool(float)> F); TFunction<bool(float)> F; };
class FTSTicker { public: struct FDelegateHandle {}; static FTSTicker& GetCoreTicker(); FDelegateHandle AddTicker(const FTickerDelegate& D, float Pause = 0.0f); void RemoveTicker(FDelegateHandle H); };
//@ Serialization/MemoryReader.h
#include "CoreMinimal.h"
class FMemoryReader : public FArchive { public: explicit FMemoryReader(const TArray<uint8>& D, bool bVarig = false); };
//@ RenderTimer.h
#include "CoreMinimal.h"
extern uint32 GRenderThreadTime; extern uint32 GGameThreadTime; extern uint32 GRHIThreadTime;
//@ RHIStats.h
#include "DynamicRHI.h"
extern int32 GNumDrawCallsRHI[1]; extern int32 GNumPrimitivesDrawnRHI[1];
//@ DynamicRHI.h
#include "CoreMinimal.h"
uint32 RHIGetGPUFrameCycles(uint32 Kort = 0);
//@ RHI.h
#include "DynamicRHI.h"
extern int32 GMaxTextureDimensions;
//@ Modules/ModuleManager.h
#include "CoreMinimal.h"
class FDefaultGameModuleImpl {};
#define IMPLEMENT_PRIMARY_GAME_MODULE(Klasse, Navn, Spill) extern "C" const char* GardModul_##Navn() { static Klasse M; (void)M; return Spill; } static_assert(true)
//@ ImageCore.h
#include "CoreMinimal.h"
namespace ERawImageFormat { enum Type : uint8 { G8, BGRA8, BGRE8, RGBA16, RGBA16F, RGBA32F }; }
enum class EGammaSpace : uint8 { Linear, Pow22, sRGB };
struct FImage { TArray64<uint8> RawData; int32 SizeX = 0, SizeY = 0, NumSlices = 0; ERawImageFormat::Type Format = ERawImageFormat::BGRA8; EGammaSpace GammaSpace = EGammaSpace::sRGB; FImage() {} FImage(int32 X, int32 Y, ERawImageFormat::Type F, EGammaSpace G = EGammaSpace::sRGB); void ChangeFormat(ERawImageFormat::Type F, EGammaSpace G); TArrayView64<FColor> AsBGRA8(); TArrayView64<const FColor> AsBGRA8() const; int32 GetWidth() const; int32 GetHeight() const; };
struct FImageView { const FImage* I; FImageView(const FImage& V) : I(&V) {} };
struct FImageCore { static void ResizeImage(const FImageView& Fra, const FImageView& Til); };
//@ ImageUtils.h
#include "ImageCore.h"
class UTexture2D;
struct FImageUtils { static bool LoadImage(const TCHAR* F, FImage& Ut); static bool SaveImageByExtension(const TCHAR* F, const FImageView& I, int32 Kvalitet = 0); static UTexture2D* ImportFileAsTexture2D(const FString& F); static UTexture2D* CreateTexture2DFromImage(const FImageView& I); };
//@ Engine/Texture2D.h
#include "UObject/Object.h"
enum TextureFilter { TF_Nearest, TF_Bilinear, TF_Trilinear, TF_Default }; enum TextureAddress { TA_Wrap, TA_Clamp, TA_Mirror }; enum EPixelFormat : uint8 { PF_Unknown, PF_B8G8R8A8, PF_G8 };
struct FUpdateTextureRegion2D { uint32 DestX, DestY; int32 SrcX, SrcY; uint32 Width, Height; FUpdateTextureRegion2D() {} FUpdateTextureRegion2D(uint32 Dx, uint32 Dy, int32 Sx, int32 Sy, uint32 B, uint32 H) : DestX(Dx), DestY(Dy), SrcX(Sx), SrcY(Sy), Width(B), Height(H) {} };
enum { LOCK_READ_ONLY = 1, LOCK_READ_WRITE = 2 }; enum { BULKDATA_SingleUse = 8 };
// Som i Unreal: Unlock tømmer et bilde som er merket som engangsbruk
struct FByteBulkData { std::vector<uint8> D; uint32 Merker = 0; void* Lock(uint32) { return D.data(); } void SetBulkDataFlags(uint32 M) { Merker |= M; } void Unlock() { if (Merker & BULKDATA_SingleUse) std::fill(D.begin(), D.end(), uint8(0)); } }; struct FTexture2DMipMap { FByteBulkData BulkData; int32 SizeX, SizeY; };
struct FTexturePlatformData { TArray64<FTexture2DMipMap> Mips; };
class UTexture : public UObject { public: uint8 SRGB : 1; uint8 NeverStream : 1; TextureFilter Filter; virtual void UpdateResource(); static UClass* StaticClass(); };
class UTexture2D : public UTexture { public: TextureAddress AddressX, AddressY; static UTexture2D* CreateTransient(int32 B, int32 H, EPixelFormat F = PF_B8G8R8A8, const FName Navn = NAME_None); FTexturePlatformData Innhold; FTexturePlatformData* GetPlatformData(); int32 GetSizeX() const; int32 GetSizeY() const; void UpdateTextureRegions(int32 Nivaa, uint32 Antall, const FUpdateTextureRegion2D* R, uint32 Radlengde, uint32 Bildepunkt, uint8* D, TFunction<void(uint8*, const FUpdateTextureRegion2D*)> Rydd = [](uint8*, const FUpdateTextureRegion2D*) {}); static UClass* StaticClass(); };
//@ Styling/SlateBrush.h
#include "UObject/Object.h"
namespace ESlateBrushDrawType { enum Type { NoDrawType, Box, Border, Image, RoundedBox }; }
struct FDeprecateSlateVector2D : FVector2f { using TVector2<float>::TVector2; FDeprecateSlateVector2D() {} FDeprecateSlateVector2D(const FVector2D& V) : FVector2f(float(V.X), float(V.Y)) {} FDeprecateSlateVector2D(const FVector2f& V) : FVector2f(V) {} operator FVector2D() const { return FVector2D(X, Y); } };
struct FSlateBrush { ESlateBrushDrawType::Type DrawAs = ESlateBrushDrawType::Image; FDeprecateSlateVector2D ImageSize; void SetResourceObject(UObject* O) { Bilde = O; } UObject* GetResourceObject() const { return Bilde; } private: UObject* Bilde = nullptr; };
//@ Rendering/RenderingCommon.h
#include "Styling/SlateBrush.h"
using SlateIndex = uint32;
class FSlateRenderTransform { public: FSlateRenderTransform() {} };
class FSlateLayoutTransform { public: explicit FSlateLayoutTransform(float S = 1.0f, FVector2D T = FVector2D::ZeroVector); };
enum class ESlateVertexRounding : uint8 { Disabled, Enabled };
struct FSlateVertex { FVector4 TexCoords; FVector2f Position; FColor Color; template <ESlateVertexRounding R> static FSlateVertex Make(const FSlateRenderTransform& T, const FVector2f P, const FVector2f Uv, const FVector2f Uv2, const FColor C) { (void)T; (void)Uv2; FSlateVertex V; V.Position = P; V.TexCoords = FVector4(Uv.X, Uv.Y, 1, 1); V.Color = C; return V; } };
struct FSlateResourceHandle { UObject* Bilde = nullptr; }; class FSlateWindowElementList; class ISlateUpdatableInstanceBuffer;
struct FGeometry { FVector2D Maal; FDeprecateSlateVector2D GetLocalSize() const; FVector2D AbsoluteToLocal(FVector2D P) const; FVector2D LocalToAbsolute(FVector2D P) const; const FSlateRenderTransform& GetAccumulatedRenderTransform() const; FSlateLayoutTransform GetAccumulatedLayoutTransform() const; float Scale = 1.0f; };
class FSlateRect { public: float Left = 0, Top = 0, Right = 0, Bottom = 0; }; class FWidgetStyle {}; class FPaintArgs {};
//@ Rendering/DrawElements.h
#include "Rendering/RenderingCommon.h"
class FSlateWindowElementList { public: struct FDel { UObject* Bilde; TArray<FSlateVertex> V; TArray<SlateIndex> I; }; std::vector<FDel> Deler; };
enum class ESlateDrawEffect : uint8 { None = 0 };
struct FSlateDrawElement { static void MakeCustomVerts(FSlateWindowElementList& Ut, uint32 Lag, const FSlateResourceHandle& H, const TArray<FSlateVertex>& V, const TArray<SlateIndex>& I, ISlateUpdatableInstanceBuffer* B, uint32 Fra, uint32 Antall, ESlateDrawEffect E = ESlateDrawEffect::None); };
//@ Widgets/SWidget.h
#include "Rendering/DrawElements.h"
#include "Styling/SlateBrush.h"
struct EVisibility { static const EVisibility Visible, Collapsed, Hidden, HitTestInvisible, SelfHitTestInvisible; };
class SWidget : public std::enable_shared_from_this<SWidget>
{
public:
	virtual ~SWidget() {} virtual int32 OnPaint(const FPaintArgs& A, const FGeometry& G, const FSlateRect& R, FSlateWindowElementList& Ut, int32 Lag, const FWidgetStyle& S, bool bPaa) const = 0; virtual FVector2D ComputeDesiredSize(float Skala) const = 0; void SetCanTick(bool b); void SetVisibility(EVisibility V); void ForceVolatile(bool b);
};
// SNew(Klasse).Navn(verdi): FArguments har én funksjon for hvert argument
#define SLATE_BEGIN_ARGS(Klasse) public: struct FArguments { using WidgetArgsType = FArguments; FArguments()
#define SLATE_ARGUMENT(Type, Navn) Type _##Navn{}; FArguments& Navn(Type V) { _##Navn = MoveTemp(V); return *this; }
#define SLATE_END_ARGS() };
namespace uekte { template <class W> struct Nyflate { TSharedRef<W> operator<<=(const typename W::FArguments& A) const { TSharedRef<W> F = MakeShared<W>(); F->Construct(A); return F; } }; }
#define SNew(Klasse) uekte::Nyflate<Klasse>() <<= Klasse::FArguments()
//@ Widgets/SLeafWidget.h
#include "Widgets/SWidget.h"
class SLeafWidget : public SWidget {};
//@ HAL/PlatformApplicationMisc.h
#include "CoreMinimal.h"
struct FPlatformApplicationMisc { static float GetDPIScaleFactorAtPoint(float X, float Y); static void ClipboardCopy(const TCHAR* Str); static void ClipboardPaste(FString& Dest); };
//@ GenericPlatform/ICursor.h
#include "CoreMinimal.h"
namespace EMouseCursor { enum Type { None, Default, TextEditBeam, ResizeLeftRight, ResizeUpDown, ResizeSouthEast, ResizeSouthWest, CardinalCross, Crosshairs, Hand, GrabHand, GrabHandClosed, SlashedCircle, EyeDropper, Custom, TotalCursorCount }; }
class ICursor { public: virtual ~ICursor() {} virtual bool IsCreateCursorFromRGBABufferSupported() const { return true; } virtual void SetTypeShape(EMouseCursor::Type Slag, void* Haandtak); virtual void* CreateCursorFromRGBABuffer(const FColor* P, int32 B, int32 H, FVector2D Spiss); };
//@ Framework/Application/SlateApplication.h
#include "Widgets/SWidget.h"
#include "GenericPlatform/ICursor.h"
class FSlateRenderer { public: FSlateResourceHandle GetResourceHandle(const FSlateBrush& B); };
class FSlateApplication { public: static bool IsInitialized(); static FSlateApplication& Get(); FSlateRenderer* GetRenderer() const; bool TakeScreenshot(const TSharedRef<SWidget>& W, TArray<FColor>& Ut, FIntVector& Maal); FVector2D GetCursorPos() const; TSharedPtr<ICursor> GetPlatformCursor() const; };
//@ InputCoreTypes.h
#include "CoreMinimal.h"
struct FKey { FKey() {} explicit FKey(const FName N) : K(N) {} bool operator==(const FKey& O) const { return K == O.K; } FName GetFName() const { return K; } FString ToString() const { return K.ToString(); } bool IsValid() const; private: FName K; };
struct EKeys { static const FKey LeftMouseButton, RightMouseButton, MiddleMouseButton, MouseScrollUp, MouseScrollDown, BackSpace, Tab, Enter, Escape, SpaceBar, PageUp, PageDown, End, Home, Left, Up, Right, Down, Insert, Delete, Zero, One, Two, Three, Four, Five, Six, Seven, Eight, Nine, A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, LeftShift, RightShift, LeftControl, RightControl, LeftAlt, RightAlt, Comma, Period, Add, Subtract; };
enum EInputEvent { IE_Pressed, IE_Released, IE_Repeat, IE_DoubleClick, IE_Axis, IE_MAX };
//@ InputKeyEventArgs.h
#include "InputCoreTypes.h"
class FViewport;
struct FInputKeyEventArgs { FViewport* Viewport = nullptr; int32 ControllerId = 0; FKey Key; EInputEvent Event = IE_Pressed; float AmountDepressed = 1.0f; static FInputKeyEventArgs CreateSimulated(const FKey& K, EInputEvent E, float Mengde, int32 Antall = 1); bool IsGamepad() const; };
//@ UnrealClient.h
#include "InputKeyEventArgs.h"
struct FScreenshotRequest { static void RequestScreenshot(const FString& F, bool bMedSkjerm, bool bNyttNavn, bool bHdr = false); static bool IsScreenshotRequested(); };
//@ Components/ActorComponent.h
#include "UObject/Object.h"
class UActorComponent : public UObject { public: AActor* GetOwner() const; void RegisterComponent(); void DestroyComponent(bool b = false); bool IsRegistered() const; uint8 bAutoActivate : 1; static UClass* StaticClass(); };
//@ Components/SceneComponent.h
#include "Components/ActorComponent.h"
namespace EComponentMobility { enum Type : uint8 { Static, Stationary, Movable }; }
class USceneComponent : public UActorComponent { public: void SetMobility(EComponentMobility::Type M); void SetupAttachment(USceneComponent* F, FName Feste = NAME_None); void SetRelativeLocation(FVector V, bool bSveip = false); void SetRelativeRotation(FRotator R, bool bSveip = false); static UClass* StaticClass(); };
//@ Components/LightComponent.h
#include "Components/SceneComponent.h"
class ULightComponentBase : public USceneComponent { public: float Intensity; FColor LightColor; uint32 CastShadows : 1; static UClass* StaticClass(); };
class ULightComponent : public ULightComponentBase { public: static UClass* StaticClass(); };
//@ Components/PointLightComponent.h
#include "Components/LightComponent.h"
enum class ELightUnits : uint8 { Unitless, Candelas, Lumens, EV, Nits };
class ULocalLightComponent : public ULightComponent { public: ELightUnits IntensityUnits; float AttenuationRadius; static UClass* StaticClass(); }; class UPointLightComponent : public ULocalLightComponent { public: float SourceRadius; static UClass* StaticClass(); };
//@ Components/DirectionalLightComponent.h
#include "Components/LightComponent.h"
class UDirectionalLightComponent : public ULightComponent { public: float LightSourceAngle, DynamicShadowDistanceMovableLight; uint32 bAtmosphereSunLight : 1; static UClass* StaticClass(); };
//@ Components/SkyLightComponent.h
#include "Components/LightComponent.h"
class USkyLightComponent : public ULightComponentBase { public: bool bRealTimeCapture; static UClass* StaticClass(); };
//@ Components/SkyAtmosphereComponent.h
#include "Components/SceneComponent.h"
class USkyAtmosphereComponent : public USceneComponent { public: static UClass* StaticClass(); };
//@ Components/ExponentialHeightFogComponent.h
#include "Components/SceneComponent.h"
class UExponentialHeightFogComponent : public USceneComponent { public: float FogDensity, FogHeightFalloff; static UClass* StaticClass(); };
//@ Materials/MaterialInstanceDynamic.h
#include "UObject/Object.h"
class UTexture;
class UMaterialInterface : public UObject { public: static UClass* StaticClass(); }; class UMaterialInstanceDynamic : public UMaterialInterface { public: static UMaterialInstanceDynamic* Create(UMaterialInterface* F, UObject* Eier); void SetTextureParameterValue(FName N, UTexture* V); void SetScalarParameterValue(FName N, float V); static UClass* StaticClass(); };
//@ ProceduralMeshComponent.h
#include "Components/SceneComponent.h"
class UMaterialInterface;
struct FProcMeshTangent { FVector TangentX; bool bFlipTangentY; FProcMeshTangent() : bFlipTangentY(false) {} FProcMeshTangent(FVector T, bool b) : TangentX(T), bFlipTangentY(b) {} };
class UProceduralMeshComponent : public USceneComponent { public: bool bUseAsyncCooking; void CreateMeshSection(int32 Nr, const TArray<FVector>& P, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& Uv, const TArray<FColor>& F, const TArray<FProcMeshTangent>& Ta, bool bKollisjon); void SetMaterial(int32 Nr, UMaterialInterface* M); int32 GetNumSections() const; static UClass* StaticClass(); };
//@ Camera/CameraComponent.h
#include "Components/SceneComponent.h"
enum EAutoExposureMethod { AEM_Histogram, AEM_Basic, AEM_Manual };
struct FPostProcessSettings
{
	uint8 bOverride_AutoExposureMethod : 1, bOverride_AutoExposureApplyPhysicalCameraExposure : 1, bOverride_AutoExposureBias : 1, bOverride_BloomIntensity : 1, bOverride_VignetteIntensity : 1, bOverride_AmbientOcclusionIntensity : 1, bOverride_ColorSaturation : 1, bOverride_ColorContrast : 1, bOverride_MotionBlurAmount : 1, bOverride_DepthOfFieldFstop : 1, bOverride_DepthOfFieldFocalDistance : 1, AutoExposureApplyPhysicalCameraExposure : 1;
	EAutoExposureMethod AutoExposureMethod; float AutoExposureBias, BloomIntensity, VignetteIntensity, AmbientOcclusionIntensity, MotionBlurAmount, DepthOfFieldFstop, DepthOfFieldFocalDistance; FVector4 ColorSaturation, ColorContrast;
};
class UCameraComponent : public USceneComponent { public: void SetFieldOfView(float V); uint8 bConstrainAspectRatio : 1; FPostProcessSettings PostProcessSettings; static UClass* StaticClass(); };
//@ GameFramework/Actor.h
#include "Components/SceneComponent.h"
namespace EEndPlayReason { enum Type : int { Destroyed, LevelTransition, EndPlayInEditor, RemovedFromWorld, Quit }; }
struct FTickFunction { uint8 bCanEverTick : 1; uint8 bStartWithTickEnabled : 1; uint8 bTickEvenWhenPaused : 1; };
class AActor : public UObject { public: FTickFunction PrimaryActorTick; virtual void Tick(float Dt); void SetActorTickEnabled(bool b); bool Destroy(bool bNett = false); FVector GetActorLocation() const; static UClass* StaticClass(); protected: TObjectPtr<USceneComponent> RootComponent; virtual void BeginPlay(); virtual void EndPlay(const EEndPlayReason::Type G); };
//@ Camera/CameraActor.h
#include "GameFramework/Actor.h"
class UCameraComponent; class ACameraActor : public AActor { public: UCameraComponent* GetCameraComponent() const; static UClass* StaticClass(); };
//@ GameFramework/PlayerController.h
#include "GenericPlatform/ICursor.h"
#include "GameFramework/Actor.h"
#include "InputKeyEventArgs.h"
struct FInputModeGameAndUI { FInputModeGameAndUI& SetHideCursorDuringCapture(bool b); };
class AController : public AActor { public: static UClass* StaticClass(); };
class APlayerController : public AController { public: uint32 bShowMouseCursor : 1, bEnableClickEvents : 1; TEnumAsByte<EMouseCursor::Type> CurrentMouseCursor = EMouseCursor::Default; virtual void PlayerTick(float Dt); virtual bool InputKey(const FInputKeyEventArgs& A); bool IsInputKeyDown(FKey K) const; bool GetMousePosition(float& X, float& Y) const; void SetInputMode(const FInputModeGameAndUI& M); void SetViewTarget(AActor* A); FString ConsoleCommand(const FString& K, bool bLogg = true); static UClass* StaticClass(); };
//@ GameFramework/GameModeBase.h
#include "Engine/World.h"
class APawn; class AGameModeBase : public AActor { public: TSubclassOf<APawn> DefaultPawnClass; TSubclassOf<APlayerController> PlayerControllerClass; virtual void StartPlay(); static UClass* StaticClass(); };
//@ GameFramework/GameUserSettings.h
#include "UObject/Object.h"
namespace EWindowMode { enum Type : int { Fullscreen, WindowedFullscreen, Windowed }; }
class UGameUserSettings : public UObject { public: static UGameUserSettings* GetGameUserSettings(); EWindowMode::Type GetFullscreenMode() const; void SetFullscreenMode(EWindowMode::Type M); void SetScreenResolution(FIntPoint P); void ConfirmVideoMode(); FIntPoint GetScreenResolution() const; FIntPoint GetDesktopResolution() const; void ApplyResolutionSettings(bool b); virtual void SaveSettings(); void SetVSyncEnabled(bool b); static UClass* StaticClass(); };
//@ Engine/GameViewportClient.h
#include "UObject/Object.h"
#include "UnrealClient.h"
class SWidget;
class UGameViewportClient : public UObject { public: uint32 bDisableWorldRendering : 1; virtual bool InputChar(FViewport* V, int32 K, TCHAR T); void GetViewportSize(FVector2D& Ut) const; bool GetMousePosition(FVector2D& Ut) const; void AddViewportWidgetContent(TSharedRef<SWidget> W, const int32 Lag = 0); void RemoveViewportWidgetContent(TSharedRef<SWidget> W); FViewport* Viewport; static UClass* StaticClass(); };
//@ Engine/World.h
#include "GameFramework/PlayerController.h"
class UGameViewportClient; class FAudioDevice;
class UWorld : public UObject { public: UGameViewportClient* GetGameViewport() const; APlayerController* GetFirstPlayerController() const; FAudioDevice* GetAudioDeviceRaw() const; bool IsGameWorld() const; float GetDeltaSeconds() const; double GetTimeSeconds() const; template <class T> T* SpawnActor(); template <class T> T* SpawnActor(const FVector& S, const FRotator& R); static UClass* StaticClass(); };
//@ Engine/Engine.h
#include "Engine/World.h"
struct FWorldContext { UWorld* World() const; }; class UEngine : public UObject { public: const std::vector<FWorldContext>& GetWorldContexts() const; UGameViewportClient* GameViewport; };
extern UEngine* GEngine;
//@ EngineUtils.h
#include "Engine/Engine.h"
// Det er bare én aktør her: spilleren
template <class T> class TActorIterator { T* A; public: explicit TActorIterator(const UWorld* W) : A(Cast<T>(W->GetFirstPlayerController())) {} T* operator*() const { return A; } T* operator->() const { return A; } explicit operator bool() const { return A != nullptr; } void operator++() { A = nullptr; } };
//@ Kismet/GameplayStatics.h
#include "Engine/World.h"
class UGameplayStatics : public UObject { public: static APlayerController* GetPlayerController(const UObject* Her, int32 Nr); };
//@ Kismet/KismetSystemLibrary.h
#include "Engine/World.h"
namespace EQuitPreference { enum Type : int { Quit, Background }; }
class UKismetSystemLibrary : public UObject { public: static void QuitGame(const UObject* Her, APlayerController* S, EQuitPreference::Type T, bool bUtenPlattform); };
//@ Components/AudioComponent.h
#include "Components/SceneComponent.h"
class USoundBase : public UObject { public: static UClass* StaticClass(); };
class UAudioComponent : public USceneComponent { public: uint8 bAutoDestroy : 1, bAllowSpatialization : 1, bIsUISound : 1; void SetSound(USoundBase* L); void Play(float Fra = 0.0f); void Stop(); bool IsPlaying() const; void SetVolumeMultiplier(float V); void SetPitchMultiplier(float V); static UClass* StaticClass(); };
//@ Sound/SoundWaveProcedural.h
#include "Components/AudioComponent.h"
#define INDEFINITELY_LOOPING_DURATION 10000.0f
enum ESoundGroup { SOUNDGROUP_Default, SOUNDGROUP_Effects, SOUNDGROUP_UI, SOUNDGROUP_Music, SOUNDGROUP_Voice }; enum class EVirtualizationMode : uint8 { Disabled, PlayWhenSilent, Restart };
class USoundWave : public USoundBase { public: int32 NumChannels; float Duration; ESoundGroup SoundGroup; uint8 bLooping : 1; EVirtualizationMode VirtualizationMode; uint32 Takt; double Slutt; /* når køen er tom */ void SetSampleRate(uint32 V); static UClass* StaticClass(); };
class USoundWaveProcedural : public USoundWave { public: void QueueAudio(const uint8* D, const int32 N); void ResetAudio(); int32 GetAvailableAudioByteCount(); static UClass* StaticClass(); };
//@ HighResScreenshot.h
#include "CoreMinimal.h"
struct FHighResScreenshotConfig {};
