#pragma once
#include "draw.hpp"
#include "audio.hpp"
#include <optional>
#include <filesystem>
namespace gate {
const C amber=rgb(0xffb343),paper=rgb(0xeee9d8),muted=rgb(0xa8bbb8),ink=rgb(0x0c1517),sea=rgb(0x7ce6c1),coral=rgb(0xff7957);
inline string num(int x){return std::to_string(x);}
inline string two(int x){return (x<10?"0":"")+num(x);}
inline string dollars(int x){return (x<0?"-$":"$")+num(std::abs(x));}
inline void rect(float x,float y,float w,float h,C c){DrawRectangleRec({x,y,w,h},c);}
inline void line(float x,float y,float u,float v,float w,C c){DrawLineEx({x,y},{u,v},w,c);}
struct App {
    Scene scene;
    Game g;
    Audio audio;
    Fonts fonts;
    Camera cam{};
    RenderTexture canvas{};
    std::optional<Save> checkpoint;
    Save chapterStart;
    std::filesystem::path path;
    bool captured=false,fieldGuide=false;
    bool paused=false,manual=false,quit=false,test=false,click=false,hover=false,saveError=false;
    float clock=0,dt=0,yaw=0,pitch=0,zoom=0,tween=0,entry=0;
    int hot=-1,medals=0,best=0;
    bool notebook=false,training=false,atlas=false;
    void floorPlan();
    void record();
    void journal();
    void endless();
    bool twoPlayers=false,walking=false,briefing=false;
    Ground cabin{0,1.85f};
    float pace=0;
    void freePlay();
    void chapter();
    void join();
    void walkCabin(bool interact);
    void cabinHud();
    void splitHud(int id);
    Input partnerInput()const;
    Camera fieldCamera(const Agent& a)const;
    P mouse{};
    R viewport{};
    void load();
    void close();
    void store(Save s);
    void restore();
    void begin(Save s,bool write=true);
    void frame();
    void update(const Input* scripted=nullptr);
    void syncCursor();
    bool streetFeed()const;
    bool doorClick=false;
    static constexpr float doorTime=1.08f;
    float crossing=0,rise=0;
    Camera seatFrom{};
    Camera arrival(Camera to)const;
    void render();
    void demo(int shot);
    void title();
    void guide();
    void pause();
    void shop();
    void ending();
    void hud();
    void fieldHud();
    void radioCall();
    void card();
    void dispute();
    void results();
    void equipment();
    void toolbar();
    void tools();
    P project(V p)const{return GetWorldToScreenEx(p,cam,1600,900);}
    bool hit(R r){bool inside=CheckCollisionPointRec(mouse,r);hover|=inside;return inside;}
    void mono(const string& s,float x,float y,float h,C c,float a=0,float spacing=0){fonts.text(fonts.mono,s,x,y,h,c,spacing,a);}
    void head(const string& s,float x,float y,float h,C c,float a=0,float spacing=0){fonts.text(fonts.display,s,x,y,h,c,spacing,a);}
    void bold(const string& s,float x,float y,float h,C c,float a=0){fonts.text(fonts.bold,s,x,y,h,c,0,a);}
    bool button(R r,const string& s,bool primary=false,bool enabled=true);
    void screenTitle(const string& category,const string& name);
};
}
