#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace RGLSurfaceSelection
{
template <class Vector> double Dot(const Vector &A, const Vector &B)
{
    return A[0] * B[0] + A[1] * B[1] + A[2] * B[2];
}

template <class Vector>
bool IntersectsBox(const Vector &Origin, const Vector &Direction, const Vector &Min, const Vector &Max, double Near,
                   double Far)
{
    for (int Axis = 0; Axis < 3; ++Axis)
    {
        // Expand the broad phase slightly so shared triangle edges survive rounding.
        const double Slack = 1.e-12 * std::max({1.0, std::abs(Min[Axis]), std::abs(Max[Axis]), std::abs(Origin[Axis])});
        const double Low = Min[Axis] - Slack - Origin[Axis];
        const double High = Max[Axis] + Slack - Origin[Axis];
        if (Direction[Axis] == 0)
        {
            if (Low > 0 || High < 0)
                return false;
            continue;
        }
        const double A = Low / Direction[Axis];
        const double B = High / Direction[Axis];
        Near = std::max(Near, std::min(A, B));
        Far = std::min(Far, std::max(A, B));
        if (Near > Far)
            return false;
    }
    return true;
}

// Shear along the dominant ray axis and test the projected edges in double precision.
// The direction need not be normalized, so a local transform preserves world ray t.
template <class Vector>
std::optional<double> IntersectTriangle(const Vector &Origin, const Vector &Direction, const Vector &A, const Vector &B,
                                        const Vector &C, double Near, double Far)
{
    int Z = 0;
    for (int Axis = 1; Axis < 3; ++Axis)
        if (std::abs(Direction[Axis]) > std::abs(Direction[Z]))
            Z = Axis;
    if (Direction[Z] == 0)
        return std::nullopt;

    int X = (Z + 1) % 3;
    int Y = (X + 1) % 3;
    if (Direction[Z] < 0)
        std::swap(X, Y);
    const double ShearX = Direction[X] / Direction[Z];
    const double ShearY = Direction[Y] / Direction[Z];
    const auto Project = [&](const Vector &P) {
        const double Depth = P[Z] - Origin[Z];
        return std::array<double, 3>{P[X] - Origin[X] - ShearX * Depth, P[Y] - Origin[Y] - ShearY * Depth,
                                     Depth / Direction[Z]};
    };
    const auto PA = Project(A), PB = Project(B), PC = Project(C);
    const double U = PB[0] * PC[1] - PB[1] * PC[0];
    const double V = PC[0] * PA[1] - PC[1] * PA[0];
    const double W = PA[0] * PB[1] - PA[1] * PB[0];
    if (std::min({U, V, W}) < 0 && std::max({U, V, W}) > 0)
        return std::nullopt;
    const double Determinant = U + V + W;
    if (Determinant == 0)
        return std::nullopt;
    const double T = (U * PA[2] + V * PB[2] + W * PC[2]) / Determinant;
    return T >= Near && T <= Far ? std::optional<double>(T) : std::nullopt;
}

// For a zero-origin beam-local ray with positive Z strictly dominant. Keep the
// reference operand order: a one-ULP difference can change a shared-edge tie.
class FPositiveZRay
{
  public:
    FPositiveZRay(double X, double Y, double Z) : Sx(X / Z), Sy(Y / Z), Dz(Z)
    {
    }
    template <class Vector>
    std::optional<double> Intersect(const Vector &A, const Vector &B, const Vector &C, double Far) const
    {
        const double Ax = A[0] - Sx * A[2], Ay = A[1] - Sy * A[2];
        const double Bx = B[0] - Sx * B[2], By = B[1] - Sy * B[2];
        const double Cx = C[0] - Sx * C[2], Cy = C[1] - Sy * C[2];
        const double U = Cx * By - Cy * Bx, V = Ax * Cy - Ay * Cx, W = Bx * Ay - By * Ax;
        if ((U < 0. || V < 0. || W < 0.) && (U > 0. || V > 0. || W > 0.))
            return std::nullopt;
        const double Det = U + V + W;
        if (Det == 0.)
            return std::nullopt;
        const double T = (U * (A[2] / Dz) + V * (B[2] / Dz) + W * (C[2] / Dz)) / Det;
        return T >= 0. && T <= Far ? std::optional<double>(T) : std::nullopt;
    }

  private:
    double Sx, Sy, Dz;
};

}
