#include "Misc/AutomationTest.h"
#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
FMeshGuidedProbe PaperProbe()
{
    FMeshGuidedProbe Probe;
    Probe.bHit = true;
    Probe.EntityId = 1;
    Probe.SceneGeneration = 3;
    Probe.MeshGeneration = 7;
    Probe.HitWorldCm = FVector(100, 0, 0);
    Probe.NormalWorld = FVector(-1, 0, 0);
    return Probe;
}

FMeshGuidedTriangle PaperPlate(double Depth, double Y, double Z, double Size)
{
    return {FVector(Depth, Y-Size, Z-Size), FVector(Depth, Y+Size, Z-Size), FVector(Depth, Y, Z+Size)};
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshPaperMaskTest, "RGL.Divergence.MeshGuided.Papers.FrustumParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLMeshPaperMaskTest::RunTest(const FString&)
{
    TArray<FMeshGuidedTriangle> Triangles = {PaperPlate(100, 0, 0, 20), PaperPlate(130, 0, 0, 20)};
    for (int32 I = 0; I < 20; ++I) Triangles.Add(PaperPlate(20 + I * .1, 10 + I * .1, 0, .1));
    FMeshGuidedMesh Mesh;
    if (!TestTrue(TEXT("test mesh builds"), FRGLMeshGuided::Build(Triangles, 7, Mesh))) return false;

    FMeshGuidedProbe Probe = PaperProbe();
    for (int32 Transform = 0; Transform < 2; ++Transform)
    {
        if (Transform)
        {
            Probe.LocalToWorld = FTransform(FQuat(FVector::ForwardVector, .3), FVector(7, 0, 0), FVector(1.25, -1, .5));
            Probe.HitWorldCm = Probe.LocalToWorld.TransformPosition(FVector(100, 0, 0));
        }
        FMeshGuidedProfile LegacyProfile, MaskProfile;
        TArray<FMeshGuidedTarget> Legacy, Masked;
        const auto A = FRGLMeshGuided::Propose(Mesh, Probe, 3, 10, 6, 1, 200, 8, Legacy, &LegacyProfile);
        const auto B = FRGLMeshGuided::Propose(Mesh, Probe, 3, 10, 6, 1, 200, 8, Masked, &MaskProfile, EMeshGuidedPath::FrustumMask);
        TestTrue(TEXT("both paths produce targets"), A==EMeshGuidedResult::Ok && B==A && Legacy.Num()==2);
        TestEqual(TEXT("same target count"), Masked.Num(), Legacy.Num());
        for (int32 I=0; I<FMath::Min(Legacy.Num(),Masked.Num()); ++I)
        {
            TestEqual(TEXT("same triangle"), Masked[I].TriangleIndex, Legacy[I].TriangleIndex);
            TestEqual(TEXT("same sample order"), Masked[I].SampleIndex, Legacy[I].SampleIndex);
            TestTrue(TEXT("same aim position and direction"), Masked[I].PointWorldCm==Legacy[I].PointWorldCm && Masked[I].DirectionWorld==Legacy[I].DirectionWorld);
        }
        TestTrue(TEXT("frustum rejects candidates inside the coarse AABB"), MaskProfile.ClippedTriangles < LegacyProfile.ClippedTriangles);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshPaperConeTest, "RGL.Divergence.MeshGuided.Papers.ConeGeometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLMeshPaperConeTest::RunTest(const FString&)
{
    const FMeshGuidedProbe Probe = PaperProbe();
    const double H = 10, V = 4;
    const double A = 100 * FMath::Tan(FMath::DegreesToRadians(H*.5));
    TArray<FMeshGuidedTarget> Out;
    auto Propose = [&](const TArray<FMeshGuidedTriangle>& Triangles, bool bFar, int32 Budget, double Near=1, double Far=200, double AnchorDepth=100)
    {
        FMeshGuidedMesh Mesh;
        if (!TestTrue(TEXT("geometry mesh builds"), FRGLMeshGuided::Build(Triangles, 7, Mesh))) return false;
        FMeshGuidedProbe FixtureProbe = Probe;
        FixtureProbe.HitWorldCm.X = AnchorDepth;
        return TestTrue(TEXT("cone proposal succeeds"), FRGLMeshGuided::Propose(Mesh, FixtureProbe, 3, H, V, Near, Far,
            Budget, Out, nullptr, EMeshGuidedPath::EllipticalCone, bFar)==EMeshGuidedResult::Ok);
    };
    Propose({PaperPlate(100, 0, 0, 50)}, false, 1);
    TestTrue(TEXT("face interior hit with all vertices outside"), Out.Num()==1 && Out[0].PointWorldCm.Equals(FVector(100, 0, 0), 1.e-8));
    Propose({PaperPlate(100, A*.99, 0, A*.002)}, false, 1);
    TestTrue(TEXT("ellipse-only boundary strip survives broad phase"), Out.Num()==1 && Out[0].PointWorldCm.Y>A*.98);
    Propose({PaperPlate(100, 0, A*.8, .01)}, false, 1);
    TestTrue(TEXT("narrow vertical angle rejects outside plate"), Out.IsEmpty());

    const TArray<FMeshGuidedTriangle> Plates = {PaperPlate(120, 0, 0, 50), PaperPlate(100, 0, 0, 50), PaperPlate(110, 0, 0, 50)};
    Propose(Plates, false, 1);
    TestTrue(TEXT("FIRST target ranks by range instead of triangle index"), Out.Num()==1 && Out[0].TriangleIndex==1);
    Propose(Plates, true, 2);
    TestTrue(TEXT("LAST retains the two farthest ranked proposals"), Out.Num()==2 && Out[0].TriangleIndex==0 && Out[1].TriangleIndex==2);

    const TArray<FMeshGuidedTriangle> EdgeCrossing = {{FVector(100,-20,1), FVector(100,20,1), FVector(100,0,20)}};
    Propose(EdgeCrossing, true, 1);
    TestTrue(TEXT("edge intersection gives a valid off-axis point"), Out.Num()==1 && FMath::Abs(Out[0].PointWorldCm.Z-1)<1.e-7 && FMath::Abs(Out[0].PointWorldCm.Y)>1);
    Propose({PaperPlate(100, 0, 0, 50), PaperPlate(100.5, 0, 0, 50)}, false, 1, 100.1, 101, 100.5);
    TestTrue(TEXT("radial near bound retains eligible off-axis points"), Out.Num()==1 && Out[0].TriangleIndex==0 && Out[0].PointWorldCm.Size()>=100.1-1.e-8);
    Propose(Plates, true, 0);
    TestTrue(TEXT("zero budget produces no proposals"), Out.IsEmpty());
    return !HasAnyErrors();
}
#endif
