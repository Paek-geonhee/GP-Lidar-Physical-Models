#include "RGLDivergence/NativeReference/RGLNativeDivergenceReference.h"
#include <cmath>

bool FRGLNativeDivergenceReference::BuildSamples(const FRGLNativeReferencePose& Pose,
    double HorizontalDegrees, double VerticalDegrees, TArray<FRGLNativeReferenceSample>& OutSamples)
{
    FRGLNativeReferencePattern Pattern;
    if (!BuildPattern(HorizontalDegrees, VerticalDegrees, Pattern)) { OutSamples.Reset(); return false; }
    return BuildSamples(Pose, Pattern, OutSamples);
}

bool FRGLNativeDivergenceReference::BuildSamples(const FRGLNativeReferencePose& Pose,
    const FRGLNativeReferencePattern& Pattern, TArray<FRGLNativeReferenceSample>& OutSamples)
{
    OutSamples.Reset();
    const auto FiniteVector = [](const FVector& V) { return FMath::IsFinite(V.X) && FMath::IsFinite(V.Y) && FMath::IsFinite(V.Z); };
    if ((Pattern.Count != 1 && Pattern.Count != SamplesPerBeam) ||
        !FiniteVector(Pose.OriginMeters) || !FiniteVector(Pose.AxisX) || !FiniteVector(Pose.AxisY) || !FiniteVector(Pose.AxisZ) ||
        !FMath::IsNearlyEqual(Pose.AxisX.SizeSquared(), 1.0, 1.e-5) ||
        !FMath::IsNearlyEqual(Pose.AxisY.SizeSquared(), 1.0, 1.e-5) ||
        !FMath::IsNearlyEqual(Pose.AxisZ.SizeSquared(), 1.0, 1.e-5) ||
        FMath::Abs(FVector::DotProduct(Pose.AxisX, Pose.AxisY)) > 1.e-5 ||
        FMath::Abs(FVector::DotProduct(Pose.AxisX, Pose.AxisZ)) > 1.e-5 ||
        FMath::Abs(FVector::DotProduct(Pose.AxisY, Pose.AxisZ)) > 1.e-5 ||
        FVector::DotProduct(FVector::CrossProduct(Pose.AxisX, Pose.AxisY), Pose.AxisZ) < 0.99999)
    {
        return false;
    }
    OutSamples.Reserve(Pattern.Count);
    OutSamples.Add({0, Pose.OriginMeters, Pose.AxisZ});
    for (int32 I = 1; I < Pattern.Count; ++I)
    {
        const auto& D = Pattern.Directions[I];
        const auto Component=[&](double X,double Y,double Z)
        {return std::fma(static_cast<float>(Z),D.Z,std::fma(static_cast<float>(Y),D.Y,static_cast<float>(X)*D.X));};
        const FVector Direction(Component(Pose.AxisX.X,Pose.AxisY.X,Pose.AxisZ.X),
            Component(Pose.AxisX.Y,Pose.AxisY.Y,Pose.AxisZ.Y),Component(Pose.AxisX.Z,Pose.AxisY.Z,Pose.AxisZ.Z));
        OutSamples.Add({I, Pose.OriginMeters, Direction});
    }
    return true;
}

bool FRGLNativeDivergenceReference::BuildPattern(double HorizontalDegrees, double VerticalDegrees,
    FRGLNativeReferencePattern& OutPattern)
{
    OutPattern.Count = 0;
    if (!FMath::IsFinite(HorizontalDegrees) || !FMath::IsFinite(VerticalDegrees) ||
        HorizontalDegrees < 0 || VerticalDegrees < 0 || (HorizontalDegrees == 0) != (VerticalDegrees == 0)) { return false; }
    OutPattern.Count = HorizontalDegrees == 0 ? 1 : SamplesPerBeam;
    OutPattern.Directions[0] = FVector3f(0, 0, 1);
    if (HorizontalDegrees == 0) { return true; }
    // Match the pinned native float angle stages; do not invent double-precision rays.
    // CPU/GPU transcendental and fused arithmetic still need runtime parity checks.
    const float HalfH = static_cast<float>(FMath::DegreesToRadians(HorizontalDegrees)) * 0.5f;
    const float HalfV = static_cast<float>(FMath::DegreesToRadians(VerticalDegrees)) * 0.5f;
    for (int32 Layer = 0; Layer < 3; ++Layer)
    {
        const float Scale = 1.0f - static_cast<float>(Layer) / 3.0f;
        for (int32 Vertex = 0; Vertex < 19; ++Vertex)
        {
            const float Phi = static_cast<float>(Vertex) * (2.0f * static_cast<float>(PI) / 19.0f);
            const float H = (HalfH * Scale) * FMath::Cos(Phi);
            const float V = (HalfV * Scale) * FMath::Sin(Phi);
            const float DX=FMath::Sin(H),DY=-FMath::Sin(V)*FMath::Cos(H),DZ=FMath::Cos(V)*FMath::Cos(H);
            OutPattern.Directions[1 + Layer * 19 + Vertex] = FVector3f(DX, DY, DZ);
        }
    }
    return true;
}

