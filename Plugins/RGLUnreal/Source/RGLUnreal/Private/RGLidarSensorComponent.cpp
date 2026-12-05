#include "RGLidarSensorComponent.h"
#include "RGLCoordinateConverter.h"
#include "RGLSensorManagerSubsystem.h"
#include "RGLSceneSubsystem.h"
#include "RGLUnrealModule.h"
#include "RGLUnifiedLidarSubsystem.h"
DEFINE_LOG_CATEGORY_STATIC(LogRGLidarSensor, Log, All);

namespace
{
FString MakeRosNameToken(const FString &Source)
{
    FString Token;
    Token.Reserve(Source.Len() + 7);
    for (const TCHAR Character : Source)
    {
        const bool bAsciiLetter =
            (Character >= TEXT('A') && Character <= TEXT('Z')) || (Character >= TEXT('a') && Character <= TEXT('z'));
        const bool bAsciiDigit = Character >= TEXT('0') && Character <= TEXT('9');
        Token.AppendChar(bAsciiLetter || bAsciiDigit || Character == TEXT('_') ? Character : TEXT('_'));
    }

    if (Token.IsEmpty())
    {
        Token = TEXT("sensor");
    }
    else if (Token[0] >= TEXT('0') && Token[0] <= TEXT('9'))
    {
        Token = TEXT("sensor_") + Token;
    }
    return Token;
}

void BuildFieldOfViewAngles(const float FieldOfViewDegrees, const float ResolutionDegrees,
                            const float MaximumFieldOfViewDegrees, TArray<float> &OutAngles)
{
    OutAngles.Reset();
    const float FieldOfView = FMath::Clamp(FieldOfViewDegrees, 0.1f, MaximumFieldOfViewDegrees);
    const float Resolution = FMath::Clamp(ResolutionDegrees, 0.1f, 360.0f);
    const int32 Count = FMath::Max(1, FMath::CeilToInt(FieldOfView / Resolution));
    const float FirstAngle = -0.5f * static_cast<float>(Count - 1) * Resolution;
    OutAngles.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        OutAngles.Add(FirstAngle + Index * Resolution);
    }
}
}

URGLidarSensorComponent::URGLidarSensorComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void URGLidarSensorComponent::BuildHorizontalAnglesDegrees(TArray<float> &OutAngles) const
{
    BuildFieldOfViewAngles(HorizontalFieldOfViewDegrees, HorizontalResolutionDegrees, 360.0f, OutAngles);
}

void URGLidarSensorComponent::BuildVerticalAnglesDegrees(TArray<float> &OutAngles) const
{
    BuildFieldOfViewAngles(VerticalFieldOfViewDegrees, VerticalResolutionDegrees, 180.0f, OutAngles);
}

void URGLidarSensorComponent::BeginPlay()
{
    Super::BeginPlay();
    EnsureStableSensorId();
    ManagedSensorId = GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->RegisterSensor(this);
    if (bAutoStart)
    {
        StartSensor();
    }
}

void URGLidarSensorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopSensor();
    if (GetWorld())
    {
        GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->UnregisterSensor(this);
    }
    Super::EndPlay(EndPlayReason);
}

bool URGLidarSensorComponent::StartSensor()
{
    if (bSensorRunning)
    {
        return true;
    }
    if (!FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())
    {
        UE_LOG(LogRGLidarSensor, Error, TEXT("Cannot start %s: RGL native library is not loaded"), *GetPathName());
        return false;
    }
    EnsureStableSensorId();
    ManagedSensorId = GetWorld()->GetSubsystem<URGLSensorManagerSubsystem>()->RegisterSensor(this);
    if (ReturnMode != ERGLLidarReturnMode::First && ReturnMode != ERGLLidarReturnMode::Last)
    {
        UE_LOG(LogRGLidarSensor, Error, TEXT("Sensor %s requires FIRST or LAST"), *GetPathName());
        return false;
    }
    if (ManagedSensorId == INDEX_NONE)
        return false;
    BuildRuntimePattern(RuntimePattern);
    ResolvedTopicName = ResolveTopicName();
    RayCount = RuntimePattern.Num();
    URGLUnifiedLidarSubsystem *UnifiedSubsystem =
        GetWorld() != nullptr ? GetWorld()->GetSubsystem<URGLUnifiedLidarSubsystem>() : nullptr;
    if (UnifiedSubsystem == nullptr || !UnifiedSubsystem->RegisterSensor(this))
    {
        UE_LOG(LogRGLidarSensor, Error, TEXT("Cannot register Unified sensor %s"), *GetPathName());
        return false;
    }
    bSensorRunning = true;
    UE_LOG(LogRGLidarSensor, Display, TEXT("LiDAR STARTED in Unified mode component=%s topic=%s"), *GetPathName(),
           *ResolvedTopicName);
    return true;
}

void URGLidarSensorComponent::StopSensor()
{
    if (!bSensorRunning)
        return;
    bSensorRunning = false;
    if (auto *Unified = GetWorld()->GetSubsystem<URGLUnifiedLidarSubsystem>())
        Unified->UnregisterSensor(this);
    LastUnifiedPointCount = 0;
}
FString URGLidarSensorComponent::ResolveTopicName() const
{
    FString TopicSuffix = TopicName;
    TopicSuffix.TrimStartAndEndInline();
    while (TopicSuffix.RemoveFromStart(TEXT("/")))
    {
    }
    if (TopicSuffix.IsEmpty())
    {
        TopicSuffix = TEXT("rgl/lidar/points");
    }

    if (!bUseOwnerActorNameAsNamespace)
    {
        return TEXT("/") + TopicSuffix;
    }

    const FString OwnerNamespace = MakeRosNameToken(GetNameSafe(GetOwner()));
    return FString::Printf(TEXT("/%s/%s"), *OwnerNamespace, *TopicSuffix);
}

void URGLidarSensorComponent::EnsureStableSensorId()
{
    if (!IsTemplate() && !StableSensorId.IsValid())
    {
        StableSensorId = FGuid::NewGuid();
    }
}
void URGLidarSensorComponent::OnComponentCreated()
{
    Super::OnComponentCreated();
    EnsureStableSensorId();
}
void URGLidarSensorComponent::PostLoad()
{
    Super::PostLoad();
    EnsureStableSensorId();
}
void URGLidarSensorComponent::PostDuplicate(EDuplicateMode::Type Mode)
{
    Super::PostDuplicate(Mode);
    if (Mode != EDuplicateMode::PIE && !IsTemplate())
    {
        StableSensorId = FGuid::NewGuid();
    }
}
void URGLidarSensorComponent::BuildRuntimePattern(TArray<FTransform> &Pattern) const
{
    TArray<float> H, V;
    BuildHorizontalAnglesDegrees(H);
    BuildVerticalAnglesDegrees(V);
    Pattern.Reset(H.Num() * V.Num());
    for (float Elevation : V)
    {
        for (float Azimuth : H)
        {
            Pattern.Emplace(FRotator(Elevation, Azimuth, 0));
        }
    }
}
FRGLNoisePreprocessSettings URGLidarSensorComponent::GetAngularRaySettings() const
{
    FRGLNoisePreprocessSettings S;
    S.bEnabled = bEnableNoise;
    S.AngularMeanDegrees = AngularNoiseMeanDegrees;
    S.HorizontalAngularStdDevDegrees = HorizontalAngularNoiseStdDevDegrees;
    S.VerticalAngularStdDevDegrees = VerticalAngularNoiseStdDevDegrees;
    return S;
}
