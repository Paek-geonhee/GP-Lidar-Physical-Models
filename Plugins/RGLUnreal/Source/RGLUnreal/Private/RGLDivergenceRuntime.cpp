#include "RGLDivergenceRuntime.h"
#include "RGLGraphSubmissionAudit.h"
#include "RGLDivergence/MeshGuided/RGLVisibleSurface.h"
#include "RGLDivergence/MeshGuided/RGLBeamVisibilityReference.h"
#include "Async/ParallelFor.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeExit.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

TSharedPtr<std::atomic<uint64>, ESPMode::ThreadSafe> RGLSceneGeneration()
{
    static auto Value = MakeShared<std::atomic<uint64>, ESPMode::ThreadSafe>(1);
    return Value;
}
namespace
{
bool HasDivergenceSamples(const FRGLDivergenceSettings &Settings)
{
    return Settings.bEnabled && Settings.HorizontalDegrees > 0 && Settings.VerticalDegrees > 0 &&
           Settings.MaxSupplementalSamples > 0;
}

FVector V(const rgl_vec3f &P)
{
    return FVector(P.value[0], P.value[1], P.value[2]);
}
rgl_vec3f R(const FVector &P)
{
    return {{(float)P.X, (float)P.Y, (float)P.Z}};
}
FVector Column(const rgl_mat3x4f &P, int32 C)
{
    return FVector(P.value[0][C], P.value[1][C], P.value[2][C]);
}
FVector FlipY(const FVector &P)
{
    return FVector(P.X, -P.Y, P.Z);
}
rgl_mat3x4f Aim(const rgl_mat3x4f &P, FVector D)
{
    const FVector Unit = D.GetSafeNormal();
    D = Unit;
    FVector X = (Column(P, 0) - Unit * FVector::DotProduct(Column(P, 0), Unit)).GetSafeNormal();
    if (X.IsNearlyZero())
    {
        X = FVector::CrossProduct(FVector::UpVector, Unit).GetSafeNormal();
    }
    const FVector Y = FVector::CrossProduct(Unit, X).GetSafeNormal();
    const FVector O = Column(P, 3);
    return {{{(float)X.X, (float)Y.X, (float)D.X, (float)O.X},
             {(float)X.Y, (float)Y.Y, (float)D.Y, (float)O.Y},
             {(float)X.Z, (float)Y.Z, (float)D.Z, (float)O.Z}}};
}
struct FRequest
{
    rgl_mat3x4f Pose;
    int32 Original = 0, Sample = 0, Round = 0;
    FString MeshAssetPath;
    uint64 MeshGeneration = 0;
    int32 TriangleIndex = INDEX_NONE;
    FVector TargetWorldCm = FVector::ZeroVector;
    int32 TargetEntity = INDEX_NONE, TargetSurface = INDEX_NONE;
};

void AccumulateMeshProfile(FMeshGuidedProfile &Total, const FMeshGuidedProfile &Profile)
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
    Total.VisibilityMs += Profile.VisibilityMs;
    Total.VisibilityChecks += Profile.VisibilityChecks;
    Total.BlockedDirections += Profile.BlockedDirections;
    Total.UncertainDirections += Profile.UncertainDirections;
}
struct FOriginalRayKey
{
    FGuid StableSensorId;
    uint64 CaptureSequence;
    int32 LocalRayIndex;
    bool operator==(const FOriginalRayKey &Other) const
    {
        return StableSensorId == Other.StableSensorId && CaptureSequence == Other.CaptureSequence &&
               LocalRayIndex == Other.LocalRayIndex;
    }
    friend uint32 GetTypeHash(const FOriginalRayKey &Key)
    {
        return HashCombineFast(HashCombineFast(GetTypeHash(Key.StableSensorId), ::GetTypeHash(Key.CaptureSequence)),
                               ::GetTypeHash(Key.LocalRayIndex));
    }
};
struct FGraph
{
    rgl_node_t Rays = nullptr, Rings = nullptr, Ranges = nullptr, Trace = nullptr, Yield = nullptr;
    void Destroy()
    {
        // Partial construction can leave nodes disconnected from the root.
        for (auto Node : {Rays, Rings, Ranges, Trace, Yield})
        {
            bool Alive = false;
            if (Node && rgl_node_is_alive(Node, &Alive) == RGL_SUCCESS && Alive)
            {
                rgl_graph_destroy(Node);
            }
        }
        Rays = Rings = Ranges = Trace = Yield = nullptr;
    }
    ~FGraph()
    {
        Destroy();
    }
};
struct FQueryBuffers
{
    TArray<rgl_mat3x4f> Input;
    TArray<rgl_vec2f> Ranges;
    TArray<int32> Rings, Hit, Entity;
    TArray<uint32> Index;
    TArray<rgl_vec3f> XYZ, Normals;
    TArray<float> Distance, Intensity;
};
bool Query(const TArray<FRGLDivergenceRay> &Base, TArray<FRequest> &Requests, const FRGLDivergenceSceneSnapshot &Scene,
           const FRGLBeamQueryOptions &Native, FRGLDivergenceExecution &Out)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Divergence_Query);
    if (Requests.IsEmpty())
        return true;
    const double Begin = FPlatformTime::Seconds();
    FGraph G;
    FQueryBuffers Bufs;
    const TCHAR *StageName = TEXT("beam-confirmation");
    auto &Input = Bufs.Input;
    auto &Ranges = Bufs.Ranges;
    auto &Rings = Bufs.Rings;
    const bool Detailed = Native.bDetailedTiming;
    double Stage = Begin;
    {
        Input.Reserve(Requests.Num());
        Ranges.Reserve(Requests.Num());
        Rings.Reserve(Requests.Num());
    }
    ON_SCOPE_EXIT
    {
        if (Detailed)
        {
            const double T = FPlatformTime::Seconds();
            G.Destroy();
            Out.GraphDestroyMs += (FPlatformTime::Seconds() - T) * 1000;
        }
    };
    for (const auto &Q : Requests)
    {
        Input.Add(Q.Pose);
        Ranges.Add(Base[Q.Original].Range);
        Rings.Add(Base[Q.Original].RingId);
    }
    if (Detailed)
    {
        const double T = FPlatformTime::Seconds();
        Out.QueryInputMs += (T - Stage) * 1000;
        Stage = T;
    }
    auto Check = [&](rgl_status_t Status) {
        if (Status == RGL_SUCCESS)
        {
            return true;
        }
        const char *Error = nullptr;
        rgl_get_last_error_string(&Error);
        Out.Error = Error ? UTF8_TO_TCHAR(Error) : TEXT("native query failed");
        return false;
    };
    const rgl_field_t Fields[] = {RGL_FIELD_XYZ_VEC3_F32,    RGL_FIELD_DISTANCE_F32,       RGL_FIELD_INTENSITY_F32,
                                  RGL_FIELD_IS_HIT_I32,      RGL_FIELD_RAY_IDX_U32,        RGL_FIELD_ENTITY_ID_I32,
                                  RGL_FIELD_NORMAL_VEC3_F32};
    if (!Check(rgl_node_rays_from_mat3x4f(&G.Rays, Input.GetData(), Input.Num())) ||
        !Check(rgl_node_rays_set_ring_ids(&G.Rings, Rings.GetData(), Rings.Num())) ||
        !Check(rgl_node_rays_set_range(&G.Ranges, Ranges.GetData(), Ranges.Num())))
    {
        return false;
    }
    {
        if (!Check(rgl_node_raytrace(&G.Trace, nullptr)) ||
            !Check(rgl_node_raytrace_configure_beam_divergence(G.Trace, 0, 0)) ||
            !Check(rgl_node_raytrace_configure_return_mode(G.Trace, RGL_RETURN_FIRST)) ||
            !Check(rgl_node_raytrace_configure_default_intensity(G.Trace, Native.DefaultIntensity)) ||
            !Check(rgl_node_raytrace_configure_reflectivity_alpha(G.Trace, Native.ReflectivityAlpha)) ||
            !Check(rgl_node_points_yield(&G.Yield, Fields, UE_ARRAY_COUNT(Fields))) ||
            !Check(rgl_graph_node_add_child(G.Rays, G.Rings)) || !Check(rgl_graph_node_add_child(G.Rings, G.Ranges)))
        {
            return false;
        }
        else if (!Check(rgl_graph_node_add_child(G.Ranges, G.Trace)))
        {
            return false;
        }
        if (!Check(rgl_graph_node_add_child(G.Trace, G.Yield)))
        {
            return false;
        }
    }
    if (Detailed)
    {
        const double T = FPlatformTime::Seconds();
        Out.GraphPrepareMs += (T - Stage) * 1000;
        Stage = T;
    }
    const double GpuBegin = Detailed ? FPlatformTime::Seconds() : 0;
    // One entry per consecutive sensor/sequence span in the exact submitted input.
    FString SubmittedMembers;
    if (RGLGraphSubmissionAudit::IsEnabled())
    {
        for (int32 First = 0; First < Requests.Num();)
        {
            const auto &Owner = Base[Requests[First].Original].Capture;
            int32 End = First + 1;
            while (End < Requests.Num())
            {
                const auto &Next = Base[Requests[End].Original].Capture;
                if (Next.SensorId != Owner.SensorId || Next.Sequence != Owner.Sequence)
                {
                    break;
                }
                ++End;
            }
            if (!SubmittedMembers.IsEmpty())
            {
                SubmittedMembers.AppendChar(TEXT(','));
            }
            SubmittedMembers.Appendf(TEXT("%d/%llu/%d"), Owner.SensorId, Owner.Sequence, End - First);
            First = End;
        }
    }
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Query_SubmitStart);
    }
    if (!Check(RGLGraphSubmissionAudit::Run(G.Rays, StageName, Native.SubmitSceneStampNs, Requests.Num(),
                                            *SubmittedMembers, &Base[0].Capture.WorldId)))
    {
        return false;
    }
    if (Detailed)
    {
        const double T = FPlatformTime::Seconds();
        Out.SubmitMs += (T - Stage) * 1000;
        Stage = T;
    }

    int32 Count = 0, Bytes = 0;
    if (!Check(rgl_graph_get_result_size(G.Yield, RGL_FIELD_XYZ_VEC3_F32, &Count, &Bytes)) || Count != Requests.Num())
    {
        Out.Error = TEXT("explicit FIRST dense query count mismatch");
        return false;
    }
    if (Detailed)
    {
        const double T = FPlatformTime::Seconds();
        Out.WaitMs += (T - Stage) * 1000;
        Stage = T;
    }
    auto &XYZ = Bufs.XYZ;
    auto &Normals = Bufs.Normals;
    auto &Distance = Bufs.Distance;
    auto &Intensity = Bufs.Intensity;
    auto &Hit = Bufs.Hit;
    auto &Entity = Bufs.Entity;
    auto &Index = Bufs.Index;
    XYZ.SetNum(Count);
    Normals.SetNum(Count);
    Distance.SetNum(Count);
    Intensity.SetNum(Count);
    Hit.SetNum(Count);
    Entity.SetNum(Count);
    Index.SetNum(Count);
    if (!Check(rgl_graph_get_result_data(G.Yield, Fields[0], XYZ.GetData())) ||
        !Check(rgl_graph_get_result_data(G.Yield, Fields[1], Distance.GetData())) ||
        !Check(rgl_graph_get_result_data(G.Yield, Fields[2], Intensity.GetData())) ||
        !Check(rgl_graph_get_result_data(G.Yield, Fields[3], Hit.GetData())) ||
        !Check(rgl_graph_get_result_data(G.Yield, Fields[4], Index.GetData())) ||
        !Check(rgl_graph_get_result_data(G.Yield, Fields[5], Entity.GetData())) ||
        !Check(rgl_graph_get_result_data(G.Yield, Fields[6], Normals.GetData())))
    {
        return false;
    }

    if (Detailed)
    {
        const double Now = FPlatformTime::Seconds();
        Out.FieldReadbackMs += (Now - Stage) * 1000;
        Out.QueryGpuSpanMs += (Now - GpuBegin) * 1000;
        Stage = Now;
    }
    TBitArray<> Seen(false, Count);
    Out.RawSamples.SetNum(Count);
    for (int32 J = 0; J < Count; ++J)
    {
        if (Index[J] >= (uint32)Count || Seen[Index[J]])
        {
            Out.Error = TEXT("invalid or duplicate emitted index");
            return false;
        }
        Seen[Index[J]] = true;
        auto &Q = Requests[Index[J]];
        const auto &B = Base[Q.Original];
        FRGLDivergenceHit H;
        H.Key = {B.Capture.StableSensorId, B.Capture.SensorId, B.LocalRayIndex, Q.Sample, Q.Round, Q.Original,
                 B.Capture.Sequence};
        H.bDivergenceActive = HasDivergenceSamples(B.Settings);
        H.SubmittedPose = Q.Pose;
        H.TargetMeshGeneration = Q.MeshGeneration;
        H.TargetTriangleIndex = Q.TriangleIndex;
        H.TargetWorldCm = Q.TargetWorldCm;
        H.TargetEntityId = Q.TargetEntity;
        H.TargetSurfaceIndex = Q.TargetSurface;
        H.TargetMeshAssetPath = MoveTemp(Q.MeshAssetPath);
        H.bHit = Hit[J] != 0;
        H.bIntensityValid = H.bHit && FMath::IsFinite(Intensity[J]);
        H.ActualWorldMeters = XYZ[J];
        H.Normal = Normals[J];
        H.EntityId = Entity[J];
        H.DistanceMeters = Distance[J];
        H.Intensity = Intensity[J];
        if (H.bHit && H.bDivergenceActive)
        {
            if (const auto *Surface = Scene.Entities.Find(H.EntityId))
                H.bMirroredSurface = Surface->LocalToWorld.GetDeterminant() < 0;
            else
            {
                Out.Error = TEXT("beam reference hit entity is absent from the captured scene");
                return false;
            }
        }
        if (H.bHit && (V(H.ActualWorldMeters).ContainsNaN() || !FMath::IsFinite(H.DistanceMeters) ||
                       H.DistanceMeters < 0 || !H.bIntensityValid))
        {
            Out.Error = TEXT("invalid hit fields");
            return false;
        }
        Out.RawSamples[Index[J]] = MoveTemp(H);
    }
    const double End = FPlatformTime::Seconds();
    if (Detailed)
        Out.MappingMs += (End - Stage) * 1000;
    Out.QueryCount++;
    Out.EmittedRays += Count;
    Out.TraceReadbackMs += (End - Begin) * 1000;
    return true;
}
}

