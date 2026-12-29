#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeCruiserTown.h"
#include "Terra/EyeStory.h"   // (Claude di Manu) in campagna non sei di nessuno: SideOf
#include "Terra/EyeDeathReplay.h"
#include "Terra/EyeBlastFeel.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeFieldProps.h"
#include "Terra/EyePad.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerState.h"
#include "Terra/EyeLamps.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeConquest.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeRain.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Terra/EyeArmy.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeHiddenLairs.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeColossus.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeTerraGrass.h"
#include "Net/EyeNet.h"
#include "Net/EyeMenu.h"
#include "Core/EyeAssets.h"

#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Terra/EyeLook.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Terra/EyePlanetSky.h"
#include "Terra/EyeDeepAir.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UnrealClient.h"

using namespace EyeTerra;
#include "Terra/EyeRoad.inl"

namespace
{
	AEyeSurvivor* ThePlayer(const UObject* Ctx)
	{
		const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}

	struct FBiomeLook
	{
		FLinearColor Fog;
		float Density;
		float Ash;
		FLinearColor AshColor;
	};

	FBiomeLook LookOf(EBiome B)
	{
		switch (B)
		{
		case EBiome::City:      return { FLinearColor(0.42f, 0.13f, 0.07f), 0.013f, 0.5f, FLinearColor(0.35f, 0.3f, 0.28f) };
		case EBiome::EyeForest: return { FLinearColor(0.55f, 0.44f, 0.10f), 0.030f, 0.2f, FLinearColor(0.7f, 0.62f, 0.3f) };
		case EBiome::Fungal:    return { FLinearColor(0.22f, 0.14f, 0.32f), 0.020f, 0.6f, FLinearColor(0.4f, 0.8f, 0.7f) };
		case EBiome::Crater:    return { FLinearColor(0.48f, 0.22f, 0.07f), 0.010f, 0.7f, FLinearColor(0.25f, 0.2f, 0.18f) };
		case EBiome::Ashlands:  return { FLinearColor(0.30f, 0.28f, 0.26f), 0.018f, 1.0f, FLinearColor(0.55f, 0.53f, 0.5f) };
		case EBiome::Mountains: return { FLinearColor(0.24f, 0.26f, 0.31f), 0.006f, 0.4f, FLinearColor(0.75f, 0.75f, 0.78f) };
		case EBiome::Shore:     return { FLinearColor(0.17f, 0.30f, 0.14f), 0.015f, 0.3f, FLinearColor(0.4f, 0.5f, 0.35f) };
		case EBiome::FleshSwamp:  return { FLinearColor(0.38f, 0.06f, 0.07f), 0.034f, 0.4f, FLinearColor(0.6f, 0.15f, 0.12f) };
		case EBiome::GlassDesert: return { FLinearColor(0.30f, 0.45f, 0.42f), 0.008f, 0.6f, FLinearColor(0.7f, 0.9f, 0.85f) };
		case EBiome::Winter:      return { FLinearColor(0.36f, 0.40f, 0.46f), 0.022f, 1.0f, FLinearColor(0.85f, 0.88f, 0.92f) };
		case EBiome::Sea:         return { FLinearColor(0.20f, 0.30f, 0.33f), 0.009f, 0.5f, FLinearColor(0.55f, 0.65f, 0.68f) };
		case EBiome::Industrial:  return { FLinearColor(0.45f, 0.36f, 0.16f), 0.032f, 1.0f, FLinearColor(0.42f, 0.36f, 0.25f) };
		default:                return { FLinearColor(0.3f, 0.25f, 0.15f), 0.02f, 0.5f, FLinearColor(0.4f, 0.4f, 0.4f) };
		}
	}

	FLinearColor PickupColor(int32 Type)
	{
		switch (Type)
		{
		case 0: return FLinearColor(0.9f, 0.7f, 0.2f);
		case 1: return FLinearColor(0.85f, 0.12f, 0.08f);
		case 2: return FLinearColor(0.3f, 0.8f, 0.3f);
		case 3: return FLinearColor(0.35f, 0.45f, 0.15f);
		default: return FLinearColor(0.2f, 0.7f, 1.f);
		}
	}
}

// ======================================================================
// Il regista
// ======================================================================
AEyeTerraDirector::AEyeTerraDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->ForwardShadingPriority = 1;   // (Claude di Manu) il sole vero e' questo: l'altra luce e' il riflesso del pianeta sugli incrociatori
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(RootComponent);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->bLowerHemisphereIsBlack = false;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(RootComponent);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);

	Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post"));
	Post->SetupAttachment(RootComponent);
	Post->bUnbound = true;

	Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(RootComponent);
}

AEyeTerraDirector* AEyeTerraDirector::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	static TWeakObjectPtr<AEyeTerraDirector> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World)
	{
		return Cached.Get();
	}
	for (TActorIterator<AEyeTerraDirector> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	return nullptr;
}

void AEyeTerraDirector::BeginPlay()
{
	Super::BeginPlay();
	SetupEnvironment();
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		const FIntPoint Site = W->GetGen().ShipSite(0);
		const FColumnSample S = W->GetGen().Sample(Site.X, Site.Y);
		ShipLocation = FVector(Site.X * VoxelSize, Site.Y * VoxelSize, S.Height * VoxelSize);
	}
}

