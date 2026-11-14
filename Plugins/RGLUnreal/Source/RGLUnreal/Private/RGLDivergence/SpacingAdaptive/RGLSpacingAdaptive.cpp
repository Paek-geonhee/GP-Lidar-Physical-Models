#include "RGLDivergence/SpacingAdaptive/RGLSpacingAdaptive.h"

namespace
{
bool Valid(const FRGLPhysicalRay& Ray, const FRGLSpacingSettings& S)
{
    if (!S.bEnabled || (S.HorizontalFullDegrees == 0 && S.VerticalFullDegrees == 0)) return true;
    return FMath::IsFinite(S.HorizontalFullDegrees) && FMath::IsFinite(S.VerticalFullDegrees)
        && S.HorizontalFullDegrees >= 0 && S.HorizontalFullDegrees < 180
        && S.VerticalFullDegrees >= 0 && S.VerticalFullDegrees < 180
        && FMath::IsFinite(S.ReferenceRangeMeters) && S.ReferenceRangeMeters > 0
        && FMath::IsFinite(S.MaxCellDiameterMeters) && S.MaxCellDiameterMeters > 0
        && FMath::IsFinite(S.RangeDiscontinuityMeters) && S.RangeDiscontinuityMeters >= 0
        && S.MaxSupplementalSamples >= 0 && S.MaxSupplementalSamples <= 1000000
        && S.MaxRefinementRounds >= 0 && S.MaxRefinementRounds <= 24
        && !Ray.DirectionSensorLocal.ContainsNaN() && !Ray.DirectionSensorLocal.IsNearlyZero();
}

bool IsOff(const FRGLSpacingSettings& S)
{
    return !S.bEnabled || (S.HorizontalFullDegrees == 0 && S.VerticalFullDegrees == 0);
}

bool SameInput(const FRGLPhysicalRay& A, const FRGLPhysicalRay& B,
    const FRGLSpacingSettings& X, const FRGLSpacingSettings& Y)
{
    return A.OriginSensorLocal == B.OriginSensorLocal && A.DirectionSensorLocal == B.DirectionSensorLocal
        && A.MinimumRangeMeters == B.MinimumRangeMeters && A.MaximumRangeMeters == B.MaximumRangeMeters
        && A.SensorId == B.SensorId && A.LocalRayIndex == B.LocalRayIndex
        && A.StableSensorId == B.StableSensorId && A.ExperimentSeed == B.ExperimentSeed
        && A.CaptureSequence == B.CaptureSequence && A.DivergenceSampleIndex == B.DivergenceSampleIndex
        && X.bEnabled == Y.bEnabled && X.HorizontalFullDegrees == Y.HorizontalFullDegrees
        && X.VerticalFullDegrees == Y.VerticalFullDegrees
        && X.ReferenceRangeMeters == Y.ReferenceRangeMeters && X.MaxCellDiameterMeters == Y.MaxCellDiameterMeters
        && X.RangeDiscontinuityMeters == Y.RangeDiscontinuityMeters
        && X.MaxSupplementalSamples == Y.MaxSupplementalSamples && X.MaxRefinementRounds == Y.MaxRefinementRounds;
}

double Radius(double Degrees, double Range)
{
    return Range * FMath::Tan(FMath::DegreesToRadians(Degrees * 0.5));
}

bool NeedsSplit(const FRGLSpacingCell& Cell, const FRGLSpacingSettings& S)
{
    const double X = (Cell.MaxX - Cell.MinX) * Radius(S.HorizontalFullDegrees, S.ReferenceRangeMeters);
    const double Y = (Cell.MaxY - Cell.MinY) * Radius(S.VerticalFullDegrees, S.ReferenceRangeMeters);
    return FMath::Sqrt(X * X + Y * Y) > S.MaxCellDiameterMeters;
}

bool IntersectsDisk(const FRGLSpacingCell& Cell)
{
    const double X = FMath::Clamp(0.0, Cell.MinX, Cell.MaxX);
    const double Y = FMath::Clamp(0.0, Cell.MinY, Cell.MaxY);
    return X * X + Y * Y <= 1.0;
}

bool Adjacent(const FRGLSpacingCell& A, const FRGLSpacingCell& B)
{
    const bool TouchX = A.MaxX == B.MinX || B.MaxX == A.MinX;
    const bool TouchY = A.MaxY == B.MinY || B.MaxY == A.MinY;
    const bool OverlapX = FMath::Min(A.MaxX, B.MaxX) >= FMath::Max(A.MinX, B.MinX);
    const bool OverlapY = FMath::Min(A.MaxY, B.MaxY) >= FMath::Max(A.MinY, B.MinY);
    return (TouchX && OverlapY) || (TouchY && OverlapX);
}

void AppendSample(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& S,
    FRGLSpacingCell& Cell, FRGLSpacingBatch& Batch)
{
    double X = (Cell.MinX + Cell.MaxX) * 0.5;
    double Y = (Cell.MinY + Cell.MaxY) * 0.5;
    // For clipped edge cells use a deterministic in-cell point nearest the origin.
    if (X * X + Y * Y > 1.0)
    {
        X = FMath::Clamp(0.0, Cell.MinX, Cell.MaxX);
        Y = FMath::Clamp(0.0, Cell.MinY, Cell.MaxY);
    }
    const FVector Forward = Base.DirectionSensorLocal.GetSafeNormal();
    const FVector Reference = FMath::Abs(Forward.Z) < 0.9 ? FVector::UpVector : FVector::RightVector;
    const FVector Right = FVector::CrossProduct(Reference, Forward).GetSafeNormal();
    const FVector Up = FVector::CrossProduct(Forward, Right).GetSafeNormal();
    FRGLSpacingSample Sample;
    Sample.Ray = Base;
    Cell.SampleIndex = Batch.Samples.Num();
    Sample.Ray.DivergenceSampleIndex = Cell.SampleIndex;
    Sample.PlaneX = X * Radius(S.HorizontalFullDegrees, S.ReferenceRangeMeters);
    Sample.PlaneY = Y * Radius(S.VerticalFullDegrees, S.ReferenceRangeMeters);
    Sample.Ray.DirectionSensorLocal = (Forward * S.ReferenceRangeMeters
        + Right * Sample.PlaneX + Up * Sample.PlaneY).GetSafeNormal();
    Batch.Samples.Add(Sample);
}

bool Split(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& S,
    const FRGLSpacingCell& Parent, FRGLSpacingBatch& Batch, TArray<FRGLSpacingCell>& Next)
{
    if (Parent.Round >= S.MaxRefinementRounds)
    {
        Batch.bCapReached = Batch.bSpacingUnresolved = true;
        Next.Add(Parent);
        return false;
    }
    const double MidX = (Parent.MinX + Parent.MaxX) * 0.5;
    const double MidY = (Parent.MinY + Parent.MaxY) * 0.5;
    FRGLSpacingCell Children[4];
    for (int32 I = 0; I < 4; ++I)
    {
        FRGLSpacingCell& C = Children[I];
        C.MinX = (I & 1) ? MidX : Parent.MinX; C.MaxX = (I & 1) ? Parent.MaxX : MidX;
        C.MinY = (I & 2) ? MidY : Parent.MinY; C.MaxY = (I & 2) ? Parent.MaxY : MidY;
        C.Round = Parent.Round + 1;
    }
    int32 Count = 0;
    for (int32 I = 0; I < 4; ++I)
    {
        if ((Parent.MinX == Parent.MaxX && (I & 1)) || (Parent.MinY == Parent.MaxY && (I & 2))) continue;
        if (IntersectsDisk(Children[I])) ++Count;
    }
    // Keep a parent intact when its full split does not fit: no partial-cell coverage claim.
    if (Batch.Samples.Num() - 1 + Count > S.MaxSupplementalSamples)
    {
        Batch.bCapReached = Batch.bSpacingUnresolved = true;
        Next.Add(Parent);
        return false;
    }
    for (int32 I = 0; I < 4; ++I)
    {
        if ((Parent.MinX == Parent.MaxX && (I & 1)) || (Parent.MinY == Parent.MaxY && (I & 2))) continue;
        auto& C = Children[I];
        if (!IntersectsDisk(C)) continue;
        AppendSample(Base, S, C, Batch);
        Next.Add(C);
    }
    return true;
}
}

