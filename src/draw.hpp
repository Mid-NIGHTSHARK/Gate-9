#pragma once
#include "game.hpp"
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <cmath>
#include <algorithm>
namespace gate {
using V=Vector3;
using P=Vector2;
using R=Rectangle;
using C=Color;
inline C rgb(unsigned x,int a=255){return C{(unsigned char)(x>>16),(unsigned char)(x>>8),(unsigned char)x,(unsigned char)a};}
inline C alpha(C c,float a){c.a=(unsigned char)(std::clamp(a,0.f,1.f)*255);return c;}
inline C glow(unsigned x){return rgb(x,254);}
inline C shade(C c,float f){return {(unsigned char)(c.r*f),(unsigned char)(c.g*f),(unsigned char)(c.b*f),c.a};}
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float ease(float x){x=sat(x);return x*x*(3-2*x);}
inline float mix(float a,float b,float f){return a+(b-a)*f;}
inline V v(float x,float y,float z){return V{x,y,z};}
constexpr V X={1,0,0},Y={0,1,0},Z={0,0,1};
inline void vertex(V a,float u=0,float w=0){rlTexCoord2f(u,w);rlVertex3f(a.x,a.y,a.z);}
inline void quad(V a,V b,V c,V d,C color){
    rlColor4ub(color.r,color.g,color.b,color.a);
    vertex(a,0,0);vertex(b,1,0);vertex(c,1,1);vertex(d,0,1);
}
inline void face(V p,V x,V y,C c){quad(p-x-y,p+x-y,p+x+y,p-x+y,c);}
inline void block(V p,V x,V y,V z,C c){
    face(p+z,x,y,c);face(p-z,x,y,c);
    face(p+x,z,y,c);face(p-x,z,y,c);
    face(p+y,x,z,c);face(p-y,x,z,c);
}
inline void box(V p,float w,float h,float d,C c){block(p,X*(w*.5f),Y*(h*.5f),Z*(d*.5f),c);}
inline void beam(V a,V b,float w,float d,C c){
    V y=Vector3Normalize(b-a),x=Vector3Normalize(Vector3CrossProduct(y,fabsf(y.z)>.96f?Y:Z));
    block((a+b)*.5f,x*(w*.5f),(b-a)*.5f,Vector3CrossProduct(x,y)*(d*.5f),c);
}
inline void tube(V a,V b,float r,C c,float endR=-1,int sides=10){
    if(endR<0)endR=r;
    V y=Vector3Normalize(b-a),x=Vector3Normalize(Vector3CrossProduct(y,fabsf(y.z)>.96f?Y:Z)),z=Vector3CrossProduct(x,y);
    V h=x;
    for(int i=1;i<=sides;i++){
        float t=i*2*PI/sides;V j=x*cosf(t)+z*sinf(t);
        quad(a+h*r,a+j*r,b+j*endR,b+h*endR,c);
        quad(a,a+h*r,a+j*r,a,c);quad(b,b+h*endR,b+j*endR,b,c);h=j;
    }
}
inline void oval(V p,V s,C c,int rings=7,int sides=12){
    for(int k=0;k<rings;k++){
        float m=PI*(float(k)/rings-.5f),n=m+PI/rings;
        auto point=[&](float a,float b){return p+v(cosf(a)*cosf(b)*s.x,sinf(a)*s.y,cosf(a)*sinf(b)*s.z);};
        V a=point(m,0),b=point(n,0);
        for(int i=1;i<=sides;i++){
            float t=i*2*PI/sides;V j=point(m,t),l=point(n,t);
            quad(a,b,l,j,c);a=j;b=l;
        }
    }
}
struct Fonts {
    Font mono{},display{},bold{};
    float displayScale=1;
    float scale(Font f) const {
        if(f.texture.id==display.texture.id)return displayScale;
        return 1;
    }
    bool legible()const{
        float w=width(bold,"INTERCOM",23,1);
        return w>=78 && w<=120 && mono.texture.id!=display.texture.id && bold.texture.id!=display.texture.id;
    }
    void load();
    void close();
    float width(Font f,const string& s,float h,float kern=0) const {return scale(f)*MeasureTextEx(f,s.c_str(),h,kern).x;}
    void text(Font f,const string& s,float x,float y,float h,C c,float kern=0,float align=0) const {
        float stretch=scale(f);
        if(stretch!=1){rlPushMatrix();rlScalef(stretch,1,1);}
        DrawTextEx(f,s.c_str(),{(x-align*width(f,s,h,kern))/stretch,y},h,kern,c);
        if(stretch!=1)rlPopMatrix();
    }
};
struct Halo{V p;float size;C color;};
struct Scene {
    Shader world{},post{};
    Texture noiseTex{};
    RenderTexture photo{},plate{},frame{},feed{},signs{},views[2]{},notice{};
    int view=-1;
    std::vector<Halo> halos;
    Camera cam{};
    int eyeLoc,subLoc,stateLoc,clockLoc,threatLoc,fxLoc,climateLoc;
    float t=0;
    bool title=false;
    V visitor{};
    void load(Fonts& fonts);
    void close();
    int photoStyle=-1;
    void photograph(int style);
    void draw(const Game& g,float clock,Camera camera,bool menu,bool cctv=false,int player=-1);
    void composite(R dest,float glitch,int player=-1);
    void tunnel();
    void interior(const Game& g);
    void wardHall();
    void district(const Game& g);
    void courtyard();
    void platform();
    void market();
    void basement(bool files);
    void records(V p,float w,float h);
    void tank(V p,int id);
    void planter(V p,float w,float d,float h,int id);
    void city(const Game& g);
    void streetSign(V center,V axis,float width,int row);
    void emitter(const Agent& f,Place site);
    void booth(const Game& g);
    float passage=0;
    void airlock(const Game& g);
    void outside();
    void poster(V p,V axis,float width);
    void human(V p,int style,float stride,float turn,bool monster=false);
    void light(V pos,float size,unsigned color){halos.push_back({pos,size,rgb(color,250)});}
    void label(V p,float w,float h);
};
constexpr V anchors[Total]={
    {-.13f,.959f,.66f},{-.43f,1.18f,.505f},{-.86f,1.148f,.50f},{-.64f,.988f,.818f},
    {.245f,1.058f,.648f},{.502f,1.058f,.648f},{1.03f,1.285f,.36f}
};
}
