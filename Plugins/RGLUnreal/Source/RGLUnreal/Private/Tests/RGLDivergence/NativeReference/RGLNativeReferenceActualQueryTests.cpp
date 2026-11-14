#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeLock.h"
#include "RGLUnrealModule.h"
#include "RGLDivergenceRuntime.h" // Available in the current uncommitted main runtime.
#include "RGLDivergence/NativeReference/RGLNativeDivergenceReference.h"

namespace RGLNativeReferenceActualQuery
{
struct FFixture
{
    rgl_mesh_t Mesh = nullptr;
    rgl_entity_t Entity = nullptr;
    rgl_node_t Rays = nullptr, Ranges = nullptr, Trace = nullptr, Yield = nullptr;
    ~FFixture()
    {
        if (Rays) { rgl_graph_destroy(Rays); }
        if (Entity) { rgl_entity_destroy(Entity); }
        if (Mesh) { rgl_mesh_destroy(Mesh); }
    }
};

bool Check(FAutomationTestBase& Test, rgl_status_t Status, const TCHAR* Where)
{
    if (Status == RGL_SUCCESS) { return true; }
    const char* Error = nullptr;
    rgl_get_last_error_string(&Error);
    Test.AddError(FString::Printf(TEXT("%s: %s"), Where, Error ? UTF8_TO_TCHAR(Error) : TEXT("unknown RGL error")));
    return false;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferenceActualQueryTest,
    "RGL.Divergence.NativeReference.Retest.ActualQuery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRGLNativeReferenceActualQueryTest::RunTest(const FString& Parameters)
{
    using namespace RGLNativeReferenceActualQuery;
    if (!TestTrue(TEXT("native library available"), FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())) { return false; }
    FScopeLock Lock(&RGLNativeMutex());
    FFixture F; // Destroy owned graph/entity/mesh before releasing the global mutex.
    constexpr int32 EntityId = 198765432; // Native API requires ID < 2^28.
    // Large plane x=20 m; off-origin forward +X ray intersects analytically at 18 m.
    // A -X ray is a miss only in a clean, standalone RGL scene.
    const rgl_vec3f Vertices[] = {{{20,-50,-50}},{{20,50,-50}},{{20,50,50}},{{20,-50,50}}};
    const rgl_vec3i Triangles[] = {{{0,1,2}},{{0,2,3}}};
    if (!Check(*this, rgl_mesh_create(&F.Mesh, Vertices, 4, Triangles, 2), TEXT("plane mesh")) ||
        !Check(*this, rgl_entity_create(&F.Entity, nullptr, F.Mesh), TEXT("plane entity")) ||
        !Check(*this, rgl_entity_set_id(F.Entity, EntityId), TEXT("plane id"))) { return false; }

    TArray<FRGLDivergenceRay> Input;
    FRGLDivergenceRay Forward;
    Forward.Capture.StableSensorId = FGuid(11,22,33,44);
    Forward.Capture.SensorId = 7; Forward.Capture.Sequence = 19;
    Forward.LocalRayIndex = 9;
    Forward.Pose = {{{0,0,1,2},{1,0,0,1},{0,1,0,2}}};
    Forward.Range = {{0.1f,50.f}};
    Forward.Settings.Method = ERGLDivergenceMethod::NativeReference;
    Forward.Settings.HorizontalDegrees = Forward.Settings.VerticalDegrees = 0.15;
    Forward.Settings.bNativeReturnCompatibility = true;
    Forward.Settings.bNativeCenterAxisOutput = true;
    Input.Add(Forward);
    FRGLDivergenceRay Back = Forward;
    Back.LocalRayIndex = 10;
    Back.Pose = {{{0,0,-1,2},{-1,0,0,1},{0,1,0,2}}};
    Input.Add(Back);

    const rgl_mat3x4f NativeRays[] = {Input[0].Pose,Input[1].Pose};
    const rgl_vec2f Ranges[] = {Input[0].Range,Input[1].Range};
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32,RGL_FIELD_DISTANCE_F32,RGL_FIELD_INTENSITY_F32,
        RGL_FIELD_IS_HIT_I32,RGL_FIELD_RAY_IDX_U32,RGL_FIELD_RETURN_TYPE_U8,RGL_FIELD_ENTITY_ID_I32};
    if (!Check(*this, rgl_node_rays_from_mat3x4f(&F.Rays,NativeRays,2),TEXT("native rays")) ||
        !Check(*this, rgl_node_rays_set_range(&F.Ranges,Ranges,2),TEXT("native ranges")) ||
        !Check(*this, rgl_node_raytrace(&F.Trace,nullptr),TEXT("native trace")) ||
        !Check(*this, rgl_node_raytrace_configure_beam_divergence(F.Trace,FMath::DegreesToRadians(.15f),FMath::DegreesToRadians(.15f)),TEXT("native divergence")) ||
        !Check(*this, rgl_node_raytrace_configure_default_intensity(F.Trace,100.f),TEXT("native intensity")) ||
        !Check(*this, rgl_node_raytrace_configure_reflectivity_alpha(F.Trace,.1f),TEXT("native reflectivity")) ||
        !Check(*this, rgl_node_points_yield(&F.Yield,Fields,UE_ARRAY_COUNT(Fields)),TEXT("native yield")) ||
        !Check(*this, rgl_graph_node_add_child(F.Rays,F.Ranges),TEXT("rays to ranges")) ||
        !Check(*this, rgl_graph_node_add_child(F.Ranges,F.Trace),TEXT("ranges to trace")) ||
        !Check(*this, rgl_graph_node_add_child(F.Trace,F.Yield),TEXT("trace to yield"))) { return false; }

    auto Live = RGLSceneGeneration();
    FRGLDivergenceSceneSnapshot Scene; Scene.LiveGeneration=Live; Scene.Generation=Live->load();
    FRGLDivergenceNativeNoise Noise;
    const ERGLLidarReturnMode Modes[] = {ERGLLidarReturnMode::First,ERGLLidarReturnMode::Last,
        ERGLLidarReturnMode::Second,ERGLLidarReturnMode::Strongest,ERGLLidarReturnMode::FirstLast,
        ERGLLidarReturnMode::FirstSecond,ERGLLidarReturnMode::FirstStrongest,
        ERGLLidarReturnMode::LastStrongest,ERGLLidarReturnMode::StrongestSecondStrongest};
    for (const auto Mode : Modes)
    {
        for (auto& Ray : Input) { Ray.Settings.ReturnMode=Mode; }
        if (!Check(*this,rgl_node_raytrace_configure_return_mode(F.Trace,RGLLidarReturnMode::ToNative(Mode)),TEXT("native return mode")) ||
            !Check(*this,rgl_graph_run(F.Rays),TEXT("native run"))) { return false; }
        int32 Count=0,Bytes=0;
        if (!Check(*this,rgl_graph_get_result_size(F.Yield,Fields[0],&Count,&Bytes),TEXT("native result size"))) { return false; }
        const int32 Slots=RGLLidarReturnMode::IsDual(Mode)?2:1;
        if (!TestEqual(TEXT("native dense slots"),Count,2*Slots)) { return false; }
        TArray<rgl_vec3f> XYZ; TArray<float> Distance,Intensity;
        TArray<int32> Hit,Entity; TArray<uint32> Index; TArray<uint8> Type;
        XYZ.SetNum(Count); Distance.SetNum(Count); Intensity.SetNum(Count); Hit.SetNum(Count);
        Entity.SetNum(Count); Index.SetNum(Count); Type.SetNum(Count);
        if (!Check(*this,rgl_graph_get_result_data(F.Yield,Fields[0],XYZ.GetData()),TEXT("native xyz")) ||
            !Check(*this,rgl_graph_get_result_data(F.Yield,Fields[1],Distance.GetData()),TEXT("native distance")) ||
            !Check(*this,rgl_graph_get_result_data(F.Yield,Fields[2],Intensity.GetData()),TEXT("native intensity read")) ||
            !Check(*this,rgl_graph_get_result_data(F.Yield,Fields[3],Hit.GetData()),TEXT("native hit")) ||
            !Check(*this,rgl_graph_get_result_data(F.Yield,Fields[4],Index.GetData()),TEXT("native ray index")) ||
            !Check(*this,rgl_graph_get_result_data(F.Yield,Fields[5],Type.GetData()),TEXT("native return type")) ||
            !Check(*this,rgl_graph_get_result_data(F.Yield,Fields[6],Entity.GetData()),TEXT("native entity"))) { return false; }
        FRGLDivergenceExecution Result;
        if (!TestTrue(FString::Printf(TEXT("actual CPU query, mode %d: %s"),(int32)Mode,*Result.Error),
                FRGLDivergenceRuntime::Execute(Input,Scene,Noise,Result))) { return false; }
        if (!TestEqual(TEXT("58 slots for each input ray"),Result.RawSamples.Num(),116) ||
            !TestEqual(TEXT("only forward ray returns"),Result.Returns.Num(),Slots)) { return false; }
        TArray<FRGLNativeReferenceHit> Ordered; Ordered.SetNum(58);
        TBitArray<> Seen(false,58);
        for (const auto& H : Result.RawSamples)
        {
            if (H.Key.OriginalGlobalIndex!=0) { continue; }
            const int32 S=H.Key.SampleIndex;
            if (!TestTrue(TEXT("sample index unique and in bounds"),S>=0 && S<58 && !Seen[S])) { return false; }
            Seen[S]=true;
            Ordered[S]={H.bHit,H.bIntensityValid,H.DistanceMeters,H.Intensity,
                FVector(H.ActualWorldMeters.value[0],H.ActualWorldMeters.value[1],H.ActualWorldMeters.value[2])};
        }
        for (int32 S=0;S<58;++S) { if (!TestTrue(TEXT("all forward samples present"),Seen[S])) { return false; } }
        FRGLNativeReferenceSelection Strict;
        if (!TestTrue(TEXT("strict reducer accepts real candidates"),FRGLNativeDivergenceReference::Reduce(Ordered,Strict))) { return false; }
        int32 PerRay[2]={0,0};
        for (int32 I=0; I<Count; ++I)
        {
            if (!TestTrue(TEXT("native ray index in range"),Index[I]<2)) { return false; }
            const int32 Ray=(int32)Index[I], Occurrence=PerRay[Ray]++;
            if (Ray==1) { TestEqual(TEXT("reverse ray misses clean scene"),Hit[I],0); continue; }
            if (!TestTrue(TEXT("forward native hit fixture plane"),Hit[I]!=0 && Entity[I]==EntityId)) { return false; }
            if (!TestTrue(TEXT("native slot index in bounds"),Occurrence<Result.Returns.Num())) { return false; }
            const auto& Ret=Result.Returns[Occurrence];
            TestEqual(TEXT("return occurrence"),Ret.ReturnOccurrence,Occurrence);
            TestEqual(TEXT("native return type"),Ret.ReturnType,Type[I]);
            TestEqual(TEXT("capture key GUID"),Ret.Candidate.Key.StableSensorId,Forward.Capture.StableSensorId);
            TestEqual(TEXT("capture sequence"),Ret.Candidate.Key.CaptureSequence,Forward.Capture.Sequence);
            TestEqual(TEXT("sensor id"),Ret.Candidate.Key.SensorId,Forward.Capture.SensorId);
            TestEqual(TEXT("global source ray"),Ret.Candidate.Key.OriginalGlobalIndex,0);
            TestEqual(TEXT("local ray"),Ret.Candidate.Key.LocalRayIndex,Forward.LocalRayIndex);
            TestTrue(TEXT("sample key range"),Ret.Candidate.Key.SampleIndex>=0 && Ret.Candidate.Key.SampleIndex<58);
            int32 StrictSample=INDEX_NONE;
            switch (Ret.ReturnType)
            {
            case RGL_RETURN_TYPE_FIRST: StrictSample=Strict.First; break;
            case RGL_RETURN_TYPE_SECOND: StrictSample=Strict.Second; break;
            case RGL_RETURN_TYPE_LAST: StrictSample=Strict.Last; break;
            case RGL_RETURN_TYPE_STRONGEST: StrictSample=Strict.Strongest; break;
            case RGL_RETURN_TYPE_SECOND_STRONGEST: StrictSample=Strict.SecondStrongest; break;
            default: AddError(TEXT("unexpected return type")); return false;
            }
            TestEqual(TEXT("strict source reducer selected sample"),Ret.Candidate.Key.SampleIndex,StrictSample);
            TestEqual(TEXT("actual entity"),Ret.Candidate.EntityId,EntityId);
            TestTrue(TEXT("distance tolerance 1mm"),FMath::Abs(Ret.Candidate.DistanceMeters-Distance[I])<=.001f);
            TestTrue(TEXT("intensity tolerance .01"),FMath::Abs(Ret.Candidate.Intensity-Intensity[I])<=.01f);
            for (int32 Axis=0; Axis<3; ++Axis)
            { TestTrue(TEXT("native center-axis XYZ tolerance 2mm/component"),FMath::Abs(Ret.OutputWorldMeters.value[Axis]-XYZ[I].value[Axis])<=.002f); }
            TestTrue(TEXT("real intersection lies on plane"),FMath::Abs(Ret.Candidate.ActualWorldMeters.value[0]-20.f)<=.001f);
            if (Mode==ERGLLidarReturnMode::First)
            { TestTrue(TEXT("analytic first plane distance 18m"),FMath::Abs(Distance[I]-18.f)<=.001f); }
        }
        TestEqual(TEXT("forward slot count"),PerRay[0],Slots);
        TestEqual(TEXT("reverse slot count"),PerRay[1],Slots);
        const auto Before=Result.Returns;
        if (!TestTrue(TEXT("explicit repeat Select succeeds"),FRGLDivergenceRuntime::Select(Input,Result))) { return false; }
        if (!TestEqual(TEXT("repeat Select count"),Result.Returns.Num(),Before.Num())) { return false; }
        for (int32 I=0;I<Before.Num();++I)
        { TestEqual(TEXT("repeat Select sample identity"),Result.Returns[I].Candidate.Key.SampleIndex,Before[I].Candidate.Key.SampleIndex); }
    }
    return !HasAnyErrors();
}
#endif