bool FRGLSpacingAdaptive::BuildInitial(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& S,
    FRGLSpacingBatch& Out)
{
    if (!Valid(Base, S)) return false;
    FRGLSpacingBatch Result;
    Result.BaseSnapshot = Base;
    Result.SettingsSnapshot = S;
    FRGLSpacingSample Center;
    Center.Ray = Base;
    Center.Ray.DivergenceSampleIndex = 0;
    Result.Samples.Add(Center);
    if (!IsOff(S))
    {
        Result.Frontier.Add(FRGLSpacingCell());
        if (S.HorizontalFullDegrees == 0) Result.Frontier[0].MinX = Result.Frontier[0].MaxX = 0;
        if (S.VerticalFullDegrees == 0) Result.Frontier[0].MinY = Result.Frontier[0].MaxY = 0;
        if (NeedsSplit(Result.Frontier[0], S))
        {
            TArray<FRGLSpacingCell> InitialCells;
            Split(Base, S, Result.Frontier[0], Result, InitialCells);
            Result.Frontier = MoveTemp(InitialCells);
        }
        for (const auto& C : Result.Frontier) Result.bSpacingUnresolved |= NeedsSplit(C, S);
    }
    Out = MoveTemp(Result);
    return true;
}

bool FRGLSpacingAdaptive::BuildOnePass(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& S,
    FRGLSpacingBatch& Out)
{
    FRGLSpacingBatch Result;
    if (!BuildInitial(Base, S, Result)) return false;
    while (Result.Frontier.Num())
    {
        TArray<FRGLSpacingCell> Next;
        bool bSplit = false;
        for (const FRGLSpacingCell& C : Result.Frontier)
        {
            if (NeedsSplit(C, S)) bSplit |= Split(Base, S, C, Result, Next);
            else Next.Add(C);
        }
        Result.Frontier = MoveTemp(Next);
        if (!bSplit) break;
    }
    Result.bSpacingUnresolved = false;
    for (const auto& C : Result.Frontier) Result.bSpacingUnresolved |= NeedsSplit(C, S);
    Out = MoveTemp(Result);
    return true;
}

