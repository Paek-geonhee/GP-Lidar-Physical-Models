#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "RGLidarSensorComponent.h"
#include "RGLSceneSubsystem.h"
#include "RGLUnifiedLidarSubsystem.h"
#include "RGLCoordinateConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"

// DVG-COLOCATED-04: controlled geometry/return diagnostics, not a throughput benchmark.
// Contracts: divergence 01/02, SENSOR_MODEL_IMPLEMENTATION_PLAN, EXPERIMENT_PROTOCOL.
namespace RGLDivergenceColocated
{
class FFixture : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    UWorld* World=nullptr;
    URGLUnifiedLidarSubsystem* Unified=nullptr;
    URGLSceneSubsystem* Scene=nullptr;
    TArray<URGLidarSensorComponent*> Sensors;
    TArray<TWeakObjectPtr<AActor>> Actors;
    UStaticMeshComponent* Foreground=nullptr;
    int32 Method=0,Phase=0,Frame=0;
    bool Initialized=false,Pending=false,Owns=false;
    double PhaseStarted=0,LastRequest=0;
    FString Directory;
    TUniquePtr<FArchive> Points,Raw,Inputs,Captures;
    TArray<uint64> LastSequence;
    const FVector Origin=FVector(100000,100000,100000);
    int32 Route() const {return Phase%3;}
    bool IsLast() const {return (Phase/3)%2!=0;}
    bool IsThin() const {return Phase/6!=0;}
    FString RouteName() const {return Route()==0?TEXT("individual"):Route()==1?TEXT("native"):TEXT("cpu");}
    FString CaseName() const {return IsThin()?TEXT("thin"):TEXT("edge");}
    FString Policy() const {return IsLast()?TEXT("last"):TEXT("first");}
    FString PhaseName() const {return CaseName()+TEXT("-")+Policy()+TEXT("-")+RouteName();}
    void Write(FArchive* File,const FString& Text){if(File){FTCHARToUTF8 Bytes(*Text);File->Serialize((void*)Bytes.Get(),Bytes.Length());}}
    bool Drain(){bool Ok=true;for(auto* S:Sensors){Ok=S->WaitForPendingScan() && Ok;}if(Unified){Ok=Unified->WaitForPendingScan() && Ok;}return Ok;}
    void Stop(){Drain();for(auto* S:Sensors){S->StopSensor();}}
    UStaticMeshComponent* Box(const FString& Label,const FVector& Position,const FVector& Scale,const FRotator& Rotation)
    {
        AActor* A=World->SpawnActor<AActor>();Actors.Add(A);A->SetActorLabel(Label);
        auto* Mesh=NewObject<UStaticMeshComponent>(A);A->SetRootComponent(Mesh);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Mesh->RegisterComponent();A->SetActorTransform(FTransform(Rotation,Position,Scale));return Mesh;
    }
    bool Configure()
    {
        Stop();
        // A cube is 100cm wide. Front surfaces stay at 10m and 20m respectively.
        const double Roll=15.0;
        const FVector Shift=IsThin()?FVector(1001,2.5,0):FVector(1001,0,0)+FRotator(0,0,Roll).RotateVector(FVector(0,-50,0));
        Foreground->GetOwner()->SetActorTransform(FTransform(FRotator(0,0,Roll),Origin+Shift,IsThin()?FVector(.02,.01,2):FVector(.02,1,2)));
        Scene->SynchronizeTransforms();
        auto* C=GetMutableDefault<URGLUnifiedLidarSettings>();
        C->bUseDivergencePreprocessor=false;C->bEnableNoise=false;
        C->HorizontalBeamDivergenceDegrees=C->VerticalBeamDivergenceDegrees=.15f;
        C->ReturnMode=IsLast()?ERGLLidarReturnMode::Last:ERGLLidarReturnMode::First;
        C->bPublishPerSensorTopics=true;C->bDivergenceNativeCenterAxisOutput=Method==0;
        Unified->ReloadSettings();Unified->SetCaptureDiagnostics(true);
        Unified->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Asynchronous);
        Unified->SetDivergencePreprocessor(Route()==2,static_cast<ERGLDivergenceMethod>(Method));
        for(int32 I=0;I<4;++I)
        {
            auto* S=Sensors[I];S->ExecutionMode=Route()==0?ERGLSensorExecutionMode::Asynchronous:ERGLSensorExecutionMode::Unified;
            S->ReturnMode=C->ReturnMode;S->bEnableNoise=false;
            S->TopicName=FString::Printf(TEXT("/rgl/dvg_colocated/m%d/%s/%s/%s/s%d/points"),Method,*CaseName(),*Policy(),*RouteName(),I);
            if(!S->StartSensor()){Test->AddError(TEXT("controlled sensor start failed"));return false;}
            Test->TestEqual(TEXT("identical 11x11 ray pattern"),S->GetCapturePattern().Num(),121);
            for(int32 J=0;J<S->GetCapturePattern().Num();++J)
            {
                const auto& P=S->GetCapturePattern()[J];
                Test->TestTrue(TEXT("co-located input ray pattern exact"),P.Equals(Sensors[0]->GetCapturePattern()[J],0));
                const auto D=FRGLCoordinateConverter::Position(FVector3f(P.GetRotation().GetForwardVector())*100.f);
                Write(Inputs.Get(),FString::Printf(TEXT("%s,%d,%d,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n"),*PhaseName(),I,J,S->GetManagedSensorId(),Origin.X*.01,Origin.Y*-.01,Origin.Z*.01,D.value[0],D.value[1],D.value[2]));
            }
        }
        Frame=0;Pending=false;PhaseStarted=FPlatformTime::Seconds();
        FFileHelper::SaveStringToFile(PhaseName(),*(Directory/TEXT("current-phase.txt")));
        return !Test->HasAnyErrors();
    }
    bool Setup()
    {
        World=GEditor->PlayWorld;Unified=World->GetSubsystem<URGLUnifiedLidarSubsystem>();Scene=World->GetSubsystem<URGLSceneSubsystem>();
        Unified->bAutomaticCaptureScheduling=false;
        for(TActorIterator<AActor> It(World);It;++It){It->SetActorTickEnabled(false);TInlineComponentArray<URGLidarSensorComponent*> Existing(*It);for(auto* S:Existing){S->StopSensor();S->bAutoStart=false;S->bAutomaticCaptureScheduling=false;}}
        Box(TEXT("DvgControlledBackground20m"),Origin+FVector(2001,0,0),FVector(.02,2,2),FRotator::ZeroRotator);
        Foreground=Box(TEXT("DvgControlledForeground10m"),Origin+FVector(1001,0,0),FVector(.02,1,2),FRotator::ZeroRotator);
        const auto Stats=Scene->RebuildScene();if(!Test->TestTrue(TEXT("transient targets registered in actual RGL Scene"),Stats.FailedComponents==0 && Stats.RegisteredEntities>=2)){return false;}
        const float Angles[4]={.05f,.15f,.5f,0};
        for(int32 I=0;I<4;++I)
        {
            AActor* A=World->SpawnActor<AActor>();Actors.Add(A);
            auto* S=NewObject<URGLidarSensorComponent>(A);A->SetRootComponent(S);
            S->bAutoStart=false;S->bAutomaticCaptureScheduling=false;S->bEnableNoise=false;
            S->StableSensorId=FGuid(0x436f6c6f+I,0x63617465,0x64323032,0x36313130);S->ExperimentSeed=104729;
            S->HorizontalFieldOfViewDegrees=S->VerticalFieldOfViewDegrees=1.01f;
            S->HorizontalResolutionDegrees=S->VerticalResolutionDegrees=.1f;
            S->HorizontalBeamDivergenceDegrees=S->VerticalBeamDivergenceDegrees=Angles[I];S->bEnableDivergence=I<3;
            S->MinimumRangeMeters=.01f;S->MaximumRangeMeters=30;S->bCaptureDiagnostics=true;
            S->bPublishWorldCoordinates=true;S->FrameId=TEXT("map");S->bUseOwnerActorNameAsNamespace=false;
            S->RegisterComponent();A->SetActorLocation(Origin);Sensors.Add(S);
        }
        LastSequence.Init(MAX_uint64,4);
        const FString Fixture=FString::Printf(TEXT("{\"stage\":\"DVG-COLOCATED-04\",\"method\":%d,\"sensors\":4,\"noise\":false,\"anglesFullDegrees\":[0.05,0.15,0.5,0],\"poseCm\":[100000,100000,100000],\"rotationDegrees\":[0,0,0],\"rayGrid\":[11,11],\"resolutionDegrees\":0.1,\"rangeMeters\":[0.01,30],\"policies\":[\"first\",\"last\"],\"routes\":[\"individual\",\"native\",\"cpu\"],\"foregroundFrontMeters\":10,\"backgroundFrontMeters\":20,\"thinWidthMeters\":0.01,\"thinCenterOffsetMeters\":0.025,\"rollDegrees\":15,\"warmupCaptures\":2,\"repeats\":3,\"capturesPerRepeat\":5,\"scope\":\"controlled functional response; no performance verdict\"}"),Method);
        return FFileHelper::SaveStringToFile(Fixture,*(Directory/TEXT("fixture.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting) && Configure();
    }
public:
    FFixture(FAutomationTestBase* T,int32 M):Test(T),Method(M){FParse::Value(FCommandLine::Get(),TEXT("RGLDvgControlledRaw="),Directory);}
    ~FFixture(){Stop();for(auto A:Actors){if(A.IsValid()){A->Destroy();}}GetMutableDefault<URGLUnifiedLidarSettings>()->ReloadConfig();}
    bool Update() override
    {
        if(!GEditor->PlayWorld){return false;}
        if(!Initialized)
        {
            Initialized=true;if(Directory.IsEmpty() || IFileManager::Get().FileExists(*(Directory/TEXT("fixture.json")))){Test->AddError(TEXT("controlled output missing or reused"));return true;}
            IFileManager::Get().MakeDirectory(*Directory,true);
            Points.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("points.csv")),FILEWRITE_NoReplaceExisting));
            Raw.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("samples.csv")),FILEWRITE_NoReplaceExisting));
            Inputs.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("inputs.csv")),FILEWRITE_NoReplaceExisting));
            Captures.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("captures.csv")),FILEWRITE_NoReplaceExisting));
            if(!Points || !Raw || !Inputs || !Captures){Test->AddError(TEXT("cannot create controlled raw"));return true;}Owns=true;
            Write(Points.Get(),TEXT("phase,frame,repeat,sensor,capture,ray,sample,return_type,x_m,y_m,z_m,distance_m,intensity\n"));
            Write(Raw.Get(),TEXT("phase,frame,sensor_id,capture,ray,sample,hit,entity,distance_m,x_m,y_m,z_m,dir_x,dir_y,dir_z\n"));
            Write(Inputs.Get(),TEXT("phase,sensor,ray,sensor_id,origin_x_m,origin_y_m,origin_z_m,dir_x,dir_y,dir_z\n"));
            Write(Captures.Get(),TEXT("phase,frame,repeat,sensor,capture,points,world_time,query_count,emitted_rays,async_mode\n"));
            if(!Setup()){return true;}
        }
        if(Test->HasAnyErrors()){return true;}
        if(Pending)
        {
            if(!Test->TestTrue(TEXT("actual asynchronous captures completed"),Drain())){return true;}
            for(int32 I=0;I<4;++I)
            {
                const auto* C=Route()==0?&Sensors[I]->GetLastDiagnosticCloud():Unified->GetLastDiagnosticClouds().Find(Sensors[I]->GetManagedSensorId());
                if(!C || !Test->TestEqual(TEXT("every original ray sees one real target"),C->WorldPoints.Num(),121)){return true;}
                if(!Test->TestTrue(TEXT("capture sequence advances"),LastSequence[I]==MAX_uint64 || C->Context.Sequence>LastSequence[I])){return true;}LastSequence[I]=C->Context.Sequence;
                Test->TestTrue(TEXT("identical static pose retained"),Sensors[I]->GetComponentLocation().Equals(Origin,0));
                const int32 Repeat=Frame<2?-1:(Frame-2)/5;
                for(int32 J=0;J<C->WorldPoints.Num();++J)
                {
                    const auto& X=C->WorldPoints[J];
                    Write(Points.Get(),FString::Printf(TEXT("%s,%d,%d,%d,%llu,%u,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g\n"),*PhaseName(),Frame,Repeat,I,C->Context.Sequence,C->LocalRayIndices[J],C->DivergenceSampleIndices.IsValidIndex(J)?C->DivergenceSampleIndices[J]:-1,C->ReturnTypes.IsValidIndex(J)?C->ReturnTypes[J]:-1,X.value[0],X.value[1],X.value[2],C->Distances[J],C->Intensities[J]));
                }
                const auto& D=Unified->GetLastDivergenceExecution();
                Write(Captures.Get(),FString::Printf(TEXT("%s,%d,%d,%d,%llu,%d,%.9g,%d,%d,%d\n"),*PhaseName(),Frame,Repeat,I,C->Context.Sequence,C->WorldPoints.Num(),World->GetTimeSeconds(),Route()==2?D.QueryCount:0,Route()==2?D.EmittedRays:0,Unified->GetSubsystemExecutionMode()==ERGLUnifiedSubsystemExecutionMode::Asynchronous));
            }
            if(Route()==2 && Frame==2)for(const auto& H:Unified->GetLastDivergenceExecution().RawSamples)
            {
                const auto& K=H.Key;const auto& X=H.ActualWorldMeters;const auto& P=H.SubmittedPose;
                Write(Raw.Get(),FString::Printf(TEXT("%s,%d,%d,%llu,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n"),*PhaseName(),Frame,K.SensorId,K.CaptureSequence,K.LocalRayIndex,K.SampleIndex,H.bHit,H.EntityId,H.DistanceMeters,X.value[0],X.value[1],X.value[2],P.value[0][2],P.value[1][2],P.value[2][2]));
            }
            Points->Flush();Raw->Flush();Inputs->Flush();Captures->Flush();
            Pending=false;++Frame;
            if(Frame>=17)
            {
                const bool Receipt=IFileManager::Get().FileExists(*(Directory/(TEXT("receipt-")+PhaseName()+TEXT(".ready"))));
                const bool Live=!FParse::Param(FCommandLine::Get(),TEXT("RGLDvgControlledLive")) || IFileManager::Get().FileExists(*(Directory/(TEXT("visual-")+PhaseName()+TEXT(".ready"))));
                if(Receipt && Live){Stop();++Phase;if(Phase==12){return true;}if(!Configure()){return true;}}
                else if(FPlatformTime::Seconds()-PhaseStarted>300){Test->AddError(TEXT("controlled original receipt/live gate timed out"));return true;}
            }
        }
        if(FPlatformTime::Seconds()-LastRequest<.1){return false;}
        Scene->SynchronizeTransforms();LastRequest=FPlatformTime::Seconds();
        if(Route()==0){for(auto* S:Sensors){if(!S->RunSingleScanForAutomationTest()){Test->AddError(TEXT("individual asynchronous request rejected"));return true;}}}
        else{Unified->CaptureNowForTest();}
        Pending=true;return false;
    }
};
bool Begin(FAutomationTestBase* Test,int32 Method)
{
    FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon"));
    UWorld* W=GEditor->GetEditorWorldContext().World();
    for(TActorIterator<AActor> It(W);It;++It){TInlineComponentArray<URGLidarSensorComponent*> Existing(*It);for(auto* S:Existing){S->bAutoStart=false;S->StopSensor();}}
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FStartPIECommand>(true));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFixture>(Test,Method));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FEndPlayMapCommand>());return true;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLColocatedNative,"RGL.Divergence.Colocated.NativeReference",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLColocatedNative::RunTest(const FString&){return RGLDivergenceColocated::Begin(this,0);}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLColocatedMesh,"RGL.Divergence.Colocated.MeshGuided",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLColocatedMesh::RunTest(const FString&){return RGLDivergenceColocated::Begin(this,1);}
#endif
