#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "RGLidarSensorComponent.h"
#include "RGLSceneSubsystem.h"
#include "RGLUnifiedLidarSubsystem.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"

namespace RGLBeamFour
{
constexpr int32 SensorCount = 4;
const TCHAR *Cases[] = {TEXT("center_miss"), TEXT("separate"), TEXT("partial"), TEXT("covered"),
                        TEXT("backface"),    TEXT("empty"),    TEXT("axis"),    TEXT("mixed")};

struct FPlate
{
    int32 Lane;
    double Depth, YMin, YMax, ZHalf;
    bool Front;
    UStaticMeshComponent *Mesh;
};

class FRun : public IAutomationLatentCommand
{
  public:
    explicit FRun(FAutomationTestBase *InTest) : Test(InTest)
    {
    }

    bool Update() override
    {
        if (!GEditor->PlayWorld)
            return false;
        if (!World && !Initialize())
            return true;
        const int32 Case = Phase / 2;
        const bool Last = Phase % 2 != 0;
        for (auto *Sensor : Sensors)
            Sensor->StopSensor();
        if (Phase % 2 == 0 && !SetScene(Case))
            return true;
        const auto Mode = Last ? ERGLLidarReturnMode::Last : ERGLLidarReturnMode::First;
        Unified->ReloadSettings();
        Unified->SetCaptureDiagnostics(true);
        for (auto *S : Sensors)
        {
            S->ReturnMode = Mode;
            if (!Test->TestTrue(TEXT("start fixed sensor"), S->StartSensor()))
                return true;
            if (!Test->TestEqual(TEXT("one axial original ray"), S->GetCapturePattern().Num(), 1))
                return true;
        }
        UE_LOG(LogTemp, Display, TEXT("BEAM_PHASE case=%s policy=%s route=%s"), Cases[Case],
               Last ? TEXT("LAST") : TEXT("FIRST"), TEXT("EC"));
        Unified->CaptureNowForTest();
        if (!Test->TestTrue(TEXT("capture completed"), Unified->WaitForPendingScan()))
            return true;
        if (!Test->TestEqual(TEXT("four originals"), Unified->GetLastTotalRayCount(), SensorCount))
            return true;
        for (int32 I = 0; I < SensorCount; ++I)
        {
            const int32 Id = Sensors[I]->GetManagedSensorId();
            const auto *Cloud = Unified->GetLastDiagnosticClouds().Find(Id);
            if (!Test->TestTrue(TEXT("original input and cloud captured"),
                                Cloud && Cloud->RayPoses.Num() == 1 && Cloud->WorldPoints.Num() <= 1))
                return true;
            const auto &Pose = Cloud->RayPoses[0];
            const auto O = Sensors[I]->GetComponentLocation();
            const bool Hit = Cloud->WorldPoints.Num() == 1;
            const bool ExpectedHit = Case != 4 && Case != 5;
            Test->TestEqual(TEXT("visible surface produces a return"), Hit, ExpectedHit);
            if (Hit && ExpectedHit && !FParse::Param(FCommandLine::Get(), TEXT("RGLBeamHoldout")))
            {
                const bool Far = ((Case == 1 || Case == 2) && Last) || (Case == 7 && (I != 0 || Last));
                Test->TestTrue(TEXT("selected surface depth agrees with fixture geometry"),
                               FMath::Abs(Cloud->WorldPoints[0].value[0] - (Far ? 12.f : 10.f)) < .002f);
            }
            const auto XYZ = Hit ? Cloud->WorldPoints[0] : rgl_vec3f{};
            const auto &D = Unified->GetLastDivergenceExecution();

            {
                Test->TestEqual(TEXT("zero or one shared confirmation query"), D.QueryCount,
                                Case == 4 || Case == 5 ? 0 : 1);
                const auto *Sample = D.RawSamples.FindByPredicate([Id](const auto &S) { return S.Key.SensorId == Id; });
                const bool bBypass = Case == 7 && I != 0;
                if (Test->TestEqual(TEXT("only selected directions enter RGL"), Sample != nullptr,
                                    Case != 4 && Case != 5) &&
                    Sample)
                {
                    Test->TestEqual(TEXT("confirmation retains the original ray index"), Sample->Key.LocalRayIndex, 0);
                    Test->TestEqual(TEXT("confirmation retains capture sequence"), Sample->Key.CaptureSequence,
                                    Cloud->Context.Sequence);
                    Test->TestEqual(TEXT("bypass or confirmation round"), Sample->Key.Round, bBypass ? 0 : 1);
                    if (bBypass || (!Last && (Case == 3 || Case == 6)))
                    {
                        Test->TestEqual(TEXT("center direction keeps the center sample key"), Sample->Key.SampleIndex,
                                        0);
                        Test->TestTrue(TEXT("center direction is the original pose"),
                                       FMemory::Memcmp(&Sample->SubmittedPose, &Pose, sizeof(Pose)) == 0);
                    }
                }
            }
            const auto *R = D.Returns.FindByPredicate([Id](const auto &X) { return X.Candidate.Key.SensorId == Id; });
            const auto Actual = R ? R->Candidate.ActualWorldMeters : rgl_vec3f{};
            Points += FString::Printf(
                TEXT("%s,%s,%s,%d,%d,%llu,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%d,%.12g,%.12g,%.12g,%.12g,%d,%d,%.12g,%."
                     "12g,%.12g\n"),
                Cases[Case], Last ? TEXT("LAST") : TEXT("FIRST"), TEXT("EC"), I, Id, Cloud->Context.Sequence, O.X, O.Y,
                O.Z, Pose.value[0][2], Pose.value[1][2], Pose.value[2][2], int32(Hit), Hit ? Cloud->Distances[0] : 0.,
                XYZ.value[0], XYZ.value[1], XYZ.value[2], R ? R->Candidate.EntityId : -1,
                R ? R->Candidate.Key.SampleIndex : -1, Actual.value[0], Actual.value[1], Actual.value[2]);

            {
                Test->TestEqual(TEXT("selected return matches output existence"), R != nullptr, Hit);
                for (const auto &Sample : D.RawSamples)
                {
                    if (Sample.Key.SensorId != Id)
                        continue;
                    const FString ExpectedPath = Sample.Key.Round > 0 ? Plane->GetPathName() : FString();
                    Test->TestEqual(TEXT("harvested sample retains its target mesh path"), Sample.TargetMeshAssetPath,
                                    ExpectedPath);
                    if (R && R->Candidate.Key.SampleIndex == Sample.Key.SampleIndex)
                    {
                        Test->TestEqual(TEXT("selected return retains its target mesh path"),
                                        R->Candidate.TargetMeshAssetPath, ExpectedPath);
                    }
                    Samples +=
                        FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%.12g,%.12g,%.12g\n"), Phase, I,
                                        Sample.Key.SampleIndex, Sample.TargetEntityId, Sample.TargetTriangleIndex,
                                        int32(Sample.bHit), Sample.EntityId, Sample.ActualWorldMeters.value[0],
                                        Sample.ActualWorldMeters.value[1], Sample.ActualWorldMeters.value[2]);
                }
            }
        }
        if (Case == 3 && Last)
            TestMovingOcclusion();
        if (++Phase < UE_ARRAY_COUNT(Cases) * 2)
            return false;
        TestSensorNoise();
        for (auto *S : Sensors)
            S->StopSensor();
        const auto Save = [this](const FString &Name, const FString &Data) {
            Test->TestTrue(Name, FFileHelper::SaveStringToFile(Data, *(Directory / Name),
                                                               FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                                                               &IFileManager::Get(), FILEWRITE_NoReplaceExisting));
        };
        Save(TEXT("geometry.csv"), Geometry);
        Save(TEXT("points.csv"), Points);
        Save(TEXT("samples.csv"), Samples);
        return true;
    }

