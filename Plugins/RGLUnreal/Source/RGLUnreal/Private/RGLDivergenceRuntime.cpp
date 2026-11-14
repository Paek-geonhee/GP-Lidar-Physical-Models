#include "RGLDivergenceRuntime.h"
#include "RGLDivergence/RGLDivergenceOptimization.h"
#include "RGLDivergence/NativeReference/RGLNativeDivergenceReference.h"
#include "RGLDivergence/SpacingAdaptive/RGLSpacingAdaptive.h"
#include "Async/ParallelFor.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeExit.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

TSharedPtr<std::atomic<uint64>,ESPMode::ThreadSafe> RGLSceneGeneration()
{
    static auto Value=MakeShared<std::atomic<uint64>,ESPMode::ThreadSafe>(1);
    return Value;
}
namespace
{
FVector V(const rgl_vec3f& P){return FVector(P.value[0],P.value[1],P.value[2]);}
rgl_vec3f R(const FVector& P){return {{(float)P.X,(float)P.Y,(float)P.Z}};}
FVector Column(const rgl_mat3x4f& P,int32 C){return FVector(P.value[0][C],P.value[1][C],P.value[2][C]);}
FVector FlipY(const FVector& P){return FVector(P.X,-P.Y,P.Z);}
FRGLNativeReferencePose Reference(const rgl_mat3x4f& P)
{return {Column(P,3),Column(P,0),Column(P,1),Column(P,2)};}
rgl_mat3x4f Aim(const rgl_mat3x4f& P,FVector D,bool Normalize=true)
{
    const FVector Unit=D.GetSafeNormal();if(Normalize){D=Unit;}FVector X=(Column(P,0)-Unit*FVector::DotProduct(Column(P,0),Unit)).GetSafeNormal();
    if(X.IsNearlyZero()){X=FVector::CrossProduct(FVector::UpVector,Unit).GetSafeNormal();}
    const FVector Y=FVector::CrossProduct(Unit,X).GetSafeNormal();const FVector O=Column(P,3);
    return {{{(float)X.X,(float)Y.X,(float)D.X,(float)O.X},{(float)X.Y,(float)Y.Y,(float)D.Y,(float)O.Y},{(float)X.Z,(float)Y.Z,(float)D.Z,(float)O.Z}}};
}
struct FRequest
{
    rgl_mat3x4f Pose;int32 Original=0,Sample=0,Round=0;
    FString MeshAssetPath;uint64 MeshGeneration=0;int32 TriangleIndex=INDEX_NONE;
    FVector TargetWorldCm=FVector::ZeroVector;FVector2D PlaneMeters=FVector2D::ZeroVector;
};

void AccumulateMeshProfile(FMeshGuidedProfile& Total, const FMeshGuidedProfile& Profile)
{
    Total.ValidateMs += Profile.ValidateMs;
    Total.BoundsMs += Profile.BoundsMs;
    Total.TraverseMs += Profile.TraverseMs;
    Total.SortMs += Profile.SortMs;
    Total.ClipMs += Profile.ClipMs;
    Total.CentroidEmitMs += Profile.CentroidEmitMs;
    Total.VisitedNodes += Profile.VisitedNodes;
    Total.VisitedTriangles += Profile.VisitedTriangles;
    Total.ClippedTriangles += Profile.ClippedTriangles;
    Total.NonemptyClips += Profile.NonemptyClips;
    Total.Proposals += Profile.Proposals;
}
struct FNativeAngles
{
    double H=0,V=0;
    bool operator==(const FNativeAngles& Other) const {return H==Other.H && V==Other.V;}
    friend uint32 GetTypeHash(const FNativeAngles& A){return HashCombineFast(::GetTypeHash(A.H),::GetTypeHash(A.V));}
};
struct FOriginalRayKey
{
    FGuid StableSensorId;
    uint64 CaptureSequence;
    int32 LocalRayIndex;
    bool operator==(const FOriginalRayKey& Other) const
    {
        return StableSensorId == Other.StableSensorId && CaptureSequence == Other.CaptureSequence && LocalRayIndex == Other.LocalRayIndex;
    }
    friend uint32 GetTypeHash(const FOriginalRayKey& Key)
    {
        return HashCombineFast(HashCombineFast(GetTypeHash(Key.StableSensorId), ::GetTypeHash(Key.CaptureSequence)), ::GetTypeHash(Key.LocalRayIndex));
    }
};
struct FGraph
{
    rgl_node_t Rays=nullptr,Rings=nullptr,Ranges=nullptr,H=nullptr,V=nullptr,Trace=nullptr,Yield=nullptr;
    void Destroy()
    {
        // Partial construction can leave nodes disconnected from the root.
        for(auto Node:{Rays,Rings,Ranges,H,V,Trace,Yield})
        {bool Alive=false;if(Node && rgl_node_is_alive(Node,&Alive)==RGL_SUCCESS && Alive){rgl_graph_destroy(Node);}}
        Rays=Rings=Ranges=H=V=Trace=Yield=nullptr;
    }
    ~FGraph(){Destroy();}
};
bool Query(const TArray<FRGLDivergenceRay>& Base,const TArray<FRequest>& Requests,
    const FRGLDivergenceNativeNoise& Native,bool Angular,FRGLDivergenceExecution& Out,TArray<rgl_mat3x4f>* Poses=nullptr)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Divergence_Query);
    if(Requests.IsEmpty()){return true;}
    const double Begin=FPlatformTime::Seconds();FGraph G;TArray<rgl_mat3x4f> Input;TArray<rgl_vec2f> Ranges;TArray<int32> Rings;
    const bool Detailed=Native.bDetailedTiming;double Stage=Begin;
    const bool bQueryStorage = RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::QueryStorage);
    if (bQueryStorage) {Input.Reserve(Requests.Num()); Ranges.Reserve(Requests.Num()); Rings.Reserve(Requests.Num());}
    ON_SCOPE_EXIT {if(Detailed){const double T=FPlatformTime::Seconds();G.Destroy();Out.GraphDestroyMs+=(FPlatformTime::Seconds()-T)*1000;}};
    for(const auto& Q:Requests){Input.Add(Q.Pose);Ranges.Add(Base[Q.Original].Range);Rings.Add(Base[Q.Original].RingId);}
    if(Detailed){const double T=FPlatformTime::Seconds();Out.QueryInputMs+=(T-Stage)*1000;Stage=T;}
    auto Check=[&](rgl_status_t Status){if(Status==RGL_SUCCESS){return true;}const char* Error=nullptr;rgl_get_last_error_string(&Error);Out.Error=Error?UTF8_TO_TCHAR(Error):TEXT("native query failed");return false;};
    const rgl_field_t Fields[]={RGL_FIELD_XYZ_VEC3_F32,RGL_FIELD_DISTANCE_F32,RGL_FIELD_INTENSITY_F32,RGL_FIELD_IS_HIT_I32,RGL_FIELD_RAY_IDX_U32,RGL_FIELD_ENTITY_ID_I32,RGL_FIELD_NORMAL_VEC3_F32,RGL_FIELD_RAY_POSE_MAT3x4_F32};
    if(!Check(rgl_node_rays_from_mat3x4f(&G.Rays,Input.GetData(),Input.Num())) ||
       !Check(rgl_node_rays_set_ring_ids(&G.Rings,Rings.GetData(),Rings.Num())) ||
       !Check(rgl_node_rays_set_range(&G.Ranges,Ranges.GetData(),Ranges.Num())) ||
       !Check(rgl_node_raytrace(&G.Trace,nullptr)) || !Check(rgl_node_raytrace_configure_beam_divergence(G.Trace,0,0)) ||
       !Check(rgl_node_raytrace_configure_return_mode(G.Trace,RGL_RETURN_FIRST)) ||
       !Check(rgl_node_raytrace_configure_default_intensity(G.Trace,Native.DefaultIntensity)) ||
       !Check(rgl_node_raytrace_configure_reflectivity_alpha(G.Trace,Native.ReflectivityAlpha)) ||
       !Check(rgl_node_points_yield(&G.Yield,Fields,UE_ARRAY_COUNT(Fields))) ||
       !Check(rgl_graph_node_add_child(G.Rays,G.Rings)) || !Check(rgl_graph_node_add_child(G.Rings,G.Ranges))){return false;}
    if(Angular)
    {
        if(!Check(rgl_node_gaussian_noise_angular_ray(&G.H,Native.MeanRadians,Native.HorizontalStdRadians,RGL_AXIS_Y)) ||
           !Check(rgl_node_gaussian_noise_angular_ray(&G.V,Native.MeanRadians,Native.VerticalStdRadians,RGL_AXIS_X)) ||
           !Check(rgl_graph_node_add_child(G.Ranges,G.H)) || !Check(rgl_graph_node_add_child(G.H,G.V)) || !Check(rgl_graph_node_add_child(G.V,G.Trace))){return false;}
    }
    else if(!Check(rgl_graph_node_add_child(G.Ranges,G.Trace))){return false;}
    if(!Check(rgl_graph_node_add_child(G.Trace,G.Yield))){return false;}
    if(Detailed){const double T=FPlatformTime::Seconds();Out.GraphPrepareMs+=(T-Stage)*1000;Stage=T;}
    const double GpuBegin=Detailed?FPlatformTime::Seconds():0;
    if(!Check(rgl_graph_run(G.Rays))){return false;}
    if(Detailed){const double T=FPlatformTime::Seconds();Out.SubmitMs+=(T-Stage)*1000;Stage=T;}
    int32 Count=0,Bytes=0;if(!Check(rgl_graph_get_result_size(G.Yield,RGL_FIELD_XYZ_VEC3_F32,&Count,&Bytes)) || Count!=Requests.Num()){Out.Error=TEXT("explicit FIRST dense query count mismatch");return false;}
    if(Detailed){const double T=FPlatformTime::Seconds();Out.WaitMs+=(T-Stage)*1000;Stage=T;}
    TArray<rgl_vec3f> XYZ,Normals;TArray<float> Distance,Intensity;TArray<int32> Hit,Entity;TArray<uint32> Index;TArray<rgl_mat3x4f> ActualPoses;
    XYZ.SetNum(Count);Normals.SetNum(Count);Distance.SetNum(Count);Intensity.SetNum(Count);Hit.SetNum(Count);Entity.SetNum(Count);Index.SetNum(Count);ActualPoses.SetNum(Count);
    if(!Check(rgl_graph_get_result_data(G.Yield,Fields[0],XYZ.GetData())) || !Check(rgl_graph_get_result_data(G.Yield,Fields[1],Distance.GetData())) ||
       !Check(rgl_graph_get_result_data(G.Yield,Fields[2],Intensity.GetData())) || !Check(rgl_graph_get_result_data(G.Yield,Fields[3],Hit.GetData())) ||
       !Check(rgl_graph_get_result_data(G.Yield,Fields[4],Index.GetData())) || !Check(rgl_graph_get_result_data(G.Yield,Fields[5],Entity.GetData())) ||
       !Check(rgl_graph_get_result_data(G.Yield,Fields[6],Normals.GetData())) || !Check(rgl_graph_get_result_data(G.Yield,Fields[7],ActualPoses.GetData()))){return false;}
    double GpuSpanMs=0;
    if(Detailed)
    {
        const double T=FPlatformTime::Seconds();Out.FieldReadbackMs+=(T-Stage)*1000;Stage=T;
        GpuSpanMs=(T-GpuBegin)*1000;Out.QueryGpuSpanMs+=GpuSpanMs;
        if(Poses){Out.ProbeGpuSpanMs+=GpuSpanMs;}else{Out.SupplementalGpuSpanMs+=GpuSpanMs;}
    }
    TBitArray<> Seen(false,Count);if(Poses){Poses->SetNum(Count);}
    if (bQueryStorage) Out.RawSamples.Reserve(Out.RawSamples.Num() + Count);
    for(int32 J=0;J<Count;++J)
    {
        if(Index[J]>=(uint32)Count || Seen[Index[J]]){Out.Error=TEXT("invalid or duplicate emitted index");return false;}Seen[Index[J]]=true;
        const auto& Q=Requests[Index[J]];const auto& B=Base[Q.Original];FRGLDivergenceHit H;
        H.Key={B.Capture.StableSensorId,B.Capture.SensorId,B.LocalRayIndex,Q.Sample,Q.Round,Q.Original,B.Capture.Sequence};
        H.Method=B.Settings.Method;H.bDivergenceActive=B.Settings.bEnabled && (B.Settings.HorizontalDegrees>0 || B.Settings.VerticalDegrees>0);
        H.SubmittedPose=ActualPoses[J];H.TargetMeshAssetPath=Q.MeshAssetPath;H.TargetMeshGeneration=Q.MeshGeneration;
        H.TargetTriangleIndex=Q.TriangleIndex;H.TargetWorldCm=Q.TargetWorldCm;H.SamplingPlaneMeters=Q.PlaneMeters;
        H.bHit=Hit[J]!=0;H.bIntensityValid=H.bHit && FMath::IsFinite(Intensity[J]);H.ActualWorldMeters=XYZ[J];H.Normal=Normals[J];H.EntityId=Entity[J];H.DistanceMeters=Distance[J];H.Intensity=Intensity[J];
        if(H.bHit && (V(H.ActualWorldMeters).ContainsNaN() || !FMath::IsFinite(H.DistanceMeters) || H.DistanceMeters<0 || !H.bIntensityValid)){Out.Error=TEXT("invalid hit fields");return false;}
        if (bQueryStorage) Out.RawSamples.Add(MoveTemp(H)); else Out.RawSamples.Add(H);
        if(Poses){(*Poses)[Index[J]]=ActualPoses[J];}
    }
    const double End=FPlatformTime::Seconds();
    if(Detailed){Out.MappingMs+=(End-Stage)*1000;Out.QueryCpuMs+=(End-Begin)*1000-GpuSpanMs;}
    Out.QueryCount++;Out.EmittedRays+=Count;Out.TraceReadbackMs+=(End-Begin)*1000;return true;
}
FRGLSpacingSettings Spacing(const FRGLDivergenceSettings& S)
{FRGLSpacingSettings X;X.bEnabled=S.bEnabled;X.HorizontalFullDegrees=S.HorizontalDegrees;X.VerticalFullDegrees=S.VerticalDegrees;X.ReferenceRangeMeters=S.ReferenceRangeMeters;X.MaxCellDiameterMeters=S.CellDiameterMeters;X.RangeDiscontinuityMeters=S.RangeDiscontinuityMeters;X.MaxSupplementalSamples=S.MaxSupplementalSamples;X.MaxRefinementRounds=S.MaxRefinementRounds;return X;}
FRGLPhysicalRay Physical(const FRGLDivergenceRay& B)
{FRGLPhysicalRay X;X.DirectionSensorLocal=FVector::ForwardVector;X.MinimumRangeMeters=B.Range.value[0];X.MaximumRangeMeters=B.Range.value[1];X.SensorId=B.Capture.SensorId;X.StableSensorId=B.Capture.StableSensorId;X.CaptureSequence=B.Capture.Sequence;X.ExperimentSeed=B.Capture.ExperimentSeed;X.LocalRayIndex=B.LocalRayIndex;return X;}
}