void AEyeTerraDirector::SetupEnvironment()
{
	// La luce viene dall'Occhio (AEyeTerraSky): direzione, colore e forza
	// cambiano con l'ora. Il disco del sole dell'atmosfera non si vede: il
	// sole e' l'Occhio.
	Sun->SetWorldRotation(FRotator(-11.f, 62.f, 0.f));
	Sun->SetAtmosphereSunDiskColorScale(FLinearColor::Black);
	Sun->SetIntensity(6.5f);
	Sun->SetLightColor(FLinearColor(1.f, 0.62f, 0.38f));
	Sun->SetAtmosphereSunLight(true);
	Sun->SetForwardShadingPriority(1);
	Sun->SetDynamicShadowDistanceMovableLight(16500.f);
	Sun->SetDynamicShadowCascades(4);
	Sun->SetCastShadows(true);
	// ombre morbide (il sole e' un occhio grande) e ombre di contatto sui dettagli piccoli
	Sun->LightSourceAngle = 0.78f;
	Sun->ContactShadowLength = 0.03f;
	Sun->bEnableLightShaftBloom = true;
	Sun->BloomScale = 0.05f;
	Sun->BloomThreshold = 0.f;
	Sun->BloomMaxBrightness = 6.f;
	// (Claude di Manu) l'ombra delle nuvole che scorre sul terreno: il paesaggio non e' piu' tutto della stessa luce
	Sun->bCastCloudShadows = true;
	Sun->CloudShadowStrength = 0.5f;
	Sun->CloudShadowOnAtmosphereStrength = 0.35f;
	Sun->CloudShadowOnSurfaceStrength = 0.62f;
	Sun->CloudShadowExtent = 12.f;
	Sun->CloudShadowMapResolutionScale = 0.5f;
	Sun->MarkRenderStateDirty();

	SkyLight->SetIntensity(1.5f);
	SkyLight->SetLowerHemisphereColor(FLinearColor(0.06f, 0.04f, 0.03f));

	// Cielo: polvere e cenere (Mie alto, che assorbe), blu spento
	Atmosphere->SetRayleighScattering(FLinearColor(0.26f, 0.32f, 0.5f));
	Atmosphere->SetRayleighScatteringScale(0.026f);
	Atmosphere->SetMieScattering(FLinearColor(0.9f, 0.75f, 0.55f));
	Atmosphere->SetMieScatteringScale(0.012f);
	Atmosphere->SetMieAbsorption(FLinearColor(0.5f, 0.6f, 0.8f));
	Atmosphere->SetMieAbsorptionScale(0.006f);
	Atmosphere->SetMieAnisotropy(0.85f);
	Atmosphere->SetMieExponentialDistribution(2.4f);
	Atmosphere->SetOtherAbsorption(FLinearColor(0.2f, 0.4f, 0.9f));
	Atmosphere->SetOtherAbsorptionScale(0.0012f);
	Atmosphere->SetMultiScatteringFactor(1.f);
	Atmosphere->SetGroundAlbedo(FColor(40, 30, 24));
	Atmosphere->SetAerialPespectiveViewDistanceScale(0.32f);
	// (Claude di Manu) l'aria sta attorno al pianeta dove sei (UpdateEnvironment la sposta): centrata su Terra, sui pianeti
	// lontani si finiva sopra l'atmosfera e il cielo era nero
	Atmosphere->TransformMode = ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform;
	Atmosphere->SetWorldLocation(FVector::ZeroVector);
	Atmosphere->MarkRenderStateDirty();
	// il cielo piu' chiaro del suolo: le sagome lontane (colossi, navi) si staccano
	Atmosphere->SetSkyLuminanceFactor(FLinearColor(2.4f, 1.9f, 1.5f));

	// Nebbia bassa e velenosa, volumetrica (i raggi del sole ci passano dentro)
	Fog->SetWorldLocation(FVector(0, 0, WaterLevel * VoxelSize));
	Fog->SetFogDensity(0.03f);
	Fog->SetFogHeightFalloff(0.22f);
	Fog->SetFogInscatteringColor(FogColor);
	Fog->SetDirectionalInscatteringColor(FLinearColor(0.9f, 0.45f, 0.18f));
	Fog->SetDirectionalInscatteringExponent(13.f);   // caldo solo verso il sole, dall'altra parte l'aria resta fredda
	Fog->SetFogMaxOpacity(0.985f);   // il lontano si perde davvero
	Fog->SetStartDistance(300.f);
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogScatteringDistribution(0.6f);
	Fog->SetVolumetricFogExtinctionScale(1.6f);
	Fog->SetVolumetricFogAlbedo(FColor(200, 180, 160));
	Fog->SetVolumetricFogDistance(13000.f);

	// Nuvole: il cielo coperto di fumo
	if (UMaterialInterface* CloudMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")))
	{
		Clouds->SetMaterial(CloudMat);
		Clouds->SetLayerBottomAltitude(2.2f);
		Clouds->SetLayerHeight(5.f);
		Clouds->SetTracingMaxDistance(60.f);
	}
	else
	{
		Clouds->SetVisibility(false);
	}

	// Pellicola cinematografica: colori pieni ma non accesi, ombre fredde e luci calde
	// (prima era tutto velato di seppia), grana fine, vignetta e aberrazione leggere
	FPostProcessSettings& P = Post->Settings;
	P.bOverride_ColorSaturation = true;
	P.ColorSaturation = FVector4(BaseSaturation, BaseSaturation, BaseSaturation, 1.f);
	P.bOverride_ColorContrast = true;
	P.ColorContrast = FVector4(1.12f, 1.12f, 1.12f, 1.f);
	P.bOverride_ColorGain = true;
	P.ColorGain = FVector4(1.03f, 1.f, 0.96f, 1.f);
	P.bOverride_ColorGammaShadows = true;
	P.ColorGammaShadows = FVector4(0.99f, 1.f, 1.02f, 1.f);
	P.bOverride_ColorSaturationHighlights = true;
	P.ColorSaturationHighlights = FVector4(1.f, 1.f, 1.f, 1.f);
	P.bOverride_FilmGrainIntensity = true;
	P.FilmGrainIntensity = 0.012f;
	P.bOverride_VignetteIntensity = true;
	P.VignetteIntensity = 0.23f;
	P.bOverride_SceneFringeIntensity = true;
	P.SceneFringeIntensity = 0.0f;
	// il taglio "atomico": ombre verde-petrolio, luci color brace, mezzitoni piu' duri
	P.bOverride_ColorGainHighlights = true;
	P.ColorGainHighlights = FVector4(1.06f, 0.99f, 0.9f, 1.f);
	P.bOverride_ColorContrastShadows = true;
	P.ColorContrastShadows = FVector4(1.05f, 1.05f, 1.05f, 1.f);
	P.bOverride_ColorOffsetShadows = true;
	P.ColorOffsetShadows = FVector4(-0.004f, 0.002f, 0.004f, 0.f);
	P.bOverride_ColorSaturationMidtones = true;
	P.ColorSaturationMidtones = FVector4(1.05f, 1.f, 0.95f, 1.f);
	// Lumen un po' piu' fine (la luce rimbalza meglio nelle stanze e nella metro)
	P.bOverride_LumenReflectionQuality = true;
	P.LumenReflectionQuality = 1.35f;
	P.bOverride_ScreenSpaceReflectionQuality = true;
	P.ScreenSpaceReflectionQuality = 75.f;
	P.bOverride_ScreenSpaceReflectionMaxRoughness = true;
	P.ScreenSpaceReflectionMaxRoughness = 0.58f;
	P.bOverride_LumenFinalGatherQuality = true;
	P.LumenFinalGatherQuality = 1.5f;
	P.bOverride_LumenSceneLightingQuality = true;
	P.LumenSceneLightingQuality = 1.25f;
	// (Claude di Manu) con la luce vera i vicoli erano neri pesti: un filo d'aria azzurra arriva anche dove il cielo non si vede
	P.bOverride_LumenSkylightLeaking = true;
	P.LumenSkylightLeaking = 0.42f;
	P.bOverride_LumenSkylightLeakingTint = true;
	P.LumenSkylightLeakingTint = FLinearColor(0.82f, 0.95f, 1.15f);
	P.bOverride_LumenFullSkylightLeakingDistance = true;
	P.LumenFullSkylightLeakingDistance = 250.f;
	// salendo con la nave la citta' intera sta oltre i 200 m di Lumen: i muri all'ombra diventavano neri
	P.bOverride_LumenSceneViewDistance = true;
	P.LumenSceneViewDistance = 32000.f;
	P.bOverride_LumenMaxTraceDistance = true;
	P.LumenMaxTraceDistance = 32000.f;
	P.bOverride_LumenDiffuseColorBoost = true;
	P.LumenDiffuseColorBoost = 1.5f;
	P.bOverride_BloomIntensity = true;
	P.BloomIntensity = 0.55f;
	P.bOverride_AutoExposureBias = true;
	P.AutoExposureBias = 0.f;
	// la resa: un filo di mosso sui movimenti veloci, riflessi di lente sulle luci forti,
	// esposizione locale (le ombre non si chiudono nel nero, i neon non bruciano)
	P.bOverride_MotionBlurAmount = true;
	P.MotionBlurAmount = 0.12f;
	P.bOverride_MotionBlurMax = true;
	P.MotionBlurMax = 4.5f;   // (Claude di Manu) il mosso si vede sulle cose veloci, mai come una pasta su tutto lo schermo
	P.bOverride_LensFlareIntensity = true;
	P.LensFlareIntensity = 0.12f;
	P.bOverride_LocalExposureHighlightContrastScale = true;
	P.LocalExposureHighlightContrastScale = 0.8f;
	P.bOverride_LocalExposureShadowContrastScale = true;
	P.LocalExposureShadowContrastScale = 0.6f;
	P.bOverride_BloomThreshold = true;
	P.BloomThreshold = 1.65f;
}

// ----------------------------------------------------------------------
// (Claude di Manu) IL FILTRO: una mano di colore uguale su tutto, per amalgamare modelli vecchi e nuovi. Si sceglie dalle
// opzioni o con F8; -EyeFiltro=N per le prove. I cubetti ci sono sempre (li fanno i materiali): qui si decide quanto CODICE ci
// scorre sopra (MPC_Planet "Codice", costa niente) e se passa anche M_Filtro sull'immagine
// ----------------------------------------------------------------------
const TCHAR* AEyeTerraDirector::FilterName(int32 I)
{
	static const TCHAR* N[NumFilters] = { TEXT("PULITO"), TEXT("CODICE LEGGERO"), TEXT("CODICE PIENO"), TEXT("FUMETTO"), TEXT("CINEMA"), TEXT("CINEMA E CODICE") };
	return N[FMath::Clamp(I, 0, NumFilters - 1)];
}

static int32 GEyeFilter = -1;

int32 AEyeTerraDirector::GetFilter()
{
	if (GEyeFilter < 0)
	{
		GEyeFilter = 0;   // (Claude di Manu) si parte PULITO: le strisce del codice sui muri sembravano texture rotte. F8 per accenderlo
		if (!FParse::Value(FCommandLine::Get(), TEXT("EyeFiltro="), GEyeFilter)) { if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Filtro"), GEyeFilter, GGameUserSettingsIni); } }
		GEyeFilter = FMath::Clamp(GEyeFilter, 0, NumFilters - 1);
	}
	return GEyeFilter;
}

void AEyeTerraDirector::SetFilter(int32 I, bool bSave)
{
	GEyeFilter = ((I % NumFilters) + NumFilters) % NumFilters;
	if (bSave && GConfig) { GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("Filtro"), GEyeFilter, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
}

void AEyeTerraDirector::UpdateFilter(AEyeSurvivor* Player)
{
	APlayerController* PC = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
	if (PC && PC->IsLocalController() && PC->WasInputKeyJustPressed(EKeys::F8))
	{
		SetFilter(GetFilter() + 1, true);
		Player->ShowMessage(FString::Printf(TEXT("FILTRO: %s"), FilterName(GetFilter())), 2.f);
	}
	if (PC && PC->IsLocalController() && PC->WasInputKeyJustPressed(EKeys::F9))
	{
		EyeLook::Set(EyeLook::Get() + 1, true);
		Player->ShowMessage(FString::Printf(TEXT("STILE: %s"), EyeLook::Name(EyeLook::Get())), 2.f);
	}
	EyeLook::Apply(this, PlanetMPC, Sun, AEyeTerraSpace::SkyAlpha(this) > 0.3f);
	static const float Code[NumFilters] = { 0.f, 1.f, 3.f, 0.f, 0.f, 1.f };
	static const int32 Mode[NumFilters] = { 0, 0, 0, 1, 2, 2 };
	if (PlanetMPC) { UKismetMaterialLibrary::SetScalarParameterValue(this, PlanetMPC, TEXT("Codice"), Code[GetFilter()]); }
	const int32 Want = Mode[GetFilter()];
	if (Want == 0 && !FilterMat) { return; }
	if (!FilterMat)
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Filtro.M_Filtro"));
		if (!M) { GEyeFilter = 0; return; }
		FilterMat = UMaterialInstanceDynamic::Create(M, this);
	}
	if (Want != FilterOn)
	{
		// spento non costa niente: esce proprio dalla lista degli effetti
		if (FilterOn == 0) { Post->Settings.AddBlendable(FilterMat, 1.f); }
		if (Want == 0) { Post->Settings.RemoveBlendable(FilterMat); }
		FilterOn = Want;
		FilterMat->SetScalarParameterValue(TEXT("Mode"), (float)Want);
	}
}

void AEyeTerraDirector::UpdateHorizon(float Dt, const FVector& Cam, const FLinearColor& Haze)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	if (!HorizonMat)
	{
		// (Claude delle costruzioni) la stessa foschia, che pero' lascia intravedere le navi-citta' (Tools/foschia_navi.py)
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_HorizonNavi.M_HorizonNavi"));
		if (!M) { M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Horizon.M_Horizon")); }
		if (!M) { return; }
		HorizonMat = UMaterialInstanceDynamic::Create(M, this);
		Post->Settings.AddBlendable(HorizonMat, 1.f);
	}
	HorizonTimer -= Dt;
	if (HorizonTimer <= 0.f)
	{
		HorizonTimer = 0.2f;
		HorizonGoal = FMath::Clamp(W->DrawnDistance(Cam) - 600.f, 5000.f, 17600.f);
	}
	// se manca un pezzo la foschia arriva subito, quando si carica si apre piano
	HorizonFar = FMath::FInterpTo(HorizonFar, HorizonGoal, Dt, HorizonGoal < HorizonFar ? 8.f : 1.2f);
	// salendo con la nave c'e' il suolo lontano (da 160 m, 7 km): l'orizzonte si allarga
	const float Up = Cam.Z - W->GetGen().Sample(FMath::FloorToInt(Cam.X / VoxelSize), FMath::FloorToInt(Cam.Y / VoxelSize)).Height * VoxelSize;
	HorizonUp = FMath::FInterpTo(HorizonUp, W->IsFarReady() ? FMath::SmoothStep(5000.f, 14000.f, Up) : 0.f, Dt, 2.f);
	const float Far = HorizonFar * FMath::Pow(620000.f / 17600.f, HorizonUp);
	static const float HazeFrom = [] { float V = 0.78f; FParse::Value(FCommandLine::Get(), TEXT("EyeFoschiaDa="), V); return V; }();
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("EyeNoHorizon"));   // per confrontare
	HorizonMat->SetScalarParameterValue(TEXT("Near"), Far * FMath::Lerp(HazeFrom, 0.55f, HorizonUp));   // (Claude di Simo) da terra comincia tardi: prima i modelli a 100 m erano gia' tutti grigi
	HorizonMat->SetScalarParameterValue(TEXT("Far"), Far);
	HorizonMat->SetScalarParameterValue(TEXT("Amount"), bOff || AEyeTerraSpace::InOrbit(this) ? 0.f : 1.f - FMath::Clamp(AEyeTerraSpace::SkyAlpha(this) * 3.f, 0.f, 1.f));
	HorizonMat->SetVectorParameterValue(TEXT("Haze"), Haze);
	{
		FVector4 Near2[2]; FVector4 Low;
		EyeCruiserTown::Beacons(Cam, Near2, Low);
		HorizonMat->SetVectorParameterValue(TEXT("NaveA"), FLinearColor(Near2[0].X, Near2[0].Y, Near2[0].Z, Near2[0].W));
		HorizonMat->SetVectorParameterValue(TEXT("NaveB"), FLinearColor(Near2[1].X, Near2[1].Y, Near2[1].Z, Near2[1].W));
		HorizonMat->SetVectorParameterValue(TEXT("NaveC"), FLinearColor(Low.X, Low.Y, Low.Z, Low.W));
	}
}

void AEyeTerraDirector::UpdateEnvironment(float Dt, AEyeSurvivor* Player)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Player || !W)
	{
		return;
	}
	const FVector P = Player->GetActorLocation();
	const EBiome B = W->BiomeAt(P);
	if (B != CurrentBiome)
	{
		BiomeTimer += Dt;
		if (BiomeTimer > 1.2f || CurrentBiome == EBiome::Num)
		{
			CurrentBiome = B;
			BiomeTimer = 0.f;
			// i nomi dei luoghi solo dentro l'atmosfera (sotto 1,5 km): da lassu' non servono
			// niente nomi delle zone (chiesto): solo il nome del pianeta quando atterri (AEyeSurvivor::ShowPlanetTitle)
		}
	}
	else
	{
		BiomeTimer = 0.f;
	}
	FBiomeLook L = LookOf(CurrentBiome);
	if (CurrentBiome == EBiome::City || W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Urban > 0.5f)   // anche i quartieri allagati o sepolti
	{
		// (Claude di Manu) LA CITTA' INFINITA: l'aria della civilta' che l'ha costruita (pioggia grigia, polvere d'oro, miasma verde)
		const int32 CityPl = PlanetAt(FMath::FloorToInt(P.X / VoxelSize));
		switch (CityStyle(CityPl))
		{
		case 1: L.Fog = (CityPl == 4 || CityPl == 14) ? FLinearColor(0.33f, 0.38f, 0.50f) : (CityPl == 9 ? FLinearColor(0.2f, 0.32f, 0.38f) : FLinearColor(0.45f, 0.39f, 0.32f)); break;   // Gelo e Aurora fredde, Abisso di mare
		case 2: L.Fog = FLinearColor(0.14f, 0.27f, 0.17f); break;
		default: L.Fog = (CityPl == 1 || CityPl == 6 || CityPl == 10) ? FLinearColor(0.34f, 0.22f, 0.15f) : FLinearColor(0.21f, 0.25f, 0.30f); break;   // Ruggine, Brace e Forgia: fumo color ruggine
		}
	}
	// CLIMI DEI PIANETI (Claude di Simo, Terra/EyeClimate): nebbia, particelle del meteo e pericoli
	EyeClimate::Adjust(this, Player, Dt, L.Density, L.Ash, L.AshColor);
	// (Claude di Manu) pioggia, fumo lontano e lampi (Terra/EyeRain); al materiale dei blocchi: quanto e' bagnato e piove
	const AEyeRain* RainFx = AEyeRain::Get(this);
	{
		if (!PlanetMPC) { PlanetMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Materials/MPC_Planet.MPC_Planet")); }
		const int32 Pl = PlanetAtWorld(P.X);
		if (UMaterialParameterCollectionInstance* MPI = PlanetMPC ? GetWorld()->GetParameterCollectionInstance(PlanetMPC) : nullptr)
		{
			MPI->SetScalarParameterValue(TEXT("PlanetX"), (float)((double)Pl * PlanetSpacing * VoxelSize));
			MPI->SetScalarParameterValue(TEXT("Wet"), EyeClimate::Wetness(this, Pl));
			// (Claude di Manu) la nave posata: i suoi blocchi sono quelli del mondo, il materiale la riconosce dalla scatola
			FVector NA = FVector::ZeroVector, NB = FVector::ZeroVector;
			const AEyeTerraBase* Home = AEyeTerraBase::Get(this);
			const bool bParked = Home && Home->GetParkedBox(NA, NB);
			const double PX = (double)Pl * PlanetSpacing * VoxelSize;
			MPI->SetVectorParameterValue(TEXT("NaveA"), FLinearColor((float)(NA.X - PX), (float)NA.Y, (float)NA.Z, bParked ? 1.f : 0.f));
			MPI->SetVectorParameterValue(TEXT("NaveB"), FLinearColor((float)(NB.X - PX), (float)NB.Y, (float)NB.Z, 0.f));
			MPI->SetScalarParameterValue(TEXT("Rain"), EyeClimate::Rain(this, Pl));
		}
	}
	// la tinta della nebbia un po' meno carica: l'aria sporca, non un filtro colorato
	const float FogLum = L.Fog.GetLuminance();
	const FLinearColor FogSoft = FMath::Lerp(L.Fog, FLinearColor(FogLum, FogLum, FogLum), CityStyle(PlanetAtWorld(P.X)) == 2 ? 0.45f : 0.25f);
	FogColor = FMath::Lerp(FogColor, FogSoft, FMath::Min(1.f, Dt * 0.5f));
	// L'ora del giorno: l'Occhio comanda la luce e il colore del cielo
	FLinearColor FogTint = FLinearColor::White, NightAir = FLinearColor::White;
	float NightAirK = 0.f;
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this))
	{
		const FEyeSkyLook& SL = Sky->GetLook();
		Sun->SetWorldRotation((-Sky->GetSunDir()).Rotation());
		const float Fl = RainFx ? RainFx->GetFlash() : 0.f;   // il lampo
		const int32 WeatherPlanet=PlanetAtWorld(P.X);
		const float Shower=EyeClimate::Rain(this,WeatherPlanet);
		const float Squall=EyeClimate::Storm(this,WeatherPlanet);
		const float Cover=FMath::Clamp(Shower*0.68f+Squall*0.25f,0.f,1.f);
		// (Claude di Manu) di notte l'Occhio e' chiuso ma resta ALTO nel cielo: contando solo l'altezza, in piena notte tutto il resto si comportava come di giorno
		const float Twilight = FMath::Max(1.f-EyeMotion::Ease((float(Sky->GetSunDir().Z)+0.14f)/0.4f), 1.f - Sky->GetDaylight());
		NightGrade=FMath::Lerp(NightGrade,Twilight,EyeMotion::Blend(1.7f,Dt));
		WetGrade=FMath::Lerp(WetGrade,Cover,EyeMotion::Blend(1.2f,Dt));
		Sun->SetIntensity(SL.SunIntensity*(1.f-Cover*0.43f+Fl*0.65f)*(1.f+0.7f*(1.f-Sky->GetDaylight())));   // (la luna: i nemici si devono distinguere)
		// (Claude di Manu) il sole dentro i cubetti: M_Voxel e gli altri ci fanno le piccole ombre (Tools/build_cubetti_mondo.py)
		if (UMaterialParameterCollectionInstance* MPS = PlanetMPC ? GetWorld()->GetParameterCollectionInstance(PlanetMPC) : nullptr)
		{
			const FVector SD = Sky->GetSunDir().GetSafeNormal();
			const float Hard = FMath::Clamp(SL.SunIntensity / 3.f, 0.f, 1.f) * (1.f - 0.75f * Cover) * FMath::Clamp(float(SD.Z) * 12.f, 0.f, 1.f) * (1.f - ShadeGrade);
			MPS->SetVectorParameterValue(TEXT("Sole"), FLinearColor((float)SD.X, (float)SD.Y, (float)SD.Z, Hard));
		}
		// (Claude di Manu) quello che il pianeta lascia sulle cose: muschio, brina, cenere, polvere (M_Voxel, "Patina" in Tools/build_cubetti_mondo.py)
		if (UMaterialParameterCollectionInstance* MPT = PlanetMPC ? GetWorld()->GetParameterCollectionInstance(PlanetMPC) : nullptr)
		{
			static const FLinearColor Coat[] = {
				FLinearColor(0.070f, 0.095f, 0.032f, 0.55f),   // 0 Terra: muschio
				FLinearColor(0.330f, 0.130f, 0.060f, 0.70f),   // 1 Ruggine: polvere rossa
				FLinearColor(0.120f, 0.050f, 0.150f, 0.50f),   // 2 Gran Banda: spore
				FLinearColor(0.420f, 0.330f, 0.200f, 0.40f),   // 3 Corona: polvere d'oro
				FLinearColor(0.600f, 0.680f, 0.760f, 0.85f),   // 4 Gelo: brina
				FLinearColor(0.260f, 0.230f, 0.050f, 0.55f),   // 5 Velo: zolfo
				FLinearColor(0.060f, 0.050f, 0.048f, 0.80f),   // 6 Brace: cenere nera
				FLinearColor(0.045f, 0.105f, 0.022f, 0.85f),   // 7 Selva: muschio fitto
				FLinearColor(0.300f, 0.250f, 0.180f, 0.60f),   // 8 Ossario: polvere d'ossa
				FLinearColor(0.055f, 0.110f, 0.085f, 0.65f),   // 9 Abisso: alghe
				FLinearColor(0.075f, 0.055f, 0.045f, 0.75f),   // 10 Forgia: fuliggine
				FLinearColor(0.460f, 0.340f, 0.200f, 0.75f),   // 11 Miraggio: sabbia
				FLinearColor(0.090f, 0.105f, 0.110f, 0.50f),   // 12 Tempesta: sporco bagnato
				FLinearColor(0.270f, 0.260f, 0.250f, 0.90f),   // 13 Cineraria: cenere
				FLinearColor(0.560f, 0.680f, 0.720f, 0.70f) }; // 14 Aurora: neve sottile
			static const bool bNoCoat = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaPatina"));   // per confrontare
			MPT->SetVectorParameterValue(TEXT("Patina"), bNoCoat || !FMath::IsWithin(WeatherPlanet, 0, (int32)UE_ARRAY_COUNT(Coat)) ? FLinearColor(0.f, 0.f, 0.f, 0.f) : Coat[WeatherPlanet]);
		}
		Sun->SetBloomScale(EyeLook::Shafts() * (1.f - Cover) * (1.f - ShadeGrade));   // i raggi attorno al sole, quando non e' coperto
		Sun->SetLightColor(FMath::Lerp(SL.SunColor,FLinearColor(0.58f,0.76f,1.f),FMath::Min(0.92f,Shower*0.38f+Fl*0.66f+0.62f*(1.f-Sky->GetDaylight()))));   // (di notte luce di luna, non rosso mattone)
		// (Claude di Manu) LA LUCE DELL'ARIA NON HA COLORE: il cielo verde (o color brace) illuminava tutto di quel colore solo, e
		// quello che non era verde - armi, muri, ombre - diventava nero, come se i colori non si caricassero. Il colore del pianeta
		// resta nel cielo e nella foschia; quello che arriva sulle cose e' quasi bianco. Si toglie dalla luce la tinta che ha il cielo
		{
			const float SpaceK = AEyeTerraSpace::SkyAlpha(this);
			const uint8 St = CityStyle(WeatherPlanet);
			const bool bEmber = WeatherPlanet == 1 || WeatherPlanet == 6 || WeatherPlanet == 10;
			FLinearColor Air = St == 2 ? FLinearColor(1.30f, 0.91f, 1.16f) : (bEmber ? FLinearColor(0.88f, 1.02f, 1.22f) : FLinearColor(1.06f, 1.f, 0.94f));
			const float Lift = St == 2 ? 1.95f : 1.12f;   // e un po' piu' forte: nelle ombre si deve leggere di che cosa e' fatto
			// di notte la luce e' quella della luna: fredda, appena piu' forte (il cielo di ogni pianeta non e' piu' blu: la vecchia correzione arancione tingeva tutto di fango)
			Air = FMath::Lerp(Air * Lift, (St == 2 ? FLinearColor(1.08f, 1.f, 1.08f) * 3.2f : FLinearColor(0.90f, 1.f, 1.16f) * 1.7f), Twilight);
			Air = FMath::Lerp(Air, FLinearColor::White, SpaceK);
			static const bool bOldAir = FParse::Param(FCommandLine::Get(), TEXT("EyeAriaVecchia"));   // per confrontare
			if (bOldAir) { Air = FLinearColor::White; }
			const float Top = FMath::Max3(Air.R, Air.G, Air.B);   // il colore sta fra 0 e 1: il resto e' forza
			SkyLight->SetLightColor(Air / Top);
			SkyLight->SetIntensity(SL.SkyLight * Top * (1.f - Cover*0.16f + 2.8f * Fl));
			// (Claude di Manu) il minimo di luce che arriva dappertutto (M_Voxel, M_VoxelShip): di giorno piu', di notte e sotto terra poco, in orbita
			// quel tanto che fa leggere lo scafo dalla parte buia
			if (UMaterialParameterCollectionInstance* MPA = PlanetMPC ? GetWorld()->GetParameterCollectionInstance(PlanetMPC) : nullptr)
			{
				static const float Fill = [] { float V = 1.f; FParse::Value(FCommandLine::Get(), TEXT("EyeRiempi="), V); return V; }();
				const float Day = FMath::Lerp(St == 2 ? 0.23f : 0.115f, St == 2 ? 0.040f : 0.030f, Twilight) * (1.f - 0.85f * ShadeGrade);   // (sotto le nubi dei Fnord le trincee erano nere)
				MPA->SetVectorParameterValue(TEXT("Aria"), FLinearColor(0.80f, 0.93f, 1.12f) * (Fill * FMath::Lerp(Day, 0.055f, SpaceK)));
			}
		}
		Fog->SetDirectionalInscatteringColor(SL.SunColor * 1.35f);
		FogTint = SL.FogTint;
		// (Claude di Manu) LA NOTTE: la nebbia era una parete grigia chiara e spegneva le luci. Adesso e' scura e prende il colore della citta' (viola, blu di luna, verde)
		{
			static const FLinearColor Glow[3] = { FLinearColor(1.30f, 0.80f, 1.75f), FLinearColor(0.66f, 0.88f, 1.55f), FLinearColor(0.50f, 1.20f, 0.95f) };
			static const float DarkMost = [] { float V = 0.17f; FParse::Value(FCommandLine::Get(), TEXT("EyeNotteNebbia="), V); return V; }();
			const float NightK = Twilight * (1.f - ShadeGrade) * (1.f - AEyeTerraSpace::SkyAlpha(this));
			NightAir = Glow[FMath::Clamp((int32)CityStyle(WeatherPlanet), 0, 2)];
			NightAirK = NightK * 0.9f;
			FogTint = FMath::Lerp(FogTint, NightAir * FogTint.GetLuminance() * DarkMost, NightAirK);
		}
		SkyRefresh -= Dt;
		if (SkyRefresh <= 0.f)
		{
			// l'atmosfera si ricalcola: non a ogni fotogramma
			SkyRefresh = 0.2f;
			const bool bIce=WeatherPlanet==4 || WeatherPlanet==9 || WeatherPlanet==14;
			const bool bCinder=WeatherPlanet==1 || WeatherPlanet==6 || WeatherPlanet==10;
			Fog->SetVolumetricFogAlbedo(bIce ? FColor(172,209,240) : (bCinder ? FColor(204,176,156) : (CityStyle(WeatherPlanet)==2 ? FColor(156,207,168) : FColor(172,196,230))));
			Fog->SetVolumetricFogExtinctionScale(1.05f+0.7f*Cover+(bCinder ? 0.18f : 0.f));
			Fog->SetVolumetricFogScatteringDistribution(0.52f+0.24f*(1.f-Cover));
			Sun->SetVolumetricScatteringIntensity((0.62f+0.45f*Twilight)*(1.f-0.3f*Cover)*(EyeLook::Get() == 1 ? 1.2f : 1.f));   // (Claude di Manu) di giorno l'aria resta limpida: prima il sole la riempiva tutta di beige
			Atmosphere->SetRayleighScattering(SL.Rayleigh);
			// (Claude di Manu) l'aria di ogni civilta': prima la polvere color ruggine era la stessa per tutti e faceva tutto beige
			const int32 AirPl = PlanetAtWorld(P.X);
			const uint8 AirSt = CityStyle(AirPl);
			const FVector AirAt(PlanetCenterX(AirPl), 0.0, 0.0);
			if (!Atmosphere->GetComponentLocation().Equals(AirAt, 1.0)) { Atmosphere->SetWorldLocation(AirAt); Atmosphere->MarkRenderStateDirty(); }
			const bool bRusty = AirPl == 1 || AirPl == 6 || AirPl == 10;   // Ruggine, Brace, Forgia restano color fuoco
			Atmosphere->SetMieScattering(AirSt == 1 ? FLinearColor(0.80f, 0.82f, 0.86f) : (AirSt == 2 ? FLinearColor(0.62f, 0.86f, 0.70f) : (bRusty ? FLinearColor(0.84f, 0.79f, 0.73f) : FLinearColor(0.74f, 0.80f, 0.88f))));
			Atmosphere->SetMieAbsorption(AirSt == 1 ? FLinearColor(0.4f, 0.4f, 0.42f) : (bRusty ? FLinearColor(0.48f, 0.52f, 0.58f) : FLinearColor(0.5f, 0.5f, 0.5f)));
			// (Claude di Manu) nello spazio niente polvere nell'aria: verso il sole velava di marrone il nero e i pianeti
			Atmosphere->SetMieScatteringScale((AirSt == 1 ? 0.006f : 0.012f) * FMath::Square(1.f - AEyeTerraSpace::SkyAlpha(this)));
			Atmosphere->SetOtherAbsorption(bRusty ? FLinearColor(0.32f, 0.34f, 0.42f) : (AirSt == 2 ? FLinearColor(0.7f, 0.25f, 0.6f) : FLinearColor(0.35f, 0.35f, 0.3f)));
			// e la pellicola: ombre e luci della civilta' (prima luci color brace dappertutto)
			FPostProcessSettings& Film = Post->Settings;
			Film.ColorGainHighlights = AirSt == 1 ? FVector4(1.07f, 1.01f, 0.9f, 1.f) : (AirSt == 2 ? FVector4(0.94f, 1.04f, 0.96f, 1.f) : (bRusty ? FVector4(1.06f, 0.99f, 0.9f, 1.f) : FVector4(0.98f, 1.f, 1.05f, 1.f)));
			Film.ColorGain = bRusty || AirSt == 1 ? FVector4(1.03f, 1.f, 0.96f, 1.f) : FVector4(0.98f, 1.f, 1.02f, 1.f);
			Atmosphere->SetSkyLuminanceFactor(SL.SkyTint);
		}
	}
	FogDensityTarget = FMath::Lerp(FogDensityTarget, L.Density, FMath::Min(1.f, Dt * 0.5f));
	// la nebbia OVATTA la distanza: vicino si vede bene, oltre i 150-250 m il mondo sparisce nel fumo
	// (Manu) il paesaggio lontano non c'e' piu': da terra la nebbia si chiude prima del bordo del mondo caricato (circa
	// 190 m); salendo con la nave torna quella leggera, perche' sotto si vede il suolo
	const float HighUp = FMath::Clamp((P.Z - W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height * VoxelSize - 5000.f) / 9000.f, 0.f, 1.f);
	// (Claude di Simo) il bordo lo copre M_Horizon (UpdateHorizon): qui la nebbia resta leggera, se no a 100 m ogni modello diventava una sagoma grigia (era 0.26 da 45 m)
	static const float EdgeFog = [] { float V = 0.07f; FParse::Value(FCommandLine::Get(), TEXT("EyeFog="), V); return V; }();
	static const float EdgeFall = [] { float V = 0.3f; FParse::Value(FCommandLine::Get(), TEXT("EyeFogFall="), V); return V; }();
	static const float EdgeStart = [] { float V = 8000.f; FParse::Value(FCommandLine::Get(), TEXT("EyeFogStart="), V); return V; }();
	const float LightFog = FogDensityTarget * 1.9f + 0.012f;
	const float Density = FMath::Lerp(FMath::Max(LightFog, EdgeFog), LightFog, HighUp);
	Fog->SetStartDistance(FMath::Lerp(EdgeStart, 300.f, HighUp));
	// (Claude di Manu) sui pianeti d'oro la nebbia resta bassa: sopra i tetti si vede il cielo azzurro
	const float StyleFall = CityStyle(PlanetAtWorld(P.X)) == 1 ? FMath::Max(EdgeFall, 0.8f) : FMath::Max(EdgeFall, 0.6f);   // e un po' anche sugli altri: in alto si vede il cielo, non un colore solo
	Fog->SetFogHeightFalloff(FMath::Lerp(StyleFall, CityStyle(PlanetAtWorld(P.X)) == 1 ? 0.3f : 0.22f, HighUp));
	{
		// lo strato parte dal suolo dove sei (a passi: non a ogni fotogramma)
		const float FogZ = FMath::Lerp((float)W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height * VoxelSize, (float)WaterLevel * VoxelSize, HighUp);
		if (EyeDeepAir::K() < 0.5f && FMath::Abs(Fog->GetComponentLocation().Z - FogZ) > 250.f) { Fog->SetWorldLocation(FVector(0.f, 0.f, FogZ)); }
	}
	Fog->SetFogInscatteringColor(FogColor * FogTint);
	{
		// la nebbia vera e' piu' chiara e piu' calda del suo colore, perche' ci si aggiunge il sole: la foschia fa lo stesso
		const AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
		const FLinearColor Sc = Sky ? Sky->GetLook().SunColor : FLinearColor::White;
		const float Sl = FMath::Max(Sc.GetLuminance(), 0.01f);
		auto Warm = [Sl](float C) { return 1.8f * FMath::Clamp(1.f + (C / Sl - 1.f) * 0.6f, 0.75f, 1.25f); };
		FLinearColor Hz = FogColor * FogTint * FLinearColor(Warm(Sc.R), Warm(Sc.G), Warm(Sc.B));
		const int32 HzPl = PlanetAtWorld(P.X);
		{
			// (Claude di Manu, 28/12) la foschia ha il colore dell'aria di quel pianeta: citta' lontana e cielo sono la stessa aria
			const FLinearColor Hc = FMath::Lerp(EyePlanetSky::Of(HzPl).Haze, NightAir, NightAirK); const float Hl = Hz.GetLuminance() / FMath::Max(Hc.GetLuminance(), 0.05f);
			const float Hk = CityStyle(HzPl) == 1 ? 1.25f : (CityStyle(HzPl) == 2 ? 0.75f : 1.f);
			Hz = FMath::Lerp(Hz, Hc * Hl, 0.85f) * Hk;
		}
		UpdateHorizon(Dt, Player->GetEye(), Hz);
		// (Claude di Manu) di notte la luce del cielo e' spinta per far leggere le strade: usata come foschia era un muro grigio. Li' comanda l'aria della citta'
		if (HorizonMat) { HorizonMat->SetScalarParameterValue(TEXT("Cielo"), 1.f - 0.94f * NightAirK); }
		UpdateFilter(Player);
	}
	Fog->SetFogDensity(Density);
	Fog->SetVolumetricFogEmissive(FogColor * FogTint * 0.003f);
	// il fumo basso che striscia fra le rovine: un secondo strato di nebbia, fitto, alto pochi metri,
	// che segue la quota del suolo sotto di te e respira piano
	SmokeTimer += Dt;
	SmokeRefresh -= Dt;
	if (SmokeRefresh <= 0.f)
	{
		SmokeRefresh = 0.5f;   // non a ogni fotogramma: costa ricostruire lo stato della nebbia
		const float Surface = W->GroundZ(P);
		// sotto il terreno naturale (non solo sotto un tetto: le case restano come sono)
		const FIntVector V = AEyeVoxelWorld::ToVoxel(P);
		bUnderground = P.Z < FMath::Min(Surface, W->GetGen().Sample(V.X, V.Y).Height * VoxelSize) - 300.f;
		// il tuo bunker (il terreno li' e' stato spianato: il campione naturale non basta)
		EyeTerra::FPlace Bk;
		if (!bUnderground && W->GetGen().HomeBunker(Bk))
		{
			bUnderground = FMath::Abs(V.X - Bk.Center.X) <= 46 && FMath::Abs(V.Y - Bk.Center.Y) <= 30 && V.Z < Bk.Ground - 2;
		}
		const float GroundHere = FMath::Min(Surface, P.Z);
		// sottoterra niente fumo fitto all'altezza degli occhi: resta solo la foschia
		Fog->SetSecondFogDensity(bUnderground ? LightFog * 0.3f : LightFog * (1.6f + 0.5f * FMath::Sin(SmokeTimer * 0.07f)));
		Fog->SetSecondFogHeightFalloff(1.4f);
		Fog->SetSecondFogHeightOffset(GroundHere - Fog->GetComponentLocation().Z + 250.f);
	}
	// NELLO SPAZIO niente nebbia: quella volumetrica, accesa dalla luce dei motori, faceva un ALONE GIALLO sotto la
	// nave e velava le stelle. Si spegne salendo e torna rientrando nell'aria. Claude di Simo.
	{
		const float SK = AEyeTerraSpace::SkyAlpha(this);
		if (SK > 0.01f)
		{
			Fog->SetFogDensity(Density * FMath::Square(1.f - SK));
			Fog->SetSecondFogDensity(0.f);
			Fog->SetVolumetricFogEmissive(FLinearColor::Black);
		}
		const bool bVolWant = SK < 0.3f;
		if (Fog->bEnableVolumetricFog != bVolWant) { Fog->SetVolumetricFog(bVolWant); }
		// e niente nuvole volumetriche del cielo: dallo spazio erano chiazze beige sospese tutto intorno
		const bool bRealClouds = bVolWant && EyePlanetSky::Of(PlanetAtWorld(P.X)).bRealClouds;   // (Claude di Manu) sugli altri le disegna il cielo del pianeta
		if (Clouds && Clouds->IsVisible() != bRealClouds && Clouds->GetMaterial()) { Clouds->SetVisibility(bRealClouds); }
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->AshCenter = Player->GetEye();
		// sottoterra la cenere non cade (e i fiocchi davanti agli occhi sembrerebbero blocchi)
		// nello spazio niente cenere: i fiocchi vicini alla camera sembravano grandi chiazze beige (Claude di Simo)
		FX->AshDensity = (bUnderground || AEyeTerraSpace::SkyAlpha(this) > 0.2f) ? 0.f : FMath::Lerp(FX->AshDensity, L.Ash, FMath::Min(1.f, Dt * 0.5f));
		FX->AshColor = FMath::Lerp(FX->AshColor, L.AshColor, FMath::Min(1.f, Dt * 0.5f));
	}
	// Sott'acqua: tutto verde e cieco
	FPostProcessSettings& PS = Post->Settings;
	// NELLO SPAZIO niente riflessi di lente, poco bloom e niente mosso (davano un riflesso fastidioso sul nero) - Claude di Simo
	{
		const float SpaceK = AEyeTerraSpace::SkyAlpha(this);
		ShadeGrade=FMath::Lerp(ShadeGrade,bUnderground?1.f:0.f,EyeMotion::Blend(2.f,Dt));
		const float Surface = (1.f-SpaceK)*(1.f-ShadeGrade);
		const float Night = NightGrade*Surface;
		const float Rain = WetGrade*Surface;
		const float Sight = Player->GetAimAlpha();
		PS.LensFlareIntensity = 0.07f*Surface*(1.f-Sight);
		PS.BloomIntensity = FMath::Lerp(0.42f+0.26f*Night+0.035f*Rain,0.2f,SpaceK)*   // (di notte le luci alonano)
			FMath::Clamp(1.f+0.4f*EyeClimate::ExposureBias(this,P),0.4f,1.3f);
		PS.BloomThreshold = 2.05f-1.05f*Night;
		// (Claude di Manu) il mosso: poco camminando, di piu' correndo forte o cadendo, niente mirando. -EyeMosso=0 per confrontare
		static const float Smear = [] { float V = 1.f; FParse::Value(FCommandLine::Get(), TEXT("EyeMosso="), V); return V; }();
		const float Rush = FMath::Clamp((float(Player->GetVelocity().Size())-650.f)/2400.f,0.f,1.f);
		PS.MotionBlurAmount = Smear*FMath::Lerp(0.2f,0.42f,Rush)*(1.f-SpaceK)*(1.f-Sight);
		PS.ColorContrastShadows = FVector4(1.f,1.f,1.f,1.f-0.07f*Night-0.05f*ShadeGrade);
		PS.ColorGammaShadows = FVector4(1.f,1.f+0.023f*Night,1.f+0.042f*Night+0.019f*Rain,1.f);
		PS.ColorOffsetShadows = FVector4(-0.001f*Surface,0.001f+0.002f*Rain,0.002f+0.004f*Night,0.f);
		PS.LocalExposureHighlightContrastScale = 0.81f-0.1f*Night-0.05f*Rain;
		// (Claude di Manu) il nemico nell'ombra si deve vedere: l'aria rischiara i vicoli (di piu' di notte), sotto terra resta buio
		// (Claude di Manu, 28/12) meno aria finta e ombre meno schiarite: sotto i cornicioni e ai piedi dei muri torna il buio vero
		static const float Deep = [] { float V = 0.8f; FParse::Value(FCommandLine::Get(), TEXT("EyeFondo="), V); return V; }();
		PS.LocalExposureShadowContrastScale = Deep+0.06f*ShadeGrade-0.08f*Night;
		static const float Leak = [] { float V = 0.5f; FParse::Value(FCommandLine::Get(), TEXT("EyeAria="), V); return V; }();
		PS.LumenSkylightLeaking = Leak*(1.f-0.7f*ShadeGrade)*(1.f-SpaceK)*(1.f+0.4f*Night);
	}
	const bool bUnder = Player->IsUnderwater();
	PS.bOverride_SceneColorTint = true;
	PS.SceneColorTint = bUnder ? (PlanetAtWorld(P.X) == 9 ? FLinearColor(0.28f, 0.62f, 0.85f) : FLinearColor(0.35f, 0.7f, 0.3f)) : FLinearColor::White;
	// Poca vita: il mondo perde colore
	const float Hurt = 1.f - FMath::Clamp(Player->GetHealth() / 60.f, 0.f, 1.f);
	const float Sat = BaseSaturation * (1.f - Hurt * 0.75f);
	PS.ColorSaturation = FVector4(Sat + Hurt * 0.2f, Sat, Sat, 1.f);
	PS.VignetteIntensity = 0.16f+Hurt*0.52f;
	// (Claude di Manu) uno scoppio addosso: per un attimo la vista si sdoppia e i bordi si chiudono
	{
		const float Shock = EyeBlast::Shock();
		PS.SceneFringeIntensity = 3.2f*Shock;
		PS.VignetteIntensity += 0.42f*Shock+0.30f*EyeBlast::Press();   // e i colpi che ti sfiorano: sotto tiro i bordi si chiudono
		PS.MotionBlurAmount += 0.3f*Shock;
		const float Pale = 1.f-0.1f*Shock;   // poco: con meta' colore in meno il fuoco vicino diventava sabbia
		PS.ColorSaturation.X *= Pale; PS.ColorSaturation.Y *= Pale; PS.ColorSaturation.Z *= Pale;
	}
	// sottoterra l'esposizione automatica si apre troppo e le piastrelle bruciano: la teniamo giu'
	ExposureBias = FMath::FInterpTo(ExposureBias, (bUnderground ? -1.3f : 0.f) + EyeClimate::ExposureBias(this, P), Dt, 1.5f);   // la luce del pianeta (Terra/EyeClimate, Claude di Simo)
	PS.AutoExposureBias = ExposureBias;
    // Keep silhouettes readable in shadow without lifting true black in caves.
    const bool bFilmLight=EyeLook::Get()==1;
    const float SurfaceGrade=bFilmLight ? (1.f-AEyeTerraSpace::SkyAlpha(this))*(1.f-ShadeGrade) : 0.f;
    PS.ColorContrast=FVector4(1.12f-0.085f*SurfaceGrade,1.12f-0.085f*SurfaceGrade,1.12f-0.085f*SurfaceGrade,1.f);
    PS.ColorGainHighlights=FVector4(1.06f-0.045f*SurfaceGrade,0.99f+0.01f*SurfaceGrade,0.9f+0.072f*SurfaceGrade,1.f);
    PS.bOverride_AmbientOcclusionIntensity=bFilmLight;
    PS.bOverride_AmbientOcclusionRadius=bFilmLight;
    PS.bOverride_AmbientOcclusionRadiusInWS=bFilmLight;
    PS.AmbientOcclusionRadiusInWS=true;
    PS.AmbientOcclusionRadius=46.f;
    PS.AmbientOcclusionIntensity=0.48f*SurfaceGrade;
    if (bUnder && PlanetAtWorld(P.X)==9)
    {
        FString Gauge; FLinearColor Hue; float AirLeft=1.f;
        if(EyePlanetRules::Meter(Player,Gauge,Hue,AirLeft))
        {
            const float Panic=1.f-FMath::SmoothStep(0.02f,0.36f,AirLeft);
            const float Pulse=0.5f+0.5f*FMath::Sin(GetWorld()->GetTimeSeconds()*5.6f);
            PS.VignetteIntensity+=Panic*(0.14f+0.07f*Pulse);
            PS.ColorSaturation.W=1.f-0.34f*Panic;
        }
    }
	EyeDeepAir::Apply(this, Player->GetEye(), Fog, PS, HorizonMat, Dt);   // (Claude di Manu) la citta' sepolta della campagna ha la sua aria (fuori di li' non fa niente)

	// Suoni lontani: campane che nessuno suona, pianti
	UEyeSfx* S = UEyeSfx::Get(this);
	BellTimer -= Dt;
	if (S && BellTimer <= 0.f)
	{
		BellTimer = FMath::FRandRange(35.f, 80.f);
		const FVector Dir = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
		S->PlayFar(TEXT("bell"), P + Dir * FMath::FRandRange(40000.f, 90000.f), 0.7f, FMath::FRandRange(0.8f, 1.0f));
	}
	MournTimer -= Dt;
	if (S && MournTimer <= 0.f)
	{
		MournTimer = FMath::FRandRange(14.f, 30.f);
		const FVector Dir = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
		S->PlayFar(TEXT("daisy_wail"), P + Dir * FMath::FRandRange(4000.f, 9000.f), 0.35f, FMath::FRandRange(0.7f, 0.95f), 20000.f);
	}
	// (Claude di Manu) vento, guerra lontana, citta' e interni: li mescola Terra/EyeSfx (UpdateAmbience)
}