bool FRGLDivergenceRuntime::Execute(const TArray<FRGLDivergenceRay> &Rays, const FRGLDivergenceSceneSnapshot &Scene,
                                    const FRGLBeamQueryOptions &Options, FRGLDivergenceExecution &Out)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RGL_Divergence_Execute);
    Out = {};
    auto Fail = [&](const TCHAR *Error) {
        Out.Error = Error;
        return false;
    };
    if (!Scene.IsCurrent())
        return Fail(TEXT("Stale scene snapshot"));
    TSet<FOriginalRayKey> Keys;
    Keys.Reserve(Rays.Num());
    bool NeedsSurface = false;
    for (const auto &Ray : Rays)
    {
        const auto &S = Ray.Settings;
        bool Duplicate = false;
        Keys.Add({Ray.Capture.StableSensorId, Ray.Capture.Sequence, Ray.LocalRayIndex}, &Duplicate);
        if (Duplicate || !Ray.Capture.StableSensorId.IsValid() || Ray.Capture.SensorId < 0 || Ray.LocalRayIndex < 0)
            return Fail(TEXT("Invalid original ray identity"));
        if (!FMath::IsFinite(S.HorizontalDegrees) || !FMath::IsFinite(S.VerticalDegrees) || S.HorizontalDegrees < 0 ||
            S.VerticalDegrees < 0 || S.HorizontalDegrees >= 179 || S.VerticalDegrees >= 179 ||
            S.MaxSupplementalSamples < 0 || !FMath::IsFinite(Ray.Range.value[0]) ||
            !FMath::IsFinite(Ray.Range.value[1]) || Ray.Range.value[0] < 0 || Ray.Range.value[1] <= Ray.Range.value[0])
            return Fail(TEXT("Invalid beam angles, budget or range"));
        if (S.ReturnMode != ERGLLidarReturnMode::First && S.ReturnMode != ERGLLidarReturnMode::Last)
            return Fail(TEXT("Beam confirmation requires FIRST or LAST"));
        NeedsSurface |= HasDivergenceSamples(S);
    }
    const double Begin = FPlatformTime::Seconds();
    auto Surface = NeedsSurface ? MakeUnique<FRGLVisibleSurface>(Scene) : nullptr;
    struct FChunk
    {
        TArray<FRequest> Requests;
        FMeshGuidedProfile Profile;
        bool Valid = true;
    };
    constexpr int32 ChunkSize = 64;
    TArray<FChunk> Chunks;
    Chunks.SetNum(FMath::DivideAndRoundUp(Rays.Num(), ChunkSize));
    ParallelFor(Chunks.Num(), [&](int32 ChunkIndex) {
        auto &Chunk = Chunks[ChunkIndex];
        for (int32 I = ChunkIndex * ChunkSize; I < FMath::Min((ChunkIndex + 1) * ChunkSize, Rays.Num()); ++I)
        {
            const auto &B = Rays[I];
            const auto &P = B.Pose;
            if (!HasDivergenceSamples(B.Settings))
            {
                Chunk.Requests.Add({P, I, 0, 0});
                continue;
            }
            FMeshGuidedProbe Beam;
            Beam.OriginWorldCm = FlipY(Column(P, 3)) * 100;
            Beam.DirectionWorld = FlipY(Column(P, 2));
            Beam.HorizontalWorld = FlipY(-Column(P, 0));
            FMeshGuidedTarget Target;
            FMeshGuidedProfile Profile;
            int32 TargetEntity = INDEX_NONE, TargetSurface = INDEX_NONE;
            if (Surface->Propose(Beam, B.Settings, B.Range.value[0] * 100., B.Range.value[1] * 100., Target,
                                 TargetEntity, TargetSurface,
                                 Options.bDetailedTiming ? &Profile : nullptr) != EMeshGuidedResult::Ok)
            {
                Chunk.Valid = false;
                break;
            }
            AccumulateMeshProfile(Chunk.Profile, Profile);
            if (!Target.SampleIndex)
                continue;

            const auto &Entity = Scene.Entities.FindChecked(TargetEntity);
            FRequest &Request = Chunk.Requests.AddDefaulted_GetRef();
            const FVector Direction = FlipY(Target.DirectionWorld);
            const bool bUseOriginalPose = Direction.Equals(Column(P, 2).GetSafeNormal(), 1.e-12);
            Request.Pose = bUseOriginalPose ? P : Aim(P, Direction);
            Request.Original = I;
            Request.Sample = bUseOriginalPose ? 0 : Target.SampleIndex;
            Request.Round = 1;
            Request.MeshAssetPath = Entity.MeshAssetPath;
            Request.MeshGeneration = Entity.Mesh->MeshGeneration;
            Request.TriangleIndex = Target.TriangleIndex;
            Request.TargetWorldCm = Target.PointWorldCm;
            Request.TargetEntity = TargetEntity;
            Request.TargetSurface = TargetSurface;
        }
    });
    TArray<FRequest> Requests;
    Requests.Reserve(Rays.Num());
    for (auto &Chunk : Chunks)
    {
        if (!Chunk.Valid)
            return Fail(TEXT("Invalid surface geometry"));
        Requests.Append(MoveTemp(Chunk.Requests));
        AccumulateMeshProfile(Out.MeshProfile, Chunk.Profile);
    }
    Out.SampleBuildMs = (FPlatformTime::Seconds() - Begin) * 1000;
    if (!Scene.IsCurrent() || !Query(Rays, Requests, Scene, Options, Out))
        return false;
    const double SelectStart = FPlatformTime::Seconds();
    // Readback order is independent of original ray order. Publish in original order.

    for (const auto &H : Out.RawSamples)
    {
        if (!H.bHit)
            continue;
        if (H.bDivergenceActive)
        {
            const double Facing = FVector::DotProduct(V(H.Normal), Column(H.SubmittedPose, 2));
            if (!FMath::IsFinite(Facing) || (H.bMirroredSurface ? Facing <= 0 : Facing >= 0))
                continue;
            const FVector Origin = FlipY(Column(H.SubmittedPose, 3)) * 100.;
            if (H.Key.Round == 1 && H.DistanceMeters > FVector::Dist(Origin, H.TargetWorldCm) * .01 + .001)
                continue;
        }
        auto &Return = Out.Returns.AddDefaulted_GetRef();
        Return.Candidate = H;
        Return.OutputWorldMeters = H.ActualWorldMeters;
        Return.ReturnType = Rays[H.Key.OriginalGlobalIndex].Settings.ReturnMode == ERGLLidarReturnMode::Last
                                ? RGL_RETURN_TYPE_LAST
                                : RGL_RETURN_TYPE_FIRST;
    }
    Out.SelectionMs = (FPlatformTime::Seconds() - SelectStart) * 1000;
    return Scene.IsCurrent();
}
