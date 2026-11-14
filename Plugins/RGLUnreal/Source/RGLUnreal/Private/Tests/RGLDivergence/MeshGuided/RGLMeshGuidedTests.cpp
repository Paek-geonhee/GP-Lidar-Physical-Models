#include "Misc/AutomationTest.h"
#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshGuidedTest, "RGL.Divergence.MeshGuided.Proposals", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLMeshGuidedTest::RunTest(const FString& Parameters)
{
    TArray<FMeshGuidedTriangle> Triangles;
    Triangles.Add({FVector(100,-100,-100), FVector(100,100,-100), FVector(100,0,100)});
    FMeshGuidedMesh Mesh; TestTrue(TEXT("valid topology"), FRGLMeshGuided::Build(Triangles, 7, Mesh));
    FMeshGuidedProbe P; P.bHit=true; P.EntityId=1; P.SceneGeneration=3; P.MeshGeneration=7;
    P.HitWorldCm=FVector(100,0,0); P.NormalWorld=FVector(-1,0,0);
    TArray<FMeshGuidedTarget> Targets;
    TestTrue(TEXT("propose"), FRGLMeshGuided::Propose(Mesh,P,3,10,10,1,200,8,Targets)==EMeshGuidedResult::Ok);
    TestEqual(TEXT("one clipped triangle"), Targets.Num(), 1);
    if (!Targets.IsEmpty()) { TestEqual(TEXT("triangle provenance"), Targets[0].TriangleIndex, 0); TestTrue(TEXT("actual triangle plane"), FMath::IsNearlyEqual(Targets[0].PointWorldCm.X,100.0,0.001)); TestEqual(TEXT("sample index"), Targets[0].SampleIndex, 1); }
    TestTrue(TEXT("zero divergence"), FRGLMeshGuided::Propose(Mesh,P,3,0,0,1,200,8,Targets)==EMeshGuidedResult::Ok && Targets.IsEmpty());
    TestTrue(TEXT("reject stale scene"), FRGLMeshGuided::Propose(Mesh,P,4,10,10,1,200,8,Targets)==EMeshGuidedResult::StaleSnapshot);
    P.MeshGeneration=8; TestTrue(TEXT("reject stale topology"), FRGLMeshGuided::Propose(Mesh,P,3,10,10,1,200,8,Targets)==EMeshGuidedResult::StaleSnapshot); P.MeshGeneration=7;
    TestTrue(TEXT("reject unsupported one-axis zero"), FRGLMeshGuided::Propose(Mesh,P,3,0,10,1,200,8,Targets)==EMeshGuidedResult::InvalidInput);
    TestTrue(TEXT("zero budget"), FRGLMeshGuided::Propose(Mesh,P,3,10,10,1,200,0,Targets)==EMeshGuidedResult::Ok && Targets.IsEmpty());
    P.LocalToWorld=FTransform(FQuat::Identity,FVector(50,0,0),FVector(2,1,1)); P.HitWorldCm=FVector(250,0,0);
    TestTrue(TEXT("transformed snapshot"), FRGLMeshGuided::Propose(Mesh,P,3,10,10,1,300,8,Targets)==EMeshGuidedResult::Ok && Targets.Num()==1);
    if (!Targets.IsEmpty()) TestTrue(TEXT("transformed plane"), FMath::IsNearlyEqual(Targets[0].PointWorldCm.X,250.0,0.001));
    P.bHit=false; TestTrue(TEXT("center miss"), FRGLMeshGuided::Propose(Mesh,P,3,10,10,1,200,8,Targets)==EMeshGuidedResult::CenterMiss && Targets.IsEmpty());
    TArray<FMeshGuidedTriangle> Invalid; Invalid.Add({FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector});
    TestFalse(TEXT("reject degenerate topology"), FRGLMeshGuided::Build(Invalid,8,Mesh));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshGuidedProfileTest, "RGL.Divergence.MeshGuided.ProfileIdentity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLMeshGuidedProfileTest::RunTest(const FString& Parameters)
{
    TArray<FMeshGuidedTriangle> T;
    T.Add({FVector(100,-100,-100),FVector(100,100,-100),FVector(100,0,100)});
    T.Add({FVector(120,-20,-20),FVector(120,20,-20),FVector(120,0,20)});
    FMeshGuidedMesh Plain, Profiled; FMeshGuidedProfile BuildProfile;
    const bool PlainBuilt=FRGLMeshGuided::Build(T,7,Plain);
    const bool ProfileBuilt=FRGLMeshGuided::Build(T,7,Profiled,&BuildProfile);
    TestTrue(TEXT("both topology builds succeed"),PlainBuilt && ProfileBuilt);
    TestTrue(TEXT("same generation and order"),Plain.MeshGeneration==Profiled.MeshGeneration && Plain.Order==Profiled.Order);
    TestEqual(TEXT("same tree nodes"),Plain.Nodes.Num(),Profiled.Nodes.Num());
    TestEqual(TEXT("build triangle count"),BuildProfile.BuildInputTriangles,T.Num());
    TestEqual(TEXT("build node count"),BuildProfile.BuildNodes,Profiled.Nodes.Num());
    TestTrue(TEXT("build time is nonnegative"),BuildProfile.BuildMs>=0);
    FMeshGuidedProbe P; P.bHit=true; P.EntityId=1; P.SceneGeneration=3; P.MeshGeneration=7;
    P.HitWorldCm=FVector(100,0,0); P.NormalWorld=FVector(-1,0,0);
    TArray<FMeshGuidedTarget> A,B; FMeshGuidedProfile Stats;
    const auto RA=FRGLMeshGuided::Propose(Plain,P,3,10,10,1,200,8,A);
    const auto RB=FRGLMeshGuided::Propose(Profiled,P,3,10,10,1,200,8,B,&Stats);
    TestTrue(TEXT("same successful status"),RA==EMeshGuidedResult::Ok && RA==RB);
    TestEqual(TEXT("same proposal count"),A.Num(),B.Num());
    for(int32 I=0;I<FMath::Min(A.Num(),B.Num());++I)
        TestTrue(TEXT("same ordered proposal and provenance"),A[I].TriangleIndex==B[I].TriangleIndex && A[I].SampleIndex==B[I].SampleIndex && A[I].PointWorldCm==B[I].PointWorldCm && A[I].DirectionWorld==B[I].DirectionWorld);
    TestEqual(TEXT("proposal counter"),Stats.Proposals,B.Num());
    TestTrue(TEXT("traversal counters consistent"),Stats.VisitedNodes>0 && Stats.VisitedTriangles>=Stats.ClippedTriangles && Stats.ClippedTriangles>=Stats.NonemptyClips && Stats.NonemptyClips>=Stats.Proposals);
    TestTrue(TEXT("phase timings nonnegative"),Stats.ValidateMs>=0 && Stats.BoundsMs>=0 && Stats.TraverseMs>=0 && Stats.SortMs>=0 && Stats.ClipMs>=0 && Stats.CentroidEmitMs>=0);
    auto CompareError=[&](const FMeshGuidedProbe& Probe,uint64 Generation,double H,double V,EMeshGuidedResult Expected)
    {
        const auto X=FRGLMeshGuided::Propose(Plain,Probe,Generation,H,V,1,200,8,A);
        const auto Y=FRGLMeshGuided::Propose(Profiled,Probe,Generation,H,V,1,200,8,B,&Stats);
        TestTrue(TEXT("same error and empty outputs"),X==Expected && X==Y && A.IsEmpty() && B.IsEmpty());
        TestEqual(TEXT("profile reset for error"),Stats.Proposals,0);
    };
    CompareError(P,4,10,10,EMeshGuidedResult::StaleSnapshot);
    CompareError(P,3,0,10,EMeshGuidedResult::InvalidInput);
    P.bHit=false; CompareError(P,3,10,10,EMeshGuidedResult::CenterMiss);
    TArray<FMeshGuidedTriangle> Invalid; Invalid.Add({FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector});
    TestFalse(TEXT("plain invalid build"),FRGLMeshGuided::Build(Invalid,8,Plain));
    TestFalse(TEXT("profiled invalid build"),FRGLMeshGuided::Build(Invalid,8,Profiled,&BuildProfile));
    TestEqual(TEXT("failed build has no nodes"),BuildProfile.BuildNodes,0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshGuidedRangeRoundoffTest, "RGL.Divergence.MeshGuided.RangeRoundoff", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLMeshGuidedRangeRoundoffTest::RunTest(const FString&)
{
    TArray<FMeshGuidedTriangle> T = {
        {FVector(100,-100,-100),FVector(100,100,-100),FVector(100,0,100)},
        {FVector(10000.5,-100,-100),FVector(10000.5,100,-100),FVector(10000.5,0,100)}};
    FMeshGuidedMesh Mesh; TestTrue(TEXT("range fixture topology"),FRGLMeshGuided::Build(T,7,Mesh));
    FMeshGuidedProbe P; P.bHit=true; P.EntityId=1; P.SceneGeneration=3; P.MeshGeneration=7; P.NormalWorld=FVector(-1,0,0);
    for (EMeshGuidedPath Path : {EMeshGuidedPath::Legacy,EMeshGuidedPath::FrustumMask,EMeshGuidedPath::EllipticalCone})
    {
        TArray<FMeshGuidedTarget> Targets;
        P.HitWorldCm=FVector(10000.0091,0,0);
        TestTrue(TEXT("observed 0.091mm boundary roundoff accepted"),FRGLMeshGuided::Propose(Mesh,P,3,.15,.15,1,10000,57,Targets,nullptr,Path)==EMeshGuidedResult::Ok);
        TestEqual(TEXT("probe allowance does not expand target clipping range"),Targets.Num(),1);
        if (!Targets.IsEmpty()) TestEqual(TEXT("out-of-range triangle is excluded"),Targets[0].TriangleIndex,0);
        TestEqual(TEXT("hit is not clamped"),P.HitWorldCm.X,10000.0091);
        P.HitWorldCm=FVector(10000.1,0,0);
        TestTrue(TEXT("real far range violation rejected"),FRGLMeshGuided::Propose(Mesh,P,3,.15,.15,1,10000,57,Targets,nullptr,Path)==EMeshGuidedResult::InvalidInput && Targets.IsEmpty());
        P.HitWorldCm=FVector(.99,0,0);
        TestTrue(TEXT("near boundary rounding accepted"),FRGLMeshGuided::Propose(Mesh,P,3,.15,.15,1,10000,0,Targets,nullptr,Path)==EMeshGuidedResult::Ok);
        P.HitWorldCm=FVector(.9,0,0);
        TestTrue(TEXT("real near range violation rejected"),FRGLMeshGuided::Propose(Mesh,P,3,.15,.15,1,10000,0,Targets,nullptr,Path)==EMeshGuidedResult::InvalidInput);
        P.HitWorldCm=FVector(100,1,0);
        TestTrue(TEXT("off-axis probe is still rejected"),FRGLMeshGuided::Propose(Mesh,P,3,.15,.15,1,10000,0,Targets,nullptr,Path)==EMeshGuidedResult::InvalidInput);
    }
    return !HasAnyErrors();
}
#endif
