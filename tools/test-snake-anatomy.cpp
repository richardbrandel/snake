// Run: c++ -std=c++17 -O2 tools/test-snake-anatomy.cpp -o /tmp/snake-anatomy-test && /tmp/snake-anatomy-test
#include "../Source/Snake/SnakeAnatomy.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <utility>
#include <array>

using Vec=std::array<double,3>;
Vec Sub(Vec A,Vec B) { return {A[0]-B[0],A[1]-B[1],A[2]-B[2]}; }
Vec Cross(Vec A,Vec B) { return {A[1]*B[2]-A[2]*B[1],A[2]*B[0]-A[0]*B[2],A[0]*B[1]-A[1]*B[0]}; }
double Dot(Vec A,Vec B) { return A[0]*B[0]+A[1]*B[1]+A[2]*B[2]; }

int main()
{
    using namespace SnakeAnatomy;
    double MaxDiameter=0., LastTail=Radius(73.);
    for (int I=0; I<=10000; ++I)
    {
        const double D=I*.01;
        assert(Radius(D)>0. && Radius(D)<=3.8);
        assert(std::abs(Vertical(D,1.5*Pi)+FloorOffset(D))<1.e-8);
        if (D>73.) { assert(Radius(D)<=LastTail+1.e-9); LastTail=Radius(D); }
        if (I>0) assert(std::abs(Height(D)-Height(D-.01))<.03);
        for (int J=0; J<Sides; ++J)
        {
            const double A=2.*Pi*J/Sides, R=SurfaceRadius(D,A);
            assert(std::isfinite(R) && R>0. && R<=3.8);
            MaxDiameter=std::max(MaxDiameter,2.*R);
            assert(Palette(D,A)>=0 && Palette(D,A)<3);
        }
        assert(Palette(D,1.5*Pi)==2);
        assert(std::abs(SurfaceRadius(D,0.)-SurfaceRadius(D,2.*Pi))<1.e-8);
        const auto C=SkinColor(D,0.), Seam=SkinColor(D,2.*Pi);
        assert(std::abs(C.R-Seam.R)<1.e-8 && std::abs(C.G-Seam.G)<1.e-8 && std::abs(C.B-Seam.B)<1.e-8);
        assert(C.R>0 && C.R<1 && C.G>0 && C.G<1 && C.B>0 && C.B<1);
    }
    assert(Radius(100.)<.03 && MaxDiameter>7.5);
    const int Count=Rings*(Sides+1)+2;
    auto Weld=[](int V) {
        if (V>=Rings*(Sides+1)) return Rings*Sides+(V-Rings*(Sides+1));
        return (V/(Sides+1))*Sides+(V%(Sides+1))%Sides;
    };
    std::map<std::pair<int,int>,int> Edges,Direction;
    std::set<int> Vertices;
    int Faces=0, Sections[3]={0,0,0}, UEWindingChecks=0;
    auto Point=[](int V)->Vec {
        if(V>=Rings*(Sides+1)) return {V==Rings*(Sides+1) ? 5. : -95.,0.,0.};
        const double D=(V/(Sides+1))*Length/(Rings-1), A=2.*Pi*(V%(Sides+1))/Sides;
        return {5.-D,SurfaceRadius(D,A)*std::cos(A),Vertical(D,A)+Relief(D,A)*std::sin(A)};
    };
    Triangles([&](int M,int A,int B,int C) {
        assert(A>=0 && B>=0 && C>=0 && A<Count && B<Count && C<Count);
        const Vec P=Point(A), Q=Point(B), R=Point(C);
        const Vec FaceCross=Cross(Sub(Q,P),Sub(R,P));
        if (A>=Rings*(Sides+1))
        {
            const Vec Outward={A==Rings*(Sides+1) ? 1. : -1.,0.,0.};
            assert(Dot(FaceCross,Outward)<0); ++UEWindingChecks;
        }
        else if (P[0]<-10. && P[0]>-90.)
        {
            const Vec Outward={0.,P[1]+Q[1]+R[1],P[2]+Q[2]+R[2]};
            // UE's KismetProceduralMeshLibrary uses reversed cross for front
            // normals. Closed-manifold consistency alone cannot catch this.
            assert(Dot(FaceCross,Outward)<0); ++UEWindingChecks;
        }
        A=Weld(A); B=Weld(B); C=Weld(C);
        assert(A!=B && B!=C && A!=C);
        ++Faces; ++Sections[M]; Vertices.insert(A); Vertices.insert(B); Vertices.insert(C);
        const int V[]={A,B,C,A};
        for (int I=0; I<3; ++I)
        {
            auto E=std::minmax(V[I],V[I+1]);
            ++Edges[E]; Direction[E]+=V[I]<V[I+1] ? 1 : -1;
        }
    });
    for (const auto& E : Edges) { assert(E.second==2); assert(Direction[E.first]==0); }
    assert(int(Vertices.size())-int(Edges.size())+Faces==2);
    for (int N : Sections) assert(N>0);
    std::printf("PASS: length=%.1fcm max sampled diameter=%.4fcm tail radius=%.3fcm\n",Length,MaxDiameter,Radius(100.));
    std::printf("PASS: %d triangles, %zu welded vertices, closed manifold; all edges paired with opposite winding; Euler=2\n",Faces,Vertices.size());
    std::printf("PASS: %d explicit UE-handedness checks (face cross dot outward normal < 0), including both caps\n",UEWindingChecks);
    std::puts("PASS: finite positive radii, continuous height, monotone tail, seamless scales, ventral palette");
}
