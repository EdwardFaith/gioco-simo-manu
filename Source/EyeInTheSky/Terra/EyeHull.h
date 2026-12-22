#pragma once
#include <cmath>

// Metres. The same transverse sections drive the visible surface, damage,
// walkable decks, landing clearance and the six recessed gun sockets.
namespace EyeHull
{
inline double Sat(double x) { return x<0 ? 0 : x>1 ? 1 : x; }
inline double Ease(double x) { x=Sat(x); return x*x*(3-2*x); }
inline double Bell(double x) { return std::exp(-x*x); }
inline double MaxD(double a,double b) { return a>b?a:b; }
inline double Station(int k) { return k==0 ? -132 : k==1 ? -12 : 104; }
inline double Beam(int f) { return f==1?38:46; }
inline double Socket(int f) { return f==0?43:f==1?35:50; }
struct Span { double bottom,top,edge; };
inline Span Section(int f,double x,double y)
{
    y=std::abs(y);
    const double t=(x+288)/576;
    if(t<=0 || t>=1) return {1,-1,0};
    const double nose=Ease((1-t)*3.8);
    const double tail=Ease(t*11);
    const double taper=std::sqrt(nose*tail);
    const double rib=std::cos((x+10)*0.126);
    const double core=(f==0?84+10*Bell((x-168)/60):f==1?72-16*t:80+34*Bell((x+143)/86)+4*rib)*taper;
    const double height=(f==0?56:f==1?45:53+19*Bell((x+140)/95))*taper;
    const double spine=Ease((x+225)/85)*Ease((177-x)/85);
    const double a=y/MaxD(1,core);
    const double q=std::sqrt(Sat(1-a*a*a*a));
    double top=height*q, bottom=-height*q*(0.78+0.14*Bell(y/24));
    // Swept delta, bifurcated lance, or a scalloped carapace.
    const double fin=f==0 ? 106*Bell((x+171)/82)+37*Bell((x+55)/115)
        : f==1 ? 83*Bell((x+179)/53)+51*Bell((x-70)/83)
        : (42+17*std::cos((x+10)*0.077))*Ease((x+273)/92)*Ease((220-x)/106);
    const double edge=core+fin*taper;
    if(y>=edge) return {1,-1,edge};
    const double u=Sat((y-core*.68)/MaxD(1,edge-core*.68));
    const double foil=(f==1?15:19)*std::sqrt(Sat(1-u*u))*taper;
    const double bend=(f==0?-12*u:f==1?23*u*u:-22*u*u)*taper;
    const double blend=Ease((a-.68)/.31);
    top+=(bend+foil-top)*blend;
    bottom+=(bend-foil-bottom)*blend;
    // Dorsal landing strip melds into paired sloped shoulders.
    const double deck=Ease((27-y)/11)*spine;
    top+=(Socket(f)+15-top)*deck;
    for(int k=0;k<3;++k)
    {
        const double dx=x-Station(k), dy=y-Beam(f);
        const double seat=Ease((27-std::sqrt(dx*dx+dy*dy))/13);
        top+=(Socket(f)-top)*seat;
    }
    return {bottom,top,edge};
}
inline int Finish(int f,double x,double y,double z,Span s)
{
    y=std::abs(y);
    const double rim=s.edge-y;
    const double h=s.top-z;
    if(x < -270 && std::abs(y-26)<13 && std::abs(z)<14) return 3;
    if(f==0 && x>240 && y*y+z*z<950) return y<5?2:3;
    if(rim<5 && x>-246 && x<210) return 1;
    if(rim>=5 && rim<10 && x>-200 && x<163) return 3;
    if(h<6 && std::abs(y-14)<2.1 && std::abs(x)<100) return 3;
    if(h<6 && y<12 && std::abs(x)<88) return 2;
    if(std::abs(z)<3 && std::fmod(x+300,24)<16 && y>33) return 3;
    const double line=std::fmod(x+480+y*(f==1?0.83:0.37),f==2?41:64);
    if(line<4 || (h<8 && std::abs(y-28)<3)) return 1;
    if(line<9 || z<s.bottom+5) return 2;
    return 0;
}

// Longitudinal stations share ring indices, so the trim follows the silhouette.
constexpr int Steps=288, Ring=144;
struct Sample { double x,y,z; int paint; };
inline Sample Skin(int f,int i,int j)
{
    const double x=i*2.-288.;
    const double angle=6.283185307179586*j/Ring;
    const double u=std::sin(angle);
    const double edge=Section(f,x,0).edge;
    if(i==0 || i==Steps) return {x,0.,0.,2};
    const double y=edge*u*.9999999;
    const Span profile=Section(f,x,y);
    const bool upper=std::cos(angle)>=0.;
    const double z=upper?profile.top:profile.bottom;
    const double r=std::abs(u);
    const double ay=std::abs(y);
    int coat=0;
    const int k=j%(Ring/2);
    const int lane=k>Ring/4?Ring/2-k:k;
    const bool bow=x>222;
    const bool aft=x<-230;
    const double phase=std::fmod(x+352.,f==2?44.:64.);
    if(!upper) coat=2;
    if(lane==19 || lane==28 || phase<2.) coat=1;
    if(lane==20 || lane==29 || (phase>=2. && phase<4.)) coat=2;
    if(lane>=33) coat=1;
    if(lane==32 && !bow && !aft) coat=3;
    if(lane==24 && (i%10)<6 && x>-185 && x<160) coat=3;
    if(upper && ay<15 && std::abs(x)<98) coat=2;
    if(upper && lane==2 && std::abs(x)<98) coat=3;
    if(aft && lane>5 && lane<15) coat=x<-266?3:2;
    if(bow && f==0 && ay<24 && std::abs(z)<24) coat=ay<4?2:3;
    if(f==1 && lane==10) coat=1;
    if(f==2 && phase<4. && lane>=19 && lane<30) coat=3;
    return {x,y,z,coat};
}
}