int64 FRGLDivergenceRuntime::MaximumSampleCount(const TArray<FRGLDivergenceRay>& Rays)
{
    int64 Count=0;
    for(const auto& Ray:Rays)
    {
        const auto& S=Ray.Settings;
        if(!S.bEnabled || (S.HorizontalDegrees==0 && S.VerticalDegrees==0)){++Count;}
        else{Count+=S.Method==ERGLDivergenceMethod::NativeReference?58:1+int64(S.MaxSupplementalSamples);}
    }
    return Count;
}

bool FRGLDivergenceRuntime::Execute(const TArray<FRGLDivergenceRay>& Rays,const FRGLDivergenceSceneSnapshot& Scene,
    const FRGLDivergenceNativeNoise& Native,FRGLDivergenceExecution& Out)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Divergence_Execute);
    Out=FRGLDivergenceExecution();
    const double ValidateStart = Native.bDetailedTiming ? FPlatformTime::Seconds() : 0;
    auto Fail=[&](const TCHAR* Error){Out.Error=Error;Out.Returns.Reset();return false;};
    if(!Scene.IsCurrent()){return Fail(TEXT("stale Scene snapshot"));}
    const bool bSkipUnusedSpacing = RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::SpacingStorage);
    bool bHasSpacing = false;
    bool bHasRefinement = false;
    bool bOnlyMeshGuided = true;
    const bool bTypedKeys = RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::TypedOriginalKeys);
    const bool bQueryStorage = RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::QueryStorage);
    TSet<FOriginalRayKey> TypedKeys;
    if (bTypedKeys) TypedKeys.Reserve(Rays.Num());
    if (bQueryStorage) Out.CenterPoses.Reserve(Rays.Num());
    bool Probe=Native.bAngular,bOnlyNativeReference=true;TSet<FString> OriginalKeys;
    for(const auto& B:Rays)
    {
        if (bTypedKeys)
        {
            bool bDuplicate = false;
            if (!B.Capture.StableSensorId.IsValid() || B.Capture.SensorId < 0 || B.LocalRayIndex < 0)
                return Fail(TEXT("invalid/duplicate original RayKey"));
            TypedKeys.Add({B.Capture.StableSensorId, B.Capture.Sequence, B.LocalRayIndex}, &bDuplicate);
            if (bDuplicate) return Fail(TEXT("invalid/duplicate original RayKey"));
        }
        else
        {
            const FString Key=B.Capture.StableSensorId.ToString()+FString::Printf(TEXT("/%llu/%d"),B.Capture.Sequence,B.LocalRayIndex);
            if(!B.Capture.StableSensorId.IsValid() || B.Capture.SensorId<0 || B.LocalRayIndex<0 || OriginalKeys.Contains(Key)){return Fail(TEXT("invalid/duplicate original RayKey"));}OriginalKeys.Add(Key);
        }
        const auto& S=B.Settings;
        bOnlyNativeReference&=S.Method==ERGLDivergenceMethod::NativeReference;
        bOnlyMeshGuided &= S.Method == ERGLDivergenceMethod::MeshGuided;
        if(S.HorizontalDegrees<0 || S.VerticalDegrees<0 || !FMath::IsFinite(S.HorizontalDegrees) || !FMath::IsFinite(S.VerticalDegrees) || S.HorizontalDegrees>=179 || S.VerticalDegrees>=179 || (S.HorizontalDegrees==0)!=(S.VerticalDegrees==0) || S.MaxSupplementalSamples<0 || S.MaxSupplementalSamples>4096 || S.MaxRefinementRounds<0 || S.MaxRefinementRounds>24 || !FMath::IsFinite(B.Range.value[0]) || !FMath::IsFinite(B.Range.value[1]) || B.Range.value[0]<0 || B.Range.value[1]<=B.Range.value[0]){return Fail(TEXT("invalid divergence settings/range"));}
        if (S.bEnabled && S.HorizontalDegrees > 0)
        {
            bHasSpacing |= S.Method != ERGLDivergenceMethod::NativeReference && S.Method != ERGLDivergenceMethod::MeshGuided;
            bHasRefinement |= S.Method == ERGLDivergenceMethod::SpacingResultGuided && S.MaxRefinementRounds > 0;
        }
        if(S.Method==ERGLDivergenceMethod::MeshGuided && S.bEnabled && S.HorizontalDegrees>0 && S.MaxSupplementalSamples>0 &&
            S.MeshPath==EMeshGuidedPath::EllipticalCone && S.ReturnMode!=ERGLLidarReturnMode::First && S.ReturnMode!=ERGLLidarReturnMode::Last)
            return Fail(TEXT("elliptical mesh targeting supports FIRST and LAST"));
        Probe|=B.Settings.bEnabled && B.Settings.Method==ERGLDivergenceMethod::MeshGuided;
        Out.CenterPoses.Add(B.Pose);
    }
    if(Rays.IsEmpty()){return true;}
    const int64 WorstCase=MaximumSampleCount(Rays);
    // Guard host/native allocation; this is an explicit unsupported budget, not silent downsampling.
    if(WorstCase>2000000){return Fail(TEXT("capture exceeds 2,000,000 explicit sample budget"));}
    if (Native.bDetailedTiming) Out.ValidateMs = (FPlatformTime::Seconds() - ValidateStart) * 1000;
    if(Probe)
    {
        const double ProbeStart = Native.bDetailedTiming ? FPlatformTime::Seconds() : 0;
        TArray<FRequest> Requests;
        if (bQueryStorage) Requests.Reserve(Rays.Num());
        for(int32 I=0;I<Rays.Num();++I){Requests.Add({Rays[I].Pose,I,0,0});}
        if (Native.bDetailedTiming) Out.ProbePrepareMs = (FPlatformTime::Seconds() - ProbeStart) * 1000;
        if(!Query(Rays,Requests,Native,Native.bAngular,Out,&Out.CenterPoses)){return false;}
    }
    const double ProbeIndexStart = Native.bDetailedTiming ? FPlatformTime::Seconds() : 0;
    TArray<int32> ProbeHits;ProbeHits.Init(INDEX_NONE,Rays.Num());
    for(int32 J=0;J<Out.RawSamples.Num();++J){const auto& K=Out.RawSamples[J].Key;if(K.SampleIndex==0){ProbeHits[K.OriginalGlobalIndex]=J;}}
    const double BuildStart=FPlatformTime::Seconds();TArray<FRequest> Requests;TArray<FRGLSpacingBatch> Adaptive;
    if (Native.bDetailedTiming) Out.ProbeIndexMs = (BuildStart - ProbeIndexStart) * 1000;
    if (!bSkipUnusedSpacing || bHasSpacing) Adaptive.SetNum(Rays.Num());
    const auto BuildMeshRequests = [&](int32 I, TArray<FRequest>& MeshRequests, FMeshGuidedProfile& TotalProfile, bool& bBudgetFilled) -> FString
    {
        const auto& B = Rays[I];
        const auto& S = B.Settings;
        const auto& P = Out.CenterPoses[I];
        const FRGLDivergenceHit* Hit = ProbeHits[I] == INDEX_NONE ? nullptr : &Out.RawSamples[ProbeHits[I]];
        if (!Hit) return TEXT("missing center probe");
        if (!Hit->bHit) return {};
        const auto* E = Scene.Entities.Find(Hit->EntityId);
        if (!E || !E->Mesh.IsValid()) return TEXT("hit entity has no captured LOD0 topology");

        FMeshGuidedProbe ProbeInput;
        ProbeInput.bHit = true;
        ProbeInput.EntityId = Hit->EntityId;
        ProbeInput.SceneGeneration = Scene.Generation;
        ProbeInput.MeshGeneration = E->Mesh->MeshGeneration;
        ProbeInput.OriginWorldCm = FlipY(Column(P, 3)) * 100;
        ProbeInput.DirectionWorld = FlipY(Column(P, 2));
        ProbeInput.HorizontalWorld = FlipY(-Column(P, 0));
        ProbeInput.HitWorldCm = FlipY(V(Hit->ActualWorldMeters)) * 100;
        ProbeInput.NormalWorld = FlipY(V(Hit->Normal));
        ProbeInput.LocalToWorld = E->LocalToWorld;
        FMeshGuidedProfile Profile;
        TArray<FMeshGuidedTarget> Targets;
        const EMeshGuidedResult ProposalResult = FRGLMeshGuided::Propose(*E->Mesh, ProbeInput, Scene.Generation, S.HorizontalDegrees, S.VerticalDegrees,
                B.Range.value[0] * 100, B.Range.value[1] * 100, S.MaxSupplementalSamples, Targets,
                Native.bDetailedTiming ? &Profile : nullptr, S.MeshPath, S.ReturnMode == ERGLLidarReturnMode::Last);
        if (ProposalResult != EMeshGuidedResult::Ok)
        {
            const FVector D = ProbeInput.DirectionWorld.GetSafeNormal();
            const FVector Delta = ProbeInput.HitWorldCm - ProbeInput.OriginWorldCm;
            return FString::Printf(TEXT("mesh target proposal failed result=%d original=%d sensor=%d local=%d sequence=%llu entity=%d scene=%llu mesh=%llu anchor_cm=%.9g cross_cm=%.9g range_cm=[%.9g,%.9g] origin=%s hit=%s normal=%s direction=%s horizontal=%s scale=%s"),
                int32(ProposalResult), I, B.Capture.SensorId, B.LocalRayIndex, B.Capture.Sequence, Hit->EntityId,
                Scene.Generation, E->Mesh->MeshGeneration, FVector::DotProduct(Delta, D), FVector::CrossProduct(Delta, D).Size(),
                B.Range.value[0]*100., B.Range.value[1]*100., *ProbeInput.OriginWorldCm.ToString(), *ProbeInput.HitWorldCm.ToString(),
                *ProbeInput.NormalWorld.ToString(), *ProbeInput.DirectionWorld.ToString(), *ProbeInput.HorizontalWorld.ToString(), *ProbeInput.LocalToWorld.GetScale3D().ToString());
        }
        AccumulateMeshProfile(TotalProfile, Profile);
        for (const auto& T : Targets)
        {
            FRequest& Request = MeshRequests.AddDefaulted_GetRef();
            Request.Pose = Aim(P, FlipY(T.DirectionWorld));
            Request.Original = I;
            Request.Sample = T.SampleIndex;
            Request.Round = 1;
            Request.MeshAssetPath = E->MeshAssetPath;
            Request.MeshGeneration = E->Mesh->MeshGeneration;
            Request.TriangleIndex = T.TriangleIndex;
            Request.TargetWorldCm = T.PointWorldCm;
        }
        bBudgetFilled |= S.MaxSupplementalSamples > 0 && Targets.Num() == S.MaxSupplementalSamples;
        return {};
    };
    constexpr int32 MeshChunkSize = 64;
    const bool bParallelMesh = bOnlyMeshGuided && Probe && Rays.Num() >= 2 * MeshChunkSize &&
        RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::ParallelMesh);
    if (bParallelMesh)
    {
        struct FMeshChunk
        {
            TArray<FRequest> Requests;
            FMeshGuidedProfile Profile;
            FString Error;
            bool bBudgetFilled = false;
        };
        TArray<FMeshChunk> Chunks;
        Chunks.SetNum(FMath::DivideAndRoundUp(Rays.Num(), MeshChunkSize));
        ParallelFor(TEXT("RGL.MeshGuidedCandidates"), Chunks.Num(), 1, [&](int32 ChunkIndex)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(RGL_MeshGuided_Chunk);
            auto& Chunk = Chunks[ChunkIndex];
            const int32 First = ChunkIndex * MeshChunkSize;
            const int32 End = FMath::Min(First + MeshChunkSize, Rays.Num());
            for (int32 I = First; I < End; ++I)
            {
                const auto& S = Rays[I].Settings;
                if (!S.bEnabled || S.HorizontalDegrees == 0) continue;
                Chunk.Error = BuildMeshRequests(I, Chunk.Requests, Chunk.Profile, Chunk.bBudgetFilled);
                if (!Chunk.Error.IsEmpty()) break;
            }
        }, EParallelForFlags::Unbalanced);

        int32 TotalRequests = 0;
        for (const auto& Chunk : Chunks)
        {
            if (!Chunk.Error.IsEmpty()) return Fail(*Chunk.Error);
            TotalRequests += Chunk.Requests.Num();
        }
        Requests.Reserve(TotalRequests);
        for (auto& Chunk : Chunks)
        {
            Requests.Append(MoveTemp(Chunk.Requests));
            AccumulateMeshProfile(Out.MeshProfile, Chunk.Profile);
            Out.bTargetBudgetFilled |= Chunk.bBudgetFilled;
        }
    }
    TMap<FNativeAngles,FRGLNativeReferencePattern> NativePatterns;
    for(int32 I=0;!bParallelMesh && I<Rays.Num();++I)
    {
        const auto& B=Rays[I];const auto& S=B.Settings;const auto& P=Out.CenterPoses[I];
        auto Append=[&](FVector D,int32 Sample,int32 Round)->FRequest*{if(Sample==0 && Probe){return nullptr;}const int32 J=Requests.Add({Sample==0?P:Aim(P,D,S.Method!=ERGLDivergenceMethod::NativeReference),I,Sample,Round});return &Requests[J];};
        if(!S.bEnabled || (S.HorizontalDegrees==0 && S.VerticalDegrees==0)){Append(Column(P,2),0,0);continue;}
        if(S.Method==ERGLDivergenceMethod::NativeReference)
        {
            if(S.MaxSupplementalSamples<57){return Fail(TEXT("native reference requires two positive angles and cap>=57"));}
            const FNativeAngles Angles{S.HorizontalDegrees,S.VerticalDegrees};auto* Pattern=NativePatterns.Find(Angles);
            if(!Pattern)
            {
                FRGLNativeReferencePattern Built;if(!FRGLNativeDivergenceReference::BuildPattern(Angles.H,Angles.V,Built)){return Fail(TEXT("native reference invalid angle pattern"));}
                Pattern=&NativePatterns.Add(Angles,MoveTemp(Built));
            }
            TArray<FRGLNativeReferenceSample> Samples;if(!FRGLNativeDivergenceReference::BuildSamples(Reference(P),*Pattern,Samples)){return Fail(TEXT("native reference invalid pose"));}
            for(const auto& Sample:Samples){Append(Sample.Direction,Sample.SampleIndex,Probe?1:0);}
        }
        else if(S.Method==ERGLDivergenceMethod::MeshGuided)
        {
            const FString Error = BuildMeshRequests(I, Requests, Out.MeshProfile, Out.bTargetBudgetFilled);
            if (!Error.IsEmpty()) return Fail(*Error);
        }
        else
        {
            auto& A=Adaptive[I];const auto Settings=Spacing(S);const auto Base=Physical(B);
            const bool Valid=S.Method==ERGLDivergenceMethod::SpacingOnePass?FRGLSpacingAdaptive::BuildOnePass(Base,Settings,A):FRGLSpacingAdaptive::BuildInitial(Base,Settings,A);
            if(!Valid){return Fail(TEXT("spacing initial build failed"));}
            for(const auto& T:A.Samples){const auto D=T.Ray.DirectionSensorLocal;if(auto* Q=Append(Column(P,2)*D.X-Column(P,0)*D.Y+Column(P,1)*D.Z,T.Ray.DivergenceSampleIndex,Probe?1:0)){Q->PlaneMeters=FVector2D(T.PlaneX,T.PlaneY);}}
        }
    }
    Out.SampleBuildMs+=(FPlatformTime::Seconds()-BuildStart)*1000;
    if(!Scene.IsCurrent()){return Fail(TEXT("Scene changed before supplemental query"));}
    if(!Query(Rays,Requests,Native,false,Out)){return false;}
    // Only active result-guided spacing can consume the lookup.
    if (bSkipUnusedSpacing ? bHasRefinement : !bOnlyNativeReference)
    {
    TMap<uint64,int32> SampleLookup;int32 IndexedSamples=0;
    for(int32 Round=1;Round<=24;++Round)
    {
        Requests.Reset();const double RoundStart=FPlatformTime::Seconds();
        for(;IndexedSamples<Out.RawSamples.Num();++IndexedSamples)
        {const auto& K=Out.RawSamples[IndexedSamples].Key;SampleLookup.Add((uint64(K.OriginalGlobalIndex)<<32)|uint32(K.SampleIndex),IndexedSamples);}
        for(int32 I=0;I<Rays.Num();++I)
        {
            const auto& B=Rays[I];const auto& S=B.Settings;if(S.Method!=ERGLDivergenceMethod::SpacingResultGuided || !S.bEnabled || Round>S.MaxRefinementRounds || Adaptive[I].Samples.IsEmpty()){continue;}
            TArray<FRGLSpacingObservation> Observed;
            for(const auto& Cell:Adaptive[I].Frontier)
            {
                const auto* HitIndex=SampleLookup.Find((uint64(I)<<32)|uint32(Cell.SampleIndex));
                const auto* H=HitIndex?&Out.RawSamples[*HitIndex]:nullptr;
                if(!H){return Fail(TEXT("missing adaptive frontier observation"));}
                Observed.Add({Cell.SampleIndex,H->bHit,H->EntityId,H->DistanceMeters});
            }
            FRGLSpacingBatch Next;if(!FRGLSpacingAdaptive::RefineFromResults(Physical(B),Spacing(S),Adaptive[I],Observed,Next)){return Fail(TEXT("adaptive refinement failed"));}
            for(int32 J=Adaptive[I].Samples.Num();J<Next.Samples.Num();++J)
            {
                const auto D=Next.Samples[J].Ray.DirectionSensorLocal;const auto& P=Out.CenterPoses[I];
                Requests.Add({Aim(P,Column(P,2)*D.X-Column(P,0)*D.Y+Column(P,1)*D.Z),I,Next.Samples[J].Ray.DivergenceSampleIndex,Round+1});
                Requests.Last().PlaneMeters=FVector2D(Next.Samples[J].PlaneX,Next.Samples[J].PlaneY);
            }
            Adaptive[I]=MoveTemp(Next);
        }
        Out.SampleBuildMs+=(FPlatformTime::Seconds()-RoundStart)*1000;
        if(Requests.IsEmpty()){break;}if(!Scene.IsCurrent()){return Fail(TEXT("Scene changed during refinement"));}
        if(!Query(Rays,Requests,Native,false,Out)){return false;}
    }
    }
    if(!Scene.IsCurrent()){return Fail(TEXT("Scene changed before selection"));}
    for(const auto& A:Adaptive){Out.bCapReached|=A.bCapReached;Out.bSpacingUnresolved|=A.bSpacingUnresolved;}
    return Select(Rays,Out);
}