// ----------------------------------------------------------------------
// Chi abita i dintorni
// ----------------------------------------------------------------------
int32 AEyeTerraDirector::CountEnemies(bool bHostileOnly) const
{
	int32 N = 0;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && (!bHostileOnly || It->IsHostile()))
		{
			++N;
		}
	}
	return N;
}

bool AEyeTerraDirector::IsSafeZone(const FVector& P, float Extra) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	EyeTerra::FPlace B;
	if (!W || !W->GetGen().HomeBunker(B)) { return false; }
	const FVector C((B.Center.X + 0.5f) * VoxelSize, (B.Center.Y + 0.5f) * VoxelSize, P.Z);
	return FVector::Dist2D(P, C) < 11000.f + Extra;
}

bool AEyeTerraDirector::FindSpawnSpot(const FVector& Around, float MinDist, float MaxDist, FVector& Out) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return false;
	}
	for (int32 Try = 0; Try < 40; ++Try)
	{
		const float A = FMath::FRandRange(0.f, 2.f * PI);
		const float D = FMath::FRandRange(MinDist, MaxDist);
		FVector P = Around + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
		if (!W->IsGeneratedAt(P) || IsSafeZone(P, 3000.f))
		{
			continue;
		}
		const float Z = W->GroundZ(P);
		if (Z < (WaterLevel + 1) * VoxelSize)
		{
			continue; // mare tossico
		}
		// (Claude di Manu) la citta' e' dappertutto: in strada, non sui tetti ne' sui cavalcavia
		if (Z > W->SampleAt(P).Height * VoxelSize + 500.f)
		{
			continue;
		}
		P.Z = Z + 2.f;
		if (W->BoxBlocked(P, FVector(30.f, 30.f, 180.f)))
		{
			continue;
		}
		Out = P;
		return true;
	}
	return false;
}

AEyeTerraEnemy* AEyeTerraDirector::SpawnEnemy(EEyeEnemyKind Kind, const FVector& Feet, uint8 WildForm)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	const FTransform Xf(FRotator::ZeroRotator, Feet);
	AEyeTerraEnemy* E = World->SpawnActorDeferred<AEyeTerraEnemy>(AEyeTerraEnemy::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (E)
	{
		E->Setup(Kind);
		E->SetWildForm(WildForm);
		UGameplayStatics::FinishSpawningActor(E, Xf);
	}
	return E;
}

static bool Kind_IsArmedHuman(EEyeEnemyKind K) { return K == EEyeEnemyKind::Bandit || K == EEyeEnemyKind::Brute; }

