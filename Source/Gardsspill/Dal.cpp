// Starter med -Dal=<navn>. Med -Bilde=<full sti> tas ett skjermbilde når lyset har roet seg, og så avsluttes spillet.
#include "Dal.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "UnrealClient.h"

ADalModus::ADalModus()
{
	DefaultPawnClass = nullptr;
}

void ADalModus::StartPlay()
{
	Super::StartPlay();
	GetWorld()->SpawnActor<ADal>();
}

ADal::ADal()
{
	PrimaryActorTick.bCanEverTick = true;
	Nett = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Nett"));
	Nett->bUseAsyncCooking = false;
	Nett->SetMobility(EComponentMobility::Movable);
	RootComponent = Nett;
}

UTexture2D* ADal::Tekstur(const FString& Navn)
{
	if (const TObjectPtr<UTexture2D>* T = Teksturer.Find(Navn)) return *T;
	UTexture2D* T = FImageUtils::ImportFileAsTexture2D(Mappe / Navn + TEXT(".png"));
	if (T)
	{
		T->Filter = TF_Nearest;
		T->AddressX = T->AddressY = TA_Wrap;
		T->UpdateResource();
	}
	else UE_LOG(LogTemp, Error, TEXT("DAL mangler teksturen %s"), *Navn);
	Teksturer.Add(Navn, T);
	return T;
}

