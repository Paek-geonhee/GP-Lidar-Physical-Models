#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "RGLidarSensorComponent.h"
#include "RGLSceneSubsystem.h"
#include "RGLUnifiedLidarSubsystem.h"
#include "RGLSensorManagerSubsystem.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "RGLDivergence/RGLDivergenceOptimization.h"

namespace RGLDivergenceRetest
{
FString Raw(){FString S;FParse::Value(FCommandLine::Get(),TEXT("RGLDvgRetestRaw="),S);return S;}
void Append(const FString& Name,const FString& Text)
{FFileHelper::SaveStringToFile(Text,*(Raw()/Name),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);}
struct FFixture
{
    FAutomationTestBase* Test;UWorld* World;URGLUnifiedLidarSubsystem* Unified;URGLSensorManagerSubsystem* Manager;
    TArray<URGLidarSensorComponent*> Sensors;TArray<FTransform> Initial;
    int32 Variant=1,Count=10,MeshPath=0,MeshBudget=-1;bool Noise=false;
    const bool bStaticGate=FParse::Param(FCommandLine::Get(),TEXT("RGLDvgStaticGate"));
    explicit FFixture(FAutomationTestBase* T):Test(T)
    {
        FParse::Value(FCommandLine::Get(),TEXT("RGLDvgVariant="),Variant);FParse::Value(FCommandLine::Get(),TEXT("RGLDvgSensors="),Count);
        FParse::Value(FCommandLine::Get(),TEXT("RGLDvgMeshPath="),MeshPath);
        FParse::Value(FCommandLine::Get(),TEXT("RGLDvgMeshBudget="),MeshBudget);
        Noise=FParse::Param(FCommandLine::Get(),TEXT("RGLDvgNativeNoise"));World=GEditor->PlayWorld;
        Unified=World->GetSubsystem<URGLUnifiedLidarSubsystem>();Manager=World->GetSubsystem<URGLSensorManagerSubsystem>();
        Unified->bAutomaticCaptureScheduling=false;Manager->bRecordCaptures=true;
        for(TActorIterator<AActor> It(World);It;++It)
        {It->SetActorTickEnabled(false);TInlineComponentArray<URGLidarSensorComponent*> Existing(*It);for(auto* S:Existing){S->bAutoStart=false;S->StopSensor();S->SetComponentTickEnabled(false);}}
        const double Cold=FPlatformTime::Seconds();auto* Scene=World->GetSubsystem<URGLSceneSubsystem>();const auto Rebuilt=Scene->RebuildScene();
        Test->TestTrue(TEXT("retest native scene complete"),Rebuilt.RegisteredEntities>0 && Rebuilt.FailedComponents==0);
        const double TopologyStart=FPlatformTime::Seconds();if(Variant==2){Test->TestTrue(TEXT("cold topology snapshot valid"),Scene->CaptureDivergenceSnapshot(true).IsCurrent());}
        Append(TEXT("cold.csv"),FString::Printf(TEXT("%s,%.12g,%.12g,%d\n"),*Manager->GetWorldIdentity().ToString(EGuidFormats::Digits),(TopologyStart-Cold)*1000,(FPlatformTime::Seconds()-TopologyStart)*1000,Rebuilt.RegisteredEntities));
        for(int32 I=0;I<Count;++I)
        {
            auto* A=World->SpawnActor<AActor>();auto* S=NewObject<URGLidarSensorComponent>(A);A->SetRootComponent(S);
            S->bAutoStart=false;S->bAutomaticCaptureScheduling=false;S->StableSensorId=FGuid(0x10203040+I,0x50607080,0x90abcdef,0xfedcba09);
            S->HorizontalFieldOfViewDegrees=360;S->HorizontalResolutionDegrees=5;S->VerticalFieldOfViewDegrees=34;S->VerticalResolutionDegrees=2;
            S->MinimumRangeMeters=.01f;S->MaximumRangeMeters=100;S->ScanRateHz=10;S->FrameId=TEXT("map");S->bPublishWorldCoordinates=true;S->bUseOwnerActorNameAsNamespace=false;
            S->RegisterComponent();const FTransform P(FRotator(-4+(I%3)*4,I*36,-9+I*2),FVector(-7000+(I%5)*3500,I<5?-650:650,250+(I%3)*150));A->SetActorTransform(P);
            Sensors.Add(S);Initial.Add(P);
        }
    }
    void Stop(){Unified->WaitForPendingScan();for(auto* S:Sensors){S->WaitForPendingScan();S->StopSensor();}}
    ~FFixture(){Stop();for(auto* S:Sensors){if(IsValid(S->GetOwner()))S->GetOwner()->Destroy();}}
    bool Configure(int32 Route,int32 Repeat,const FString& Phase)
    {
        Stop();auto* C=GetMutableDefault<URGLUnifiedLidarSettings>();C->bEnableNoise=Noise;
        C->HorizontalBeamDivergenceDegrees=C->VerticalBeamDivergenceDegrees=Route==0?0:(Noise?.5f:.15f);
        C->DefaultIntensity=100;C->ReflectivityAlpha=.1f;C->ReturnMode=ERGLLidarReturnMode::First;C->bPublishPerSensorTopics=true;C->ScanRateOverrideHz=10;
        C->bUseDivergencePreprocessor=Route==2;C->DivergenceMethod=Variant-1;C->bDivergenceNativeCenterAxisOutput=Variant==1;
        Unified->ReloadSettings();Unified->bDivergenceDetailedTiming=!FParse::Param(FCommandLine::Get(),TEXT("RGLDvgCoarseOnly"));
        Unified->SetCaptureDiagnostics(false);Unified->SetSubsystemExecutionMode(ERGLUnifiedSubsystemExecutionMode::Asynchronous);
        Unified->SetDivergencePreprocessor(Route==2,Variant==1?ERGLDivergenceMethod::NativeReference:ERGLDivergenceMethod::MeshGuided,
            static_cast<EMeshGuidedPath>(MeshPath));
        const uint64 Seeds[3]={104729,130363,155921};
        for(int32 I=0;I<Sensors.Num();++I)
        {
            auto* S=Sensors[I];const int32 G=Count==4?I:(I==9?3:I/3);
            const float AR[4]={.1f,3,10,0},HP[4]={.05f,.15f,.35f,0},D[4]={.01f,.03f,.08f,0};
            S->ExperimentSeed=Seeds[Repeat%3];S->bEnableNoise=Noise && G!=3;S->bEnableAngularHitpointNoise=Noise && G!=3;
            S->AngularNoiseMeanDegrees=0;S->HorizontalAngularNoiseStdDevDegrees=S->VerticalAngularNoiseStdDevDegrees=AR[G];
            S->HitpointAngularMeanDegrees=.01f;S->HorizontalHitpointStdDevDegrees=S->VerticalHitpointStdDevDegrees=HP[G];
            S->DistanceNoiseMeanMeters=.005f;S->DistanceNoiseStdDevBaseMeters=D[G];S->DistanceNoiseStdDevRisePerMeter=.002f;
            S->HorizontalBeamDivergenceDegrees=S->VerticalBeamDivergenceDegrees=C->HorizontalBeamDivergenceDegrees;S->bEnableDivergence=Route!=0;
            S->ReturnMode=ERGLLidarReturnMode::First;S->bCaptureDiagnostics=false;S->DefaultIntensity=100;S->ReflectivityAlpha=.1f;
            if(Variant==2 && MeshBudget>=0) S->DivergenceMaxSupplementalSamples=MeshBudget;
            S->ExecutionMode=ERGLSensorExecutionMode::Unified;S->GetOwner()->SetActorTransform(Initial[I]);
            S->TopicName=FString::Printf(TEXT("/rgl/divergence/retest/v%d/%s/sensor_%02d/points"),Variant,*Phase,I);
            if(!S->StartSensor()){Test->AddError(TEXT("retest sensor startup failed"));return false;}
        }
        FString Topics;for(int32 I=0;I<Sensors.Num();++I){if(I)Topics+=TEXT(",");Topics+=TEXT("\"")+Sensors[I]->TopicName+TEXT("\"");}
        return FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"phase\":\"%s\",\"topics\":[%s],\"sensors\":%d}"),*Phase,*Topics,Count),*(Raw()/TEXT("phase.json")));
    }
    void Capture(double Elapsed)
    {
        if (!bStaticGate)
        {
            const double P=FMath::Fmod(Elapsed,4.0),Offset=500*(P<=2?P:4-P);
            for(int32 I=0;I<Sensors.Num();++I){auto Pose=Initial[I];Pose.AddToTranslation(FVector(Offset,0,0));Sensors[I]->GetOwner()->SetActorTransform(Pose);}
        }
        Unified->CaptureNowForTest();
    }
    void Export(const FString& Prefix)
    {
        Stop();FString Lines;
        if (bStaticGate && Prefix.EndsWith(TEXT("route2")))
        {
            const auto& Returns=Unified->GetLastDivergenceExecution().Returns;
            Test->TestTrue(TEXT("static gate contains actual selected returns"), !Returns.IsEmpty());
            FString Selected=TEXT("sensor,local_ray,sample,slot,type,entity,range,intensity,actual_x,actual_y,actual_z,output_x,output_y,output_z\n");
            for (const auto& Return : Returns)
            {
                const auto& H=Return.Candidate;
                Selected+=FString::Printf(TEXT("%s,%d,%d,%d,%u,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n"),
                    *H.Key.StableSensorId.ToString(EGuidFormats::Digits), H.Key.LocalRayIndex, H.Key.SampleIndex,
                    Return.ReturnOccurrence, static_cast<uint32>(Return.ReturnType), H.EntityId, H.DistanceMeters, H.Intensity,
                    H.ActualWorldMeters.value[0], H.ActualWorldMeters.value[1], H.ActualWorldMeters.value[2],
                    Return.OutputWorldMeters.value[0], Return.OutputWorldMeters.value[1], Return.OutputWorldMeters.value[2]);
            }
            Test->TestTrue(TEXT("selected return file saved"), FFileHelper::SaveStringToFile(Selected, *(Raw()/TEXT("selected-returns.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
        }
        for(const auto& M:Manager->GetMetrics())
        {
            const auto& K=M.Context;if(!K.Tag.StartsWith(Prefix))continue;const auto& T=M.Timing;
            if(M.Status==TEXT("completed") && Unified->bDivergenceDetailedTiming)
            {
                Test->TestTrue(TEXT("GPU query service span positive"),T.QueryGpuSpanMs>0 && T.QueryCpuMs>=0);
                Test->TestTrue(TEXT("publish service partition valid"),T.PublishGpuSpanMs>0 && T.PublishCpuMs>=0 && FMath::Abs(T.PublishMs-T.PublishCpuMs-T.PublishGpuSpanMs)<.001);
                if(T.DivergenceBuildMs>0)
                {
                    Test->TestTrue(TEXT("explicit query CPU/GPU partition closes"),FMath::Abs(T.ReadbackMs-T.QueryCpuMs-T.QueryGpuSpanMs)<.001);
                    Test->TestTrue(TEXT("probe plus supplemental GPU service spans close"),FMath::Abs(T.QueryGpuSpanMs-T.ProbeGpuSpanMs-T.SupplementalGpuSpanMs)<.001);
                }
            }
            TArray<FString> V={Prefix,K.Tag,K.WorldId.ToString(EGuidFormats::Digits),FString::FromInt(K.SensorId),K.StableSensorId.ToString(EGuidFormats::Digits),FString::Printf(TEXT("%llu"),K.Sequence),M.Status};
            const double Values[]={K.RequestedSeconds,T.ReadySeconds,T.PrepareMs,T.QueueMs,T.ExecuteMs,T.SubmitMs,T.ReadbackMs,T.PostprocessMs,T.PublishMs,
                T.SnapshotStartSeconds,T.SnapshotEndSeconds,T.WorkerStartSeconds,T.NativeAcquiredSeconds,T.GraphPrepareMs,T.QueryInputMs,T.QuerySubmitMs,T.QueryWaitMs,T.QueryReadbackMs,T.QueryMapMs,T.QueryDestroyMs,T.DivergenceBuildMs,T.DivergenceSelectMs,T.NativePostNoiseMs,
                T.MeshValidateMs,T.MeshBoundsMs,T.MeshTraverseMs,T.MeshSortMs,T.MeshClipMs,T.MeshEmitMs,
                T.QueryGpuSpanMs,T.QueryCpuMs,T.ProbeGpuSpanMs,T.SupplementalGpuSpanMs,T.PublishGpuSpanMs,T.PublishCpuMs,
                T.DivergenceValidateMs,T.DivergenceProbePrepareMs,T.DivergenceProbeIndexMs,T.DivergenceSceneClockMs,
                T.DivergenceResultPackMs,T.PublishLockWaitMs};
            for(double X:Values){V.Add(FString::Printf(TEXT("%.17g"),X));}
            for(int64 X:{T.MeshVisitedNodes,T.MeshVisitedTriangles,T.MeshClippedTriangles,T.MeshNonemptyClips,T.MeshProposals}){V.Add(FString::Printf(TEXT("%lld"),X));}
            V.Add(FString::FromInt(T.Points));V.Add(FString::FromInt(T.QueryBatches));V.Add(FString::FromInt(T.SubmittedRays));V.Add(FString::Printf(TEXT("%llu"),K.ExperimentSeed));
            Lines+=FString::Join(V,TEXT(","))+TEXT("\n");
            if(M.Status==TEXT("failed")){Test->AddError(TEXT("retest actual capture failed"));}
        }
        Append(TEXT("captures.csv"),Lines);
    }
};
class FPerformance : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;TUniquePtr<FFixture> Fixture;FString Mode,Phase;int32 Index,End,NextTick=0;
    bool bMeshCpuOnly;
    bool bTraceEnabled=false,bTraceRegionOpen=false;
    double Start=0,ConfiguredAt=0;bool Configured=false;double Warm=10,Measure=30;int32 Route=0;
public:
    FPerformance(FAutomationTestBase* T,const FString& W,int32 First,int32 Last,bool bInMeshCpuOnly)
        :Test(T),Mode(W),Index(First),End(Last),bMeshCpuOnly(bInMeshCpuOnly)
    {bTraceEnabled=FParse::Param(FCommandLine::Get(),TEXT("RGLInsightsTrace"));if(FParse::Param(FCommandLine::Get(),TEXT("RGLDvgGate"))){Warm=1;Measure=3;}}
    ~FPerformance(){if(bTraceRegionOpen){TRACE_END_REGION(TEXT("RGL_Measure"));}}
    bool Update() override
    {
        if(!GEditor->PlayWorld || !FPaths::FileExists(Raw()/TEXT("subscriber-ready.json")))return false;
        if(!Fixture)Fixture=MakeUnique<FFixture>(Test);
        if(Test->HasAnyErrors())return true;
        if(!Configured)
        {
            const int32 Repeat=bMeshCpuOnly?Index:Index/3;
            Route=bMeshCpuOnly?2:(Index%3+Repeat)%3;
            Phase=FString::Printf(TEXT("%s_r%d_route%d"),*Mode,Repeat,Route);
            const double Transition=FPlatformTime::Seconds();if(!Fixture->Configure(Route,Repeat,Phase))return true;
            ConfiguredAt=FPlatformTime::Seconds();Append(TEXT("transitions.csv"),FString::Printf(TEXT("%s,%.17g,%.17g\n"),*Phase,Transition,ConfiguredAt));Configured=true;
            FFileHelper::SaveStringToFile(Phase,*(Raw()/TEXT("progress.txt")));
        }
        if(Start==0)
        {
            FString Ack;FFileHelper::LoadFileToString(Ack,*(Raw()/TEXT("phase-ready.txt")));
            if(Ack!=Phase){if(FPlatformTime::Seconds()-ConfiguredAt>60){Test->AddError(TEXT("subscriber phase readiness timeout"));return true;}return false;}
            Start=FPlatformTime::Seconds();NextTick=0;
        }
        Fixture->Unified->PollCaptureCompletion();const double Now=FPlatformTime::Seconds(),Elapsed=Now-Start;
        if(bTraceEnabled && !bTraceRegionOpen && Elapsed>=Warm && Elapsed<Warm+Measure)
        {TRACE_BEGIN_REGION(TEXT("RGL_Measure"));bTraceRegionOpen=true;}
        if(Elapsed<Warm+Measure)
        {
            const int32 Due=FMath::FloorToInt(Elapsed*10);
            if(Due>=NextTick)
            {
                // Never burst backdated requests to disguise a Game Thread stall as sustained 10Hz.
                const int32 Skipped=Due-NextTick;NextTick=Due+1;
                Fixture->Manager->MeasurementTag=Phase+(Elapsed<Warm?TEXT("_warmup"):TEXT("_measure"));
                const double Before=FPlatformTime::Seconds();Fixture->Capture(Elapsed);
                Append(TEXT("requests.csv"),FString::Printf(TEXT("%s,%d,%.17g,%.17g,%.17g,%d\n"),*Phase,Due,Start+Due*.1,Before,FPlatformTime::Seconds(),Skipped));
            }
            return false;
        }
        if(bTraceRegionOpen){TRACE_END_REGION(TEXT("RGL_Measure"));bTraceRegionOpen=false;}
        Fixture->Export(Phase);
        Append(TEXT("boundaries.csv"),FString::Printf(TEXT("%s,%s,%.17g,%.17g,%.17g,%.17g,%d\n"),*Phase,*Fixture->Manager->GetWorldIdentity().ToString(EGuidFormats::Digits),Start,Start+Warm,Start+Warm+Measure,FPlatformTime::Seconds(),NextTick));
        Start=0;Configured=false;++Index;
        if(Index<End && !Test->HasAnyErrors())return false;
        Fixture.Reset();return true;
    }
};
class FWaitEnd : public IAutomationLatentCommand
{bool Update() override{return !GEditor->PlayWorld;}};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLDvgRetestPerformance,"GP.Experiments.DivergenceRetest",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLDvgRetestPerformance::RunTest(const FString&)
{
    using namespace RGLDivergenceRetest;const FString D=Raw();if(D.IsEmpty()){AddError(TEXT("RGLDvgRetestRaw required"));return false;}
    FString Mode;FParse::Value(FCommandLine::Get(),TEXT("RGLDvgWorld="),Mode);if(Mode!=TEXT("keep") && Mode!=TEXT("recreate")){AddError(TEXT("keep/recreate required"));return false;}
    int32 MeshPath = 0;
    FParse::Value(FCommandLine::Get(), TEXT("RGLDvgMeshPath="), MeshPath);
    if (MeshPath == static_cast<int32>(EMeshGuidedPath::EllipticalCone))
    {
        const FString ConeModeFile = D / TEXT("cone-mode.txt");
        if (FPaths::FileExists(ConeModeFile) ||
            !FFileHelper::SaveStringToFile(FString::FromInt(RGLDivergenceOptimization::GetConeMask()), *ConeModeFile))
        {
            AddError(TEXT("Could not record the effective EllipticalCone optimization mask"));
            return false;
        }
    }
    const TMap<FString,FString> Headers={
        {TEXT("cold.csv"),TEXT("world_id,scene_rebuild_ms,topology_snapshot_ms,entities\n")},
        {TEXT("transitions.csv"),TEXT("phase,transition_start,path_ready\n")},
        {TEXT("requests.csv"),TEXT("phase,tick,nominal_seconds,actual_seconds,dispatch_done_seconds,skipped_slots\n")},
        {TEXT("boundaries.csv"),TEXT("phase,world_id,start,measure_start,measure_end,drained,next_tick\n")},
        {TEXT("captures.csv"),TEXT("phase,tag,world_id,sensor_id,guid,sequence,status,requested_seconds,ready_seconds,prepare_ms,queue_ms,execute_ms,submit_ms,readback_ms,postprocess_ms,publish_ms,snapshot_start,snapshot_end,worker_start,native_acquired,graph_prepare_ms,query_input_ms,query_submit_ms,query_wait_ms,query_readback_ms,query_map_ms,query_destroy_ms,divergence_build_ms,divergence_select_ms,native_post_noise_ms,mesh_validate_ms,mesh_bounds_ms,mesh_traverse_ms,mesh_sort_ms,mesh_clip_ms,mesh_emit_ms,query_gpu_span_ms,query_cpu_ms,probe_gpu_span_ms,supplemental_gpu_span_ms,publish_gpu_span_ms,publish_cpu_ms,divergence_validate_ms,divergence_probe_prepare_ms,divergence_probe_index_ms,divergence_scene_clock_ms,divergence_result_pack_ms,publish_lock_wait_ms,mesh_visited_nodes,mesh_visited_triangles,mesh_clipped_triangles,mesh_nonempty_clips,mesh_proposals,points,query_batches,submitted_rays,seed\n")}};
    for(const auto& H:Headers){if(FPaths::FileExists(D/H.Key)){AddError(TEXT("raw overwrite forbidden"));return false;}Append(H.Key,H.Value);}
    const bool Gate=FParse::Param(FCommandLine::Get(),TEXT("RGLDvgGate"));
    const bool bMeshCpuOnly=FParse::Param(FCommandLine::Get(),TEXT("RGLDvgMeshCpuProfile"));
    int32 SingleRepeat=INDEX_NONE;
    if(FParse::Value(FCommandLine::Get(),TEXT("RGLDvgRepeatIndex="),SingleRepeat) &&
        (Gate || !bMeshCpuOnly || !FParse::Param(FCommandLine::Get(),TEXT("RGLDvgProfile")) || Mode!=TEXT("recreate") || SingleRepeat<0 || SingleRepeat>2))
    {AddError(TEXT("single repeat index requires CPU mesh recreate profile and index 0..2"));return false;}
    const int32 RepeatCount=Gate || FParse::Param(FCommandLine::Get(),TEXT("RGLDvgProfile"))?1:3;
    const int32 Conditions=bMeshCpuOnly?RepeatCount:3*RepeatCount;
    auto* Defaults=GetMutableDefault<URGLUnifiedLidarSettings>();Defaults->bUseDivergencePreprocessor=false;
    FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/RGLBenchmarks/Maps/LV_RGL_04_StreetCanyon"));
    UWorld* W=GEditor->GetEditorWorldContext().World();for(TActorIterator<AActor> It(W);It;++It){TInlineComponentArray<URGLidarSensorComponent*> Sensors(*It);for(auto* S:Sensors){S->bAutoStart=false;S->StopSensor();}}
    for(int32 I=0;I<(Mode==TEXT("keep")?1:Conditions);++I)
    {
        ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(true));
        const int32 Begin=SingleRepeat==INDEX_NONE?I:SingleRepeat;
        FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FPerformance>(this,Mode,Begin,Mode==TEXT("keep")?Conditions:Begin+1,bMeshCpuOnly));
        ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FWaitEnd>());
    }
    return true;
}
#endif
