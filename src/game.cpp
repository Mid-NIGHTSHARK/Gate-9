#include "game.hpp"
#include <algorithm>
#include <random>
#include <cmath>
namespace gate {
string Visitor::reason() const {
    switch(fault){
        case Fault::Ink:return "Counterfeit microprint";
        case Fault::Route:return "False destination";
        case Fault::Code:return "False pass number";
        case Fault::Cargo:return "Restricted cargo";
        case Fault::Cold:return "Mimic / cold tissue";
        case Fault::Pulse:return "Mimic / no pulse";
        case Fault::Fever:return "Mimic / overheating";
        default:return "Civilian";
    }
}
void Game::begin(Save checkpoint){
    *this=Game{};
    save=checkpoint; startCash=save.cash; screen=Screen::Duty;
    std::mt19937 rng(save.seed+save.night*1291u);
    const char* names[]={"Mara Voss","Otis Ren","Ilya Ward","Ada Price","Juno Hale","Hugo Pike","Alix Reed","Noor Bell","Remy Cole","Toni Park","Emil Lake","Jo Ellis","Ash Wood","Kim West","Ari Finn","Mika Lane","Eli Moss","Sam Diaz","Max Levy","Lou Finch"};
    const char* routes[]={"Dock 04","Ward 12","East Hill","Mill 08","Quay 19","North Pit"};
    using F=Fault;
    std::vector<F> pool={F::Clear,F::Clear,F::Clear,F::Cold,rng()%2?F::Cargo:F::Route};
    if(save.night==2) pool={F::Ink,F::Clear,rng()%2?F::Code:F::Cargo,F::Fever,F::Clear,F::Clear};
    if(save.night==3) pool={F::Pulse,F::Clear,F::Cargo,F::Clear,rng()%2?F::Ink:F::Cold,F::Clear,rng()%2?F::Code:F::Route};
    std::shuffle(pool.begin(),pool.end(),rng);
    if(save.night>1)strayAt=2+rng()%(save.night+1);
    int offset=rng()%20;
    for(auto fault:pool){
        Visitor v;
        v.fault=fault;
        v.style=(offset+int(line.size())*7)%20;
        v.name=names[v.style];
        int r=rng()%6;
        v.route=routes[r]; v.claim=routes[(r+(fault==F::Route))%6];
        int n=1000+rng()%8980;
        v.code=std::to_string(n); v.spoken=std::to_string(n+(fault==F::Code));
        v.temp=fault==F::Cold ? 311+rng()%45 : fault==F::Fever ? 381+rng()%32 : 360+rng()%19;
        v.bpm=fault==F::Pulse ? 0 : 58+rng()%39;
        line.push_back(v);
    }
    left=limit(); cue(Bell);
}
bool Game::buy(int id){
    if(screen!=Screen::Shop || id<0 || id>3 || owns(id) || save.cash<prices[id])return false;
    save.gear|=1<<id; save.cash-=prices[id]; cue(Chime);return true;
}
bool Game::use(int id){
    if(screen!=Screen::Duty || deployed || id<0 || id>=Total)return false;
    if(id==Lever){
        closed=!closed; cue(Clank); noise=.25f;
        return true;
    }
    if(!active())return false;
    if(id==Admit || id==Refuse)decide(id==Admit);
    else if(id==Pass){showPass=!showPass; scan[id]=1; cue(Tap);}
    else if(!ready(id) && scan[id]==0){
        scan[id]=.001f;
        if(owns(Scanner) && id>=Violet)scan[Violet]=scan[Heat]=.001f;
        if(id==Radio)speech=4;
        cue(id==Radio?Speech:Sweep);
    }else if(id==Radio && ready(id)){speech=4;cue(Speech);}
    else return false;
    return true;
}
void Game::decide(bool yes,bool timeout){
    const auto& v=person();
    bool correct=!timeout && yes==v.clean();
    int delta=correct?16:timeout?-24:!yes?-24:v.mimic()?-35:-30;
    if(correct)right++;
    else {mistakes++;save.errors++;}
    save.cash+=delta;
    admitted[index]=yes;
    if(correct){
        field.charge=std::min(100,field.charge+50);
        field.health=std::min(100,field.health+8);
        message("Patrol   /   HP "+std::to_string(field.health)+"    ARC "+std::to_string(field.charge)+"%");
    }
    allowed=yes; speech=0;
    verdict=(timeout?"Timed out / ":yes?"Admitted / ":"Denied / ")+v.reason()+"   "+(delta>0?"+$":"-$")+std::to_string(std::abs(delta));
    phase=Phase::Leave; age=0; cue(Stamp);
    if(yes && v.mimic()){
        save.scares++; incident=Incident::Tail; threat=6.4f; intruder=v.style;
    }
}
void Game::tick(float dt){
    if(screen!=Screen::Duty || deployed)return;
    reportTime=std::max(0.f,reportTime-dt);
    dispatch();
    speech=std::max(0.f,speech-dt); noise=std::max(0.f,noise-dt);
    shutter=std::clamp(shutter+(closed?dt:-dt)*2.45f,0.f,1.f);
    if(incident!=Incident::Quiet)threat-=dt;
    if(incident==Incident::Tail && threat<=0){
        incident=Incident::Attack; threat=(owns(Alarm)?8.f:5.f)-.5f*(save.night-1);
        noise=.6f; cue(Cut); cue(Warning);
    }
    if(danger()){
        if(shutter>=.98f || threat<=0){
            if(shutter<.98f){
                if(!owns(Locks)||spent){screen=Screen::Eaten;cue(Death);return;}
                spent=true; closed=true; shutter=1;
            }
            incident=Incident::Blocked;threat=2;noise=.55f;cue(Knock);
        }else if(int(threat)!=int(threat+dt)){cue(Knock);noise=.23f;}
        return;
    }
    if(incident==Incident::Blocked){
        if(threat<=0){incident=Incident::Quiet;cue(Safe);dispatch();}
        else if(shutter<.90f){incident=Incident::Attack;threat=2;cue(Warning);}
        return;
    }
    age+=dt;
    if(phase==Phase::Walk || phase==Phase::Leave){
        step-=dt;
        if(step<=0){step=.43f;cue(Step);}
    }
    if(phase==Phase::Walk && age>=3.45f){
        age=0;phase=Phase::Inspect;left=limit();cue(Chime);
    }else if(phase==Phase::Inspect){
        for(int i=1;i<=Heat;i++){
            if(scan[i]>0 && !ready(i) && active()){
                scan[i]=std::min(1.f,scan[i]+dt/(i==Radio?1.25f:owns(Scanner)?.65f:1.45f));
                if(ready(i))cue(Chime);
            }
        }
        left-=dt;
        if(left<=0)decide(false,true);
        else if(left<8 && int(left)!=int(left+dt))cue(Buzz);
    }else if(phase==Phase::Leave && age>=3.2f){
        age=0;scan={};showPass=false;verdict.clear();
        if(index+1<int(line.size())){
            index++;phase=Phase::Walk;
            // A stray from an unstaffed lane can reach the gate on later shifts.
            if(index==strayAt && incident==Incident::Quiet){
                incident=Incident::Tail;threat=2.97f;intruder=(person().style+9)%20;
            }
        }
        else phase=Phase::Clear;
        dispatch();
    }else if(phase==Phase::Clear && incident==Incident::Quiet && defended && traced){
        screen=save.cash<0?Screen::Fired:save.night==3?Screen::Won:Screen::Shop;
        cue(screen==Screen::Fired?Death:Bell);
    }
}
}