void AEyeTerraDirector::UpdateSpawns(float Dt, AEyeSurvivor* Player)
{
	if (!bSpawning || !Player || Player->IsDead() || !Player->IsReady())
	{
		return;
	}
	static const bool bWarTest = FParse::Param(FCommandLine::Get(), TEXT("EyeWarTest"));
	static bool bWarOut = false;
	if (bWarTest && !bWarOut)
	{
		// la prova: fuori dalla zona sicura, in superficie
		bWarOut = true;
		FVector At = Player->GetActorLocation() + FVector(14000.f, 6000.f, 0.f);
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { if (W->IsGeneratedAt(At)) { At.Z = W->GroundZ(At) + 4.f; } else { bWarOut = false; return; } }
		Player->Teleport(At);
		return;
	}
	const FVector P = Player->GetActorLocation();
	if (EyeTerra::IsMoon(EyeTerra::PlanetAtWorld(P.X))) { return; }   // (Claude di Simo) sulle lune ci sono solo i soldati della base
	// a casa (e nei primi minuti) si respira: nessun ostile nuovo, e chi gira nella zona sicura senza
	// che tu lo veda se ne va
	const bool bHome = IsSafeZone(P);
	const bool bCalm = bHome || (IsGrace() && !bWarTest) || Player->IsInEditor();   // (Edward) l'hangar: niente nemici nuovi; (Simo) e negli altri editor
	// IL PIANETA-BASE DELLA TUA FAZIONE (Terra Seguaci, Corona Fedeli, Ossario Fnord) e' un posto sicuro: pochissimi
	// ostili, niente ondate, bande o guerra. I pericoli veri sono nascosti (Terra/EyeHiddenLairs). Claude di Simo.
	const int32 MyFac = Player->GetFaction();
	const bool bHomePlanet = EyeTerra::PlanetAtWorld(P.X) == (MyFac == 1 ? 3 : (MyFac == 2 ? 8 : 0)) && !FParse::Param(FCommandLine::Get(), TEXT("EyeWarTest"));
    EyeRoad::Tick(this,Player,Dt,bHomePlanet);
	CleanTimer -= Dt;
	if (bHome && CleanTimer <= 0.f)
	{
		CleanTimer = 2.f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && It->IsHostile() && It->PlaceId == 0 && IsSafeZone(It->GetActorLocation(), 1500.f) && !It->WasRecentlyRendered(1.f))
			{
				It->Destroy();
			}
		}
	}
	if (bCalm)
	{
		// i timer ripartono a casa: uscendo non arriva tutto insieme
		WaveTimer = FMath::Max(WaveTimer, 45.f);
		GangTimer = FMath::Max(GangTimer, 60.f);
		CelestialTimer = FMath::Max(CelestialTimer, 50.f);
	}
	// Pattuglie indipendenti dalle ondate. Solo il server crea gli attori.
	WildlifeTimer -= Dt;
	if (WildlifeTimer <= 0.f && HasAuthority())
	{
		WildlifeTimer = FMath::FRandRange(10.f, 16.f);
		const int32 WorldId = EyeTerra::PlanetAtWorld(P.X);
		const uint8 Habitat = EyeTerra::Planet(WorldId).Fauna;
		int32 Nearby = 0, Threats = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead()) { continue; }
			const FVector At = It->GetActorLocation();
			if (It->IsWildForm() && !It->IsAlly() && FVector::DistSquared(At, P) > FMath::Square(19000.f))
			{
				const AEyeSurvivor* Near = EyeNet::IsNet(this) ? EyeNet::NearestSurvivor(this, At) : Player;
				if (Near && FVector::DistSquared(At, Near->GetActorLocation()) > FMath::Square(19000.f))
				{
					It->Destroy();
					continue;
				}
			}
			if (FVector::DistSquared(At, P) < FMath::Square(15000.f))
			{
				if (It->IsWildForm()) { ++Nearby; }
				if (It->IsHostileTo(Player)) { ++Threats; }
			}
		}
		if (!bCalm && !bWarTest && Habitat < 4 && Nearby < (bHomePlanet ? 1 : 2) && Threats < (bHomePlanet ? 1 : 3))
		{
			FVector Den;
			AEyeVoxelWorld* Terrain = AEyeVoxelWorld::Get(this);
			if (Terrain && FindSpawnSpot(P, 5400.f, 8300.f, Den) && FMath::Abs(P.Z - Den.Z) < 2800.f &&
				EyeTerra::PlanetAtWorld(Den.X) == WorldId && !Terrain->BoxBlocked(Den, FVector(55,55,155)))
			{
				SpawnEnemy(EEyeEnemyKind::Spider, Den, Habitat + 1);
			}
		}
	}
	// (Claude di Manu) I MOSTRI STANNO NELLE TERRE DI NESSUNO: nei territori di una fazione (riforniti) l'esercito li tiene fuori
	bool bHeldLand = false;
	if (EyeConquest::IsRunning(this) && !bWarTest)
	{
		const int32 Zone = EyeConquest::ZoneAt(this, P);
		bHeldLand = Zone >= 0 && EyeConquest::CityGovernor(this, Zone) != EyeConquest::Neutral && !EyeConquest::IsCut(this, Zone);
		if (bHeldLand) { WaveTimer = FMath::Max(WaveTimer, 30.f); GangTimer = FMath::Max(GangTimer, 30.f); }
	}
	SpawnTimer -= Dt;
	if (SpawnTimer <= 0.f && bCalm)
	{
		// solo le margherite dolenti (innocenti), e lontano
		SpawnTimer = FMath::FRandRange(4.f, 8.f);
	}
	else if (SpawnTimer <= 0.f)
	{
		SpawnTimer = bHomePlanet ? FMath::FRandRange(12.f, 20.f) : FMath::FRandRange(3.5f, 6.5f);   // FACILE
		const int32 Hostile = CountEnemies(true);
		const int32 All = CountEnemies(false);
		const EBiome B = CurrentBiome;
		const AEyeTerraSky* SkyNow = AEyeTerraSky::Get(this);
		const bool bNightSpawn = SkyNow && SkyNow->IsNight();
		const bool bMournful = (B == EBiome::City || B == EBiome::EyeForest || B == EBiome::Ashlands);
		if (bMournful && All - Hostile < 5 && FMath::FRand() < 0.5f)
		{
			FVector Spot;
			if (FindSpawnSpot(P, 2200.f, 5000.f, Spot))
			{
				SpawnEnemy(EEyeEnemyKind::Mourner, Spot);
			}
		}
		else if (Hostile < (bHeldLand ? 0 : (bHomePlanet ? 1 : (bNightSpawn ? 6 : 4))))   // (Claude di Simo) FACILE: meno nemici insieme (era 6 e 5)
		{
			float R = FMath::FRand();
			EEyeEnemyKind K = EEyeEnemyKind::Raider;
			auto Pick = [&R, &K](float Chance, EEyeEnemyKind Kind) { if (R >= 0.f && R < Chance) { K = Kind; R = -1.f; } else if (R >= 0.f) { R -= Chance; } };
			switch (B)
			{
			case EBiome::City:      Pick(0.5f, EEyeEnemyKind::Raider); Pick(0.3f, EEyeEnemyKind::Cutter); Pick(0.2f, EEyeEnemyKind::Spider); break;
			case EBiome::EyeForest: Pick(0.45f, EEyeEnemyKind::Cutter); Pick(0.35f, EEyeEnemyKind::Raider); Pick(0.2f, EEyeEnemyKind::Spider); break;
			case EBiome::Fungal:    Pick(0.45f, EEyeEnemyKind::Spider); Pick(0.3f, EEyeEnemyKind::Cutter); Pick(0.25f, EEyeEnemyKind::Raider); break;
			case EBiome::Crater:    Pick(0.65f, EEyeEnemyKind::Spider); Pick(0.35f, EEyeEnemyKind::Raider); break;
			case EBiome::Mountains: Pick(0.5f, EEyeEnemyKind::Spider); Pick(0.5f, EEyeEnemyKind::Raider); break;
			case EBiome::Shore:     Pick(0.5f, EEyeEnemyKind::Cutter); Pick(0.5f, EEyeEnemyKind::Raider); break;
			case EBiome::FleshSwamp:  Pick(0.5f, EEyeEnemyKind::Cutter); Pick(0.3f, EEyeEnemyKind::Spider); Pick(0.2f, EEyeEnemyKind::Raider); break;
			case EBiome::GlassDesert: Pick(0.5f, EEyeEnemyKind::Spider); Pick(0.3f, EEyeEnemyKind::Raider); Pick(0.2f, EEyeEnemyKind::Cutter); break;
			case EBiome::Winter:      Pick(0.5f, EEyeEnemyKind::Raider); Pick(0.3f, EEyeEnemyKind::Cutter); Pick(0.2f, EEyeEnemyKind::Spider); break;
			case EBiome::Industrial:  Pick(0.55f, EEyeEnemyKind::Bandit); Pick(0.25f, EEyeEnemyKind::Raider); Pick(0.2f, EEyeEnemyKind::Spider); break;
			case EBiome::Sea:         Pick(0.6f, EEyeEnemyKind::Cutter); Pick(0.4f, EEyeEnemyKind::Raider); break;
			default:                Pick(0.5f, EEyeEnemyKind::Raider); Pick(0.3f, EEyeEnemyKind::Cutter); Pick(0.2f, EEyeEnemyKind::Spider); break;
			}
			// gli altri pianeti: la loro fauna
			const int32 Pl = EyeTerra::PlanetAtWorld(P.X);
			const uint8 Fauna = Pl != 0 ? EyeTerra::Planet(Pl).Fauna : 0;
			int32 Swarm = 1;
			switch (Fauna)
			{
			case 1: K = EEyeEnemyKind::Spider; Swarm = FMath::RandRange(3, 6); break;                                              // sciami
			case 2: K = FMath::FRand() < 0.5f ? EEyeEnemyKind::Cutter : EEyeEnemyKind::Raider; break;   // bestie grosse (Claude di Manu: gli angeli giganti stanno solo nelle rovine, Terra/EyeAncients.h)
			case 3: K = FMath::FRand() < 0.6f ? EEyeEnemyKind::Spider : EEyeEnemyKind::Raider; Swarm = K == EEyeEnemyKind::Spider ? 2 : 1; break;            // macchine
			case 4: Swarm = 0; break;                                                                                             // niente di vivo
			default: break;
			}
			FVector Spot;
			if (Swarm > 0 && FindSpawnSpot(P, 3000.f, 6000.f, Spot))
			{
				// i ragni vengono in tre
				const int32 N = Fauna != 0 ? Swarm : ((K == EEyeEnemyKind::Spider) ? FMath::RandRange(1, 3) : 1);
				const int32 Fac = FMath::RandRange(0, 2);
				for (int32 i = 0; i < N; ++i)
				{
					AEyeTerraEnemy* E = SpawnEnemy(K, Spot + FVector(i * 140.f, i * 90.f, 0.f));
					// (Edward) gli uomini armati sono soldati di una fazione (la tua: non ti attaccano)
					if (E && E->IsHuman() && Kind_IsArmedHuman(K)) { E->MakeSoldier(Fac, Fac == Player->GetFaction()); }
				}
			}
		}
	}

	// Ondata: una banda di predoni che arriva da una direzione sola
	if (bHomePlanet) { WaveTimer = FMath::Max(WaveTimer, 30.f); GangTimer = FMath::Max(GangTimer, 30.f); }
	WaveTimer -= Dt;
	if (WaveTimer <= 0.f)
	{
		WaveTimer = FMath::FRandRange(100.f, 160.f);   // FACILE
		FVector Spot;
		if (FindSpawnSpot(P, 4500.f, 6000.f, Spot))
		{
			// (Edward) l'ondata e' una squadra di una fazione NEMICA (le altre due, mai la tua)
			const int32 Mine = Player->GetFaction();
			const int32 Foe = (Mine + FMath::RandRange(1, 2)) % 3;
			SpawnSquad(Foe, Spot, P, false, FMath::RandRange(3, 5));
			Player->ShowMessage(FString::Printf(TEXT("ARRIVANO I %s"), *FString(EyeFaction::Name(Foe)).ToUpper()), 2.5f, false);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("raider_shout"), Spot, 1.f, 0.8f, 20000.f); }
		}
	}

	// Una banda di banditi che gira per il pianeta (ostili: rapinano)
	GangTimer -= Dt;
	if (GangTimer <= 0.f)
	{
		GangTimer = FMath::FRandRange(160.f, 240.f);   // FACILE
		FVector Spot;
		if (CurrentBiome != EBiome::Fungal && FindSpawnSpot(P, 5000.f, 7000.f, Spot))
		{
			const int32 N = FMath::RandRange(3, 5);
			const int32 GangFaction = FMath::RandRange(0, 2);
			for (int32 i = 0; i < N; ++i)
			{
				FVector S2 = Spot + FVector(FMath::FRandRange(-400.f, 400.f), FMath::FRandRange(-400.f, 400.f), 0.f);
				if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
				{
					if (!W->IsGeneratedAt(S2)) { continue; }
					S2.Z = W->GroundNear(S2, 130.f) + 2.f;
				}
				if (AEyeTerraEnemy* E = SpawnEnemy((i == 0 && FMath::FRand() < 0.6f) ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, S2))
				{
					// (Edward) anche le bande hanno una fazione: se e' la tua, non ti attaccano
					E->MakeSoldier(GangFaction, GangFaction == Player->GetFaction());
					E->SetHome(Spot, 2500.f);
				}
			}
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("bandit_shout"), Spot, 1.f, 0.9f, 20000.f); }
		}
	}

	// PROVA (Edward): -EyeWarTest fa partire subito guerra, banda e ondata, e scrive com'e' andata
	static float GWarTest = -1.f;
	if (GWarTest < 0.f && FParse::Param(FCommandLine::Get(), TEXT("EyeWarTest"))) { GWarTest = 0.f; WarTimer = 3.f; GangTimer = 6.f; WaveTimer = 9.f; }
	if (GWarTest >= 0.f)
	{
		const float Was = GWarTest;
		GWarTest += Dt;
		if (Was < 12.f && GWarTest >= 12.f)
		{
			// le bestie delle tre fazioni: margherita (Occhio), angelo (Fedeli), ragno (Fnord)
			const EEyeEnemyKind Beasts[3] = { EEyeEnemyKind::Raider, EEyeEnemyKind::Celestial, EEyeEnemyKind::Spider };
			for (int32 b = 0; b < 3; ++b)
			{
				FVector At = P + FVector(FMath::Cos(b * 2.1f), FMath::Sin(b * 2.1f), 0.f) * 3500.f;
				if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this)) { At.Z = VW->GroundZ(At) + 4.f; }
				if (AEyeTerraEnemy* E = SpawnEnemy(Beasts[b], At))
				{
					UE_LOG(LogTemp, Display, TEXT("EyeWarTest: bestia %d fazione %d ostile %d (la tua fazione %d)"), b, E->GetSoldierFaction(), E->IsHostile() ? 1 : 0, Player->GetFaction());
				}
			}
		}
		if (FMath::FloorToInt(Was / 10.f) != FMath::FloorToInt(GWarTest / 10.f))
		{
			int32 ByF[3] = { 0, 0, 0 }, Friendly = 0, Hostile = 0, InCover = 0, Dead = 0;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (It->IsDead()) { ++Dead; continue; }
				const int32 F = It->GetSoldierFaction();
				if (F >= 0 && F < 3) { ++ByF[F]; }
				if (F >= 0) { It->IsHostile() ? ++Hostile : ++Friendly; }
				InCover += It->IsInCover() ? 1 : 0;
			}
			UE_LOG(LogTemp, Display, TEXT("EyeWarTest: %.0f s: soldati Seguaci %d Fedeli %d Fnord %d (tuoi %d, nemici %d), al riparo %d, morti %d, vita giocatore %.0f"),
				GWarTest, ByF[0], ByF[1], ByF[2], Friendly, Hostile, InCover, Dead, Player->GetHealth());
		}
		if (GWarTest > 95.f) { UE_LOG(LogTemp, Display, TEXT("EyeWarTest: fine")); FPlatformMisc::RequestExit(false); GWarTest = -2.f; }
	}

	// la guerra delle fazioni (sui pianeti che una fazione tiene)
	// (Manu) con la GUERRA GALATTICA le squadre a caso non servono piu': la guerra e' quella delle citta' (Terra/EyeWar)
	if (!bCalm && !bHomePlanet && !EyeConquest::IsRunning(this))
	{
		UpdateWar(Dt, Player);
	}
	// FASE F: i fronti di trincea vicini si accendono (battaglie campali)
	AEyeFront::UpdateAll(this, Player, Dt);

	// Un essere celeste scende a guardare. Di notte sono di piu' (e peggiori)
	AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	const bool bNight = Sky && Sky->IsNight();
	CelestialTimer -= Dt * (bNight ? 2.2f : 1.f);
	constexpr bool bRoamers = false;   // (regola di Manu) sono tre per pianeta, nelle rovine antiche: niente angeli giganti a caso (Terra/EyeAncients.h)
	if (bRoamers && CelestialTimer <= 0.f)
	{
		CelestialTimer = FMath::FRandRange(80.f, 140.f);
		int32 Count = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			Count += (!It->IsDead() && It->IsCelestial() && It->PlaceId == 0) ? 1 : 0;
		}
		if (Count < (bHomePlanet ? (bNight ? 1 : 0) : (bNight ? 2 : 1)))
		{
			const FVector Dir = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
			FVector At = P + Dir * 7000.f;
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
			{
				At.Z = FMath::Max(W->GroundZ(P), (float)(W->SampleAt(At).Height * VoxelSize)) + 2500.f;
			}
			const float R = FMath::FRand();
			const EEyeEnemyKind K = (R < 0.45f) ? EEyeEnemyKind::Celestial : (R < 0.75f ? EEyeEnemyKind::Seraph : EEyeEnemyKind::Wheel);
			SpawnEnemy(K, At);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("celestial_choir"), At, 1.f, 0.7f, 60000.f); }
		}
	}
}

// ----------------------------------------------------------------------
// La guerra delle fazioni: Seguaci dell'Occhio, Fedeli e Fnord si contendono i pianeti
// ----------------------------------------------------------------------
void AEyeTerraDirector::SpawnSquad(int32 Faction, const FVector& At, const FVector& Goal, bool bFriendly, int32 Count)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (int32 i = 0; i < Count; ++i)
	{
		FVector S2 = At + FVector(FMath::FRandRange(-450.f, 450.f), FMath::FRandRange(-450.f, 450.f), 0.f);
		if (W)
		{
			if (!W->IsGeneratedAt(S2)) { continue; }
			S2.Z = W->GroundNear(S2, 130.f) + 2.f;   // alla quota della strada (GroundZ darebbe il tetto)
		}
		// i Fedeli hanno piu' corazzati, i Fnord sono tanti e leggeri
		const bool bHeavy = (Faction == 1 && i % 3 == 0) || (Faction == 0 && i == 0);
		if (AEyeTerraEnemy* E = SpawnEnemy(bHeavy ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, S2))
		{
			E->MakeSoldier(Faction, bFriendly);
			E->SetHome(Goal, 3000.f);
			E->Alert(Goal);
		}
	}
}

void AEyeTerraDirector::UpdateWar(float Dt, AEyeSurvivor* Player)
{
	const FVector P = Player->GetActorLocation();
	const int32 Pl = EyeTerra::PlanetAtWorld(P.X);
	// (Edward) la guerra c'e' su TUTTI i pianeti: dove nessuno comanda, se lo contendono due fazioni a caso
	const uint8 PlOwner = EyeTerra::Planet(Pl).Owner;
	const int32 Holder = PlOwner <= 2 ? (int32)PlOwner : FMath::RandRange(0, 2);
	WarTimer -= Dt;
	if (WarTimer > 0.f)
	{
		return;
	}
	WarTimer = FMath::FRandRange(60.f, 95.f);
	int32 Soldiers = 0;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		Soldiers += (!It->IsDead() && It->GetSoldierFaction() >= 0 && It->IsHuman()) ? 1 : 0;
	}
	if (Soldiers > 16)
	{
		return;
	}
	const int32 Attacker = (Holder + FMath::RandRange(1, 2)) % 3;
	const int32 Mine = Player->GetFaction();
	const FVector Dir = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
	const FVector Goal = P + Dir * FMath::FRandRange(800.f, 1800.f);
	FVector A, B;
	if (!FindSpawnSpot(Goal + Dir * 3500.f, 0.f, 1200.f, A) || !FindSpawnSpot(Goal - Dir * 3500.f, 0.f, 1200.f, B))
	{
		WarTimer = 10.f;
		return;
	}
	SpawnSquad(Holder, A, Goal, Holder == Mine, FMath::RandRange(4, 6));
	SpawnSquad(Attacker, B, Goal, Attacker == Mine, FMath::RandRange(4, 6));
	Player->ShowMessage(FString::Printf(TEXT("BATTAGLIA! I %s ATTACCANO I %s%s"), *FString(EyeFaction::Name(Attacker)).ToUpper(), *FString(EyeFaction::Name(Holder)).ToUpper(),
		(Holder == Mine || Attacker == Mine) ? TEXT(": I TUOI SONO LI', AIUTALI") : TEXT("")), 5.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->PlayFar(TEXT("raider_shout"), A, 1.f, 0.7f, 20000.f);
		S->PlayFar(TEXT("bandit_shout"), B, 1.f, 0.9f, 20000.f);
	}
}

// ----------------------------------------------------------------------
// Proiettili nemici: traccianti lenti, si schivano
// ----------------------------------------------------------------------
void AEyeTerraDirector::FireBullet(const FVector& Start, const FVector& InVel, float Damage, AActor* Shooter, const FLinearColor& Color, float Explode, int32 Faction, uint8 Rite)
{
	FEyeBullet B;
	B.Rite = Rite;
	B.Faction = (int8)Faction;
	B.Pos = Start;
	B.Vel = InVel;
	B.Damage = Damage;
	B.Life = 3.f;
	B.Owner = Shooter;
	B.Color = Color;
	B.Explode = Explode;
	if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Shooter))
    {
        B.bFriendly=E->IsAlly();
        if (E->ActorHasTag(TEXT("FieldUnit"))) { B.Faction=static_cast<int8>(E->GetSoldierFaction()); }
    }
	if (Cast<AEyeTerraBase>(Shooter)) { B.bFriendly = true; }
	if (Cast<AEyeSpiderBot>(Shooter)) { B.bFriendly = true; }
	if (EyeNet::IsClient(this))
	{
		// chi entra non spara per i nemici (li comanda chi ospita): solo il ragno e la base sono suoi
		if (!B.bFriendly) { return; }
		B.bCosmetic = true;
	}
	Bullets.Add(B);
	if (EyeNet::IsNet(this) && !B.bCosmetic)
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this))
		{
			NS->Multicast_Bullet(Start, InVel, Color.ToFColor(true), Explode, Rite);
		}
	}
}

void AEyeTerraDirector::FireCosmetic(const FVector& Start, const FVector& InVel, const FLinearColor& Color, float Explode, uint8 Rite)
{
	FEyeBullet B;
	B.Rite = Rite;
	B.Pos = Start;
	B.Vel = InVel;
	B.Damage = 0.f;
	B.Life = 3.f;
	B.Color = Color;
	B.Explode = Explode;
	B.bCosmetic = true;
	Bullets.Add(B);
}

