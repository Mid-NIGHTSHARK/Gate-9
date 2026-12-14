#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <string>

namespace gate {
struct Ground {
    float x=0,z=0;
    Ground operator+(Ground p)const{return {x+p.x,z+p.z};}
    Ground operator-(Ground p)const{return {x-p.x,z-p.z};}
    Ground operator*(float s)const{return {x*s,z*s};}
    float length()const{return std::sqrt(x*x+z*z);}
    Ground unit()const{return *this*(1.f/std::max(.001f,length()));}
    float dot(Ground p)const{return x*p.x+z*p.z;}
};
constexpr Ground door{0,3.85f};
constexpr Ground supplies{-6.6f,-5.8f};
constexpr Ground districts[][3]={
    {{-5,-13},{6,-21},{-3,-31}},
    {{5,-14},{-7,-24},{3,-34}},
    {{-7,-16},{7,-27},{-4,-35}}
};
constexpr const char* locations[]={"South market","Tram depot","Ward 12","East Hill","North Pit","Flood line","Ground zero"};
enum Place {Street, Hospital, Flats, Metro, Shops, Archive, Vault, Places};
constexpr const char* placeName[]={"Gate 09","Hospital","Apartments","Underpass","Old shops","Archive","Cold store"};
constexpr Ground entrance[]={{0,0},{-9,-10},{9,-16},{-9,-28},{9,-33},{-7,-34},{7,-34}};
constexpr Ground salvage[]={{-5,-21},{5,-31}};
constexpr Ground crates[]={{-4,-7},{4,-14},{-3,-25},{5,-34}};
struct Fixture {
    Ground p;
    float w,d,height;
    bool contains(Ground v,float pad=0)const{
        return std::abs(v.x-p.x)<w+pad && std::abs(v.z-p.z)<d+pad;
    }
};
// Half extents used by both the renderer and collision tests.
constexpr Fixture fixtures[Places][4]={
    {},
    {{{-6,-5},2.4f,.65f,1.14f},{{5,-17},.79f,3,1.4f},{{-7,-24},1,3,1.12f},{{2,-34},2,.65f,1.12f}},
    {{{6,-7},3.2f,.6f,1.45f},{{-6,-15},3,.65f,1.37f},{{7,-24},2,.6f,1.22f},{{-6,-28},1.1f,.67f,1.25f}},
    {{{6,-9},1.1f,2.4f,1.18f},{{-6,-15},1.2f,2.5f,1.27f},{{7,-21},1,1.7f,1.19f},{{-7,-27},1,2,1.23f}},
    {{{-7,-7},.64f,3,1.62f},{{4,-6},.71f,3,1.62f},{{-5,-16},.7f,2.8f,1.62f},{{7,-25},.72f,4,1.62f}},
    {},{}
};
enum class Transit { None, Running, Waiting, Lost, Safe, Decoy };
constexpr Ground busStop{-2.1f,-32.f};
enum class Case { Passes, Rescue, Missing, Grid, Source };
constexpr const char* caseTitle[]={"Pass trace","Evacuation","Missing person","Grid failure","Patient zero"};
enum Item { Med, Nova, Shield, Items };
constexpr const char* itemName[]={"First aid","Nova charge","Aegis dome"};
enum Badge { Accurate=1, Medic=2, Explorer=4, Slayer=8, Dawn=16, Veteran=32 };
enum Skill { Lens, Prism, Barrier, Bastion, Salvager, Surgeon, Skills };
enum class Call { Patrol, Defense, Trace };
enum class Kind { Walker, Runner, Brute, Siren };
struct Enemy {
    Ground pos;
    Kind kind=Kind::Walker;
    int hp=2,maxHp=2;
    float stagger=0,flash=0,attack=.6f,age=0,angle=0;
    Ground aim{};
    float windup=0,lunge=0,chill=0;
    bool hunter=false,shadow=false,frozen=false;
    bool warden=false,enraged=false,choir=false,source=false;
    bool boss()const{return warden || choir || source;}
    float warning()const{return kind==Kind::Siren?1.45f:kind==Kind::Brute?1.1f:.75f;}
    float radius()const{return choir?3.1f:warden?4.45f:kind==Kind::Brute?3.6f:kind==Kind::Siren?2.15f:.94f;}
    Ground echoCenter(float side)const{
        auto d=(aim-pos).unit();
        return aim+Ground{-d.z,d.x}*(side*5.6f);
    }
    bool areaHit(Ground p)const{
        if((p-aim).length()<=radius())return true;
        return choir && ((p-echoCenter(-1)).length()<=radius() || (p-echoCenter(1)).length()<=radius());
    }
    float core()const{return kind==Kind::Siren?2.15f+.19f*std::sin(age*3):kind==Kind::Runner?.93f:1.32f*scale();}
    float scale()const{return choir?1.52f:warden?1.69f:kind==Kind::Brute?1.37f:kind==Kind::Runner?.82f:1.f;}
};
struct Burst {Ground pos;float height,age;bool killed;};
struct Link {Ground pos;float height;};
struct Input {
    float forward=0,side=0,lookX=0,lookY=0;
    bool sprint=false,fire=false,burst=false,vent=false,interact=false,pressed=false,again=false,dash=false,chain=false,focus=false,finish=false;
    int item=-1,cycle=0;
    bool contract=false;
};
enum class Emitter { UV, Frost, Flare };
constexpr const char* deviceNames[]={"UV","FROST","FLARE"};
struct Agent {
    Ground player{0,1.6f},impact{},drift{};
    float yaw=0,pitch=-.06f,walk=0,motion=0,step=0;
    float shot=0,impactY=0,hit=0,vent=0,damage=0,revive=0;
    float dash=0,cooldown=0,arc=0,critical=0,focus=0;
    Emitter device=Emitter::UV;
    int charge=50,health=100,cells=16;
    std::vector<Link> links;
    float recovery()const{return device==Emitter::UV?.155f:device==Emitter::Frost?.48f:.68f;}
    float flashTime()const{return shot/(recovery()*(focus?.55f:1.f));}
    Ground ahead()const{return {std::sin(yaw),-std::cos(yaw)};}
    Ground right()const{return {std::cos(yaw),std::sin(yaw)};}
    float eye()const{return 1.58f+.031f*std::sin(walk)*motion;}
};
struct Field : Agent {
    Call job=Call::Patrol;
    Case mission=Case::Passes;
    Place room=Street,destination=Street;
    bool endless=false,escort=false,ambushed=false;
    Transit transit=Transit::None;
    Ground passenger{1,-4};
    float nerve=100,peril=0;
    bool duplicateSeen=false;
    bool guarding()const{return transit==Transit::Running || transit==Transit::Waiting;}
    bool pursuit()const{return guarding() || transit==Transit::Decoy;}
    int stage=0,subject=0,wavesCleared=0;
    Ground survivor{},domePos{},novaPos{},stillPos{},finisherPos{};
    float dome=0,nova=0,still=0;
    int dodges=0;
    std::array<int,Items> pack{1,1,1};
    std::array<int,Places> looted{},broken{};
    std::vector<Enemy> waiting;
    bool fixture(int i)const{return fixtures[room][i].w>0 && !(broken[room]&(16<<i));}
    bool interiorCase()const{return job==Call::Trace && mission!=Case::Passes && !finished;}
    bool onSite()const{return interiorCase() && room==destination;}
    bool atExit()const{return std::abs(player.x)<=2.25f && player.z>=.9f;}
    Place portal()const;
    int cache()const;
    Ground objective()const;
    std::string action()const;
    std::string interaction()const;
    int finisherTarget()const;
    bool atObjective()const{return onSite() && (objective()-player).length()<2.45f;}
    bool stageDone()const{return stage>=(mission==Case::Rescue?1:mission==Case::Missing?2:3);}
    Agent partner;
    bool duo=false,raid=false;
    int wave=0,rounds=0,kills=0,streak=0;
    float delay=0,progress=0,clock=0,noteTime=0;
    Ground pulseCenter{};
    float pulse=0,pulseVisual=0,finisher=0;
    int carrier=0,scanning=-1,scanned=0;
    bool finished=true,medkit=true,practice=false,interrupted=false;
    float doorGrace=0,doorBuffer=0;
    int contactsCleared()const{return (scanned&1)+((scanned>>1)&1)+(scanned>>2);}
    std::string note;
    std::array<Ground,3> sites{};
    std::vector<Enemy> enemies;
    std::vector<Burst> bursts;
    // Use the full illuminated entrance instead of a single point on the wall.
    bool atDoor()const{return !endless && room==Street && atExit();}
    bool atKit()const{return room==Street && medkit && (supplies-player).length()<2.2f;}
    int nearest()const;
    void say(const std::string& text,float time=2.4f){note=text;noteTime=time;}
};
}
