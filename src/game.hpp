#pragma once
#include "field.hpp"
#include <array>
#include <string>
#include <vector>
#include <cstdint>

namespace gate {
using std::string;
enum class Fault { Clear, Ink, Route, Code, Cargo, Cold, Pulse, Fever };
enum Tool { Pass, Radio, Violet, Heat, Admit, Refuse, Lever, Total };
enum Gear { CameraKit, Scanner, Locks, Alarm };
enum class Phase { Walk, Inspect, Leave, Clear };
enum class Incident { Quiet, Tail, Attack, Blocked };
enum class Screen { Title, Duty, Shop, Won, Fired, Eaten, Fallen };
enum Cue { Tap, Chime, Speech, Sweep, Stamp, Clank, Cut, Knock, Safe, Step, Death, Bell, Warning, Buzz, Zap, Shatter, PulseWave, Dispatch, Pain, Rush, Thunder, Howl, Core, CueCount };
constexpr int prices[] = {35,55,65,35};
constexpr const char* gearNames[] = {"CCTV link","Dual scanner","Steel deadbolt","Trip alarm"};
constexpr const char* gearInfo[] = {"Shows the return before power fails.","UV and thermal run together, faster.","Stops one missed breach per shift.","Adds 3 seconds to the breach warning."};
struct Visitor {
    string name, route, claim, code, spoken;
    int style=0, temp=366, bpm=74;
    Fault fault=Fault::Clear;
    bool mimic() const {return fault==Fault::Cold || fault==Fault::Pulse || fault==Fault::Fever;}
    bool clean() const {return fault==Fault::Clear;}
    string reason() const;
};
struct Save {
    uint32_t seed=1;
    int night=1, cash=20, gear=0, errors=0, scares=0;
};
struct Game {
    Save save;
    Field field;
    bool deployed=false,defended=false,traced=false;
    std::array<bool,7> admitted{};
    int watchIndex=-1;
    float reportTime=0;
    string report;
    bool hasWork()const{return field.job!=Call::Patrol && !field.finished;}
    bool canLeave()const{return !deployed && screen==Screen::Duty && incident==Incident::Quiet && phase!=Phase::Leave;}
    void dispatch();
    void assign(Call job);
    void settle();
    void message(const string& text){report=text;reportTime=4;}
    string caseNote()const;
    Call call() const;
    bool deploy();
    void patrol(float dt,const Input& input);
    void nextWave();
    void spawn(Ground pos,Kind kind);
    void strike(int index,int amount,float height);
    void advanceEnemies(float dt);
    void chain();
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
    void begin(Save checkpoint);
    void tick(float dt);
    bool use(int tool);
    bool buy(int gear);
    void decide(bool yes, bool timeout=false);
    const Visitor& person() const {return line.at(index);}
    bool owns(int id) const {return (save.gear & (1<<id))!=0;}
    bool danger() const {return incident==Incident::Attack;}
    bool warning() const {return incident==Incident::Tail && owns(CameraKit);}
    bool ready(int i) const {return scan[i]>=1;}
    bool active() const {return !deployed && phase==Phase::Inspect && !danger() && !closed && shutter<.02f;}
    float limit() const {return save.night==1 ? 55 : save.night==2 ? 44 : 36;}
    void cue(Cue c){sounds.push_back(c);}
};
}