  private:
    FAutomationTestBase *Test;
    UWorld *World = nullptr;
    URGLUnifiedLidarSubsystem *Unified = nullptr;
    URGLSceneSubsystem *Scene = nullptr;
    TArray<URGLidarSensorComponent *> Sensors;
    TArray<FPlate> Plates;
    UStaticMesh *Plane = nullptr;
    FString Directory, Geometry = TEXT("case,lane,entity,depth_cm,y_min_cm,y_max_cm,z_half_cm,front\n");
    FString Points = TEXT("case,policy,route,lane,sensor,seq,ox_cm,oy_cm,oz_cm,dx,dy,dz,hit,range_m,x_m,y_m,z_m,entity,"
                          "sample,actual_x_m,actual_y_m,actual_z_m\n");
    FString Samples = TEXT("phase,lane,sample,proposal_entity,triangle,hit,entity,x_m,y_m,z_m\n");
    int32 Phase = 0;
    bool Initialize()
    {
        if (!FParse::Value(FCommandLine::Get(), TEXT("RGLDvgRetestRaw="), Directory))
            Directory = FPaths::ProjectSavedDir() / TEXT("Automation/BeamFour") / FGuid::NewGuid().ToString();
        IFileManager::Get().MakeDirectory(*Directory, true);
        World = GEditor->PlayWorld;
        Scene = World->GetSubsystem<URGLSceneSubsystem>();
        Unified = World->GetSubsystem<URGLUnifiedLidarSubsystem>();
        Unified->bAutomaticCaptureScheduling = false;
        Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        if (!Test->TestNotNull(TEXT("stock finite plane"), Plane))
            return false;
        for (int32 I = 0; I < SensorCount; ++I)
        {
            auto *A = World->SpawnActor<AActor>();
            auto *S = NewObject<URGLidarSensorComponent>(A);
            A->SetRootComponent(S);
            S->bAutoStart = S->bEnableNoise = S->bEnableAngularHitpointNoise = false;
            S->StableSensorId = FGuid(0xBEA40001, I + 1, 42, 7);
            S->HorizontalFieldOfViewDegrees = S->VerticalFieldOfViewDegrees = .1f;
            S->HorizontalResolutionDegrees = S->VerticalResolutionDegrees = 1.f;
            S->HorizontalBeamDivergenceDegrees = S->VerticalBeamDivergenceDegrees = .5f;
            S->bEnableDivergence = true;
            S->DivergenceMaxSupplementalSamples = 1;
            S->MinimumRangeMeters = .01f;
            S->MaximumRangeMeters = 30.f;
            S->bUseOwnerActorNameAsNamespace = false;
            S->bPublishWorldCoordinates = true;
            S->FrameId = TEXT("map");
            S->TopicName = FString::Printf(TEXT("/rgl/beam_four/sensor_%d/points"), I);
            S->RegisterComponent();
            A->SetActorLocation(FVector(0, I * 100., 500.));
            Sensors.Add(S);
        }
        return true;
    }
    void AddPlate(int32 I, double Depth, double YMin, double YMax, double ZHalf, bool Front = true)
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("RGLBeamHoldout")))
        {
            // Alternate depths, reflected lateral offsets and unequal plate heights.
            // The independent oracle reads these recorded dimensions.
            const double DepthScale[] = {0.73, 0.89, 1.11, 1.27};
            Depth *= DepthScale[I];
            const double A = -YMax * (0.85 + 0.04 * I) + 0.11;
            const double B = -YMin * (0.85 + 0.04 * I) + 0.11;
            YMin = A;
            YMax = B;
            ZHalf *= 0.70 + 0.19 * I;
        }
        auto *A = World->SpawnActor<AActor>();
        auto *M = NewObject<UStaticMeshComponent>(A);
        A->SetRootComponent(M);
        M->SetMobility(EComponentMobility::Movable);
        M->SetStaticMesh(Plane);
        M->RegisterComponent();
        const FQuat Q =
            FQuat::FindBetweenNormals(FVector::UpVector, Front ? -FVector::ForwardVector : FVector::ForwardVector);
        A->SetActorTransform(FTransform(Q, Sensors[I]->GetComponentLocation() + FVector(Depth, (YMin + YMax) / 2., 0),
                                        FVector(2. * ZHalf / 100., (YMax - YMin) / 100., 1.)));
        Plates.Add({I, Depth, YMin, YMax, ZHalf, Front, M});
    }
    bool SetScene(int32 K)
    {
        for (const auto &P : Plates)
        {
            Scene->UnregisterStaticMeshComponent(P.Mesh);
            P.Mesh->GetOwner()->Destroy();
        }
        Plates.Reset();
        for (int32 I = 0; I < SensorCount; ++I)
        {
            const double Offset = I % 2 == 0 ? -1.45445 : -2.18168;
            if (K <= 1)
                AddPlate(I, 1000, Offset - .1, Offset + .1, .1);
            if (K == 1 || K == 3 || K == 4)
                AddPlate(I, 1200, -20, 20, 20);
            if (K == 2)
            {
                AddPlate(I, 1000, -4, .8, 1.);
                AddPlate(I, 1200, -1., I % 2 == 0 ? 1.9 : 1.55, .4);
            }
            if (K == 3 || K == 4)
                AddPlate(I, 1000, -20, 20, 20, K == 3);
            if (K == 6)
                AddPlate(I, 1000, -15, 20, 10);
            if (K == 7)
            {
                AddPlate(I, 1000, Offset - .1, Offset + .1, .1);
                AddPlate(I, 1200, -20, 20, 20);
            }
            auto *S = Sensors[I];
            S->bEnableDivergence = K != 7 || I != 1;
            S->HorizontalBeamDivergenceDegrees = S->VerticalBeamDivergenceDegrees = K == 7 && I == 2 ? 0.f : .5f;
            S->DivergenceMaxSupplementalSamples = K == 7 && I == 3 ? 0 : 1;
        }
        const auto Stats = Scene->RebuildScene();
        if (!Test->TestTrue(TEXT("scene registered"), Stats.FailedComponents == 0))
            return false;
        for (const auto &P : Plates)
        {
            const int32 Entity = Scene->GetEntityId(P.Mesh);
            if (!Test->TestTrue(TEXT("geometry entity registered"), Entity != INDEX_NONE))
                return false;
            Geometry += FString::Printf(TEXT("%s,%d,%d,%.10g,%.10g,%.10g,%.10g,%d\n"), Cases[K], P.Lane, Entity,
                                        P.Depth, P.YMin, P.YMax, P.ZHalf, int32(P.Front));
        }
        return true;
    }

    void TestSensorNoise()
    {
        if (!SetScene(6))
            return;
        for (int32 Lane = 0; Lane < Sensors.Num(); ++Lane)
        {
            auto *Sensor = Sensors[Lane];
            Sensor->ReturnMode = ERGLLidarReturnMode::First;
            Sensor->bEnableNoise = Lane != 3;
            Sensor->AngularNoiseMeanDegrees = Lane == 0 ? 0.1f : 0.f;
            Sensor->HorizontalAngularNoiseStdDevDegrees = Sensor->VerticalAngularNoiseStdDevDegrees = 0.f;
            Sensor->bEnableAngularHitpointNoise = Lane == 1;
            Sensor->HitpointAngularMeanDegrees = 1.f;
            Sensor->DistanceNoiseMeanMeters = Lane == 2 ? 1.f : 0.f;
            Sensor->DistanceNoiseStdDevBaseMeters = Sensor->DistanceNoiseStdDevRisePerMeter = 0.f;
        }
        Unified->CaptureNowForTest();
        if (!Test->TestTrue(TEXT("mixed noise capture completed"), Unified->WaitForPendingScan()))
            return;
        const auto &Batch = Unified->GetLastDivergenceExecution();
        Test->TestEqual(TEXT("all three noise stages share one intersection"), Batch.QueryCount, 1);
        for (int32 Lane = 0; Lane < Sensors.Num(); ++Lane)
        {
            const auto *Cloud = Unified->GetLastDiagnosticClouds().Find(Sensors[Lane]->GetManagedSensorId());
            if (!Test->TestTrue(TEXT("each lane retained its own point and index"),
                                Cloud && Cloud->WorldPoints.Num() == 1 && Cloud->NativeWorldPoints.Num() == 1 &&
                                    Cloud->Distances.Num() == 1 && Cloud->NativeDistances.Num() == 1 &&
                                    Cloud->RayPoses.Num() == 1 && Cloud->LocalRayIndices.Num() == 1 &&
                                    Cloud->LocalRayIndices[0] == 0))
                continue;
            const bool Rotated = FMath::Square(Cloud->RayPoses[0].value[1][2]) + FMath::Square(Cloud->RayPoses[0].value[2][2]) > 1.e-8;
            Test->TestEqual(TEXT("angular-ray noise rotates only lane zero"), Rotated, Lane == 0);
            const auto &P = Cloud->WorldPoints[0];
            const auto &Base = Cloud->NativeWorldPoints[0];
            Test->TestEqual(TEXT("hitpoint angle changes lane one's transverse coordinate"),
                            FMath::Square(P.value[1] - Base.value[1]) + FMath::Square(P.value[2] - Base.value[2]) > .0001, Lane == 1);
            Test->TestTrue(TEXT("one-metre distance bias reaches only lane two"),
                           FMath::Abs(Cloud->Distances[0] - Cloud->NativeDistances[0] - (Lane == 2 ? 1.f : 0.f)) <
                               .001f);
            if (Lane == 3)
                Test->TestTrue(TEXT("disabled lane retains actual intersection XYZ"),
                               FMemory::Memcmp(&P, &Base, sizeof(P)) == 0);
        }
    }

    void TestMovingOcclusion()
    {
        // Same registered plates throughout, including the alternate lane depths.
        const auto IsForeground = [this](const FPlate &P) {
            return Plates.ContainsByPredicate(
                [&P](const FPlate &Other) { return Other.Lane == P.Lane && Other.Depth > P.Depth; });
        };
        for (const double Offset : {20., 35., 0.})
        {
            for (const auto &Plate : Plates)
                if (IsForeground(Plate))
                    Plate.Mesh->SetWorldLocation(Sensors[Plate.Lane]->GetComponentLocation() +
                                                 FVector(Plate.Depth, (Plate.YMin + Plate.YMax) * .5 + Offset, 0));
            UE_LOG(LogTemp, Display, TEXT("BEAM_MOVING_OCCLUSION start offset_cm=%.0f"), Offset);
            Unified->CaptureNowForTest();
            if (!Test->TestTrue(TEXT("moving occlusion capture completed"), Unified->WaitForPendingScan()))
                return;
            const auto &D = Unified->GetLastDivergenceExecution();
            Test->TestTrue(TEXT("one confirmation for four moving lanes"), D.QueryCount == 1);
            Test->TestEqual(TEXT("all moving lanes return LAST"), D.Returns.Num(), SensorCount);
            int32 CheckedLanes = 0;
            for (const auto &Plate : Plates)
            {
                if (IsForeground(Plate) != (Offset == 0.))
                    continue;
                const auto SensorId = Sensors[Plate.Lane]->GetManagedSensorId();
                const auto *R = D.Returns.FindByPredicate(
                    [SensorId](const auto &Hit) { return Hit.Candidate.Key.SensorId == SensorId; });
                if (!Test->TestNotNull(TEXT("original moving lane"), R))
                    continue;
                Test->TestEqual(TEXT("moved LAST entity"), R->Candidate.EntityId, Scene->GetEntityId(Plate.Mesh));
                Test->TestEqual(TEXT("moved LAST type"), R->ReturnType, static_cast<uint8>(RGL_RETURN_TYPE_LAST));
                Test->TestEqual(TEXT("moved LAST original ray"), R->Candidate.Key.LocalRayIndex, 0);
                Test->TestTrue(TEXT("moved LAST actual RGL plane depth within 1 mm"),
                               FMath::Abs(R->Candidate.ActualWorldMeters.value[0] - Plate.Depth * .01) < .001);
                ++CheckedLanes;
            }
            Test->TestEqual(TEXT("all four moved depths checked"), CheckedLanes, SensorCount);
            UE_LOG(LogTemp, Display, TEXT("BEAM_MOVING_OCCLUSION end"));
        }
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLBeamFourSensorPIE, "RGL.Release.BeamVisibilityFourSensor",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLBeamFourSensorPIE::RunTest(const FString &)
{
    FAutomationEditorCommonUtils::CreateNewMap();
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(true));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<RGLBeamFour::FRun>(this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