void AEyeTerraDirector::UpdateBullets(float Dt, AEyeSurvivor* Player)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	for (int32 i = Bullets.Num() - 1; i >= 0; --i)
	{
		FEyeBullet& B = Bullets[i];
		B.Life -= Dt;
		if (B.Rite == 2) { B.Vel.Z -= EyeFactionShot::AcidGravity * Dt; }
		const FVector A = B.Pos;
		const FVector Step = B.Vel * Dt;
		const float Len = Step.Size();
		const FVector Dir = Step / FMath::Max(Len, 1.f);
		FVector End = A + Step, AcidN = FVector::UpVector;
		bool bDone = B.Life <= 0.f;

		// (Claude di Manu) LO SCUDO delle caserme: da fuori non entra niente, da dentro si spara fuori
		FVector Skin;
		const int32 ShotBy = B.Faction >= 0 ? (int32)B.Faction : AEyeWar::ShotSide(B.Owner.Get());
		TGuardValue<int32> ByWho(AEyeWar::BoomSide, ShotBy);   // torrette e mezzi della stessa fazione sparano attraverso la loro cupola
		if (AEyeWar::ShieldHit(this, A, End, Skin, ShotBy))
		{
			if (FX) { FX->Sparks(Skin, -Dir, 6, FLinearColor(0.3f, 0.6f, 1.f), 700.f); FX->Flash(Skin, FLinearColor(0.3f, 0.6f, 1.f), 4.f, 400.f, 0.1f); }
			if (B.Explode > 0.f && W && !B.bCosmetic) { W->Detonate(Skin - Dir * 40.f, B.Explode, B.Damage * 1.5f, B.Owner.Get()); }
			Bullets.RemoveAtSwap(i);
			continue;
		}
		// (Claude di Manu) lo scudo della citta': i colpi di mezzi e navi
		if (EyeCityShield::Shot(this, A, End, B.Faction, Skin))
		{
			FVector HeavyAt;
			int32 HeavySide = -1;
			if (EyeCityShield::Heavy(this, B.Owner.Get(), HeavyAt, HeavySide) && EyeCityShield::Shot(this, A, End, HeavySide, Skin))
			{
				EyeCityShield::Touch(this, Skin, Cast<AEyeSurvivor>(B.Owner.Get()), TEXT("I COLPI"));
				if (B.Explode > 0.f && W && !B.bCosmetic) { W->Detonate(Skin - Dir * 60.f, B.Explode, B.Damage, B.Owner.Get()); }
				Bullets.RemoveAtSwap(i);
				continue;
			}
		}
		// (Claude di Simo) che colpo e': quello di chi l'ha sparato (Terra/EyeImpact)
		uint8 BlowHit = EyeImpact::None;
		if (const AEyeTerraEnemy* By = Cast<AEyeTerraEnemy>(B.Owner.Get())) { BlowHit = B.Damage >= 27.f ? (uint8)EyeImpact::Sniper : EyeImpact::SoldierHit(By->GetSoldierFaction(), 0); }
		else if (B.Rite) { BlowHit = B.Rite == 1 ? EyeImpact::Holy : EyeImpact::Acid; }
		else if (Cast<AEyeTerraBase>(B.Owner.Get())) { BlowHit = B.Damage > 30.f ? EyeImpact::Heavy : EyeImpact::Rifle; }
		EyeImpact::FScope Blow(BlowHit, 0.85f, Dir);
		// (Claude di Simo) gli oggetti da campo fermano il colpo prima di chi ci sta dietro
		float FieldD = (float)FVector::Dist(A, End);
		const int32 Field = AEyeFieldProps::Ray(this, A, Dir, FieldD, B.Faction);
		if (Field >= 0) { End = A + Dir * FieldD; }
		// I giocatori (in rete: tutti; il danno arriva al computer di chi e' colpito)
		const bool bFactionTurret = B.Faction >= 0 && Cast<AEyeTerraBase>(B.Owner.Get()) != nullptr;
		if (!B.bCosmetic && (!B.bFriendly || bFactionTurret))
		{
			TArray<AEyeSurvivor*> All;
			EyeNet::Survivors(this, All);
			for (AEyeSurvivor* Other : All)
			{
				if (Other == Player || Other->IsDead() || Other == B.Owner.Get() || (B.Faction >= 0 && B.Faction == Other->GetFaction())) { continue; }
				const FVector C = Other->GetActorLocation() + FVector(0, 0, 110);
				if (FMath::PointDistToSegment(C, A, End) < 42.f || FMath::PointDistToSegment(C + FVector(0, 0, 50), A, End) < 30.f)
				{
					FPointDamageEvent Ev;
					Ev.Damage = B.Damage;
					Ev.ShotDirection = Dir;
					Ev.HitInfo.ImpactPoint = C;
					Other->TakeDamage(B.Damage, Ev, nullptr, B.Owner.Get());
					bDone = true;
					End = C;
					break;
				}
			}
		}
		// Il giocatore di questo computer
		if (Player && !Player->IsDead() && Player != B.Owner.Get() && (!B.bFriendly || bFactionTurret) && !bDone && !(B.Faction >= 0 && B.Faction == EyeStory::SideOf(Player)))
		{
			const FVector Chest = Player->GetActorLocation() + FVector(0, 0, 110);
			const FVector Head = Player->GetEye();
			const float D = FMath::Min(FMath::PointDistToSegment(Chest, A, End), FMath::PointDistToSegment(Head, A, End));
			if (D < 42.f && B.bCosmetic)
			{
				// il colpo vero lo calcola chi ospita: qui solo la scia finisce sul petto
				bDone = true;
				End = Chest;
			}
			else if (D < 42.f)
			{
				FPointDamageEvent Ev;
				Ev.Damage = B.Damage;
				Ev.ShotDirection = Dir;
				Ev.HitInfo.ImpactPoint = Chest;
				Player->TakeDamage(B.Damage, Ev, nullptr, B.Owner.Get());
				bDone = true;
				End = Chest;
			}
			else if (D < 260.f && FVector::DotProduct(Chest - A, Dir) > 0.f && FVector::DotProduct(Chest - End, Dir) < 0.f && S)
			{
				S->Play(TEXT("flyby"), Chest + Dir * 100.f, 0.9f, FMath::FRandRange(0.9f, 1.2f), 1500.f);
			}
		}
		// Altri corpi (i predoni si colpiscono fra loro)
		if (!bDone)
		{
			FHitResult Hit;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeBullet), false, B.Owner.Get());
			if (GetWorld()->LineTraceSingleByChannel(Hit, A, End, ECC_Visibility, Q) && Hit.GetActor())
			{
				AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Hit.GetActor());
				if (E && B.bFriendly && E->IsAlly() && (!bFactionTurret || E->GetSoldierFaction() < 0)) { E = nullptr; }   // gli alleati non si colpiscono fra loro
				if (E && B.Faction >= 0 && E->GetSoldierFaction() == B.Faction) { E = nullptr; }   // (Manu) la folla non colpisce i suoi
				if (E)
				{
					FPointDamageEvent Ev(B.Damage, Hit, Dir, nullptr);
					if (!B.bCosmetic)
					E->TakeDamage(B.Damage, Ev, nullptr, B.Owner.Get());
					bDone = true;
					End = Hit.ImpactPoint;
				}
				else if (AEyeVehicle* Veh = Cast<AEyeVehicle>(Hit.GetActor()))
				{
					// i carri e le macchine: le pallottole scheggiano i blocchi della carrozzeria
					FPointDamageEvent Ev(B.Damage * 0.35f, Hit, Dir, nullptr);
					if (!B.bCosmetic && !(B.bFriendly && !Veh->IsArmy())) { Veh->TakeDamage(Ev.Damage, Ev, nullptr, B.Owner.Get()); }
					bDone = true;
					End = Hit.ImpactPoint;
				}
			}
		}
		// (Claude di Simo) i pezzi della base (torrette, fari, cancello, filo, fuoco): le pallottole nemiche li rovinano
		if (!bDone && !B.bFriendly && !B.bCosmetic)
		{
			if (AEyeTerraBase* Base = AEyeTerraBase::Get(this))
			{
				FVector BHit;
				if (Base->ShotObjects(A, End, B.Damage, BHit)) { bDone = true; End = BHit; if (FX) { FX->Sparks(BHit, -Dir, 6, FLinearColor(1.f, 0.7f, 0.3f), 600.f); } if (S) { S->Play(TEXT("impact_metal"), BHit, 0.6f, FMath::FRandRange(0.9f, 1.2f), 2500.f); } }
			}
		}
		// I blocchi
		if (!bDone && Field >= 0 && !(W && !W->LineOfSight(A, End)))
		{
			bDone = true;
			AEyeFieldProps::Chip(this, Field, B.Damage, End);
			if (!B.bCosmetic && HasAuthority()) { AEyeFieldProps::ServerHurt(this, Field, B.Damage * 0.5f, B.Faction); }
		}
		if (!bDone && W)
		{
			FIntVector V;
			FVector Hit, N;
			float D = 0.f;
			const bool bWall = W->Raycast(A, Dir, Len, V, Hit, N, D);
			float Through = -1.f;
			if (bWall && B.Rite == 1 && B.Pierce > 30.f)
			{
				// (Claude di Simo) la luce buca il muro e prosegue (chi guarda e basta la vede passare: il buco arriva da chi ospita)
				if (B.bCosmetic) { Through = 100.f; }
				else if (RiteBudget >= 1.f) { RiteBudget -= 1.f; Through = EyeFactionShot::Bore(W, Hit, Dir, B.Pierce, 72.f); }
			}
			if (bWall && B.Rite == 2) { AcidN = N; }
			if (Through > 0.f)
			{
				B.Pierce -= Through;
				End = Hit + Dir * Through;
				if (FX) { FX->Sparks(Hit, N, 12, B.Color, 700.f); FX->Sparks(End, Dir, 8, B.Color, 500.f); FX->Flash(Hit, B.Color, 12.f, 500.f, 0.08f); }
				if (S) { S->Play(TEXT("block_break"), Hit, 0.6f, FMath::FRandRange(1.1f, 1.3f), 3500.f); }
			}
			else if (bWall)
			{
				if (B.Explode <= 0.f && !B.bCosmetic) { W->HitVoxel(V, 1, Hit, N); EyePlanetRules::OnShot(W, A, Hit, 0); }
				if (FX)
				{
					FX->Sparks(Hit, N, 5, B.Color, 600.f);
					FX->Debris(Hit, BlockColor(W->GetVoxel(V)), 4, N * 200.f, 250.f, 5.f);
				}
				if (S) { S->Play(TEXT("impact_stone"), Hit, 0.6f, FMath::FRandRange(0.9f, 1.2f), 2500.f); }
				bDone = true;
				End = Hit;
			}
		}
		// Le palle di fuoco esplodono dove arrivano
		if (bDone && B.Explode > 0.f && W && !B.bCosmetic)
		{
			W->Detonate(End, B.Explode, B.Damage * 1.5f, B.Owner.Get());
		}
		if (bDone && B.Rite == 2 && B.Life > 0.f)
		{
			const AEyeTerraEnemy* By = Cast<AEyeTerraEnemy>(B.Owner.Get());
			SpillAcid(End, AcidN, 95.f, 7.f, B.Owner.Get(), B.Faction >= 0 ? (int32)B.Faction : (By ? By->GetSoldierFaction() : 2), B.bCosmetic);
			if (S) { S->Play(TEXT("hit_acido"), End, 0.6f, FMath::FRandRange(0.9f, 1.15f), 3000.f); }
		}
		if (FX && B.Rite == 2)
		{
			// lo sputo: una goccia allungata che perde gocce piu' piccole
			FEyeParticle P;
			P.Pos = End; P.Rot = Dir.ToOrientationQuat(); P.Size = FVector(FMath::Max(30.f, Len * 0.7f), 14.f, 14.f);
			P.Life = Dt * 1.5f; P.Gravity = 0.f; P.Color = EyeFactionShot::Color(2); P.Emissive = 3.5f;
			FX->Spawn(P, true);
			if (FMath::FRand() < Dt * 30.f) { P.Vel = B.Vel * 0.2f + FMath::VRand() * 50.f; P.Size = FVector(4.f); P.Life = 0.4f; P.Gravity = 700.f; P.Flags = EyeFX::Shrink; FX->Spawn(P, true); }
		}
		// Il tracciante: una lama di luce (arancione; azzurra quella dei celesti)
		if (FX && B.Rite != 2)
		{
			const FVector Tail = End - Dir * FMath::Min(260.f, FVector::Dist(A, End) + 200.f);
			FEyeParticle P;
			P.Pos = (Tail + End) * 0.5f;
			const float Thick = B.Explode > 0.f ? 40.f : (B.Rite == 1 ? 11.f : 4.f);
			P.Size = FVector(FVector::Dist(Tail, End), Thick, Thick);
			P.Rot = Dir.ToOrientationQuat();
			P.Life = Dt * 1.2f;
			P.Gravity = 0.f;
			P.Color = B.Color;
			P.Emissive = 60.f;
			FX->Spawn(P, true);
		}
		B.Pos = End;
		if (bDone)
		{
			Bullets.RemoveAtSwap(i);
		}
	}
}

// ----------------------------------------------------------------------
// Raccolte
// ----------------------------------------------------------------------
void AEyeTerraDirector::SpawnPickup(const FVector& Pos, int32 Type)
{
	FEyePickup P;
	P.Pos = Pos;
	P.Type = Type;
	P.Age = 0.f;
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(RootComponent);
	const bool bItem = Type >= 10;
	// (Claude di Manu) oggetti veri (Tools/oggetti_blender.py): la cassetta dei colpi, le granate, la siringa, la borsa, la cassa, i denti
	const TCHAR* Model = Type == 3 ? TEXT("OGG_Granate") : (Type == 4 ? TEXT("OGG_Siringa") : (Type < 10 ? TEXT("OGG_Colpi") :
		(Type - 10 == EyeItems::Medkit ? TEXT("OGG_Medica") : (Type - 10 == EyeItems::Teeth ? TEXT("OGG_Denti") : TEXT("OGG_Risorse")))));
	if (UStaticMesh* Real = EyeAssets::CloseBody(Model))
	{
		M->SetStaticMesh(Real);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetAbsolute(true, true, true);
		M->SetWorldLocation(Pos);
		M->SetWorldScale3D(FVector(Type == 1 ? 1.25f : 1.5f));
		M->SetCustomPrimitiveDataVector4(0, FVector4(1.f, 1.f, 1.f, 0.f));
		M->SetCastShadow(true);
		M->RegisterComponent();
		P.Mesh = M;
		Pickups.Add(P);
		return;
	}
	EyeAssets::PutShape(M, Type == 4 ? TEXT("Cylinder") : (bItem ? TEXT("Sphere") : TEXT("Cube")));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetAbsolute(true, true, true);
	M->SetWorldLocation(Pos);
	M->SetWorldScale3D(Type == 4 ? FVector(0.12f, 0.12f, 0.3f) : (bItem ? FVector(0.2f) : FVector(0.26f, 0.18f, 0.16f)));
	EyeAssets::Smooth(M);
	const FLinearColor C = bItem ? EyeItems::Info(Type - 10).Color : PickupColor(Type);
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 6.f));
	M->SetCustomPrimitiveDataFloat(4, 0.5f);
	M->SetCustomPrimitiveDataFloat(5, 0.f);
	M->SetCastShadow(false);
	M->RegisterComponent();
	P.Mesh = M;
	Pickups.Add(P);
}

void AEyeTerraDirector::SpawnItem(const FVector& Pos, int32 Item, int32 Count)
{
	if (Count <= 0 || Item < 0 || Item >= EyeItems::Num)
	{
		return;
	}
	SpawnPickup(Pos, 10 + Item);
	Pickups.Last().Count = Count;
}

void AEyeTerraDirector::UpdatePickups(float Dt, AEyeSurvivor* Player)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (int32 i = Pickups.Num() - 1; i >= 0; --i)
	{
		FEyePickup& P = Pickups[i];
		P.Age += Dt;
		if (W && !W->IsSolid(AEyeVoxelWorld::ToVoxel(P.Pos - FVector(0, 0, 20))) && W->IsGeneratedAt(P.Pos))
		{
			// (Edward) cade accelerando con la gravita' vera
			P.FallVel = float(-EyeTerra::IntegrateAirFall(-P.FallVel,Dt,5500.0,EyeTerra::GravityAt(P.Pos.X)));
			P.Pos.Z -= FMath::Min(P.FallVel * Dt, 40.f);   // a passi corti: non attraversa i pavimenti sottili
		}
		else { P.FallVel = 0.f; }
		const float Bob = FMath::Sin(P.Age * 3.f) * 8.f + 22.f;
		P.Mesh->SetWorldLocationAndRotation(P.Pos + FVector(0, 0, Bob), FRotator(0.f, P.Age * 90.f, 0.f));
		bool bTaken = false;
		if (Player && !Player->IsDead() && FVector::Dist(Player->GetActorLocation() + FVector(0, 0, 60), P.Pos) < 140.f)
		{
			bTaken = true;
			FString Msg;
			switch (P.Type)
			{
			case 0: Player->GiveAmmo(0, 12); Msg = TEXT("+12 COLPI RIVOLTELLA"); break;
			case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 21: case 22:
			{
				const int32 Got = Player->GiveItem(P.Type - 10, P.Count);
				if (Got <= 0)
				{
					bTaken = false;
					if (Player->GetMessageTime() <= 0.f) { Player->ShowMessage(TEXT("ZAINO PIENO"), 1.f); }
					break;
				}
				P.Count -= Got;
				bTaken = P.Count <= 0;
				Msg = FString::Printf(TEXT("+%d %s"), Got, EyeItems::Info(P.Type - 10).Name);
				break;
			}
			case 1: Player->GiveAmmo(1, 8); Msg = TEXT("+8 CARTUCCE"); break;
			case 2: Player->GiveAmmo(2, 30); Msg = TEXT("+30 COLPI MITRA"); break;
			case 3: Player->GiveGrenades(2); Msg = TEXT("+2 GRANATE"); break;
			default: if (Player->GetFaction() == 2) { break; } Player->Heal(50.f); Msg = TEXT("SIRINGA: +50"); break;
			}
			if (!Msg.IsEmpty())
			{
				Player->ShowMessage(Msg, 1.5f, false);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(P.Type == 4 ? FName("heal") : (P.Type == 22 ? FName("coins") : FName("pickup")), 0.8f, 1.f); }
			}
		}
		if (bTaken || P.Age > (P.Type >= 10 ? 400.f : 90.f) || P.Pos.Z < -1000.f)
		{
			P.Mesh->DestroyComponent();
			Pickups.RemoveAtSwap(i);
		}
	}
}

// ----------------------------------------------------------------------
// La nave: rarissima, in fondo a un cratere lontano
// ----------------------------------------------------------------------
void AEyeTerraDirector::BuildShip()
{
	bShipBuilt = true;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (W && W->IsGeneratedAt(ShipLocation))
	{
		// appoggiata sul gradone piu' alto sotto di lei (sporge, come caduta)
		float Top = -1e9f;
		for (int32 ix = -2; ix <= 2; ++ix)
		{
			for (int32 iy = -2; iy <= 2; ++iy)
			{
				Top = FMath::Max(Top, W->GroundZ(ShipLocation + FVector(ix * 550.f, iy * 400.f, 0.f)));
			}
		}
		ShipLocation.Z = Top;
	}
	Ship = NewObject<USceneComponent>(this);
	Ship->SetupAttachment(RootComponent);
	Ship->SetAbsolute(true, true, true);
	Ship->SetWorldLocationAndRotation(ShipLocation + FVector(0, 0, 120), FRotator(-6.f, 35.f, 8.f));
	Ship->RegisterComponent();
	auto Box = [this](const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough, float Metal, float Em, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"))
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(Ship);
		EyeAssets::PutShape(M, Shape);
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetRelativeLocationAndRotation(Loc, Rot);
		M->SetRelativeScale3D(Size / 100.f);
		EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
		M->SetCustomPrimitiveDataFloat(4, Rough);
		M->SetCustomPrimitiveDataFloat(5, Metal);
		M->RegisterComponent();
	};
	const FLinearColor Hull(0.18f, 0.17f, 0.16f), Rust(0.25f, 0.1f, 0.04f), Gold(0.7f, 0.5f, 0.15f);
	Box(FVector(0, 0, 0), FVector(1400, 360, 260), Hull, 0.5f, 0.8f, 0.f);
	Box(FVector(760, 0, -10), FVector(400, 280, 200), Hull, 0.5f, 0.8f, 0.f, FRotator(-8, 0, 0));
	Box(FVector(980, 0, 30), FVector(160, 180, 120), FLinearColor(0.9f, 0.6f, 0.2f), 0.1f, 0.f, 1.5f, FRotator(-15, 0, 0)); // la cabina accesa
	Box(FVector(-200, 0, 150), FVector(700, 120, 80), Rust, 0.8f, 0.5f, 0.f);
	for (int32 s = -1; s <= 1; s += 2)
	{
		Box(FVector(-150, s * 700.f, -40), FVector(700, 1100, 40), Hull, 0.5f, 0.8f, 0.f, FRotator(0, s * -12.f, s * 6.f));
		Box(FVector(-500, s * 1150.f, 40), FVector(500, 60, 260), Gold, 0.3f, 1.f, 0.f, FRotator(0, 0, s * -20.f));
		Box(FVector(-760, s * 180.f, 0), FVector(120, 160, 160), FLinearColor(0.3f, 0.8f, 1.f), 0.2f, 0.f, 8.f, FRotator(90, 0, 0), TEXT("Cylinder"));
	}
	Box(FVector(-700, 0, 230), FVector(300, 30, 320), Rust, 0.8f, 0.5f, 0.f, FRotator(-30, 0, 0));

	ShipBeacon = NewObject<UPointLightComponent>(this);
	ShipBeacon->SetupAttachment(Ship);
	ShipBeacon->SetRelativeLocation(FVector(0, 0, 500));
	ShipBeacon->SetIntensity(200000.f);
	ShipBeacon->SetAttenuationRadius(6000.f);
	ShipBeacon->SetLightColor(FLinearColor(0.4f, 0.8f, 1.f));
	ShipBeacon->SetCastShadows(false);
	ShipBeacon->RegisterComponent();
}