bool FRGLSpacingAdaptive::RefineFromResults(const FRGLPhysicalRay& Base, const FRGLSpacingSettings& S,
    const FRGLSpacingBatch& Previous, const TArray<FRGLSpacingObservation>& Observations,
    FRGLSpacingBatch& Out)
{
    if (!Valid(Base, S) || !SameInput(Base, Previous.BaseSnapshot, S, Previous.SettingsSnapshot)
        || Previous.Samples.IsEmpty() || Observations.Num() != Previous.Frontier.Num()) return false;
    TSet<int32> Seen;
    for (const auto& O : Observations)
    {
        if (Seen.Contains(O.SampleIndex) || (O.bHit && (!FMath::IsFinite(O.DistanceMeters)
            || O.DistanceMeters < 0 || O.EntityId == INDEX_NONE))) return false;
        Seen.Add(O.SampleIndex);
    }
    for (const auto& C : Previous.Frontier)
        if (!Seen.Contains(C.SampleIndex) || !Previous.Samples.IsValidIndex(C.SampleIndex)) return false;
    FRGLSpacingBatch Result = Previous;
    TArray<FRGLSpacingCell> Next;
    for (const auto& C : Previous.Frontier)
    {
        const FRGLSpacingObservation* O = Observations.FindByPredicate(
            [&C](const FRGLSpacingObservation& Value) { return Value.SampleIndex == C.SampleIndex; });
        bool bRefine = false;
        for (const auto& Other : Previous.Frontier)
        {
            if (Other.SampleIndex == C.SampleIndex || !Adjacent(C, Other)) continue;
            const FRGLSpacingObservation* Neighbor = Observations.FindByPredicate(
                [&Other](const FRGLSpacingObservation& Value) { return Value.SampleIndex == Other.SampleIndex; });
            if (O->bHit != Neighbor->bHit || (O->bHit && Neighbor->bHit
                && (O->EntityId != Neighbor->EntityId
                    || FMath::Abs(O->DistanceMeters - Neighbor->DistanceMeters) > S.RangeDiscontinuityMeters)))
            {
                bRefine = true;
                break;
            }
        }
        if (bRefine && NeedsSplit(C, S)) Split(Base, S, C, Result, Next);
        else Next.Add(C);
    }
    Result.Frontier = MoveTemp(Next);
    Result.bSpacingUnresolved = false;
    for (const auto& C : Result.Frontier) Result.bSpacingUnresolved |= NeedsSplit(C, S);
    Out = MoveTemp(Result);
    return true;
}
