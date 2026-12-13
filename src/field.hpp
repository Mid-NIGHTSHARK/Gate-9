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
constexpr const char* locations[]={"South market","Tram depot","Ward 12"};
enum class Call { Patrol, Defense, Trace };
enum class Kind { Walker, Runner, Brute, Siren };
struct Enemy {
    Ground pos;
    Kind kind=Kind::Walker;
    int hp=2,maxHp=2;
    float stagger=0,flash=0,attack=.6f,age=0,angle=0;
    Ground aim{};
    float windup=0,lunge=0;
    bool warden=false,enraged=false;
    float warning()const{return kind==Kind::Siren?1.45f:kind==Kind::Brute?1.1f:.75f;}
    float radius()const{return warden?4.45f:kind==Kind::Brute?3.6f:kind==Kind::Siren?2.15f:.94f;}
    float core()const{return kind==Kind::Siren?2.15f+.19f*std::sin(age*3):kind==Kind::Runner?.93f:1.32f*scale();}
    float scale()const{return warden?1.69f:kind==Kind::Brute?1.37f:kind==Kind::Runner?.82f:1.f;}
};
struct Burst {Ground pos;float height,age;bool killed;};
struct Link {Ground pos;float height;};
struct Input {
    float forward=0,side=0,lookX=0,lookY=0;
    bool sprint=false,fire=false,burst=false,vent=false,interact=false,pressed=false,again=false,dash=false,chain=false;
};
struct Field {
    Call job=Call::Patrol;
    Ground player{0,1.6f},impact{},pulseCenter{};
    float yaw=0,pitch=-.06f,walk=0,motion=0,step=0,clock=0;
    float delay=0,shot=0,impactY=0,hit=0,pulse=0,vent=0,damage=0,progress=0;
    Ground drift{};
    float noteTime=0,dash=0,cooldown=0,arc=0,critical=0;
    int charge=50;
    std::vector<Link> links;
    int health=100,cells=16,wave=0,rounds=0,kills=0,streak=0;
    int carrier=0,scanning=-1,scanned=0;
    bool finished=true,medkit=true,practice=false,interrupted=false;
    float doorGrace=0,doorBuffer=0;
    int contactsCleared()const{return (scanned&1)+((scanned>>1)&1)+(scanned>>2);}
    std::string note;
    std::array<Ground,3> sites{};
    std::vector<Enemy> enemies;
    std::vector<Burst> bursts;
    Ground ahead()const{return {std::sin(yaw),-std::cos(yaw)};}
    Ground right()const{return {std::cos(yaw),std::sin(yaw)};}
    float eye()const{return 1.58f+.031f*std::sin(walk)*motion;}
    // Use the full illuminated entrance instead of a single point on the wall.
    bool atDoor()const{return std::abs(player.x-door.x)<=2.25f && player.z>=door.z-2.95f;}
    bool atKit()const{return medkit && (supplies-player).length()<2.2f;}
    int nearest()const;
    void say(const std::string& text,float time=2.4f){note=text;noteTime=time;}
};
}