void AEyeTerraDirector::UpdateShip(float Dt, AEyeSurvivor* Player)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!bShipBuilt && W && W->IsGeneratedAt(ShipLocation))
	{
		BuildShip();
	}
	if (!bShipBuilt || !Player)
	{
		return;
	}
	if (ShipBeacon && !bWreckLooted)
	{
		ShipBeacon->SetIntensity(120000.f + FMath::Sin(Time * 2.f) * 80000.f);
	}
	const float D = FVector::Dist(Player->GetActorLocation(), ShipLocation);
	if (!bShipFound && D < 2500.f)
	{
		bShipFound = true;
		Player->ShowMessage(TEXT("UN RELITTO. IL NUCLEO E' ANCORA CALDO."), 4.f, true);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bell"), 0.6f, 1.4f); }
	}
	// Il relitto non vola piu': si smonta (circuiti, cristalli, rottami) una volta sola
	if (D < 900.f && !Player->IsDead() && !bWreckLooted)
	{
		APlayerController* PC = Cast<APlayerController>(Player->GetController());
		if (Player->GetMessageTime() <= 0.f)
		{
			Player->ShowMessage(TEXT("[F] SMONTA IL RELITTO"), 0.5f, false);
		}
		if (PC && PC->WasInputKeyJustPressed(EKeys::F) && !Player->IsInMenu())
		{
			bWreckLooted = true;
			using namespace EyeItems;
			const FStack Loot[] = { { Crystals, 6 }, { Circuits, 8 }, { Scrap, 20 }, { EyeItems::Gold, 4 } };
			for (const FStack& L : Loot)
			{
				const int32 Got = Player->GiveItem(L.Item, L.Count);
				if (Got < L.Count) { SpawnItem(Player->GetActorLocation() + FMath::VRand() * 80.f + FVector(0, 0, 60), L.Item, L.Count - Got); }
			}
			Player->ShowMessage(TEXT("IL BOTTINO DEL RELITTO VA ALLA FAZIONE"), 4.f, false);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("metal_break"), 1.f, 0.8f); }
			if (ShipBeacon) { ShipBeacon->SetIntensity(0.f); }
		}
	}
}

void AEyeTerraDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	AEyeSurvivor* Player = ThePlayer(this);
	UpdateEnvironment(Dt, Player);
	AEyeLamps::Ensure(this);   // (Claude di Manu) le lampade fanno luce
	// i nemici li mette chi ospita (e chi entra li riceve): attorno a ogni giocatore, a turno
	if (!EyeNet::IsClient(this))
	{
		SpawnTurnTimer -= Dt;
		if (SpawnTurnTimer <= 0.f || !SpawnFor.IsValid())
		{
			SpawnTurnTimer = 4.f;
			TArray<AEyeSurvivor*> All;
			EyeNet::Survivors(this, All);
			All.RemoveAll([](const AEyeSurvivor* S) { return S->IsDead() || !S->IsReady(); });
			SpawnFor = All.Num() ? All[(SpawnTurn++) % All.Num()] : Player;
		}
		UpdateSpawns(Dt, SpawnFor.IsValid() ? SpawnFor.Get() : Player);
		if (bSpawning) { EyeLairs::Update(this, Dt); }   // (Claude di Simo) per tutti i giocatori, non solo per chi ospita
	}
	else if (Player && Player->IsReady()) { AEyeFront::UpdateAll(this, Player, Dt); }   // (Claude di Simo) chi entra accende le copie dei fronti di chi ospita
	SlowMo = FMath::Max(0.f, SlowMo - Dt);
	UpdateBullets(Dt * (SlowMo > 0.f ? 0.15f : 1.f), Player);
	UpdateAcid(Dt);
	UpdatePickups(Dt, Player);
	UpdateShip(Dt, Player);
	// (Edward) LA GUERRA DELLE FAZIONI tipo PlanetSide: basi da conquistare, legioni, carri (Terra/EyeWar)
	AEyeWar::UpdateAll(this, Player, Dt);
}

// ======================================================================
// Modalita'
// ======================================================================
AEyeTerraGameMode::AEyeTerraGameMode()
{
	DefaultPawnClass = AEyeSurvivor::StaticClass();
	PlayerControllerClass = AEyeTerraController::StaticClass();
	HUDClass = AEyeTerraHUD::StaticClass();
	GameStateClass = AEyeNetState::StaticClass();
}

void AEyeTerraGameMode::StartPlay()
{
	// lo stesso mondo lo costruisce da se' anche chi entra (Net/EyeNet.cpp). "L'amico" via MQTT non serve
	// piu': ora c'e' il multiplayer vero.
	EyeNet::SpawnWorld(GetWorld());
	Super::StartPlay();
}

void AEyeTerraGameMode::Logout(AController* Exiting)
{
	if (Exiting && Exiting->PlayerState) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->ForgetPlayer(Exiting->PlayerState->GetPlayerId()); } }
	Super::Logout(Exiting);
}

void AEyeTerraGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if (NewPlayer && !NewPlayer->IsLocalController())
	{
		if (AEyeNetState* S = AEyeNetState::Get(this))
		{
			S->SendHistoryTo(Cast<AEyeTerraController>(NewPlayer));
		}
	}
}

// ======================================================================
// Controllore
// ======================================================================
AEyeTerraController::AEyeTerraController()
{
	bShowMouseCursor = false;
}

void AEyeTerraController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController()) { SEyeMenu::ApplyGraphics(SEyeMenu::GetGraphics()); SEyeMenu::ApplyOptions(); }   // la grafica scelta nel menu
	SetInputMode(FInputModeGameOnly());
	// (Claude di Simo) LA LINEA CADUTA: si riprova a rientrare, il menu non si apre
	if (UEyeSessions* Ses = UEyeSessions::Get(this); Ses && Ses->bRejoining && IsLocalController())
	{
		if (GetNetMode() == NM_Client) { Ses->RejoinDone(); }
		else if (GetNetMode() == NM_Standalone) { Ses->ScheduleRejoin(1.5f); return; }
	}
	// il menu all'avvio (solo la prima volta, da soli: in rete si e' gia' scelto)
	if (IsLocalController() && GetNetMode() == NM_Standalone && !FParse::Param(FCommandLine::Get(), TEXT("EyeTerraTest")) && !FParse::Param(FCommandLine::Get(), TEXT("EyeWalkTest")) && !FParse::Param(FCommandLine::Get(), TEXT("nomenu")))
	{
		UEyeSessions* S = UEyeSessions::Get(this);
		// (Claude di Manu) LA MEMORIA IN DUE: chi ospitava e' uscito, riapro la partita (da me) con la storia comune
		if (S && S->bContinueAsHost)
		{
			S->bContinueAsHost = false;
			S->bTellContinued = true;
			const FString Keep = S->Status;
			S->Host();
			if (S->Status.IsEmpty()) { S->Status = Keep; }
		}
		else if (S && !S->bMenuDone) { OpenEyeMenu(false); }
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("EyeTerraTest")))
	{
		EyeTerraTest();
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("EyeWalkTest")))
	{
		bWalk = true;
		DisableInput(this);
		ConsoleCommand(TEXT("r.MotionBlurQuality 0"));
	}
}

void AEyeTerraController::EyeGod()
{
	if (AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn()))
	{
		P->bGodMode = !P->bGodMode;
		P->ShowMessage(P->bGodMode ? TEXT("DIO") : TEXT("MORTALE"), 1.5f);
	}
}

void AEyeTerraController::EyeSpawn(int32 Kind)
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !D || !W)
	{
		return;
	}
	const FVector Fwd = P->GetView().Vector().GetSafeNormal2D();
	FVector At = P->GetActorLocation() + Fwd * (Kind == 4 ? 4000.f : 1400.f);
	At.Z = W->GroundZ(At) + (Kind == 4 ? 1600.f : 2.f);
	const EEyeEnemyKind K = (EEyeEnemyKind)FMath::Clamp(Kind, 0, (int32)EEyeEnemyKind::Wheel);
	if (K == EEyeEnemyKind::Seraph || K == EEyeEnemyKind::Wheel) { At.Z = W->GroundZ(At) + 1400.f; }
	D->SpawnEnemy(K, At);
}

void AEyeTerraController::EyeTime(float T)
{
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this))
	{
		Sky->SetTimeOfDay(T);
	}
}

void AEyeTerraController::EyeGive(int32 Item, int32 Count)
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	if (!P)
	{
		return;
	}
	if (Item < 0)
	{
		for (int32 i = 0; i < EyeItems::Num; ++i) { P->GiveItem(i, FMath::Max(Count, 10)); }
		return;
	}
	P->GiveItem(Item, Count);
}

void AEyeTerraController::GoToPlace(int32 Type, FRotator* OutLook)
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !W)
	{
		return;
	}
	const FVector Me = P->GetActorLocation();
	TArray<FPlace> Places;
	W->GetGen().PlacesNear(FMath::FloorToInt(Me.X / VoxelSize), FMath::FloorToInt(Me.Y / VoxelSize), 2600, Places);
	const FPlace* Best = nullptr;
	float BestD = 1e12f;
	for (const FPlace& Pl : Places)
	{
		if ((int32)Pl.Type != Type) { continue; }
		const float Dd = FVector2D::Distance(FVector2D(Me), FVector2D(Pl.Center) * VoxelSize);
		if (Dd < BestD) { BestD = Dd; Best = &Pl; }
	}
	if (!Best)
	{
		P->ShowMessage(TEXT("NIENTE QUI VICINO"), 2.f);
		return;
	}
	// davanti all'ingresso, a distanza: guardando il centro
	const FVector C(Best->Center.X * VoxelSize, Best->Center.Y * VoxelSize, Best->Ground * VoxelSize);
	FVector At = C + FVector(-(Best->Radius + 14) * VoxelSize, -(Best->Radius + 6) * VoxelSize * 0.5f, 0.f);
	// metro: sul marciapiede, davanti al banco di mezzo, guardando i binari e lo schermo
	const float MetroY0 = (Best->Center.Y - 7) + (Best->Ground - Best->Floor - 1) + 1;
	if (Best->Type == EPlace::Metro) { At = FVector((Best->Center.X - 7 + 3.5f) * VoxelSize, (MetroY0 + 1.5f) * VoxelSize, Best->Floor * VoxelSize + 20.f); }
	if (Best->Type == EPlace::CelestialBase) { At = C + FVector(-90.f * VoxelSize, -40.f * VoxelSize, 0.f); }
	At.Z = FMath::Max(At.Z, (float)(W->GetGen().Sample(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize)).Height * VoxelSize)) + 40.f;
	if (Best->Type == EPlace::Metro) { At.Z = Best->Floor * VoxelSize + 20.f; }
	P->Teleport(At);
	if (OutLook) { *OutLook = (C + FVector(0, 0, Best->Type == EPlace::CelestialBase ? 4000.f : 200.f) - At).Rotation(); }
	if (Best->Type == EPlace::Metro && OutLook) { *OutLook = FRotator(4.f, 90.f, 0.f); }
}

bool AEyeTerraController::GoToBiome(int32 Kind, FRotator& OutLook)
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !W)
	{
		return false;
	}
	const FGenerator& Gen = W->GetGen();
	const FVector Me = P->GetActorLocation();
	const FIntPoint Mv(FMath::FloorToInt(Me.X / VoxelSize), FMath::FloorToInt(Me.Y / VoxelSize));
	auto Height = [&Gen](const FVector2D& V) { return Gen.Sample(FMath::FloorToInt(V.X), FMath::FloorToInt(V.Y)).Height; };
	if (Kind == 1)
	{
		// la citta'-fabbrica piu' vicina: su un incrocio a meta' raggio, guardando il centro
		const int32 CX = FloorDiv(Mv.X, FGenerator::CityCell), CY = FloorDiv(Mv.Y, FGenerator::CityCell);
		FCity Best;
		float BestD = 1e12f;
		for (int32 dx = -10; dx <= 10; ++dx)
		{
			for (int32 dy = -10; dy <= 10; ++dy)
			{
				FCity C;
				if (Gen.CityInCell(CX + dx, CY + dy, C) && C.Kind == 1)
				{
					const float D = FVector2D::Distance(FVector2D(Mv), FVector2D(C.Center));
					if (D < BestD) { BestD = D; Best = C; }
				}
			}
		}
		if (BestD > 1e11f) { return false; }
		const int32 Lots = FMath::Max(1, (int32)(Best.Radius * 0.45f) / FGenerator::LotPitch);
		const FVector At((Best.Center.X + Lots * FGenerator::LotPitch + FGenerator::StreetWidth / 2) * VoxelSize, (Best.Center.Y + FGenerator::StreetWidth / 2) * VoxelSize, Best.Ground * VoxelSize + 60.f);
		P->Teleport(At);
		OutLook = (FVector(Best.Center.X * VoxelSize, Best.Center.Y * VoxelSize, Best.Ground * VoxelSize + 1500.f) - At).Rotation();
		return true;
	}
	// mare o montagne: a cerchi sempre piu' larghi
	for (int32 R = 200; R < 30000; R += 200)
	{
		const int32 NA = FMath::Max(16, R / 120);
		for (int32 i = 0; i < NA; ++i)
		{
			const float A = i * 2.f * PI / NA;
			const FVector2D V = FVector2D(Mv) + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
			if (Kind == 0)
			{
				if (Height(V) > WaterLevel - 8) { continue; }
				bool bOpen = true;
				for (int32 k = 0; k < 8 && bOpen; ++k)
				{
					const float B = k * PI / 4.f;
					bOpen = Height(V + FVector2D(FMath::Cos(B), FMath::Sin(B)) * 160.f) <= WaterLevel - 5;
				}
				if (!bOpen) { continue; }
				// la riva: dal mare verso di me, finche' non c'e' terra
				const FVector2D Dir = (FVector2D(Mv) - V).GetSafeNormal();
				FVector2D Coast = V;
				for (int32 s = 0; s < 3000 && Height(Coast) <= WaterLevel + 1; s += 4) { Coast += Dir * 4.f; }
				Coast += Dir * 6.f;
				const FVector At(Coast.X * VoxelSize, Coast.Y * VoxelSize, Height(Coast) * VoxelSize + 60.f);
				P->Teleport(At);
				const FVector Sea(V.X * VoxelSize, V.Y * VoxelSize, WaterLevel * VoxelSize);
				OutLook = FRotator(2.f, (Sea - At).Rotation().Yaw, 0.f);
				return true;
			}
			const FColumnSample S = Gen.Sample(FMath::FloorToInt(V.X), FMath::FloorToInt(V.Y));
			if (S.MountainMask > 0.7f && S.Height > 140)
			{
				const FVector2D Dir = (FVector2D(Mv) - V).GetSafeNormal();
				const FVector2D Stand = V + Dir * 1100.f;
				const FVector At(Stand.X * VoxelSize, Stand.Y * VoxelSize, FMath::Max(Height(Stand), WaterLevel + 1) * VoxelSize + 60.f);
				P->Teleport(At);
				OutLook = (FVector(V.X * VoxelSize, V.Y * VoxelSize, S.Height * VoxelSize * 0.8f) - At).Rotation();
				UE_LOG(LogTemp, Display, TEXT("EyeGoBiome: montagna alta %d (maschera %.2f) a %d voxel, io a quota %d"), S.Height, S.MountainMask, R, Height(Stand));
				return true;
			}
		}
	}
	return false;
}

void AEyeTerraController::EyeGoBiome(int32 Kind)
{
	FRotator Look;
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	if (P && GoToBiome(Kind, Look)) { P->SetView(Look.Yaw, Look.Pitch); }
	else if (P) { P->ShowMessage(TEXT("NIENTE QUI VICINO"), 2.f); }
}

void AEyeTerraController::EyeGo(int32 Place)
{
	FRotator Look;
	GoToPlace(Place, &Look);
	if (AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn())) { P->SetView(Look.Yaw, Look.Pitch); }
}

void AEyeTerraController::EyeShip()
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	if (P && D)
	{
		P->Teleport(D->GetShipLocation() + FVector(-2200.f, 0.f, 3000.f));
	}
}

void AEyeTerraController::EyeTerraTest()
{
	bTest = true;
	TestTime = 0.f;
	TestStep = 0;
	if (AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn()))
	{
		P->bScripted = true;
		P->bGodMode = true;
	}
	if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
	{
		D->bSpawning = false;
	}
	DisableInput(this);
	ConsoleCommand(TEXT("r.MotionBlurQuality 0"));
}

extern ENGINE_API float GAverageFPS;   // la media del motore (UnrealEngine.cpp)

void AEyeTerraController::Shot(const FString& Name)
{
	const FString File = FPaths::ProjectSavedDir() / TEXT("Screenshots/Terra_") + Name + TEXT(".png");
	FScreenshotRequest::RequestScreenshot(File, true, false);
	UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: foto %s  (%.0f fps)"), *File, GAverageFPS);
}

