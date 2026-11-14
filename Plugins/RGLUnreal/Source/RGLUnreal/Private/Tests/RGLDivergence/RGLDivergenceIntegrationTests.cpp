#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "RGLidarSensorComponent.h"
#include "RGLSceneSubsystem.h"
#include "RGLUnifiedLidarSubsystem.h"
#include "RGLSensorManagerSubsystem.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"

namespace RGLDivergenceIntegration
{
class FMovingOwners : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;int32 Method,Count=4,Route=0,Frame=0,Frames=41;
    bool Initialized=false,Pending=false;double LastRequest=0,RouteStarted=0;
    bool OwnsOutput=false;
    TUniquePtr<FArchive> PointFile,PoseFile,FrameFile,RawFile;
    TArray<uint64> LastSequence;
    FString Directory;TArray<TWeakObjectPtr<AActor>> Owners;TArray<URGLidarSensorComponent*> Sensors;TArray<FTransform> Initial;
    TArray<FString> PointRows,PoseRows,FrameRows;FBox Road=FBox(ForceInit);
    URGLUnifiedLidarSubsystem* Unified=nullptr;UWorld* World=nullptr;
    FString RouteName() const {return Route==0?TEXT("individual"):Route==1?TEXT("native"):TEXT("cpu");}
    int32 Group(int32 I) const {return Count==4?I:(I==9?3:I/3);}
    bool Drain(){bool Ok=true;for(auto* S:Sensors){Ok=S->WaitForPendingScan() && Ok;}if(Unified){Ok=Unified->WaitForPendingScan() && Ok;}return Ok;}
    void Stop(){Drain();for(auto* S:Sensors){S->StopSensor();}}
    bool Configure()
    {
        Stop();auto* C=GetMutableDefault<URGLUnifiedLidarSettings>();C->bUseDivergencePreprocessor=false;
        C->bEnableNoise=FParse::Param(FCommandLine::Get(),TEXT("RGLDvgNoise"));C->AngularNoiseMeanDegrees=0;C->HorizontalAngularNoiseStdDevDegrees=C->VerticalAngularNoiseStdDevDegrees=.02f;
        C->DistanceNoiseMeanMeters=0;C->DistanceNoiseStdDevBaseMeters=.01f;C->DistanceNoiseStdDevRisePerMeter=0;
        C->HorizontalBeamDivergenceDegrees=C->VerticalBeamDivergenceDegrees=.15f;C->ReturnMode=ERGLLidarReturnMode::First;C->bPublishPerSensorTopics=true;C->ScanRateOverrideHz=10;
        C->bDivergenceNativeCenterAxisOutput=Method==0;Unified->ReloadSettings();Unified->SetCaptureDiagnostics(true);Unified->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Asynchronous);
        Unified->SetDivergencePreprocessor(Route==2,static_cast<ERGLDivergenceMethod>(Method));
        for(int32 I=0;I<Count;++I)
        {
            auto* S=Sensors[I];S->bEnableNoise=C->bEnableNoise;S->HorizontalAngularNoiseStdDevDegrees=S->VerticalAngularNoiseStdDevDegrees=.02f;S->DistanceNoiseStdDevBaseMeters=.01f;S->DistanceNoiseStdDevRisePerMeter=0;
            S->ExecutionMode=Route==0?ERGLSensorExecutionMode::Asynchronous:ERGLSensorExecutionMode::Unified;
            S->TopicName=FString::Printf(TEXT("/rgl/divergence/m%d/n%d/%s/sensor_%02d/points"),Method,Count,*RouteName(),I);
            Owners[I]->SetActorTransform(Initial[I]);if(!S->StartSensor()){return false;}
        }
        Frame=0;Pending=false;RouteStarted=FPlatformTime::Seconds();
        FFileHelper::SaveStringToFile(RouteName(),*(Directory/TEXT("current-route.txt")));
        return true;
    }
    bool Setup()
    {
        World=GEditor->PlayWorld;Unified=World->GetSubsystem<URGLUnifiedLidarSubsystem>();Unified->bAutomaticCaptureScheduling=false;
        for(TActorIterator<AActor> It(World);It;++It)
        {
            It->SetActorTickEnabled(false);TInlineComponentArray<URGLidarSensorComponent*> Existing(*It);for(auto* S:Existing){S->StopSensor();S->bAutoStart=false;S->SetComponentTickEnabled(false);}
            if(It->GetActorLabel()==TEXT("Road")){Road=It->GetComponentsBoundingBox(true);}
        }
        if(!Test->TestTrue(TEXT("actual StreetCanyon Road bounds identified"),Road.IsValid!=0 && Road.GetSize().X>20000 && Road.GetSize().Y>2000)){return false;}
        const auto SceneStats=World->GetSubsystem<URGLSceneSubsystem>()->RebuildScene();
        if(!Test->TestTrue(TEXT("native Scene registration complete"),SceneStats.RegisteredEntities>0 && SceneStats.FailedComponents==0)){return false;}
        const float Angle[4]={.05f,.15f,.5f,0};
        float Uniform=-1;FParse::Value(FCommandLine::Get(),TEXT("RGLDvgUniform="),Uniform);
        for(int32 I=0;I<Count;++I)
        {
            auto* A=World->SpawnActor<AActor>();auto* S=NewObject<URGLidarSensorComponent>(A);A->SetRootComponent(S);S->bAutoStart=false;S->bAutomaticCaptureScheduling=false;
            S->StableSensorId=FGuid(0x10203040+I,0x50607080,0x90abcdef,0xfedcba09);S->ExperimentSeed=104729;
            S->HorizontalFieldOfViewDegrees=360;S->HorizontalResolutionDegrees=5;S->VerticalFieldOfViewDegrees=34;S->VerticalResolutionDegrees=2;S->MinimumRangeMeters=.01f;S->MaximumRangeMeters=100;S->ScanRateHz=10;
            S->HorizontalBeamDivergenceDegrees=S->VerticalBeamDivergenceDegrees=Angle[Group(I)];S->bEnableDivergence=Group(I)!=3;S->ReturnMode=ERGLLidarReturnMode::First;
            if(Uniform>=0){S->HorizontalBeamDivergenceDegrees=S->VerticalBeamDivergenceDegrees=Uniform;S->bEnableDivergence=Uniform>0;}
            S->bCaptureDiagnostics=true;S->bPublishWorldCoordinates=true;S->FrameId=TEXT("map");S->bUseOwnerActorNameAsNamespace=false;
            S->RegisterComponent();const FTransform Pose(FRotator(-4+(I%3)*4,I*36,-9+I*2),FVector(-7000+(I%5)*3500,I<5?-650:650,250+(I%3)*150));A->SetActorTransform(Pose);
            Owners.Add(A);Sensors.Add(S);Initial.Add(Pose);
        }
        FString Manifest=FString::Printf(TEXT("{\"method\":%d,\"sensors\":%d,\"frames\":%d,\"scope\":\"functional moving-owner PIE; not benchmark verdict\",\"map\":\"LV_RGL_04_StreetCanyon\",\"rayCount\":1224,\"rangeMeters\":[0.01,100],\"fullAnglesDegrees\":[0.05,0.15,0.5,0],\"groups\":\"A/B/C/Off\",\"worldOutput\":true,\"trajectory\":{\"type\":\"kinematic triangle displacement on actual owner\",\"axis\":\"world X\",\"distanceCm\":1000,\"speedCmPerSecond\":500,\"periodSeconds\":4,\"sampleSimulationStep\":0.1},\"roadBounds\":[%.9g,%.9g,%.9g,%.9g]}"),Method,Count,Frames,Road.Min.X,Road.Max.X,Road.Min.Y,Road.Max.Y);
        if(Uniform>=0){Manifest=Manifest.LeftChop(1)+FString::Printf(TEXT(",\"uniformFullAngleDegrees\":%.9g}"),Uniform);}
        if(!FFileHelper::SaveStringToFile(Manifest,*(Directory/TEXT("fixture.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting)){return false;}
        LastSequence.Init(MAX_uint64,Count);
        PointRows.Add(TEXT("route,frame,sensor,group,capture,ray,sample,return_slot,return_type,x_m,y_m,z_m,distance_m,intensity"));
        PoseRows.Add(TEXT("route,frame,pose_time_s,world_time_s,sensor,capture,owner_x_cm,owner_y_cm,owner_z_cm,sensor_x_cm,sensor_y_cm,sensor_z_cm"));
        FrameRows.Add(TEXT("route,frame,points,query_count,emitted_rays,trace_readback_ms,build_ms,select_ms,cap_reached,spacing_unresolved"));
        return Configure();
    }
    void Save()
    {
        if(!OwnsOutput){return;}
        auto Write=[](FArchive* File,TArray<FString>& Rows){if(!File){return;}for(const auto& Row:Rows){FTCHARToUTF8 Text(*(Row+TEXT("\n")));File->Serialize((void*)Text.Get(),Text.Length());}File->Flush();Rows.Reset();};
        Write(PointFile.Get(),PointRows);Write(PoseFile.Get(),PoseRows);Write(FrameFile.Get(),FrameRows);if(RawFile){RawFile->Flush();}
    }
public:
    FMovingOwners(FAutomationTestBase* T,int32 M):Test(T),Method(M)
    {
        FParse::Value(FCommandLine::Get(),TEXT("RGLDvgRaw="),Directory);FParse::Value(FCommandLine::Get(),TEXT("RGLDvgSensors="),Count);FParse::Value(FCommandLine::Get(),TEXT("RGLDvgFrames="),Frames);
    }
    ~FMovingOwners(){Stop();Save();for(auto A:Owners){if(A.IsValid()){A->Destroy();}}GetMutableDefault<URGLUnifiedLidarSettings>()->ReloadConfig();}
    bool Update() override
    {
        if(!GEditor->PlayWorld){return false;}
        if(!Initialized)
        {
            Initialized=true;if((Count!=4 && Count!=10) || Frames<3 || Directory.IsEmpty() || IFileManager::Get().FileExists(*(Directory/TEXT("fixture.json")))){Test->AddError(TEXT("invalid/reused divergence fixture output"));return true;}
            IFileManager::Get().MakeDirectory(*Directory,true);if(!Setup()){return true;}
            PointFile.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("points.csv")),FILEWRITE_NoReplaceExisting));
            PoseFile.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("poses.csv")),FILEWRITE_NoReplaceExisting));
            FrameFile.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("frames.csv")),FILEWRITE_NoReplaceExisting));
            RawFile.Reset(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("samples.csv")),FILEWRITE_NoReplaceExisting));
            if(!PointFile || !PoseFile || !FrameFile || !RawFile){Test->AddError(TEXT("raw files already exist or cannot be created"));return true;}
            OwnsOutput=true;
            const FString Header=TEXT("frame,sensor_id,stable_id,capture,ray,sample,round,hit,actual_entity,distance_m,intensity,actual_x_m,actual_y_m,actual_z_m,origin_x_m,origin_y_m,origin_z_m,dir_x,dir_y,dir_z,target_mesh,target_generation,target_triangle,target_x_cm,target_y_cm,target_z_cm,plane_x_m,plane_y_m,method,divergence_path\n");
            FTCHARToUTF8 Text(*Header);RawFile->Serialize((void*)Text.Get(),Text.Length());
        }
        if(Test->HasAnyErrors()){return true;}
        if(Pending)
        {
            if(!Test->TestTrue(TEXT("all asynchronous captures completed successfully"),Drain())){return true;}int32 Total=0;
            for(int32 I=0;I<Count;++I)
            {
                const auto* Found=Route==0?&Sensors[I]->GetLastDiagnosticCloud():Unified->GetLastDiagnosticClouds().Find(Sensors[I]->GetManagedSensorId());
                if(!Found){Test->AddError(TEXT("capture completed without sensor result"));return true;}const auto& Cloud=*Found;
                if(!Test->TestTrue(TEXT("moving sensor produced live actual hits"),Cloud.WorldPoints.Num()>0 && Cloud.WorldPoints.Num()==Cloud.Distances.Num())){return true;}
                if(!Test->TestTrue(TEXT("fresh capture sequence and synchronized ray fields"),(LastSequence[I]==MAX_uint64 || Cloud.Context.Sequence>LastSequence[I]) && Cloud.LocalRayIndices.Num()==Cloud.WorldPoints.Num())){return true;}LastSequence[I]=Cloud.Context.Sequence;
                Total+=Cloud.WorldPoints.Num();const auto A=Owners[I]->GetActorLocation();const auto P=Sensors[I]->GetComponentLocation();
                Test->TestTrue(TEXT("root sensor follows real owner"),A.Equals(P,.001));
                PoseRows.Add(FString::Printf(TEXT("%s,%d,%.9g,%.9g,%d,%llu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g"),*RouteName(),Frame,Frame*.1,World->GetTimeSeconds(),I,Cloud.Context.Sequence,A.X,A.Y,A.Z,P.X,P.Y,P.Z));
                for(int32 J=0;J<Cloud.WorldPoints.Num();++J)
                {
                    const auto& X=Cloud.WorldPoints[J];const int32 Sample=Cloud.DivergenceSampleIndices.IsValidIndex(J)?Cloud.DivergenceSampleIndices[J]:-1;
                    const int32 Slot=Cloud.ReturnOccurrences.IsValidIndex(J)?Cloud.ReturnOccurrences[J]:0;const int32 Type=Cloud.ReturnTypes.IsValidIndex(J)?Cloud.ReturnTypes[J]:RGL_RETURN_TYPE_FIRST;
                    PointRows.Add(FString::Printf(TEXT("%s,%d,%d,%d,%llu,%u,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g"),*RouteName(),Frame,I,Group(I),Cloud.Context.Sequence,Cloud.LocalRayIndices[J],Sample,Slot,Type,X.value[0],X.value[1],X.value[2],Cloud.Distances[J],Cloud.Intensities.IsValidIndex(J)?Cloud.Intensities[J]:0));
                }
            }
            const auto& D=Unified->GetLastDivergenceExecution();
            if(Route==2)for(const auto& H:D.RawSamples)
            {
                const auto& K=H.Key;const auto& P=H.SubmittedPose;const auto& X=H.ActualWorldMeters;const auto& T=H.TargetWorldCm;
                const FString Row=FString::Printf(TEXT("%d,%d,%s,%llu,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%s,%llu,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%s\n"),Frame,K.SensorId,*K.StableSensorId.ToString(),K.CaptureSequence,K.LocalRayIndex,K.SampleIndex,K.Round,H.bHit,H.EntityId,H.DistanceMeters,H.Intensity,X.value[0],X.value[1],X.value[2],P.value[0][3],P.value[1][3],P.value[2][3],P.value[0][2],P.value[1][2],P.value[2][2],*H.TargetMeshAssetPath,H.TargetMeshGeneration,H.TargetTriangleIndex,T.X,T.Y,T.Z,H.SamplingPlaneMeters.X,H.SamplingPlaneMeters.Y,static_cast<int32>(H.Method),H.GetDivergenceFeaturePath());
                FTCHARToUTF8 Text(*Row);RawFile->Serialize((void*)Text.Get(),Text.Length());
            }
            FrameRows.Add(FString::Printf(TEXT("%s,%d,%d,%d,%d,%.9g,%.9g,%.9g,%d,%d"),*RouteName(),Frame,Total,Route==2?D.QueryCount:0,Route==2?D.EmittedRays:0,Route==2?D.TraceReadbackMs:0,Route==2?D.SampleBuildMs:0,Route==2?D.SelectionMs:0,Route==2 && D.bCapReached,Route==2 && D.bSpacingUnresolved));
            Pending=false;++Frame;
            Save();
            if(Frame>=Frames)
            {
                const bool Live=FParse::Param(FCommandLine::Get(),TEXT("RGLDvgLiveGate"));
                const bool VisualReady=IFileManager::Get().FileExists(*(Directory/(TEXT("visual-")+RouteName()+TEXT(".ready"))));
                if(!Live || VisualReady)
                {Save();Stop();++Route;if(Route>=3){return true;}if(!Configure()){Test->AddError(TEXT("divergence route start failed"));return true;}}
                else if(FPlatformTime::Seconds()-RouteStarted>300){Test->AddError(TEXT("live RViz capture gate timeout"));return true;}
            }
        }
        if(FPlatformTime::Seconds()-LastRequest<.1){return false;}
        const double Phase=FMath::Fmod(Frame*.1,4.0);const double Offset=500*(Phase<=2?Phase:4-Phase);
        for(int32 I=0;I<Count;++I)
        {
            auto Pose=Initial[I];Pose.AddToTranslation(FVector(Offset,0,0));const auto P=Pose.GetLocation();
            if(!Test->TestTrue(TEXT("owner trajectory inside actual road XY"),P.X>=Road.Min.X && P.X<=Road.Max.X && P.Y>=Road.Min.Y && P.Y<=Road.Max.Y)){return true;}
            Owners[I]->SetActorTransform(Pose);
        }
        World->GetSubsystem<URGLSceneSubsystem>()->SynchronizeTransforms();LastRequest=FPlatformTime::Seconds();
        if(Route==0){for(auto* S:Sensors){if(!S->RunSingleScanForAutomationTest()){Test->AddError(TEXT("individual asynchronous capture rejected"));return true;}}}
        else{Unified->CaptureNowForTest();}
        Pending=true;return false;
    }
};
bool Begin(FAutomationTestBase* Test,int32 Method)
{
    auto* C=GetMutableDefault<URGLUnifiedLidarSettings>();C->bUseDivergencePreprocessor=false;
    FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon"));
    UWorld* W=GEditor->GetEditorWorldContext().World();
    for(TActorIterator<AActor> It(W);It;++It){TInlineComponentArray<URGLidarSensorComponent*> Existing(*It);for(auto* S:Existing){S->bAutoStart=false;S->StopSensor();}}
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FStartPIECommand>(true));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FMovingOwners>(Test,Method));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FEndPlayMapCommand>());return true;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDvgMovingNative,"RGL.Divergence.Integration.NativeReference",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDvgMovingNative::RunTest(const FString&){return RGLDivergenceIntegration::Begin(this,0);}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDvgMovingMesh,"RGL.Divergence.Integration.MeshGuided",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDvgMovingMesh::RunTest(const FString&){return RGLDivergenceIntegration::Begin(this,1);}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDvgMovingSpacing,"RGL.Divergence.Integration.SpacingAdaptive",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDvgMovingSpacing::RunTest(const FString&){return RGLDivergenceIntegration::Begin(this,2);}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDvgMovingResult,"RGL.Divergence.Integration.ResultGuided",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDvgMovingResult::RunTest(const FString&){return RGLDivergenceIntegration::Begin(this,3);}
#endif
