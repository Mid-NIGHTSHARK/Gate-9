#pragma once
#include "field.hpp"
#include <array>
#include <string>
#include <vector>
#include <cstdint>

namespace gate {
using std::string;
enum class Fault { Clear, Ink, Route, Code, Cargo, Cold, Pulse, Fever, Mirror };
enum Tool { Pass, Radio, Violet, Heat, Admit, Refuse, Lever, Total };
enum Gear { CameraKit, Scanner, Locks, Alarm, Floodlights, Generator, GearCount };
enum class Phase { Walk, Inspect, Leave, Clear };
enum class Incident { Quiet, Tail, Attack, Blocked };
enum class Screen { Title, Duty, Shop, Won, Fired, Eaten, Fallen };
enum Cue { Tap, Chime, Speech, Sweep, Stamp, Clank, Cut, Knock, Safe, Step, Death, Bell, Warning, Buzz, Zap, Shatter, PulseWave, Dispatch, Pain, Rush, Thunder, Howl, Core, Phone, Footfall, Storm, Crystal, FlarePop, CueCount };
constexpr int prices[] = {35,55,65,35,75,70};
constexpr const char* gearNames[] = {"CCTV link","Dual scanner","Steel deadbolt","Trip alarm","UV perimeter","Backup grid"};
constexpr const char* gearInfo[] = {"Shows the return before power fails.","UV and thermal run together, faster.","Stops one missed breach per shift.","Adds 3 seconds to the breach warning.","Burns threats near the door.","Prevents grid blackouts."};
constexpr int nights=7;
constexpr const char* skillName[]={"Overdrive","Prism","Bastion field","Quickstep","Scavenger","Trauma care"};
constexpr const char* skillInfo[]={"X spends 50 arc for rapid UV for 5s","Overdrive adds one damage","Domes last eight seconds","Dash resets in 1.3 seconds","Caches give an extra item","Med packs restore full health"};
constexpr const char* evidence[]={
    "The pass was printed six hours before its owner was born.",
    "A nurse recorded two heartbeats sharing one patient file.",
    "Ward 12 grew replacement organs from tunnel fungus.",
    "A tram carried the first culture beneath this checkpoint.",
    "The fungus learned voices through our intercom lines.",
    "Every approved pass feeds a copy to the root below us.",
    "The root is silent. The last voice on tape is yours."
};
struct Visitor {
    string name, route, claim, code, spoken;
    int style=0, temp=366, bpm=74;
    int memory=0;bool copy=false;
    // Three punched stops on the original card. One caller has copied a wrong stop.
    int punches=-1,forgery=-1;
    bool dispute()const{return punches>=0 && (clean() || fault==Fault::Mirror);}
    int answer(bool window)const{return window==clean()?punches:forgery;}
    Fault fault=Fault::Clear;
    bool mimic() const {return fault==Fault::Mirror || fault==Fault::Cold || fault==Fault::Pulse || fault==Fault::Fever;}
    bool clean() const {return fault==Fault::Clear;}
    string reason() const;
};
struct Save {
    uint32_t seed=1;
    int night=1, cash=20, gear=0, errors=0, scares=0;
    int infection=24,welcomed=0,refused=0,skills=0,points=0,rescued=0,secrets=0,clues=0;
    std::array<int,Items> stock{1,1,1};
};
struct Game {
    Save save;
    Field field;
    bool freeMode=false,lockerUsed=false;
    int contracts=0;
    void sandbox(uint32_t seed);
    void setDuo(bool enabled);
    void regroup();
    void moveAgent(Agent& a,float dt,const Input& in);
    void updateEmbers(float dt);
    void fireDevice(Agent& a,const Input& in);
    void assist(float dt);
    int awards=0,eventAt=-1,eventKind=0;
    float blackout=0,weatherTime=0,lightning=0,rain=0,stormTimer=0,echo=0;
    bool trained(int i)const{return (save.skills&(1<<i))!=0;}
    bool train(int i);
    void survival(uint32_t seed,int medals);
    void weather(float dt);
    void planCase();
    void travel(Place room);
    void quarters();
    void rest(float dt,const Input& input);
    bool doErrand();
    bool recalled=false;
    bool canRecall()const;
    bool recall();
    bool explore(float dt,const Input& input);
    void equipment(float dt,const Input& input);
    void completeCase();
    void breakCrate(int id);
    void shatter(int id);
    void infect(int n){save.infection=std::clamp(save.infection+n,0,100);}
    string outcome()const;
    string outcomeStory()const;
    bool deployed=false,defended=false,traced=false;
    bool disputed()const{return index==0 && !line.empty() && person().dispute();}
    bool splitFeed()const{return disputed() && phase==Phase::Inspect && incident==Incident::Quiet && !closed && !blackout;}
    bool sentCopy=false,passengerChosen=false;
    void crossingTick(float dt,const Input& input);
    std::array<bool,7> admitted{};
    int watchIndex=-1;
    float reportTime=0;
    string report;
    bool hasWork()const{return field.job!=Call::Patrol && !field.finished;}
    bool canLeave()const{return !deployed && !blackout && screen==Screen::Duty && incident==Incident::Quiet && phase!=Phase::Leave;}
    void dispatch();
    void assign(Call job);
    void settle();
    void message(const string& text){report=text;reportTime=4;}
    string caseNote()const;
    Call call() const;
    bool deploy();
    void patrol(float dt,const Input& input,const Input& second={});
    void nextWave();
    void spawn(Ground pos,Kind kind);
    void strike(int index,int amount,float height);
    void advanceEnemies(float dt);
    void chain(Agent& a);
    void extract();
    Screen screen=Screen::Title;
    Phase phase=Phase::Walk;
    Incident incident=Incident::Quiet;
    std::vector<Visitor> line;
    int index=0, startCash=0, right=0, mistakes=0, intruder=0, strayAt=-1;
    float speech=0, age=0, left=0, shutter=0, threat=0, noise=0, step=0;
    bool closed=false, spent=false, allowed=false;
    std::array<float,4> scan{};
    bool showPass=false;
    string verdict;
    std::vector<Cue> sounds;
    void begin(Save checkpoint,int medals=0);
    void tick(float dt);
    bool use(int tool);
    bool buy(int gear);
    void decide(bool yes, bool timeout=false);
    const Visitor& person() const {return line.at(index);}
    bool owns(int id) const {return (save.gear & (1<<id))!=0;}
    bool danger() const {return incident==Incident::Attack;}
    bool warning() const {return incident==Incident::Tail && owns(CameraKit);}
    bool ready(int i) const {return scan[i]>=1;}
    bool active() const {return !deployed && phase==Phase::Inspect && !danger() && !blackout && !closed && shutter<.02f;}
    float limit() const {return save.night==1 ? 55 : save.night==2 ? 44 : 36;}
    void cue(Cue c){sounds.push_back(c);}
};
}