void AEyeTerraController::RunTest(float Dt)
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !D || !W)
	{
		return;
	}
	P->bScripted = true;
	if (TestStep == 0)
	{
		// aspetta che il mondo ci sia (e un po' di piu', per le mesh lontane)
		if (P->IsReady() && W->GetPendingCount() == 0)
		{
			TestTime += Dt;
		}
		if (TestTime > 4.f)
		{
			// -EyeTestFrom=N: salta ai passi che servono
			TestStep = 1;
			FParse::Value(FCommandLine::Get(), TEXT("EyeTestFrom="), TestStep);
			TestTime = 0.f;
		}
		return;
	}
	// -EyeTestTo=N: dopo il passo N esce
	int32 TestTo = 999;
	if (FParse::Value(FCommandLine::Get(), TEXT("EyeTestTo="), TestTo) && TestStep > TestTo && TestStep < 37) { TestStep = 37; TestTime = 0.f; }
	const bool bEnter = TestTime == 0.f;   // primo fotogramma del passo
	TestTime += Dt;
	const FRotator View = P->GetView();
	auto Next = [this](float At) { if (TestTime >= At) { ++TestStep; TestTime = 0.f; return true; } return false; };
	switch (TestStep)
	{
	case 1:
	{
		if (bEnter && TestSub == 0)
		{
			// chi c'e' intorno (per le prestazioni): per tipo e per distanza
			TMap<FString, int32> Census;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				const float Dd = FVector::Dist(It->GetActorLocation(), P->GetActorLocation());
				const FString Key = FString::Printf(TEXT("%s %s %s"), *UEnum::GetValueAsString(It->GetKind()), It->PlaceId ? TEXT("luogo") : TEXT("regista"), Dd < 5000.f ? TEXT("<50m") : (Dd < 15000.f ? TEXT("<150m") : TEXT(">150m")));
				Census.FindOrAdd(Key)++;
			}
			for (const TPair<FString, int32>& C : Census) { UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: censimento %s = %d"), *C.Key, C.Value); }
			UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: partenza sottoterra %d, Z=%.0f"), D->IsUnderground() ? 1 : 0, P->GetActorLocation().Z);
			for (TActorIterator<AEyeTerraGrass> It(GetWorld()); It; ++It) { UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: erba, fiori e sassi: %d istanze"), It->GetInstanceCount()); }
		}
		// il bunker: il dormitorio, la sala comando, l'armeria, poi fuori (la nave sul tetto)
		EyeTerra::FPlace Bk;
		if (!W->GetGen().HomeBunker(Bk))
		{
			P->SetView(View.Yaw, 4.f);
			if (Next(1.f)) { Shot(TEXT("01_partenza")); }
			break;
		}
		auto BAt = [&Bk](float X, float Y, float Z) { return FVector((Bk.Center.X + X) * VoxelSize, (Bk.Center.Y + Y) * VoxelSize, Z * VoxelSize); };
		struct FBView { FVector From, To; const TCHAR* Name; };
		const float Fz = (float)Bk.Floor, Gz = (float)Bk.Ground;
		const FBView Views[] = {
			{ BAt(-35.f, 14.f, Fz), BAt(-34.f, 28.f, Fz + 2.f), TEXT("01a_bunker_dormitorio") },
			{ BAt(-11.f, -11.f, Fz), BAt(0.f, 13.f, Fz + 5.f), TEXT("01b_bunker_sala") },
			{ BAt(18.f, -14.f, Fz), BAt(40.f, -15.f, Fz + 2.f), TEXT("01c_bunker_poligono") },
			{ BAt(12.f, -84.f, Gz), BAt(0.5f, 0.f, Gz + 4.f), TEXT("01d_bunker_fuori") },
			{ BAt(8.f, -88.f, Gz), BAt(0.5f, -68.f, Gz + 2.f), TEXT("01e_fortificazioni") },
		};
		constexpr int32 NumViews = UE_ARRAY_COUNT(Views);
		if (TestSub >= NumViews)
		{
			// i veicoli del piazzale: prima tutti e due da fuori, poi la jeep (guida), il carro (spara)
			const int32 VS = TestSub - NumViews;
			AEyeVehicle* Jeep = nullptr;
			AEyeVehicle* Tank = nullptr;
			{
				// i piu' vicini al bunker (gli altri sono parcheggiati ai posti)
				float BestJ = 8000.f, BestT = 8000.f;
				for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
				{
					const float Dd = FVector::Dist2D(It->GetActorLocation(), BAt(0.f, -22.f, Gz));
					if (It->GetKind() == EEyeVehicleKind::Jeep && Dd < BestJ) { BestJ = Dd; Jeep = *It; }
					if (It->GetKind() == EEyeVehicleKind::Tank && Dd < BestT) { BestT = Dd; Tank = *It; }
				}
			}
			AEyeVehicle* V = VS == 1 ? Jeep : (VS == 2 ? Tank : nullptr);
			if (TestTime < Dt * 1.5f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: veicoli jeep %d carro %d"), Jeep ? 1 : 0, Tank ? 1 : 0);
				// scendi da quello di prima (qui: la foto del passo prima e' gia' fatta)
				if (AEyeVehicle* Old = P->GetDriving()) { Old->Exit(); }
				P->SetRiding(false);
				if (V)
				{
					P->Teleport(V->GetDoor() - FVector(0.f, 0.f, 90.f));
					V->Enter(P);
					V->SetScripted(VS == 1 ? 1.f : 0.5f, 0.f);
				}
				else if (VS == 0 && Jeep)
				{
					// sospesi un poco sopra il piazzale (fermi), di lato: tutti e due i veicoli nella foto
					const FVector Mid = Tank ? (Jeep->GetActorLocation() + Tank->GetActorLocation()) * 0.5f : Jeep->GetActorLocation();
					P->SetRiding(false);
					P->Teleport(BAt(12.f, -17.f, Fz));
				}
			}
			if (VS == 2 && V && TestTime > 2.5f && TestTime < 2.5f + Dt * 1.5f) { P->SetView(P->GetView().Yaw, 7.f); V->FireCannon(); }
			if (VS == 0)
			{
				const FVector Look = Jeep ? (Tank ? (Jeep->GetActorLocation() + Tank->GetActorLocation()) * 0.5f : Jeep->GetActorLocation()) : BAt(0.f, -45.f, Gz);
				const FRotator R = (Look + FVector(0, 0, 80.f) - P->GetEye()).Rotation();
				P->SetView(R.Yaw, R.Pitch);
			}
			const float ShotAt = VS == 1 ? 3.5f : (VS == 2 ? 2.62f : 3.f);
			if (TestTime > ShotAt)
			{
				static const TCHAR* Names[] = { TEXT("01f_veicoli"), TEXT("01g_jeep_guida"), TEXT("01h_carro_cannone") };
				Shot(Names[FMath::Min(VS, 2)]);
				if (V) { UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: %s a %.0f km/h, mosso fino a %s"), V->GetKindName(), V->GetSpeedKmh(), *V->GetActorLocation().ToString()); }
				TestTime = 0.f;
				if (++TestSub >= NumViews + 3)
				{
					// (si scende al passo dopo: la foto si scatta a fine fotogramma)
					TestSub = 0;
					P->SetRiding(false);
					Next(0.f);
				}
			}
			break;
		}
		const FBView& BV = Views[FMath::Min(TestSub, NumViews - 1)];
		if (TestTime < Dt * 1.5f)
		{
			FVector From = BV.From;
			if (TestSub >= 3) { From.Z = W->GroundZ(From) + 2.f; }
			P->Teleport(From);
			if (TestSub == 4)
			{
				// le difese davanti all'uscita: il cancello, il filo spinato, il faro, la mitragliera
				if (AEyeTerraBase* Base = AEyeTerraBase::Get(this))
				{
					auto Ground = [&](float X, float Y) { FVector G = BAt(X, Y, Gz); G.Z = W->GroundZ(G); return G; };
					Base->PlaceFree(EyeItems::B_Gate, Ground(0.5f, -71.f), 90.f);
					Base->PlaceFree(EyeItems::B_Wire, Ground(-12.f, -73.f), 90.f);
					Base->PlaceFree(EyeItems::B_Wire, Ground(13.f, -73.f), 90.f);
					Base->PlaceFree(EyeItems::B_Searchlight, Ground(-16.f, -64.f), -90.f);
					Base->PlaceFree(EyeItems::B_HeavyTurret, Ground(17.f, -64.f), -90.f);
					for (int32 x = -20; x <= 20; ++x)
					{
						if (x >= -8 && x <= 8) { continue; }   // il cancello (largo: ci passa il carro)
						for (int32 z = 0; z < 3; ++z) { W->SetVoxel(AEyeVoxelWorld::ToVoxel(Ground(x + 0.5f, -70.5f) + FVector(0, 0, 25.f + z * VoxelSize)), z == 2 ? EyeTerra::Hull : EyeTerra::ConcreteDark); }
					}
				}
			}
		}
		{
			const FRotator R = (BV.To - P->GetEye()).Rotation();
			P->SetView(R.Yaw, R.Pitch);
		}
		if (TestTime > (TestSub >= 3 ? 5.f : 1.5f))
		{
			Shot(BV.Name);
			TestTime = 0.f;
			++TestSub;
		}
		break;
	}
	case 2:
		if (bEnter)
		{
			if (AEyeVehicle* Old = P->GetDriving()) { Old->Exit(); }
			P->SetView(View.Yaw + 180.f, 18.f);
		}
		if (Next(1.5f)) { Shot(TEXT("02_cielo")); }
		break;
	case 3:
		if (bEnter)
		{
			P->SetView(View.Yaw + 180.f, 0.f);
			const FVector Fwd = FRotator(0.f, View.Yaw + 180.f, 0.f).Vector();
			FVector A = P->GetActorLocation() + Fwd * 900.f;
			A.Z = W->GroundZ(A) + 2.f;
			D->SpawnEnemy(EEyeEnemyKind::Raider, A);
			FVector B = P->GetActorLocation() + Fwd * 700.f + FVector(-Fwd.Y, Fwd.X, 0.f) * 350.f;
			B.Z = W->GroundZ(B) + 2.f;
			D->SpawnEnemy(EEyeEnemyKind::Mourner, B);
		}
		if (Next(2.f)) { Shot(TEXT("03_margherite")); }
		break;
	case 4:
	{
		// mira alla testa del predone e spara
		AEyeTerraEnemy* Target = nullptr;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->GetKind() == EEyeEnemyKind::Raider && !It->IsDead()) { Target = *It; }
		}
		if (Target)
		{
			const FRotator R = (Target->GetHeadLocation() - P->GetEye()).Rotation();
			P->SetView(R.Yaw, R.Pitch);
			P->Scripted.bFire = true;
			P->Scripted.bFirePressed = bEnter;
		}
		else
		{
			P->Scripted.bFire = false;
		}
		if (Next(0.35f)) { Shot(TEXT("04_sparo")); P->Scripted.bFire = false; }
		break;
	}
	case 5:
		if (Next(1.f)) { Shot(TEXT("05_gore")); }
		break;
	case 6:
		if (bEnter)
		{
			P->SetView(View.Yaw, -8.f);
			P->Scripted.bGrenade = true;
		}
		if (Next(2.2f)) { Shot(TEXT("06_granata")); }
		break;
	case 7:
		if (bEnter)
		{
			const FVector Fwd = FRotator(0.f, View.Yaw, 0.f).Vector();
			for (int32 i = 0; i < 3; ++i)
			{
				FVector A = P->GetActorLocation() + Fwd * (1000.f + i * 200.f) + FVector(-Fwd.Y, Fwd.X, 0.f) * (i - 1) * 300.f;
				A.Z = W->GroundZ(A) + 2.f;
				D->SpawnEnemy(EEyeEnemyKind::Spider, A);
			}
			FVector C = P->GetActorLocation() + Fwd * 4500.f;
			C.Z = W->GroundZ(P->GetActorLocation()) + 1800.f;
			D->SpawnEnemy(EEyeEnemyKind::Celestial, C);
		}
		P->SetView(View.Yaw, 10.f);
		if (Next(2.5f)) { Shot(TEXT("07_ragni_celeste")); }
		break;
	case 8:
		if (bEnter)
		{
			EyeShip();
			UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: nave in %s"), *D->GetShipLocation().ToString());
		}
		if (W->IsAreaReady(P->GetActorLocation(), 3) && TestTime > 3.f)
		{
			const FRotator R = (D->GetShipLocation() + FVector(0, 0, 250.f) - P->GetEye()).Rotation();
			P->SetView(R.Yaw, R.Pitch);
		}
		if (Next(14.f))
		{
			Shot(TEXT("08_nave"));
			UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: nave trovata %d, giocatore %s"), D->IsShipFound(), *P->GetActorLocation().ToString());
		}
		break;
	case 9:
	case 10:
	{
		// un colosso (9), poi l'Occhio nel cielo (10)
		FVector Look = P->GetEye() + FRotator(6.f, View.Yaw + 90.f, 0.f).Vector() * 1000.f;
		for (TActorIterator<AEyeColossi> It(GetWorld()); It; ++It)
		{
			if (TestStep == 9 && It->Num() > 0) { Look = It->GetLookPoint(TestColossus % It->Num()); }
		}
		AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
		if (TestStep == 10 && Sky)
		{
			Look = P->GetEye() + Sky->GetSunDir() * 100000.f + FVector(0, 0, -12000.f);
		}
		const FRotator R = (Look - P->GetEye()).Rotation();
		P->SetView(R.Yaw, FMath::Clamp(R.Pitch, -30.f, 60.f));
		const bool bColossus = TestStep == 9;
		if (Next(2.f)) { Shot(bColossus ? TEXT("09_colosso") : TEXT("10_occhio")); }
		break;
	}
	case 11: case 12: case 13: case 14:
	{
		// l'Occhio a ore diverse: alba, mezzogiorno, tramonto, notte
		static const float Hours[] = { 0.03f, 0.3f, 0.62f, 0.85f };
		static const TCHAR* Names[] = { TEXT("11_occhio_alba"), TEXT("12_occhio_giorno"), TEXT("13_occhio_tramonto"), TEXT("14_notte") };
		const int32 k = TestStep - 11;
		if (bEnter) { EyeTime(Hours[k]); }
		if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this))
		{
			const FRotator R = Sky->GetSunDir().Rotation();
			P->SetView(R.Yaw, FMath::Clamp(R.Pitch - 12.f, -10.f, 70.f));
		}
		if (Next(2.5f)) { Shot(Names[k]); }
		break;
	}
	case 15: ++TestStep; TestTime = 0.f; break;   // (era il supermercato, tolto)
	case 16: case 17: case 18: case 19:
	{
		// i luoghi: metro, avamposto dei banditi, sopravvissuti, base celeste
		static const int32 Types[] = { (int32)EPlace::Metro, (int32)EPlace::BanditOutpost, (int32)EPlace::CivilOutpost, (int32)EPlace::CelestialBase };
		static const TCHAR* Names[] = { TEXT("16_metro"), TEXT("17_banditi"), TEXT("18_sopravvissuti"), TEXT("19_base_celeste") };
		const int32 k = TestStep - 16;
		if (bEnter) { EyeTime(0.28f); EyeGo(Types[k]); TestSub = 0; }
		AEyeTerraPlaces* Pl = AEyeTerraPlaces::Get(this);
		if (TestSub == 0 && TestTime > 9.f && W->IsAreaReady(P->GetActorLocation(), 2))
		{
			Shot(Names[k]);
			if (Pl)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: %s - video %d, schermi %d, in onda %d - %s"), Names[k], Pl->GetVideoCount(), Pl->GetScreenCount(), Pl->GetPlayingCount(), *Pl->GetVideoDebug());
			}
			// poi lo sguardo sullo schermo piu' vicino (se c'e', entro 60 m): il video si deve vedere
			FVector Scr;
			if (Pl && Pl->GetNearestScreen(P->GetEye(), Scr) && FVector::Dist(Scr, P->GetEye()) < 6000.f) { TestSub = 1; TestTime = 0.001f; }
			else { Next(0.f); }
		}
		else if (TestSub == 1)
		{
			FVector Scr;
			if (Pl && Pl->GetNearestScreen(P->GetEye(), Scr)) { const FRotator R = (Scr - P->GetEye()).Rotation(); P->SetView(R.Yaw, R.Pitch); }
			if (TestTime > 1.5f) { Shot(FString(Names[k]) + TEXT("_schermo")); TestSub = 0; Next(0.f); }
		}
		else if (TestTime > 30.f) { Next(0.f); Shot(Names[k]); }
		break;
	}
	case 20:
	{
		// il ragno: lo guardo
		if (bEnter) { EyeGive(-1, 20); }
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
		{
			if (bEnter)
			{
				// il ragno a quattro metri, di tre quarti
				const FVector Fwd = FRotator(0.f, View.Yaw, 0.f).Vector();
				FVector At = P->GetActorLocation() + Fwd * 420.f;
				At.Z = W->GroundZ(At);
				Bot->PlaceAt(At, View.Yaw + 140.f);
				Bot->bStay = true;
			}
			if (TestTime < 1.f) { Bot->Say(TEXT("Sono qui. Porto io lo zaino.")); }
			const FRotator R = (Bot->GetActorLocation() + FVector(0, 0, 40) - P->GetEye()).Rotation();
			P->SetView(R.Yaw, R.Pitch);
		}
		if (Next(3.f)) { Shot(TEXT("20_ragno")); if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->bStay = false; } }
		break;
	}
	case 21:
		if (bEnter) { P->OpenMenu(EEyeMenu::Spider); P->MenuTab = EyeTab::Craft; TestSub = 0; }
		if (TestSub == 0 && TestTime > 1.f) { Shot(TEXT("21_menu_fabbrica")); TestSub = 1; }
		if (TestSub == 1 && TestTime > 1.3f) { P->MenuTab = EyeTab::Wardrobe; TestSub = 2; }
		if (TestSub == 2 && TestTime > 2.f) { Shot(TEXT("21b_armadio")); TestSub = 3; }
		if (TestSub == 3 && TestTime > 2.3f) { P->MenuTab = EyeTab::Build; TestSub = 4; }
		if (Next(3.2f)) { Shot(TEXT("21c_costruisci")); TestSub = 0; }
		break;
	case 22:
		if (bEnter) { P->CloseMenu(); P->OpenMenu(EEyeMenu::Map); }
		if (Next(1.f)) { Shot(TEXT("22_mappa")); }
		break;
	case 23:
	{
		// la nave-casa costruita (tutte le tappe), vista da fuori di tre quarti
		AEyeTerraBase* Base = AEyeTerraBase::Get(this);
		if (bEnter && Base)
		{
			P->CloseMenu();
			// dietro di me (lontano dai palazzi), poi il punto da cui la nave si vede tutta
			const FVector Fwd = FRotator(0.f, View.Yaw, 0.f).Vector();
			FVector G = P->GetActorLocation() - Fwd * 3600.f;
			G.Z = W->GroundZ(G);
			Base->DebugBuildShip(G, View.Yaw + 180.f);
			FVector Yard;
			Base->GetObjectLocation(EyeItems::B_Shipyard, Yard);
			for (int32 c : { 7, 9, 10, 11 })
			{
				FVector At;
				if (!Base->GetShipRoom(c, At, TestLook)) { continue; }
				At.Z = W->GroundZ(At) + 60.f;
				if (W->LineOfSight(At + FVector(0, 0, 200.f), Yard + FVector(0, 0, 300.f)) || c == 11)
				{
					P->Teleport(At);
					break;
				}
			}
		}
		if (Base) { FVector Y; if (Base->GetObjectLocation(EyeItems::B_Shipyard, Y)) { const FRotator R = (Y + FVector(0, 0, 300) - P->GetEye()).Rotation(); P->SetView(R.Yaw, R.Pitch); } }
		if (TestTime > 4.f && (W->IsAreaReady(P->GetActorLocation(), 1) || TestTime > 20.f) && Next(TestTime)) { Shot(TEXT("23_nave_sul_bunker")); TestSub = 0; }
		break;
	}
	case 24:
	{
		// dentro, in prima persona, stanza per stanza
		static const int32 Rooms[] = { 6, 1, 2, 3, 4, 5, 0 };
		static const TCHAR* Names[] = { TEXT("24a_rampa"), TEXT("24b_officina"), TEXT("24c_soggiorno"), TEXT("24d_cucina"), TEXT("24e_camera"), TEXT("24f_plancia"), TEXT("24g_sala_macchine") };
		AEyeTerraBase* Base = AEyeTerraBase::Get(this);
		FVector At;
		FRotator Look;
		if (Base && Base->GetShipRoom(Rooms[TestSub], At, Look))
		{
			if (TestTime < Dt * 1.5f) { P->Teleport(At); }
			P->SetView(Look.Yaw, Look.Pitch);
		}
		if (TestTime > 2.2f)
		{
			Shot(Names[TestSub]);
			TestTime = 0.f;
			if (++TestSub >= (int32)UE_ARRAY_COUNT(Rooms)) { TestSub = 0; Next(0.f); }
		}
		break;
	}
	case 25:
	{
		// una cannonata sul fianco: il ragno ripara col laser
		AEyeTerraBase* Base = AEyeTerraBase::Get(this);
		FVector At;
		FRotator Look;
		if (bEnter && Base)
		{
			Base->DebugDamageShip();
			if (Base->GetShipRoom(8, At, Look)) { P->Teleport(At); }
		}
		if (Base && Base->GetShipRoom(8, At, Look)) { P->SetView(Look.Yaw, Look.Pitch); }
		if (TestTime > 1.f && TestSub == 0) { Shot(TEXT("25a_nave_colpita")); TestSub = 1; }
		if (Next(3.5f))
		{
			Shot(TEXT("25b_ragno_ripara"));
			TestSub = 0;
			UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: riparazione %d%%, danni %d"), Base ? Base->GetShipWorkPercent() : -1, Base ? Base->GetShipDamage() : -1);
		}
		break;
	}
	case 26: case 27: case 28: case 29: case 30:
	{
		// i biomi nuovi: il mare (due foto), le rovine antiche, le montagne
		static const int32 Kinds[] = { 0, 0, 1, 1, 2 };
		static const TCHAR* Names[] = { TEXT("26_mare"), TEXT("27_mare_2"), TEXT("28_fabbriche"), TEXT("29_rovine_antiche"), TEXT("30_montagne") };
		const int32 k = TestStep - 26;
		const bool bMove = (k == 0 || k == 2 || k == 4);
		if (bEnter)
		{
			EyeTime(k == 3 ? 0.42f : 0.3f);
			if (bMove)
			{
				FRotator Look;
				if (GoToBiome(Kinds[k], Look)) { TestLook = Look; }
				else { UE_LOG(LogTemp, Warning, TEXT("EyeTerraTest: bioma %d non trovato"), Kinds[k]); }
			}
		}
		P->SetView(TestLook.Yaw, TestLook.Pitch);
		const float Wait = (k == 1) ? 6.f : (k == 3 ? 3.f : (k == 4 ? 25.f : 10.f));
		if (TestTime > Wait && (W->IsAreaReady(P->GetActorLocation(), 2) || TestTime > 30.f) && Next(TestTime))
		{
			Shot(Names[k]);
		}
		break;
	}
	case 31: case 32:
	{
		// la fila: banditi, un bruto, sopravvissuti, un mercante, un ragno d'oro (fermi, in posa)
		if (bEnter && TestStep == 31)
		{
			EyeTime(0.3f);
			EyeGo(2);
			TestLineup.Reset();
		}
		if (TestStep == 31 && TestTime > 8.f && TestLineup.Num() == 0)
		{
			static const EEyeEnemyKind Kinds[] = { EEyeEnemyKind::Bandit, EEyeEnemyKind::Bandit, EEyeEnemyKind::Brute, EEyeEnemyKind::Bandit, EEyeEnemyKind::Civilian, EEyeEnemyKind::Trader, EEyeEnemyKind::Civilian, EEyeEnemyKind::Civilian, EEyeEnemyKind::Spider };
			const FVector Fwd = FRotator(0.f, View.Yaw, 0.f).Vector();
			const FVector Right = FRotator(0.f, View.Yaw + 90.f, 0.f).Vector();
			for (int32 i = 0; i < UE_ARRAY_COUNT(Kinds); ++i)
			{
				FVector At = P->GetActorLocation() + Fwd * (Kinds[i] == EEyeEnemyKind::Spider ? 700.f : 520.f) + Right * (i - 4) * 105.f;
				At.Z = W->GroundZ(At) + 2.f;
				if (AEyeTerraEnemy* E = D->SpawnEnemy(Kinds[i], At))
				{
					E->SetActorRotation(FRotator(0.f, View.Yaw + 180.f, 0.f));
					E->CustomTimeDilation = 0.f;
					TestLineup.Add(E);
				}
			}
			P->SetView(View.Yaw, -6.f);
		}
		if (TestStep == 31 && TestLineup.Num() && Next(10.f)) { Shot(TEXT("31_persone")); }
		if (TestStep == 32)
		{
			// da vicino: le facce dei primi due banditi
			if (TestLineup.Num() > 1 && TestLineup[1].IsValid())
			{
				const FVector Face = TestLineup[1]->GetActorLocation() + FVector(0, 0, 165.f);
				if (bEnter) { P->Teleport(Face - FRotator(0.f, View.Yaw, 0.f).Vector() * 260.f + FVector(0, 0, -170.f) + FRotator(0.f, View.Yaw + 90.f, 0.f).Vector() * 50.f); }
				const FRotator R = (Face - P->GetEye()).Rotation();
				P->SetView(R.Yaw, R.Pitch);
			}
			if (Next(2.f)) { Shot(TEXT("32_facce")); }
		}
		break;
	}
	case 33:
	{
		// per ultimo il decollo (poi si cambia mappa)
		AEyeTerraBase* Base = AEyeTerraBase::Get(this);
		FVector Cab;
		FRotator Look;
		if (bEnter && Base && Base->GetShipCabin(Cab, Look)) { P->Teleport(Cab); P->SetView(Look.Yaw, Look.Pitch); }
		if (TestTime > 6.f && TestSub == 0 && Base && Base->GetShipCabin(Cab, Look)) { P->Teleport(Cab); Base->DebugLaunch(P); TestSub = 1; }
		if (TestSub == 1 && TestTime > 11.f)
		{
			Shot(TEXT("33_decollo"));
			// e poi giu': l'atterraggio (L), la casa torna blocchi nel mondo
			if (Base) { Base->DebugLand(); }
			TestSub = 2;
			LandStart = TestTime;
		}
		if (TestSub == 2 && Base && (!Base->IsFlying() || TestTime - LandStart > 45.f))
		{
			UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: atterraggio %s dopo %.1f s"), Base->IsFlying() ? TEXT("FALLITO") : TEXT("riuscito"), TestTime - LandStart);
			TestSub = 3;
			LandStart = TestTime;
		}
		if (TestSub == 3 && TestTime - LandStart > 2.5f && Next(0.f)) { Shot(TEXT("33b_atterrata")); TestSub = 0; }
		break;
	}
	case 34: case 35: case 36:
	{
		// i luoghi nuovi: il grattacielo nella radura, il monolito; poi la nave da sbarco e le lune
		const int32 k = TestStep - 34;
		if (bEnter)
		{
			EyeTime(k == 2 ? 0.36f : 0.31f);
			const EyeTerra::EPlace Want = (k == 1) ? EyeTerra::EPlace::Monolith : EyeTerra::EPlace::Skyscraper;
			const FIntVector V = AEyeVoxelWorld::ToVoxel(P->GetActorLocation());
			const int32 CX = EyeTerra::FloorDiv(V.X, EyeTerra::FGenerator::WonderCell), CY = EyeTerra::FloorDiv(V.Y, EyeTerra::FGenerator::WonderCell);
			bool bFound = false;
			for (int32 R = 0; R < 12 && !bFound; ++R)
			for (int32 dy = -R; dy <= R && !bFound; ++dy)
			for (int32 dx = -R; dx <= R && !bFound; ++dx)
			{
				if (FMath::Max(FMath::Abs(dx), FMath::Abs(dy)) != R) { continue; }
				EyeTerra::FPlace Pl;
				if (!W->GetGen().WonderInCell(CX + dx, CY + dy, Pl) || Pl.Type != Want) { continue; }
				bFound = true;
				const float Back = (k == 0) ? 58.f : 52.f;
				const FVector C(Pl.Center.X * VoxelSize, Pl.Center.Y * VoxelSize, Pl.Ground * VoxelSize);
				P->Teleport(C + FVector(-Back * VoxelSize, -Back * 0.6f * VoxelSize, 4.f));
				TestSpot = C;
				UE_LOG(LogTemp, Display, TEXT("EyeTerraTest: %s a %s (alto %d voxel)"), k == 1 ? TEXT("monolito") : TEXT("grattacielo"), *C.ToString(), Pl.Floor);
			}
			if (!bFound) { UE_LOG(LogTemp, Warning, TEXT("EyeTerraTest: luogo %d non trovato"), k); TestSpot = P->GetActorLocation() + FVector(3000.f, 0, 0); }
			if (k == 2)
			{
				for (TActorIterator<AEyeSkyWar> It(GetWorld()); It; ++It)
				{
					It->ForceLander(P->GetActorLocation() + FVector(9000.f, 3000.f, 0.f), 0);
				}
			}
		}
		FRotator R;
		if (k == 2)
		{
			// la nave da sbarco davanti e, dietro, la luna rossa bassa
			R = ((P->GetActorLocation() + FVector(9000.f, 3000.f, 4600.f)) - P->GetEye()).Rotation();
			R.Pitch += 4.f;
		}
		else
		{
			R = ((TestSpot + FVector(0, 0, k == 0 ? 2200.f : 1800.f)) - P->GetEye()).Rotation();
		}
		P->SetView(R.Yaw, R.Pitch);
		static const TCHAR* Names[] = { TEXT("34_grattacielo"), TEXT("35_monolito"), TEXT("36_nave_sbarco") };
		if (TestTime > 8.f && (W->IsAreaReady(P->GetActorLocation(), 2) || TestTime > 30.f) && Next(TestTime)) { Shot(Names[k]); }
		break;
	}
	case 37:
		if (Next(0.5f)) { ConsoleCommand(TEXT("quit")); }
		break;
	default:
		break;
	}
}