bool FRGLDivergenceRuntime::Select(const TArray<FRGLDivergenceRay>& Rays,FRGLDivergenceExecution& Out)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Divergence_Select);
    const double Begin=FPlatformTime::Seconds();Out.Returns.Reset();TArray<TArray<int32>> Groups;Groups.SetNum(Rays.Num());
    if(Out.CenterPoses.Num()!=Rays.Num()){Out.Error=TEXT("missing original center poses");return false;}
    for(int32 J=0;J<Out.RawSamples.Num();++J)
    {
        const auto& H=Out.RawSamples[J];if(!Groups.IsValidIndex(H.Key.OriginalGlobalIndex)){Out.Error=TEXT("candidate original index outside sidecar");return false;}
        const auto& B=Rays[H.Key.OriginalGlobalIndex];if(H.Key.StableSensorId!=B.Capture.StableSensorId || H.Key.SensorId!=B.Capture.SensorId || H.Key.CaptureSequence!=B.Capture.Sequence || H.Key.LocalRayIndex!=B.LocalRayIndex || H.Key.SampleIndex<0){Out.Error=TEXT("candidate identity mismatch");return false;}
        if(H.Method!=B.Settings.Method || H.bDivergenceActive!=(B.Settings.bEnabled && (B.Settings.HorizontalDegrees>0 || B.Settings.VerticalDegrees>0))){Out.Error=TEXT("candidate feature-path mismatch");return false;}
        Groups[H.Key.OriginalGlobalIndex].Add(J);
    }
    for(int32 I=0;I<Groups.Num();++I)
    {
        auto& G=Groups[I];G.Sort([&](int32 A,int32 B){return Out.RawSamples[A].Key.SampleIndex<Out.RawSamples[B].Key.SampleIndex;});
        TArray<FRGLNativeReferenceHit> Slots;int32 Previous=INDEX_NONE;
        for(int32 J:G){const auto& H=Out.RawSamples[J];if(H.Key.SampleIndex==Previous){Out.Error=TEXT("duplicate candidate sample key");Out.Returns.Reset();return false;}Previous=H.Key.SampleIndex;Slots.Add({H.bHit,H.bIntensityValid,H.DistanceMeters,H.Intensity,V(H.ActualWorldMeters)});}
        if(G.IsEmpty() || Out.RawSamples[G[0]].Key.SampleIndex!=0){Out.Error=TEXT("missing center sample");Out.Returns.Reset();return false;}
        const auto& Settings=Rays[I].Settings;
        if(Settings.Method==ERGLDivergenceMethod::NativeReference)
        {
            const int32 Expected=Settings.bEnabled && (Settings.HorizontalDegrees>0 || Settings.VerticalDegrees>0)?58:1;
            if(G.Num()!=Expected || Out.RawSamples[G.Last()].Key.SampleIndex!=Expected-1){Out.Error=TEXT("incomplete native-reference sample sidecar");Out.Returns.Reset();return false;}
        }
        const bool bFirstOnly = RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::FirstSelection) &&
            Settings.ReturnMode == ERGLLidarReturnMode::First && !Settings.bNativeReturnCompatibility;
        // Exact native compatibility intentionally retains its duplicate-slot behavior.
        FRGLNativeReferenceSelection S;
        for(int32 J=0;J<Slots.Num();++J)
        {
            const auto& H=Slots[J];if(!H.bHit){continue;}
            if(!FMath::IsFinite(H.DistanceMeters) || !H.bHasIntensity || !FMath::IsFinite(H.Intensity)){Out.Error=TEXT("invalid authoritative candidate score");Out.Returns.Reset();return false;}
            if (bFirstOnly)
            {
                // G is sorted by sample index. Strict comparison retains the old stable-sort tie rule.
                if (S.First == INDEX_NONE || H.DistanceMeters < Slots[S.First].DistanceMeters) S.First = J;
                continue;
            }
            if(S.First==INDEX_NONE){S.First=S.Second=S.Last=S.Strongest=S.SecondStrongest=J;continue;}
            if(H.DistanceMeters<Slots[S.First].DistanceMeters){S.Second=S.First;S.First=J;}
            else if(Slots[S.First].DistanceMeters<H.DistanceMeters && H.DistanceMeters<Slots[S.Second].DistanceMeters){S.Second=J;}
            if(H.DistanceMeters>Slots[S.Last].DistanceMeters){S.Last=J;}
            if(H.Intensity>Slots[S.Strongest].Intensity){S.SecondStrongest=S.Strongest;S.Strongest=J;}
            else if(Slots[S.Strongest].Intensity>H.Intensity && H.Intensity>Slots[S.SecondStrongest].Intensity){S.SecondStrongest=J;}
        }
        if(!Settings.bNativeReturnCompatibility && !bFirstOnly)
        {
            TArray<int32> ByDistance,ByIntensity;
            for(int32 J=0;J<Slots.Num();++J){if(Slots[J].bHit){ByDistance.Add(J);ByIntensity.Add(J);}}
            ByDistance.StableSort([&](int32 A,int32 B){return Slots[A].DistanceMeters<Slots[B].DistanceMeters;});
            ByIntensity.StableSort([&](int32 A,int32 B){return Slots[A].Intensity>Slots[B].Intensity;});
            S.First=ByDistance.IsEmpty()?INDEX_NONE:ByDistance[0];S.Second=ByDistance.Num()>1?ByDistance[1]:INDEX_NONE;
            S.Last=ByDistance.IsEmpty()?INDEX_NONE:ByDistance.Last();S.Strongest=ByIntensity.IsEmpty()?INDEX_NONE:ByIntensity[0];S.SecondStrongest=ByIntensity.Num()>1?ByIntensity[1]:INDEX_NONE;
        }
        TArray<TPair<int32,uint8>> Pick;auto Add=[&](int32 J,uint8 T){Pick.Add({J,T});};
        switch(Rays[I].Settings.ReturnMode)
        {
        case ERGLLidarReturnMode::First:Add(S.First,RGL_RETURN_TYPE_FIRST);break;
        case ERGLLidarReturnMode::Second:Add(S.Second,RGL_RETURN_TYPE_SECOND);break;
        case ERGLLidarReturnMode::Last:Add(S.Last,RGL_RETURN_TYPE_LAST);break;
        case ERGLLidarReturnMode::Strongest:Add(S.Strongest,RGL_RETURN_TYPE_STRONGEST);break;
        case ERGLLidarReturnMode::FirstLast:Add(S.First,RGL_RETURN_TYPE_FIRST);Add(S.Last,RGL_RETURN_TYPE_LAST);break;
        case ERGLLidarReturnMode::FirstSecond:Add(S.First,RGL_RETURN_TYPE_FIRST);Add(S.Second,RGL_RETURN_TYPE_SECOND);break;
        case ERGLLidarReturnMode::FirstStrongest:Add(S.First,RGL_RETURN_TYPE_FIRST);Add(S.Strongest,RGL_RETURN_TYPE_STRONGEST);break;
        case ERGLLidarReturnMode::LastStrongest:Add(S.Last,RGL_RETURN_TYPE_LAST);Add(S.Strongest,RGL_RETURN_TYPE_STRONGEST);break;
        case ERGLLidarReturnMode::StrongestSecondStrongest:Add(S.Strongest,RGL_RETURN_TYPE_STRONGEST);Add(S.SecondStrongest,RGL_RETURN_TYPE_SECOND_STRONGEST);break;
        }
        TSet<int32> Emitted;
        for(int32 Slot=0;Slot<Pick.Num();++Slot)
        {
            const int32 J=Pick[Slot].Key;if(J==INDEX_NONE){continue;}
            if(!Settings.bNativeReturnCompatibility && Emitted.Contains(J)){continue;}Emitted.Add(J);
            if(!G.IsValidIndex(J) || !Out.RawSamples[G[J]].bHit){Out.Error=TEXT("selection does not name a real hit");Out.Returns.Reset();return false;}
            FRGLDivergenceReturn Return;Return.Candidate=Out.RawSamples[G[J]];Return.ReturnOccurrence=Slot;Return.ReturnType=Pick[Slot].Value;
            Return.OutputWorldMeters=Return.Candidate.ActualWorldMeters;
            if(Rays[I].Settings.bNativeCenterAxisOutput){Return.OutputWorldMeters=R(FRGLNativeDivergenceReference::CenterAxisPosition(Reference(Out.CenterPoses[I]),Return.Candidate.DistanceMeters));}
            if (RGLDivergenceOptimization::IsEnabled(RGLDivergenceOptimization::EPass::QueryStorage)) Out.Returns.Add(MoveTemp(Return));
            else Out.Returns.Add(Return);
        }
    }
    Out.SelectionMs=(FPlatformTime::Seconds()-Begin)*1000;return true;
}

