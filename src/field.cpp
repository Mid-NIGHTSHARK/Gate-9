#include "game.hpp"
#include <algorithm>

namespace gate {
namespace {
constexpr float tau=6.283185307f;
Ground inside(Ground p){
    return {std::clamp(p.x,-9.65f,9.65f),std::clamp(p.z,-37.6f,3.45f)};
}
void decay(float& timer,float dt){timer=std::max(0.f,timer-dt);}
}
int Field::nearest()const{
    if(job!=Call::Trace || finished)return -1;
    int id=-1;
    for(int i=0;i<3;i++)
        if(!(scanned&(1<<i)) && (id<0 || (sites[i]-player).length()<(sites[id]-player).length()))id=i;
    return id;
}
// Calls share the lane's file list. A paused assignment never recreates the street.
Call Game::call()const{
    if(!canLeave())return Call::Patrol;
    if(hasWork() && !field.practice)return field.job;
    if(index>=1 && !defended)return Call::Defense;
    if(index>=3 && !traced)return Call::Trace;
    return Call::Patrol;
}
string Game::caseNote()const{
    if(field.job==Call::Defense){
        if(field.practice)return "Optional patrol";
        if(index && admitted[0] && !line[0].clean())return "Runner followed #"+line[0].code;
        if(!index)return "Protect the crossing";
        return "Pass #"+line[0].code+(admitted[0]?" entered.":" denied.");
    }
    if(field.job==Call::Trace){
        for(int i=0;i<3;i++)if(admitted[i] && line[i].mimic())return "Breach linked to #"+line[i].code;
        return "Duplicate pass in files 01-03";
    }
    return "Lane clear";
}
void Game::assign(Call job){
    auto& f=field;
    // Health, supplies, UV charge and streak belong to the whole shift.
    f.job=job;f.finished=false;f.practice=false;f.interrupted=false;
    f.scanned=0;f.scanning=-1;f.progress=0;f.enemies.clear();f.bursts.clear();
    f.wave=0;f.rounds=0;f.delay=0;
    if(job==Call::Trace){
        for(int i=0;i<3;i++)f.sites[i]=districts[save.night-1][i];
        // An admitted mimic resurfaces. Otherwise one of the passes was copied.
        f.carrier=int((save.seed/7+save.night)%3);
        for(int i=0;i<3;i++)if(admitted[i] && line[i].mimic()){f.carrier=i;break;}
        f.say("Dispatch    /    Check the first three passes",3);
    }else{
        f.delay=2;f.rounds=save.night==3?3:2;
        f.say("Incoming swarm    /    Protect the crossing",2);
    }
}
void Game::dispatch(){
    Call next=call();
    if(next==Call::Patrol || (hasWork() && !field.practice))return;
    assign(next);cue(Dispatch);
}
bool Game::deploy(){
    if(!canLeave())return false;
    dispatch();
    deployed=true;
    auto& f=field;
    f.player={0,1.6f};f.yaw=0;f.pitch=-.06f;f.motion=0;f.shot=0;f.hit=0;
    f.damage=0;f.doorBuffer=0;f.doorGrace=f.interrupted?.85f:0;
    if(f.interrupted)f.say("Back on patrol    /    Progress retained",1.8f);
    else if(f.finished)f.say(defended?"Street clear    /    E at the door to return":"[F] Start defense early    /    [E] Back inside");
    f.interrupted=false;
    cue(Clank);
    return true;
}
void Game::settle(){
    auto& f=field;
    if(!f.finished || f.practice || f.job==Call::Patrol)return;
    if(f.job==Call::Defense && !defended){
        defended=true;
        message("Gate secured    +$8    /    Lane reopened");
    }else if(f.job==Call::Trace && !traced){
        traced=true;
        // Return evidence to the inspection desk, including the current open file.
        for(int i=std::max(index,3);i<int(line.size()) && phase!=Phase::Clear;i++){
            if(!line[i].clean()){watchIndex=i;break;}
        }
        message("Trace closed    +$8    /    Pass #"+line[f.carrier].code);
    }else return;
    save.cash+=8;f.health=std::min(100,f.health+25);cue(Safe);
}
void Game::extract(){
    if(!deployed || !field.atDoor())return;
    auto& f=field;
    f.interrupted=!f.finished;f.scanning=-1;f.progress=0;
    f.bursts.clear();f.shot=0;f.hit=0;
    if(f.interrupted)message("Back inside    /    Patrol paused");
    else if(f.job==Call::Patrol || f.practice)message("Back inside    /    Gate 09");
    settle();
    deployed=false;cue(Clank);dispatch();
}
void Game::spawn(Ground pos,Kind kind){
    Enemy e;e.pos=inside(pos);e.kind=kind;
    e.hp=e.maxHp=kind==Kind::Brute?8:kind==Kind::Runner?2:3;
    field.enemies.push_back(e);
}
void Game::nextWave(){
    auto& f=field;
    f.wave++;
    const int count=2+save.night+f.wave+(f.practice?1:0);
    for(int i=0;i<count;i++){
        float lane=(i+.5f)/count;
        Ground pos={-9+18*lane,f.player.z-13-(i%3)*2.1f};
        if(f.player.z<-20)pos.z=f.player.z+13+(i%3)*2;
        if(i==0 && f.wave>1)pos={f.player.x>0?-9.f:9.f,f.player.z-4};
        Kind kind=i==count-1 && f.wave==f.rounds?Kind::Brute:
                  (i+save.night+f.wave)%3==0?Kind::Runner:Kind::Walker;
        spawn(pos,kind);
    }
    // A false clearance lets a runner slip into each remaining wave.
    if(!f.practice && index>0 && admitted[0] && !line[0].clean())
        spawn({f.player.x>0?-8.f:8.f,f.player.z-6},Kind::Runner);
    f.say("WAVE  "+std::to_string(f.wave)+"  /  "+std::to_string(f.rounds),1.3f);
    cue(Warning);
}
void Game::strike(int index,int amount,float height){
    auto& f=field;auto& e=f.enemies[index];
    e.hp-=amount;e.flash=.11f;e.stagger=.12f;f.hit=.14f;
    f.bursts.push_back({e.pos,height,0,e.hp<=0});
    if(e.hp<=0){
        f.kills++;f.streak++;cue(Shatter);
        if(f.streak%5==0){f.health=std::min(100,f.health+15);f.say("5 in a row    /    +15 health",1.4f);}
    }
}
void Game::patrol(float dt,const Input& in){
    if(!deployed || screen!=Screen::Duty)return;
    auto& f=field;
    // Interact before movement and crowd separation, even during an attack.
    decay(f.doorBuffer,dt);
    if(in.pressed && (door-f.player).length()<5)f.doorBuffer=.28f;
    if(f.doorBuffer>0 && f.atDoor()){extract();return;}
    f.clock+=dt;decay(f.doorGrace,dt);
    for(auto* t:{&f.shot,&f.hit,&f.damage,&f.pulse,&f.noteTime,&f.step})decay(*t,dt);
    if(f.vent>0){decay(f.vent,dt);if(!f.vent){f.cells=16;cue(Chime);}}
    for(auto& b:f.bursts)b.age+=dt;
    f.bursts.erase(std::remove_if(f.bursts.begin(),f.bursts.end(),[](Burst b){return b.age>.46f;}),f.bursts.end());
    f.yaw=std::remainder(f.yaw+in.lookX,tau);
    f.pitch=std::clamp(f.pitch+in.lookY,-1.22f,1.22f);
    Ground move=f.ahead()*in.forward+f.right()*in.side;
    f.motion=std::min(1.f,move.length());
    float speed=in.sprint?7.3f:4.45f;
    f.player=inside(f.player+move.unit()*(speed*dt));
    // Keep the camera outside the body of a contact, including on transformation.
    auto separate=[&](Ground p,float radius){
        Ground separation=f.player-p;
        if(separation.length()<radius){
            if(separation.length()<.001f)separation=f.ahead()*-1;
            f.player=inside(p+separation.unit()*radius);
        }
    };
    if(f.job==Call::Trace)for(int j=0;j<3;j++)
        if(!(f.scanned&(1<<j)))separate(f.sites[j],.79f);
    for(const auto& e:f.enemies)separate(e.pos,.67f*e.scale());
    if(f.motion>.1f){
        f.walk+=speed*dt*2.41f;
        if(!f.step){f.step=1.69f/speed;cue(Step);}
    }
    if(f.doorBuffer>0 && f.atDoor()){extract();return;}
    if(in.again && f.finished){
        settle();
        if(!defended)assign(Call::Defense);
        else{
            assign(Call::Defense);f.practice=true;f.rounds=2;f.delay=1.3f;
            f.say("Extra patrol    /    Two more waves");
        }
        cue(Dispatch);
    }
    if(in.pressed && !f.atKit() && (f.nearest()<0 || (f.sites[f.nearest()]-f.player).length()>=2.6f)){
        f.say("Gate 09    /    Follow the green door marker",1.5f);
    }
    if(in.pressed && f.atKit() && f.health==100)f.say("Health full    /    Cache reserved",1.4f);
    if(in.pressed && f.atKit() && f.health<100){
        f.medkit=false;f.health=100;f.say("Medical cache    /    Health restored");cue(Safe);
    }
    int id=f.nearest();
    if(id>=0 && (f.sites[id]-f.player).length()<2.6f && in.interact){
        if(f.scanning!=id){f.scanning=id;f.progress=0;cue(Sweep);}
        f.progress+=dt*(owns(Scanner)?1.8f:1.f);
        if(f.progress>=1){
            f.scanned|=1<<id;f.scanning=-1;f.progress=0;
            if(id==f.carrier){
                f.say((admitted[id] && line[id].mimic()?"INFECTED   /   ":"COPY   /   ")+line[id].name+"   #"+line[id].code);cue(Cut);
                spawn(f.sites[id],Kind::Brute);
                f.enemies.back().stagger=1.05f;
                for(int j=0;j<save.night+1;j++){
                    float x=f.player.x>0?-8.f:8.f;
                    spawn({x,f.player.z+(j-1)*5.f},j==0?Kind::Runner:Kind::Walker);
                }
            }else{f.say("Cleared    /    #"+line[id].code,1.8f);cue(Safe);}
        }
    }else{f.scanning=-1;f.progress=0;}

    if(in.vent && !f.vent && f.cells<16){f.vent=1.15f;cue(Sweep);}
    if(in.fire && !f.shot && !f.vent && f.scanning<0){
        f.shot=.155f;cue(Zap);
        if(--f.cells==0){f.vent=1.15f;cue(Sweep);}
        int target=-1;
        float range=49,hitY=0;
        for(int i=0;i<int(f.enemies.size());i++){
            const auto& e=f.enemies[i];
            Ground delta=e.pos-f.player;
            float along=delta.dot(f.ahead()),offset=std::abs(delta.dot(f.right()));
            float y=f.eye()+std::tan(f.pitch)*along;
            float radius=e.scale()*.44f+.012f*along;
            if(along>.01f && along<range && offset<=radius && y>0 && y<1.99f*e.scale()){
                target=i;range=along;hitY=y;
            }
        }
        f.impact=f.player+f.ahead()*range;f.impactY=f.eye()+std::tan(f.pitch)*range;
        if(target>=0)strike(target,hitY>1.51f*f.enemies[target].scale()?2:1,hitY);
    }
    if(in.burst && !f.pulse){
        f.pulse=7;f.pulseCenter=f.player;cue(PulseWave);
        for(int i=0;i<int(f.enemies.size());i++){
            auto& e=f.enemies[i];
            Ground delta=e.pos-f.player;
            if(e.hp>0 && delta.length()<6.5f){
                strike(i,3,1.1f);e.stagger=1.25f;
                e.pos=inside(e.pos+delta.unit()*3.8f);
            }
        }
    }
    f.enemies.erase(std::remove_if(f.enemies.begin(),f.enemies.end(),[](const Enemy& e){return e.hp<=0;}),f.enemies.end());
    for(auto& e:f.enemies){
        e.age+=dt;decay(e.flash,dt);decay(e.stagger,dt);decay(e.attack,dt);
        Ground delta=f.player-e.pos;
        e.angle=std::atan2(delta.x,delta.z);
        if(e.stagger>0 || f.doorGrace>0)continue;
        float reach=.69f+.48f*e.scale();
        if(delta.length()>reach){
            float rate=e.kind==Kind::Brute?1.39f:e.kind==Kind::Runner?3.59f:2.12f;
            Ground dir=delta.unit();
            if(e.kind==Kind::Runner)dir=dir+Ground{-dir.z,dir.x}*(.4f*std::sin(4*e.age));
            for(const auto& other:f.enemies){
                Ground d=e.pos-other.pos;
                if(&other!=&e && d.length()<.88f)dir=dir+d.unit()*.54f;
            }
            e.pos=inside(e.pos+dir*((rate+.18f*save.night)*dt));
        }else if(!e.attack && !f.damage){
            f.health-=e.kind==Kind::Brute?28:14;
            f.damage=.65f;e.attack=1.1f;f.streak=0;cue(Pain);
            if(f.health<=0){screen=Screen::Fallen;cue(Death);return;}
        }
    }
    if(f.finished || !f.enemies.empty())return;
    if(f.wave<f.rounds){
        if(!f.delay){f.delay=2.8f;f.say("Street clear    /    Next wave in 3",2.4f);cue(Bell);}
        decay(f.delay,dt);if(!f.delay)nextWave();
    }else if(f.job!=Call::Trace || f.scanned==7){
        f.finished=true;cue(Safe);
        f.say(f.practice?"Extra patrol complete":"Sector secure    /    Return to collect $8",3.5f);
    }
}
}
