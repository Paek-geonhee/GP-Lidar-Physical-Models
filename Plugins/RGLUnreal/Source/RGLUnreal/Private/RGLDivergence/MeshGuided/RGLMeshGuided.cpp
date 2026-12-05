#include "RGLDivergence/MeshGuided/RGLMeshGuided.h"
#include "HAL/PlatformTime.h"
#include <limits>

namespace
{
struct FPhaseTimer
{
    double *Output;
    double Start;
    explicit FPhaseTimer(double *In) : Output(In), Start(In ? FPlatformTime::Seconds() : 0)
    {
    }
    void Stop()
    {
        if (Output)
        {
            *Output += (FPlatformTime::Seconds() - Start) * 1000.0;
            Output = nullptr;
        }
    }
    ~FPhaseTimer()
    {
        Stop();
    }
};
FBox BoundsOf(const FMeshGuidedTriangle &T)
{
    FBox B(ForceInit);
    B += T.A;
    B += T.B;
    B += T.C;
    return B;
}
bool Finite(const FVector &V)
{
    return FMath::IsFinite(V.X) && FMath::IsFinite(V.Y) && FMath::IsFinite(V.Z);
}
int32 BuildNode(FMeshGuidedMesh &Mesh, int32 First, int32 Count)
{
    const int32 Index = Mesh.Nodes.AddDefaulted();
    FBox Bounds(ForceInit), Centers(ForceInit);
    for (int32 I = First; I < First + Count; ++I)
    {
        const FBox B = BoundsOf(Mesh.Triangles[Mesh.Order[I]]);
        Bounds += B;
        Centers += B.GetCenter();
    }
    Mesh.Nodes[Index].Bounds = Bounds;
    if (Count <= 4)
    {
        Mesh.Nodes[Index].First = First;
        Mesh.Nodes[Index].Count = Count;
        return Index;
    }
    const FVector Extent = Centers.GetExtent();
    const int32 Axis = Extent.X >= Extent.Y && Extent.X >= Extent.Z ? 0 : (Extent.Y >= Extent.Z ? 1 : 2);
    // Tie-break by triangle index for reproducible trees.
    TArray<int32> Part;
    Part.Reserve(Count);
    for (int32 I = First; I < First + Count; ++I)
        Part.Add(Mesh.Order[I]);
    Part.Sort([&](int32 A, int32 B) {
        const double X = BoundsOf(Mesh.Triangles[A]).GetCenter()[Axis],
                     Y = BoundsOf(Mesh.Triangles[B]).GetCenter()[Axis];
        return X == Y ? A < B : X < Y;
    });
    for (int32 I = 0; I < Count; ++I)
        Mesh.Order[First + I] = Part[I];
    const int32 Half = Count / 2;
    const int32 L = BuildNode(Mesh, First, Half), R = BuildNode(Mesh, First + Half, Count - Half);
    Mesh.Nodes[Index].Left = L;
    Mesh.Nodes[Index].Right = R;
    return Index;
}
}
bool FRGLMeshGuided::Build(const TArray<FMeshGuidedTriangle> &Triangles, uint64 MeshGeneration, FMeshGuidedMesh &Out,
                           FMeshGuidedProfile *Profile)
{
    if (Profile)
    {
        *Profile = FMeshGuidedProfile();
        Profile->BuildInputTriangles = Triangles.Num();
    }
    FPhaseTimer Timer(Profile ? &Profile->BuildMs : nullptr);
    Out = FMeshGuidedMesh();
    if (Triangles.IsEmpty())
        return false;
    for (const FMeshGuidedTriangle &T : Triangles)
        if (!Finite(T.A) || !Finite(T.B) || !Finite(T.C) ||
            FVector::CrossProduct(T.B - T.A, T.C - T.A).SizeSquared() < 1.e-16)
            return false;
    Out.MeshGeneration = MeshGeneration;
    Out.Triangles = Triangles;
    for (int32 I = 0; I < Triangles.Num(); ++I)
        Out.Order.Add(I);
    BuildNode(Out, 0, Out.Order.Num());
    if (Profile)
        Profile->BuildNodes = Out.Nodes.Num();
    return true;
}
