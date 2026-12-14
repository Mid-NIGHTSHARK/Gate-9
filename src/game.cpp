#include "game.hpp"
#include <algorithm>
#include <random>
#include <cmath>
namespace gate {
string Visitor::reason() const {
    switch(fault){
        case Fault::Mirror:return "Copied punch card";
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
void Game::begin(Save checkpoint,int medals){
    *this=Game{};
    awards=medals;
    save=checkpoint;
    field.pack=save.stock;
    if(medals&Accurate)field.charge=70;
    if(medals&Veteran)field.charge=100;
    if(medals&Slayer)field.pack[Shield]=std::min(5,field.pack[Shield]+1);
    if(save.night==1 && (medals&Dawn))save.points++;
    if(medals&Medic)field.pack[Med]=std::min(5,field.pack[Med]+1);
    if(medals&Explorer)field.pack[Nova]=std::min(5,field.pack[Nova]+1);
    stormTimer=6+save.seed%12;
    startCash=save.cash; screen=Screen::Duty;
    std::mt19937 rng(save.seed+save.night*1291u);
    const char* names[]={"Mara Voss","Otis Ren","Ilya Ward","Ada Price","Juno Hale","Hugo Pike","Alix Reed","Noor Bell","Remy Cole","Toni Park","Emil Lake","Jo Ellis","Ash Wood","Kim West","Ari Finn","Mika Lane","Eli Moss","Sam Diaz","Max Levy","Lou Finch"};
    const char* routes[]={"Dock 04","Ward 12","East Hill","Mill 08","Quay 19","North Pit"};
    using F=Fault;
    std::vector<F> pool={F::Clear,F::Clear,F::Clear,F::Cold,rng()%2?F::Cargo:F::Route};
    if(save.night==2) pool={F::Ink,F::Clear,rng()%2?F::Code:F::Cargo,F::Fever,F::Clear,F::Clear};
    if(save.night>=3) pool={F::Pulse,F::Clear,F::Cargo,F::Clear,rng()%2?F::Ink:F::Cold,F::Clear,rng()%2?F::Code:F::Route};
    if(save.night>3){
        pool[3]=save.infection>=45 || save.night>=6?F::Fever:F::Clear;
        pool[4]=save.night%2?F::Code:F::Cold;
    }
    std::shuffle(pool.begin(),pool.end(),rng);
    bool doubleBooking=save.night==1 || save.night==4 || save.night==6;
    std::mt19937 calls(save.seed+save.night*701u);
    if(doubleBooking){
        bool imposter=(calls()&1)!=0;
        auto it=std::find_if(pool.begin(),pool.end(),[&](Fault fault){
            return imposter?(fault==F::Cold || fault==F::Fever || fault==F::Pulse):fault==F::Clear;
        });
        if(it!=pool.end())std::iter_swap(pool.begin(),it);
        if(imposter)pool[0]=F::Mirror;
    }
    if(save.night>1)strayAt=2+rng()%std::min(4,save.night+1);
    int offset=rng()%20;
    // Guarantee a returning face when records exist. A familiar face is never proof.
    int used=0;
    int reserved=save.welcomed&-save.welcomed;
    for(auto fault:pool){
        Visitor v;
        v.fault=fault;
        if(doubleBooking && line.empty()){
            v.punches=int(calls()%64);
            v.forgery=v.punches^((1+int(calls()%3))<<(2*(calls()%3)));
        }
        v.style=(offset+int(line.size())*7)%20;
        int preferred=v.mimic()?save.welcomed:v.clean()?save.refused:0;
        if(v.clean() && !(preferred&~used))preferred=save.welcomed;
        int available=(preferred&~used)?preferred:((1<<20)-1);
        if(v.mimic() && reserved){available=reserved;reserved=0;}
        else if(reserved){
            available&=~reserved;
            if(!(available&~used))available=((1<<20)-1)&~reserved;
        }
        while(!((available&~used)&(1<<v.style)))v.style=(v.style+1)%20;
        used|=1<<v.style;
        v.memory=(save.welcomed&(1<<v.style))?1:(save.refused&(1<<v.style))?-1:0;
        v.copy=v.mimic() && v.memory==1;
        v.name=names[v.style];
        int r=rng()%6;
        v.route=routes[r]; v.claim=routes[(r+(fault==F::Route))%6];
        int n=1000+rng()%8980;
        v.code=std::to_string(n); v.spoken=std::to_string(n+(fault==F::Code));
        v.temp=fault==F::Cold ? 311+rng()%45 : fault==F::Fever ? 381+rng()%32 : 360+rng()%19;
        v.bpm=fault==F::Pulse ? 0 : 58+rng()%39;
        line.push_back(v);
    }
    eventAt=1+int(rng()%(line.size()-1));
    eventKind=int((save.seed+save.night)%3);
    left=limit(); cue(Bell);
}
bool Game::buy(int id){
    if(screen!=Screen::Shop || id<0 || id>=GearCount || owns(id) || save.cash<prices[id])return false;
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
    int bit=1<<v.style;
    save.welcomed=(save.welcomed&~bit)|(yes?bit:0);
    save.refused=(save.refused&~bit)|(yes?0:bit);
    infect(correct?(v.clean()?-1:-2):yes?(v.mimic()?21:11):6);
    if(correct){
        field.charge=std::min(100,field.charge+50);
        if(field.duo){
            field.partner.charge=std::min(100,field.partner.charge+50);
            field.partner.health=std::min(100,field.partner.health+8);
        }
        field.health=std::min(100,field.health+8);
        if(v.memory>0 && yes)field.pack[Med]=std::min(5,field.pack[Med]+1);
        message("Patrol   /   HP "+std::to_string(field.health)+"    ARC "+std::to_string(field.charge)+"%");
    }
    if(disputed()){
        passengerChosen=!timeout && !defended && !hasWork();
        sentCopy=!correct;
    }
    allowed=yes; speech=0;recalled=false;
    verdict=string(timeout?"Timed out / ":yes?"Admitted / ":"Denied / ")+(v.copy?"Stolen face / ":"")+v.reason()+"   "+(delta>0?"+$":"-$")+std::to_string(std::abs(delta));
    if(disputed() && !timeout){
        verdict=correct?v.name+" cleared for the last bus.  +$16":"The copy got the seat.  -$"+std::to_string(-delta);
        if(correct)save.welcomed|=bit;
        else save.welcomed&=~bit;
        save.refused&=~bit;
    }
    phase=Phase::Leave; age=0; cue(Stamp);
    if(yes && v.mimic()){
        save.scares++; incident=Incident::Tail; threat=6.4f; intruder=v.style;
    }
}
bool Game::canRecall()const{
    return screen==Screen::Duty && !deployed && phase==Phase::Leave && allowed && !recalled &&
           incident==Incident::Tail && person().mimic() && age>.19f && age<3.05f &&
           !closed && shutter<.02f && !blackout;
}
bool Game::recall(){
    if(!canRecall())return false;
    recalled=true;incident=Incident::Quiet;threat=0;admitted[index]=false;
    save.welcomed&=~(1<<person().style);infect(-15);
    if(disputed())sentCopy=passengerChosen=false;
    verdict="Copy intercepted    /    Fine stands. Breach prevented.";
    noise=.25f;cue(Zap);cue(Shatter);return true;
}
void Game::tick(float dt){
    if(screen!=Screen::Duty || deployed)return;
    weather(dt);
    shutter=std::clamp(shutter+(closed?dt:-dt)*2.45f,0.f,1.f);
    if(blackout>0){
        blackout=std::max(0.f,blackout-dt);
        if(!blackout)cue(Chime);
        return;
    }
    reportTime=std::max(0.f,reportTime-dt);
    dispatch();
    speech=std::max(0.f,speech-dt); noise=std::max(0.f,noise-dt);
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
        if(disputed())cue(Phone);
        else if(person().memory)message(person().name+(person().memory>0?"  /  You let me through last time.":"  /  You turned me away last time."));
        if(index==eventAt && incident==Incident::Quiet){
            if(eventKind==0){cue(Phone);message("LINE 09    /    I can hear you through my teeth.");}
            if(eventKind==1){cue(Footfall);echo=2.4f;message("REAR SENSOR    /    Footsteps inside the booth");}
            if(eventKind==2){
                if(owns(Generator))message("GRID FAULT    /    Backup power online");
                else {blackout=2.6f;noise=.32f;cue(Cut);message("Grid restored    /    Another voice on the line");}
            }
        }
    }else if(phase==Phase::Inspect){
        for(int i=1;i<=Heat;i++){
            if(scan[i]>0 && !ready(i) && active()){
                scan[i]=std::min(1.f,scan[i]+dt/(i==Radio?1.25f:owns(Scanner)?.65f:1.45f));
                if(ready(i))cue(Chime);
            }
        }
        if(!freeMode)left-=dt;
        if(left<=0)decide(false,true);
        else if(!freeMode && left<8 && int(left)!=int(left+dt))cue(Buzz);
    }else if(phase==Phase::Leave && age>=3.2f){
        age=0;scan={};showPass=false;verdict.clear();
        if(index+1<int(line.size())){
            index++;phase=Phase::Walk;
            // A stray from an unstaffed lane can reach the gate on later shifts.
            if(index==strayAt && incident==Incident::Quiet){
                incident=Incident::Tail;threat=2.97f;intruder=(person().style+9)%20;
            }
        }
        else if(freeMode){
            Game fresh;Save next=save;next.seed+=701;fresh.begin(next);
            line=std::move(fresh.line);save.seed=next.seed;
            index=0;admitted={};phase=Phase::Walk;
        }else phase=Phase::Clear;
        dispatch();
    }else if(phase==Phase::Clear && incident==Incident::Quiet && defended && traced){
        screen=save.cash<0?Screen::Fired:save.night==nights?Screen::Won:Screen::Shop;
        if(!mistakes)awards|=Accurate;
        if(screen==Screen::Won)awards|=Dawn;
        save.stock=field.pack;
        if(screen==Screen::Shop){
            save.points++;
            // The district falls further each dawn, especially after a compromised shift.
            infect(9+std::min(8,mistakes*2));
        }
        cue(screen==Screen::Fired?Death:Bell);
    }
}
}