bool FRGLNativeDivergenceReference::Reduce(const TArray<FRGLNativeReferenceHit>& Slots, FRGLNativeReferenceSelection& Out)
{
    Out = {};
    if (Slots.Num() != 1 && Slots.Num() != SamplesPerBeam) { return false; }
    for (const auto& Hit : Slots)
    {
        if (Hit.bHit && (!FMath::IsFinite(Hit.DistanceMeters) || !FMath::IsFinite(Hit.ActualPositionMeters.X) ||
            !FMath::IsFinite(Hit.ActualPositionMeters.Y) || !FMath::IsFinite(Hit.ActualPositionMeters.Z) ||
            (Hit.bHasIntensity && !FMath::IsFinite(Hit.Intensity)))) { return false; }
    }
    int32 FirstHit = INDEX_NONE;
    bool bAllIntensities = true;
    for (int32 I = 0; I < Slots.Num(); ++I)
    {
        if (!Slots[I].bHit) { continue; }
        if (FirstHit == INDEX_NONE) { FirstHit = I; }
        bAllIntensities &= Slots[I].bHasIntensity;
    }
    if (FirstHit == INDEX_NONE) { return true; }
    Out.First = Out.Second = Out.Last = FirstHit;
    if (bAllIntensities) { Out.Strongest = Out.SecondStrongest = FirstHit; Out.bIntensityComplete = true; }
    for (int32 I = FirstHit + 1; I < Slots.Num(); ++I)
    {
        if (!Slots[I].bHit) { continue; }
        const double D = Slots[I].DistanceMeters;
        if (D < Slots[Out.First].DistanceMeters) { Out.Second = Out.First; Out.First = I; }
        else if (Slots[Out.First].DistanceMeters < D && D < Slots[Out.Second].DistanceMeters) { Out.Second = I; }
        if (D > Slots[Out.Last].DistanceMeters) { Out.Last = I; }
        if (bAllIntensities)
        {
            const double Value = Slots[I].Intensity;
            if (Value > Slots[Out.Strongest].Intensity) { Out.SecondStrongest = Out.Strongest; Out.Strongest = I; }
            else if (Slots[Out.Strongest].Intensity > Value && Value > Slots[Out.SecondStrongest].Intensity) { Out.SecondStrongest = I; }
        }
    }
    return true;
}

FVector FRGLNativeDivergenceReference::CenterAxisPosition(const FRGLNativeReferencePose& Pose, double DistanceMeters)
{
    return Pose.OriginMeters + DistanceMeters * Pose.AxisZ;
}

bool FRGLNativeDivergenceReference::Recover(const TArray<FRGLNativeReferenceKey>& Sidecar,
    const TArray<uint32>& RayIndices, const TArray<FRGLNativeReferenceHit>& Hits,
    TArray<FRGLNativeReferenceRecoveredHit>& Out)
{
    Out.Reset();
    if (RayIndices.Num() != Hits.Num()) { return false; }
    for (const auto& Key : Sidecar)
    {
        if (!Key.StableSensorId.IsValid() || Key.SensorId < 0 || Key.LocalRayIndex < 0 ||
            Key.SampleIndex < 0 || Key.SampleIndex >= SamplesPerBeam) { return false; }
    }
    TSet<uint32> Seen;
    TArray<FRGLNativeReferenceRecoveredHit> Pending;
    Pending.Reserve(Hits.Num());
    for (int32 I = 0; I < Hits.Num(); ++I)
    {
        const uint32 Index = RayIndices[I];
        if (Index >= static_cast<uint32>(Sidecar.Num()) || Seen.Contains(Index) || !Hits[I].bHit) { return false; }
        Seen.Add(Index);
        Pending.Add({Sidecar[Index], Hits[I]});
    }
    Out = MoveTemp(Pending);
    return true;
}