bool AEyeTerraController::InputKey(const FInputKeyEventArgs& Params)
{
	EyePad::OnKey(Params);
	return Super::InputKey(Params);
}

float AEyeTerraController::SpawnIdle() { return FApp::IsUnattended() ? 0.f : 12.f; }   // (nelle prove nessuno clicca)

void AEyeTerraController::PlayerTick(float DeltaTime)
{
	EyePad::Tick(this, DeltaTime);   // (Claude di Simo) prima che i tasti si leggano
	Super::PlayerTick(DeltaTime);
	if (bWalk) { RunWalk(DeltaTime); }
	if (bTest)
	{
		RunTest(DeltaTime);
	}
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	if (P && P->IsDead())
	{
		DeadWait += DeltaTime;
		const bool bChoosing = bDeathMouse;   // lo schermo della scelta c'era gia' (lo SPAZIO che salta il replay non vale)
		// (Claude di Simo) nella Conquista si sceglie dove rinascere
		if (EyeFrontline::On(this))
		{
			// (Claude di Manu, regola di Manu) come in Battlefield: la piantina si clicca
			if (!bDeathMouse && !AEyeDeathReplay::Live(this) && !P->IsInMenu())
			{
				bDeathMouse = true;
				bShowMouseCursor = true;
				FInputModeGameAndUI Mode;
				Mode.SetHideCursorDuringCapture(false);
				SetInputMode(Mode);
				int32 VX = 0, VY = 0;
				GetViewportSize(VX, VY);
				SetMouseLocation(VX / 2, VY / 2);
			}
			if (WasInputKeyJustPressed(EKeys::A) || WasInputKeyJustPressed(EKeys::Left)) { EyeFrontline::MovePick(P, -1); }
			if (WasInputKeyJustPressed(EKeys::D) || WasInputKeyJustPressed(EKeys::Right)) { EyeFrontline::MovePick(P, 1); }
			if (WasInputKeyJustPressed(EKeys::W) || WasInputKeyJustPressed(EKeys::Up)) { EyeSquad::Change(P, -1); }
			if (WasInputKeyJustPressed(EKeys::S) || WasInputKeyJustPressed(EKeys::Down)) { EyeSquad::Change(P, 1); }
			if (bChoosing && (WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::SpaceBar))) { bSpawnNow = true; }
		}
		if (const float Need = EyeFrontline::RespawnTime(P); DeadWait > Need && (bSpawnNow || DeadWait > Need + (EyeFrontline::On(this) ? SpawnIdle() : 0.f)))
		{
			DeadWait = 0.f;
			bSpawnNow = false;
			P->Respawn();
		}
	}
	else
	{
		bSpawnNow = false;
		DeadWait = 0.f;
	}
	if (bDeathMouse && P && !P->IsDead()) { bDeathMouse = false; if (!P->IsInMenu()) { bShowMouseCursor = false; SetInputMode(FInputModeGameOnly()); } }
}

// ----------------------------------------------------------------------
// La prova vera: si cammina con i tasti (simulati), nessun teletrasporto
// ----------------------------------------------------------------------
void AEyeTerraController::RunWalk(float Dt)
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	EyeTerra::FPlace Bk;
	if (!P || !D || !W || !W->GetGen().HomeBunker(Bk)) { return; }
	P->bScripted = true;
	P->Scripted = FEyeSurvivorInput();
	if (WalkIdx < 0)
	{
		if (P->IsReady() && W->GetPendingCount() == 0) { WalkTime += Dt; }
		if (WalkTime > 3.f)
		{
			WalkIdx = 0;
			WalkTime = 0.f;
			// si nasce nella capitale: la passeggiata di prova parte dal dormitorio, sotto
			P->Teleport(FVector((Bk.Center.X - 35 + 0.5f) * VoxelSize, (Bk.Center.Y + 14 + 0.5f) * VoxelSize, Bk.Floor * VoxelSize + 4.f));
			WalkLast = P->GetActorLocation();
			// la prima cosa: guardarsi i piedi
			P->SetView(P->GetView().Yaw, -72.f);
			WalkPause = 1.2f;
			UE_LOG(LogTemp, Display, TEXT("EyeWalkTest: si parte da %s, sottoterra %d, salute %.0f"), *P->GetActorLocation().ToString(), D->IsUnderground() ? 1 : 0, P->GetHealth());
		}
		return;
	}
	if (WalkPause > 0.f)
	{
		WalkPause -= Dt;
		if (WalkPause <= 0.f && WalkIdx == 0 && WalkTotal == 0.f) { Shot(TEXT("w01_gambe")); WalkTotal = 0.001f; }
		return;
	}
	struct FPt { float X, Y, Lvl; const TCHAR* Name; float LookYaw, LookPitch; bool bPush; };
	// Lvl: in voxel sopra il pavimento (0 = stanze, 13 = suolo)
	static const FPt Path[] = {
		{ -43.3f, 12.f, 0, TEXT("w02_arma_al_muro"), 180.f, 0.f, true },
		{ -30.f, 8.f, 0, nullptr, 0, 0, false },
		{ -20.f, 8.f, 0, nullptr, 0, 0, false },
		{ -10.f, 8.f, 0, nullptr, 0, 0, false },
		{ -6.f, 0.f, 0, nullptr, 0, 0, false },
		{ 0.f, -9.f, 0, nullptr, 0, 0, false },
		{ 0.f, -19.f, 0, TEXT("w03_garage"), -90.f, -4.f, false },
		{ 0.f, -29.f, 0, nullptr, 0, 0, false },
		{ 0.f, -45.f, 7, nullptr, 0, 0, false },
		{ 0.f, -62.f, 13, TEXT("w04_rampa"), 90.f, -18.f, false },
		{ 0.f, -80.f, 13, TEXT("w05_fuori"), 90.f, 4.f, false },
		{ 0.f, -45.f, 7, nullptr, 0, 0, false },
		{ 0.f, -29.f, 0, nullptr, 0, 0, false },
		{ 0.f, -12.f, 0, nullptr, 0, 0, false },
		{ -6.f, -4.f, 0, nullptr, 0, 0, false },
		{ -1.f, 11.f, 0, nullptr, 0, 0, false },
		{ -1.f, 19.f, 0, nullptr, 0, 0, false },
		{ -4.f, 23.5f, 0, nullptr, 0, 0, false },
		{ -13.5f, 23.5f, 0, nullptr, 0, 0, false },
		{ -13.5f, 27.5f, 0, nullptr, 0, 0, false },
		{ 0.f, 27.5f, 7, TEXT("w06_scalone"), 0.f, 18.f, false },
		{ 13.f, 27.5f, 13, nullptr, 0, 0, false },
		{ 14.5f, 25.5f, 13, nullptr, 0, 0, false },
		{ 12.5f, 24.5f, 13, nullptr, 0, 0, false },
		{ 12.5f, 18.f, 13, TEXT("w07_tetto_nave"), 1000.f, -6.f, false },
	};
	constexpr int32 Num = UE_ARRAY_COUNT(Path);
	auto BAt = [&Bk](float X, float Y, float Z) { return FVector((Bk.Center.X + X) * VoxelSize, (Bk.Center.Y + Y) * VoxelSize, Z * VoxelSize); };
	if (WalkIdx >= Num && WalkTotal < 60.f)
	{
		// sul tetto un minuto, fermi, a vedere se arriva qualcuno (la zona sicura)
		WalkTotal += Dt;
		return;
	}
	// poi giu' dal tetto, fino alla nave: su per il gradino, dentro dalla porta, lungo il corridoio
	// fino alla cabina, e via (F al posto di guida)
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	struct FShipPt { float X, Y; const TCHAR* Name; float LookYaw, LookPitch; };
	static const FShipPt ShipPath[] = {
		{ 17.5f, -7.f, TEXT("w08_nave_porta"), 90.f, 4.f },
		{ 17.5f, -1.5f, nullptr, 0, 0 },
		{ 17.5f, 3.f, nullptr, 0, 0 },
		{ 17.5f, 9.5f, TEXT("w09_nave_officina"), 180.f, -4.f },
		{ 29.f, 9.5f, TEXT("w10_nave_salotto"), 0.f, -4.f },
		{ 39.f, 9.5f, nullptr, 0, 0 },
		{ 46.f, 9.5f, TEXT("w11_nave_letto"), 0.f, -4.f },
		{ 53.f, 10.f, TEXT("w12_nave_cabina"), 0.f, 0.f },
	};
	constexpr int32 NumShip = UE_ARRAY_COUNT(ShipPath);
	if (WalkIdx >= Num && Base && ShipIdx <= NumShip + 1)
	{
		if (ShipIdx == NumShip)
		{
			// al posto di guida: F e si parte
			ShipT += Dt;
			if (ShipT < 0.5f) { P->Scripted.bUse = true; return; }
			if (ShipT > 9.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeWalkTest: nave: in volo %d, a %s"), Base->IsFlying() ? 1 : 0, *P->GetActorLocation().ToString());
				Shot(TEXT("w13_nave_decolla"));
				++ShipIdx;
				ShipT = 0.f;
			}
			return;
		}
		if (ShipIdx > NumShip)
		{
			ShipT += Dt;
			if (ShipT < 3.f) { return; }
			++ShipIdx;
		}
		else
		{
			const FShipPt& S = ShipPath[ShipIdx];
			// lo yaw delle foto e' relativo alla nave (0 = verso la prua)
			const FVector Fwd = Base->ShipPoint(FVector(1, 0, 0)) - Base->ShipPoint(FVector::ZeroVector);
			const FVector SGoal = Base->ShipPoint(FVector(S.X, S.Y, 2.f));
			const FVector SFeet = P->GetActorLocation();
			FVector STo = SGoal - SFeet;
			STo.Z = 0.f;
			ShipT += Dt;
			if (STo.Size() < 45.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeWalkTest: nave, tappa %d raggiunta in %.1f s, a %s"), ShipIdx, ShipT, *SFeet.ToString());
				if (S.Name)
				{
					P->SetView(Fwd.Rotation().Yaw + S.LookYaw, S.LookPitch);
					Shot(S.Name);
					WalkPause = 0.6f;
				}
				++ShipIdx;
				ShipT = 0.f;
				WalkStill = 0.f;
				WalkLast = SFeet;
				return;
			}
			P->SetView(STo.Rotation().Yaw, 0.f);
			P->Scripted.Move = FVector2D(1.f, 0.f);
			if (FVector::Dist(SFeet, WalkLast) > 30.f) { WalkLast = SFeet; WalkStill = 0.f; }
			else { WalkStill += Dt; }
			if (WalkStill > 4.f)
			{
				const FVector Ahead = SFeet + STo.GetSafeNormal() * 45.f;
				FString Col;
				for (int32 z = 0; z <= 4; ++z) { Col += W->IsSolid(AEyeVoxelWorld::ToVoxel(Ahead + FVector(0, 0, 25.f + z * VoxelSize))) ? TEXT("#") : TEXT("."); }
				UE_LOG(LogTemp, Warning, TEXT("EyeWalkTest: nave, BLOCCATO verso la tappa %d a %s (davanti, dal basso: %s), lo porto avanti"), ShipIdx, *SFeet.ToString(), *Col);
				++WalkFails;
				P->Teleport(SGoal + FVector(0, 0, 4.f));
				WalkStill = 0.f;
			}
			return;
		}
	}
	if (WalkIdx >= Num)
	{
		int32 Near = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && It->IsHostile() && FVector::Dist2D(It->GetActorLocation(), P->GetActorLocation()) < 11000.f)
			{
				++Near;
				UE_LOG(LogTemp, Display, TEXT("EyeWalkTest: ostile %s (luogo %d) a %.0f m"), *UEnum::GetValueAsString(It->GetKind()), (int32)It->PlaceId, FVector::Dist2D(It->GetActorLocation(), P->GetActorLocation()) / 100.f);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EyeWalkTest: FINE: %d tappe, %d bloccate, salute %.0f, ostili entro 110 m: %d, %.0f fps"), Num, WalkFails, P->GetHealth(), Near, GAverageFPS);
		ConsoleCommand(TEXT("quit"));
		bWalk = false;
		return;
	}
	const FPt& T = Path[WalkIdx];
	const FVector Goal = BAt(T.X, T.Y, (float)Bk.Floor + T.Lvl);
	const FVector Feet = P->GetActorLocation();
	FVector To = Goal - Feet;
	To.Z = 0.f;
	WalkTime += Dt;
	const bool bArrived = T.bPush ? WalkTime > 2.2f : To.Size() < 60.f;
	if (bArrived)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeWalkTest: tappa %d raggiunta in %.1f s, a %s (z pavimento+%.1f voxel), salute %.0f, %.0f fps"), WalkIdx, WalkTime, *Feet.ToString(), Feet.Z / VoxelSize - Bk.Floor, P->GetHealth(), GAverageFPS);
		if (T.Name)
		{
			float LY = T.LookYaw;
			if (LY > 999.f) { LY = (BAt(0.5f, 0.5f, Bk.Ground + 4.f) - P->GetEye()).Rotation().Yaw; }
			P->SetView(LY, T.LookPitch);
			Shot(T.Name);
			WalkPause = 0.6f;
		}
		++WalkIdx;
		WalkTime = 0.f;
		WalkStill = 0.f;
		WalkLast = Feet;
		return;
	}
	// cammina verso la tappa (guardando dove va)
	const float Yaw = To.Rotation().Yaw;
	P->SetView(Yaw, 0.f);
	P->Scripted.Move = FVector2D(1.f, 0.f);
	// bloccato? (fermo per 4 secondi)
	if (FVector::Dist(Feet, WalkLast) > 30.f) { WalkLast = Feet; WalkStill = 0.f; }
	else { WalkStill += Dt; }
	if (WalkStill > 4.f && !T.bPush)
	{
		// cosa c'e' davanti: la testa sbatte? i piedi?
		const FVector Ahead = Feet + To.GetSafeNormal() * 45.f;
		FString Col;
		for (int32 z = 0; z <= 4; ++z) { Col += W->IsSolid(AEyeVoxelWorld::ToVoxel(Ahead + FVector(0, 0, 25.f + z * VoxelSize))) ? TEXT("#") : TEXT("."); }
		UE_LOG(LogTemp, Warning, TEXT("EyeWalkTest: BLOCCATO verso la tappa %d a %s (davanti, dal basso: %s), lo porto avanti"), WalkIdx, *Feet.ToString(), *Col);
		++WalkFails;
		P->Teleport(Goal + FVector(0, 0, 4.f));
		WalkStill = 0.f;
	}
}
