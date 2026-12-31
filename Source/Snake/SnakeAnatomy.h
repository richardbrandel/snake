#pragma once

// Original procedural anatomy, centimetres. No engine dependency: the profile and
// scale topology can be checked by tools/test-snake-anatomy.cpp without Unreal.
#include <cmath>
#include <algorithm>

namespace SnakeAnatomy
{
constexpr int Rings = 321;
constexpr int Sides = 96;
constexpr double Length = 100.0;
constexpr double Pi = 3.14159265358979323846;
inline double Clamp(double X, double A, double B) { return std::max(A, std::min(B, X)); }
inline double Smooth(double X) { X = Clamp(X, 0., 1.); return X * X * (3. - 2. * X); }
inline double Fract(double X) { return X - std::floor(X); }

// Distance is measured from the nose, not the collision sphere. Broad cheek,
// constricted neck, muscular trunk and a genuinely pointed 24 cm tail.
inline double Radius(double D)
{
    const double X[] = {0., 1.2, 3., 6., 9., 14., 27., 53., 73., 88., 97., 100.};
    const double R[] = {.06, 1.8, 2.75, 3.35, 2.6, 2.65, 3.8, 3.7, 2.8, 1.4, .38, .025};
    for (int I = 1; I < 12; ++I)
        if (D <= X[I]) return R[I-1] + (R[I]-R[I-1]) * Smooth((D-X[I-1])/(X[I]-X[I-1]));
    return R[11];
}
inline double Height(double D) { return Radius(D) * (.65 + .17 * Smooth((D - 8.) / 6.)); }

// The belly is broad/flattened, rather than a circular hose balanced on a point.
inline double Vertical(double D, double Angle)
{
    const double S = std::sin(Angle);
    return Height(D) * (S < -.65 ? -.65 + (S + .65) * .28 : S);
}
inline double FloorOffset(double D) { return Height(D) * .748; }

// Fine overlapping diamond scales, with subtle physical relief (maximum .045 cm).
// Ventral scutes run across the underside, rather than wrapping as toy rings.
inline double Relief(double D, double A)
{
    if (D < 10. || D > 97.) return 0.;
    const double Row = D / .95;
    const double Around = A / (2. * Pi) * 30.;
    const double U = std::abs(Fract(Around + (int(std::floor(Row)) % 2) * .5) - .5) * 2.;
    const double V = std::abs(Fract(Row) - .5) * 2.;
    return .045 * std::pow(std::max(0., 1. - .6 * U - .7 * V), 2.);
}
inline double SurfaceRadius(double D, double A)
{
    // Relief is cut into the nominal envelope, not added outside 7.6 cm.
    return Radius(D) - ((D >= 10. && D <= 97.) ? .045 : 0.) + Relief(D, A);
}
inline int Palette(double D, double A)
{
    const double S = std::sin(A);
    if (S < -.48) return 2;
    const double Saddle = std::sin(D * .36 + .6 * std::cos(A * 2.));
    const double SideSpot = std::sin(D * .67 + std::cos(A) * 2.4);
    if ((S > .15 && Saddle > .36) || (S <= .15 && SideSpot > .72)) return 1;
    return 0;
}

struct FColor { double R, G, B; };
inline FColor Mix(FColor A, FColor B, double T)
{
    return { A.R+(B.R-A.R)*T, A.G+(B.G-A.G)*T, A.B+(B.B-A.B)*T };
}
// Continuous pigment field: no per-quad colour classification. Warped saddle
// edges and fine cellular pigmentation interpolate across vertices, including
// across the old palette section boundaries. Trigonometric angular frequencies
// are integers so the pattern matches exactly at the longitudinal UV seam.
inline FColor SkinColor(double D, double A)
{
    const double S=std::sin(A);
    const double Noise=std::sin(D*1.17+std::sin(A*7.))*std::sin(D*.49+std::cos(A*5.));
    const double Warp=.55*std::sin(D*.14)+.7*std::cos(A*2.)+.18*Noise;
    const double Saddle=Smooth((std::sin(D*.32+Warp)+.12+Noise*.23)/.65);
    const double Flank=Smooth((std::sin(D*.63+std::cos(A)*2.+Noise*.3)-.52)/.42);
    const double Dorsal=Smooth((S+.32)/.7);
    const double Mark=Clamp(Saddle*Dorsal+Flank*(1.-Dorsal)*.7,0.,1.);
    FColor Color=Mix({.255,.217,.124},{.072,.059,.031},Mark);
    Color=Mix(Color,{.38,.325,.20},.10+.08*Noise);
    const double Belly=Smooth((-.23-S)/.43);
    Color=Mix(Color,{.47,.40,.267},Belly);
    const double Row=D/.95;
    const double U=std::abs(Fract(A/(2.*Pi)*30.+(int(std::floor(Row))%2)*.5)-.5)*2.;
    const double V=std::abs(Fract(Row)-.5)*2.;
    const double Edge=Smooth((.6*U+.7*V-.65)/.32);
    const double Scute=Smooth((std::abs(std::sin(D*Pi/.95))-.87)/.13);
    const double ScaleShade=(D>10. ? (1.-.22*Edge*(1.-Belly)-.13*Scute*Belly) : 1.);
    return {Color.R*ScaleShade,Color.G*ScaleShade,Color.B*ScaleShade};
}

// Shared by rendering and the standalone topology test. The last vertex in a
// ring duplicates the first for UV wrapping; tests weld that pair geometrically.
template<class Emit> void Triangles(Emit Add)
{
    const int Stride = Sides + 1;
    for (int I = 0; I < Rings - 1; ++I)
        for (int J = 0; J < Sides; ++J)
        {
            const int M = Palette((I + .5) * Length / (Rings - 1), 2. * Pi * (J + .5) / Sides);
            const int K = I * Stride + J;
            // UE front faces use the OPPOSITE of the conventional outward
            // cross(edge1,edge2). Keep analytical vertex normals outward.
            Add(M, K, K + 1, K + Stride);
            Add(M, K + 1, K + Stride + 1, K + Stride);
        }
    const int Cap = Rings * Stride;
    for (int J = 0; J < Sides; ++J)
    {
        Add(0, Cap, J + 1, J);
        const int K = (Rings - 1) * Stride + J;
        Add(0, Cap + 1, K, K + 1);
    }
}
}