bool FRGLDivergenceRuntime::NativePostNoise(TArray<rgl_vec3f>& Positions,TArray<float>& Distances,
    const FRGLNoisePreprocessSettings& Hitpoint,const FRGLNoisePreprocessSettings& Distance,FString& Error)
{
    if(Positions.Num()!=Distances.Num()){Error=TEXT("post-noise field count mismatch");return false;}
    if(Positions.IsEmpty()){return true;}
    struct FPoint{rgl_vec3f Position;float Distance;};TArray<FPoint> Points;TArray<int32> Active;
    for(int32 I=0;I<Positions.Num();++I)
    {
        const auto& P=Positions[I];
        if(V(P).ContainsNaN() || !FMath::IsFinite(Distances[I])){Error=TEXT("nonfinite native post-noise input");return false;}
        // Entry-state bypass only. Newly corrected zero/negative distances are retained.
        if(Distances[I]==0 && P.value[0]==0 && P.value[1]==0 && P.value[2]==0){continue;}
        Active.Add(I);Points.Add({P,Distances[I]});
    }
    if(Points.IsEmpty()){return true;}
    const rgl_field_t Fields[]={RGL_FIELD_XYZ_VEC3_F32,RGL_FIELD_DISTANCE_F32};
    FGraph G; // Rays owns the point-input root here too.
    auto Check=[&](rgl_status_t S){if(S==RGL_SUCCESS){return true;}const char* E=nullptr;rgl_get_last_error_string(&E);Error=E?UTF8_TO_TCHAR(E):TEXT("post noise native failure");return false;};
    if(!Check(rgl_node_points_from_array(&G.Rays,Points.GetData(),Points.Num(),Fields,2))){return false;}
    rgl_node_t Last=G.Rays;
    auto Link=[&](rgl_node_t Node){if(!Check(rgl_graph_node_add_child(Last,Node))){return false;}Last=Node;return true;};
    if(Hitpoint.bEnabled)
    {
        if(!Check(rgl_node_gaussian_noise_angular_hitpoint(&G.H,FMath::DegreesToRadians(Hitpoint.AngularMeanDegrees),FMath::DegreesToRadians(Hitpoint.HorizontalAngularStdDevDegrees),RGL_AXIS_Y)) || !Link(G.H) ||
           !Check(rgl_node_gaussian_noise_angular_hitpoint(&G.V,FMath::DegreesToRadians(Hitpoint.AngularMeanDegrees),FMath::DegreesToRadians(Hitpoint.VerticalAngularStdDevDegrees),RGL_AXIS_X)) || !Link(G.V)){return false;}
    }
    if(Distance.bEnabled)
    {if(!Check(rgl_node_gaussian_noise_distance(&G.Trace,Distance.DistanceMeanMeters,Distance.DistanceStdDevBaseMeters,Distance.DistanceStdDevRisePerMeter)) || !Link(G.Trace)){return false;}}
    if(!Check(rgl_node_points_yield(&G.Yield,Fields,2)) || !Link(G.Yield) || !Check(rgl_graph_run(G.Rays))){return false;}
    int32 Count=0,Bytes=0;
    if(!Check(rgl_graph_get_result_size(G.Yield,Fields[0],&Count,&Bytes))){return false;}
    if(Count!=Points.Num()){Error=TEXT("native post-noise active field count mismatch");return false;}
    TArray<rgl_vec3f> Noised;TArray<float> NoisedDistances;Noised.SetNum(Count);NoisedDistances.SetNum(Count);
    if(!Check(rgl_graph_get_result_data(G.Yield,Fields[0],Noised.GetData())) || !Check(rgl_graph_get_result_data(G.Yield,Fields[1],NoisedDistances.GetData()))){return false;}
    for(int32 I=0;I<Count;++I){if(V(Noised[I]).ContainsNaN() || !FMath::IsFinite(NoisedDistances[I])){Error=TEXT("nonfinite native post-noise output");return false;}}
    for(int32 I=0;I<Count;++I){Positions[Active[I]]=Noised[I];Distances[Active[I]]=NoisedDistances[I];}
    return true;
}
