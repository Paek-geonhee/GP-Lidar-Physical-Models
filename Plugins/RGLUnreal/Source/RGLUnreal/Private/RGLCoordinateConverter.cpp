#include "RGLCoordinateConverter.h"

namespace
{
constexpr float CentimetersToMeters = 0.01f;

FVector ConvertDirection(const FVector& Value)
{
    return FVector(Value.X, -Value.Y, Value.Z);
}
}

rgl_vec3f FRGLCoordinateConverter::Position(const FVector3f& UnrealPositionCm)
{
    return {{
        UnrealPositionCm.X * CentimetersToMeters,
        -UnrealPositionCm.Y * CentimetersToMeters,
        UnrealPositionCm.Z * CentimetersToMeters
    }};
}

rgl_mat3x4f FRGLCoordinateConverter::Transform(const FTransform& UnrealTransform)
{
    // C * M * C converts handedness. Vertex positions already have the first C applied.
    const FVector X = ConvertDirection(UnrealTransform.TransformVector(FVector::XAxisVector));
    const FVector Y = -ConvertDirection(UnrealTransform.TransformVector(FVector::YAxisVector));
    const FVector Z = ConvertDirection(UnrealTransform.TransformVector(FVector::ZAxisVector));
    const FVector T = ConvertDirection(UnrealTransform.GetTranslation()) * CentimetersToMeters;

    return {{
        {static_cast<float>(X.X), static_cast<float>(Y.X), static_cast<float>(Z.X), static_cast<float>(T.X)},
        {static_cast<float>(X.Y), static_cast<float>(Y.Y), static_cast<float>(Z.Y), static_cast<float>(T.Y)},
        {static_cast<float>(X.Z), static_cast<float>(Y.Z), static_cast<float>(Z.Z), static_cast<float>(T.Z)}
    }};
}
