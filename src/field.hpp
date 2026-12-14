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
enum Place {Street, Hospital, Flats, Metro, Shops, Archive, Vault, Canal, Quarters, Places};
constexpr const char* placeName[]={"Gate 09","Hospital","Apartments","Underpass","Old shops","Archive","Cold store","Canal square","Staff quarters"};
constexpr Ground entrance[]={{0,0},{-9,-10},{9,-16},{-9,-28},{9,-33},{-7,-34},{7,-34},{0,-37},{0,2}};
constexpr Ground salvage[]={{-5,-21},{5,-31}};
constexpr Ground crates[]={{-4,-7},{4,-14},{-3,-25},{5,-34}};
// Two supply cases followed by four breakable capacitors, in Place order.
constexpr Ground pickups[Places][6]={
    {salvage[0],salvage[1],crates[0],crates[1],crates[2],crates[3]},
    {{-8,-13},{7,-32},{5,-6},{-1,-16},{3,-24},{-8,-34}},
    {{8,-14},{-7,-32},{-3,-6},{6,-17},{-5,-23},{3,-33}},
    {{-8,-10},{7,-31},{2,-7},{4,-16},{-4,-23},{-2,-33}},
    {{7,-13},{-8,-24},{-4,-6},{4,-15},{-3,-21},{3,-32}},
    {{-8,-13},{6,-29},{4,-7},{-3,-19},{6,-25},{-6,-34}},
    {{8,-10},{-8,-27},{0,-8},{4,-14},{-3,-24},{2,-33}},
    {{-14,-9},{14,-23},{-8,-12},{9,-13},{-11,-25},{11,-6}}
};
// Three sequential stops and a deeper rescue location per dispatch district.
constexpr Ground caseSites[Shops+1][4]={
    {},
    {{-15,-13},{-3.4f,-22},{7,-53},{-6,-63}},
    {{-15,-10},{15,-20},{-6,-53},{6,-63}},
    {{2,-10},{-2,-21},{3,-30},{-3,-27}},
    {{-4,-11},{4,-18},{3,-28},{-4,-26}}
};
struct Fixture {
    Ground p;
    float w,d,height;
    bool contains(Ground v,float pad=0)const{
        return std::abs(v.x-p.x)<w+pad && std::abs(v.z-p.z)<d+pad;
    }
};
// Half extents used by both the renderer and collision tests.
constexpr int fixtureCount=8;
constexpr Fixture fixtures[Places][fixtureCount]={
    {},
    // Emergency intake. The two isolation screens have offset openings.
    {{{-3,-5},2.4f,.65f,1.14f},{{6,-16},.79f,3,1.4f},{{-7,-26},1,3,1.12f},{{4,-34},2,.65f,1.12f},
     {{-4.3f,-9},5.6f,.16f,2.56f},{{7.7f,-9},2.25f,.16f,2.56f},
     {{-7.6f,-19},2.35f,.16f,2.56f},{{4.55f,-19},5.4f,.16f,2.56f}},
    // Furnished courtyards with a central garden and stair landings.
    {{{5,-7},2.8f,.6f,1.15f},{{-6,-15},3,.65f,1.13f},{{6,-24},2,.6f,1.22f},{{-6,-28},1.1f,.67f,1.25f},
     {{0,-12},2,2,.91f},{{0,-24},1.65f,2,.94f},{{-8,-5},1.4f,1,1.7f},{{7,-32},1,1,1.7f}},
    // Ticket barriers and service barriers along the platform.
    {{{5,-9},1.1f,2.4f,1.18f},{{-6,-15},1.2f,2.5f,1.27f},{{7,-21},1,1.7f,1.19f},{{-7,-27},1,2,1.23f},
     {{-6,-4},2.9f,.38f,1.16f},{{0,-4},1.5f,.38f,1.16f},{{6,-4},2.9f,.38f,1.16f},{{2,-26},.45f,2.1f,1.75f}},
    {{{-7,-7},.64f,3,1.62f},{{4,-6},.71f,3,1.62f},{{-5,-16},.7f,2.8f,1.62f},{{7,-25},.72f,4,1.62f},
     {{-1,-8},.67f,4,2.12f},{{1,-18},.67f,4,2.12f},{{-1,-28},.67f,3,2.12f},{{-6,-30},.67f,2,2.12f}},
    {{{-6,-6},3.45f,.61f,2.7f},{{3,-11},5.4f,.61f,2.7f},{{-6,-16},3.6f,.61f,2.7f},{{5,-22},4,.61f,2.7f},
     {{-4,-27},4.8f,.61f,2.7f},{{3,-32},5,.61f,2.7f}},
    {{{-4,-6},1.24f,1.24f,3.24f},{{4,-6},1.24f,1.24f,3.24f},{{0,-13},1.24f,1.24f,3.24f},
     {{-6,-17},1.24f,1.24f,3.24f},{{6,-19},1.24f,1.24f,3.24f},{{0,-22},1.24f,1.24f,3.24f},
     {{-5,-30},1.24f,1.24f,3.24f},{{6,-27},1.24f,1.24f,3.24f}}
};
constexpr Ground canalGate[]={{0,2},{-17,-6},{17,-7},{-17,-23},{17,-24}};
constexpr Ground rearGate(Place p){return {p==Metro?5.f:-5.f,-36.6f};}
constexpr bool multiLevel(Place p){return p==Hospital || p==Flats;}
inline float elevation(Place place,Ground p){
    return multiLevel(place)?std::clamp((-38.f-p.z)*.5f,0.f,4.f):0;
}
inline bool fragile(Place room,int i){
    return (room==Hospital && i>=4) || (room==Flats && i<4) ||
           (room==Metro && i<4) || (room==Shops && i<4);
}
enum class Material { Wall, Bed, Desk, Sofa, Cabinet, Counter, Fountain, Garden };
struct Structure : Fixture { Material type; };
struct Wing {float side,z;int id;bool upstairs;};
constexpr Wing wings(Place p,int i){
    return {i%2?1.f:-1.f,i>=2?(i<4?-53.f:-63.f):p==Hospital?-13.f:i?-20.f:-10.f,i,i>=2};
}
const std::vector<Structure>& structures(Place p);
bool walkable(Place room,Ground p,float pad=.28f);
Ground slide(Place room,Ground start,Ground end);
bool clearPath(Place room,Ground from,Ground to,float pad=.25f);
Ground waypoint(Place room,Ground from,Ground to);
struct Errand {Place room;Ground point;const char* task;const char* result;};
constexpr Errand errands[][3]={
    {{Hospital,{-15,-13},"Collect insulin in Pharmacy","Cold pack sealed. Find the family in 204."},
     {Flats,{6,-63},"Take insulin to flat 204","Her fever broke. Bring the report to triage."},
     {Hospital,{15,-13},"File the recovery report","Ward reopened. Infection -8, +$18"}},
    {{Flats,{-15,-10},"Recover the tenant's key","The key tag reads 201. Someone is still upstairs."},
     {Flats,{-6,-53},"Check the radio in 201","A voice on channel 6. Meet at the canal."},
     {Canal,{0,-25},"Meet the missing tenant","Tenant safe. +1 rescue, +$20"}},
    {{Canal,{-10,-16},"Inspect the damaged relay","The square is dark. Find a fuse at checkout."},
     {Shops,{-4,-11},"Pick up the spare fuse","Route power through the tram platform."},
     {Metro,{-3,-21},"Restore the tram circuit","Canal lights restored. +$16 and full arc"}}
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
    float windup=0,lunge=0,chill=0,thaw=0,hatch=0;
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
struct Burst {Ground pos;float height,age;bool killed,flare=false;};
struct Link {Ground pos;float height;};
struct Input {
    float forward=0,side=0,lookX=0,lookY=0;
    bool sprint=false,fire=false,burst=false,vent=false,interact=false,pressed=false,again=false,dash=false,chain=false,focus=false,finish=false;
    int item=-1,cycle=0;
    bool contract=false,track=false;
};
enum class Emitter { UV, Frost, Flare };
constexpr const char* deviceNames[]={"UV PISTOL","CRYO SHOTGUN","FLARE"};
struct Ember {
    Ground pos,velocity;
    float y,vy,life;
    bool partner;
};
struct PulseZone {
    Ground center;
    float remaining;
    bool hunter;
};
struct Agent {
    Ground player{0,1.6f},impact{},drift{},stillPos{};
    float still=0;
    float yaw=0,pitch=-.06f,walk=0,motion=0,step=0;
    float shot=0,impactY=0,hit=0,vent=0,damage=0,revive=0;
    float dash=0,cooldown=0,arc=0,critical=0,focus=0;
    float swap=0,shotDuration=1;
    Emitter device=Emitter::UV,last=Emitter::UV,fired=Emitter::UV;
    int charge=50,health=100,cells=16;
    std::vector<Link> links;
    float recovery()const{return device==Emitter::UV?.155f:device==Emitter::Frost?.81f:.95f;}
    float flashTime()const{return fired==device?shot/shotDuration:0;}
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
    Ground survivor{},domePos{},novaPos{},finisherPos{};
    float dome=0,nova=0;
    int dodges=0;
    std::array<int,Items> pack{1,1,1};
    std::array<int,Places> looted{},broken{};
    std::vector<Enemy> waiting;
    Ground supply(int i)const{return pickups[room][i];}
    Ground crate(int i)const{return pickups[room][i+2];}
    bool fixture(int i)const{return fixtures[room][i].w>0 && !(broken[room]&(16<<i));}
    bool interiorCase()const{return job==Call::Trace && mission!=Case::Passes && !finished;}
    bool onSite()const{return interiorCase() && room==destination;}
    bool atExit()const{return std::abs(player.x)<=2.25f && player.z>=.9f;}
    Place portal()const;
    int tracked=0;
    std::array<int,3> errandsDone{};
    const Errand* errand()const{return errandsDone[tracked]<3?&errands[tracked][errandsDone[tracked]]:nullptr;}
    bool nearbyJob()const;
    Ground routeTo(Place destination,Ground stop)const;
    void cycleJob();
    bool offDuty()const{return room==Quarters;}
    bool radioHeard=false;
    float sleep=0,coldTime=0;
    int cache()const;
    Ground objective()const;
    std::string action()const;
    std::string interaction()const;
    int finisherTarget()const;
    bool atObjective()const{return onSite() && (objective()-player).length()<2.45f && clearPath(room,player,objective(),0);}
    bool stageDone()const{return stage>=(mission==Case::Rescue?1:mission==Case::Missing?2:3);}
    Agent partner;
    bool duo=false,raid=false,nestDue=false;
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
    std::vector<Ember> embers;
    std::vector<PulseZone> zones;
    std::vector<Burst> bursts;
    // Use the full illuminated entrance instead of a single point on the wall.
    bool atDoor()const{return !endless && room==Street && atExit();}
    bool atKit()const{return room==Street && medkit && (supplies-player).length()<2.2f;}
    int nearest()const;
    void say(const std::string& text,float time=2.4f){note=text;noteTime=time;}
};
}