bool ADal::Last(const FString& Fil)
{
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data, *Fil)) return false;
	FMemoryReader Les(Data);
	const auto Tall = [&Les] { float V = 0; Les << V; return V; };
	const auto Punkt = [&Tall] { const float X = Tall(), Y = Tall(), Z = Tall(); return FVector(X, Y, Z); };

	// Kamera: sted, mål, synsfelt. Sol: retning, farge, styrke. Himmelens styrke, tåke og eksponering
	const FVector Sted = Punkt(), Maal = Punkt();
	const float Synsfelt = Tall();
	const FVector Solretning = Punkt(), Solfarge = Punkt();
	const float Solstyrke = Tall(), Himmel = Tall(), Taake = Tall(), Eksponering = Tall(), Uskarp = Tall();

	ACameraActor* Kamera = GetWorld()->SpawnActor<ACameraActor>(Sted, (Maal - Sted).Rotation());
	UCameraComponent* K = Kamera->GetCameraComponent();
	K->SetFieldOfView(Synsfelt);
	K->bConstrainAspectRatio = false;
	FPostProcessSettings& P = K->PostProcessSettings;
	P.bOverride_AutoExposureMethod = true; P.AutoExposureMethod = AEM_Manual;
	P.bOverride_AutoExposureApplyPhysicalCameraExposure = true; P.AutoExposureApplyPhysicalCameraExposure = false;
	P.bOverride_AutoExposureBias = true; P.AutoExposureBias = Eksponering;
	P.bOverride_BloomIntensity = true; P.BloomIntensity = 0.5f;
	P.bOverride_VignetteIntensity = true; P.VignetteIntensity = 0.25f;
	P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = 0.8f;
	P.bOverride_ColorSaturation = true; P.ColorSaturation = FVector4(0.94, 0.94, 0.94, 1.0);
	P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(0.94, 0.94, 0.94, 1.0);
	P.bOverride_MotionBlurAmount = true; P.MotionBlurAmount = 0.0f;
	if (Uskarp > 0.0f)
	{
		P.bOverride_DepthOfFieldFstop = true; P.DepthOfFieldFstop = Uskarp;
		P.bOverride_DepthOfFieldFocalDistance = true; P.DepthOfFieldFocalDistance = FVector::Dist(Sted, Maal);
	}
	if (APlayerController* S = UGameplayStatics::GetPlayerController(this, 0)) S->SetViewTarget(Kamera);

	const auto Nytt = [this]<typename C>(TSubclassOf<C> Klasse)
	{
		C* Del = NewObject<C>(this, Klasse);
		Del->SetMobility(EComponentMobility::Movable);
		Del->SetupAttachment(RootComponent);
		return Del;
	};
	UDirectionalLightComponent* Sol = Nytt(TSubclassOf<UDirectionalLightComponent>(UDirectionalLightComponent::StaticClass()));
	Sol->SetRelativeRotation(Solretning.Rotation());
	Sol->Intensity = Solstyrke;
	Sol->LightColor = FLinearColor(Solfarge.X, Solfarge.Y, Solfarge.Z).ToFColor(true);
	Sol->LightSourceAngle = 1.2f;
	Sol->bAtmosphereSunLight = true;
	Sol->DynamicShadowDistanceMovableLight = 20000.0f;
	Sol->RegisterComponent();
	Nytt(TSubclassOf<USkyAtmosphereComponent>(USkyAtmosphereComponent::StaticClass()))->RegisterComponent();
	USkyLightComponent* Lys = Nytt(TSubclassOf<USkyLightComponent>(USkyLightComponent::StaticClass()));
	Lys->bRealTimeCapture = true;
	Lys->Intensity = Himmel;
	Lys->RegisterComponent();
	if (Taake > 0.0f)
	{
		UExponentialHeightFogComponent* D = Nytt(TSubclassOf<UExponentialHeightFogComponent>(UExponentialHeightFogComponent::StaticClass()));
		D->FogDensity = Taake;
		D->FogHeightFalloff = 0.12f;
		D->RegisterComponent();
	}

	int32 AntallLys = 0;
	Les << AntallLys;
	for (int32 I = 0; I < AntallLys; ++I)
	{
		const FVector Her = Punkt(), Farge = Punkt();
		const float Styrke = Tall(), Radius = Tall();
		UPointLightComponent* L = Nytt(TSubclassOf<UPointLightComponent>(UPointLightComponent::StaticClass()));
		L->SetRelativeLocation(Her);
		L->LightColor = FLinearColor(Farge.X, Farge.Y, Farge.Z).ToFColor(true);
		L->IntensityUnits = ELightUnits::Unitless;
		L->Intensity = Styrke;
		L->AttenuationRadius = Radius;
		L->CastShadows = false;
		L->RegisterComponent();
	}

	int32 Deler = 0;
	Les << Deler;
	for (int32 D = 0; D < Deler; ++D)
	{
		uint8 Lengde = 0, Slag = 0;
		int32 AntallHjorner = 0, AntallTall = 0;
		Les << Lengde;
		TArray<ANSICHAR> Navn;
		Navn.SetNumZeroed(Lengde + 1);
		Les.Serialize(Navn.GetData(), Lengde);
		Les << Slag << AntallHjorner << AntallTall;
		TArray<FVector> Punkter, Normaler;
		TArray<FVector2D> Uv;
		TArray<FProcMeshTangent> Tangenter;
		TArray<int32> Trekanter;
		Punkter.Reserve(AntallHjorner); Normaler.Reserve(AntallHjorner); Uv.Reserve(AntallHjorner); Tangenter.Reserve(AntallHjorner);
		for (int32 I = 0; I < AntallHjorner; ++I)
		{
			Punkter.Add(Punkt());
			const FVector N = Punkt().GetSafeNormal();
			Normaler.Add(N);
			const float U = Tall(), V = Tall();
			Uv.Add(FVector2D(U, V));
			Tangenter.Add(FProcMeshTangent(FVector::CrossProduct(N, FMath::Abs(N.Z) > 0.9 ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(), false));
		}
		Trekanter.SetNumUninitialized(AntallTall);
		Les.Serialize(Trekanter.GetData(), static_cast<int64>(AntallTall) * 4);
		if (Les.IsError()) return false;
		Nett->CreateMeshSection(D, Punkter, Trekanter, Normaler, Uv, TArray<FColor>(), Tangenter, false);
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Materialer[FMath::Min<int32>(Slag, Materialer.Num() - 1)], this);
		M->SetTextureParameterValue(TEXT("Bilde"), Tekstur(ANSI_TO_TCHAR(Navn.GetData())));
		Nett->SetMaterial(D, M);
	}
	return true;
}

void ADal::BeginPlay()
{
	Super::BeginPlay();
	for (const TCHAR* N : {TEXT("M_Fast"), TEXT("M_Figur"), TEXT("M_Blad"), TEXT("M_Glod"), TEXT("M_Vann")})
		Materialer.Add(LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materialer/%s.%s"), N, N)));
	Mappe = FPaths::ProjectContentDir() / TEXT("Dal");
	FString Navn = TEXT("aar3");
	FParse::Value(FCommandLine::Get(), TEXT("Dal="), Navn);
	FParse::Value(FCommandLine::Get(), TEXT("Bilde="), Bildefil);
	const bool bOk = Last(Mappe / Navn + TEXT(".dal"));
	UE_LOG(LogTemp, Display, TEXT("DAL %s: %s, %d deler"), *Navn, bOk ? TEXT("OK") : TEXT("FEIL"), Nett->GetNumSections());
}

void ADal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Tid += DeltaTime;
	if (Bildefil.IsEmpty()) return;
	if (!bTatt && Tid > 5.0f)
	{
		bTatt = true;
		FScreenshotRequest::RequestScreenshot(Bildefil, false, false);
	}
	if (Tid > 6.5f) UGameplayStatics::GetPlayerController(this, 0)->ConsoleCommand(TEXT("quit"));
}
