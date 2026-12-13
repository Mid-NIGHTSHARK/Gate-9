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
    f.bursts.clear();f.links.clear();f.dash=f.arc=f.critical=0;f.shot=0;f.hit=0;
    if(f.interrupted)message("Back inside    /    Patrol paused");
    else if(f.job==Call::Patrol || f.practice)message("Back inside    /    Gate 09");
    settle();
    deployed=false;cue(Clank);dispatch();
}
void Game::spawn(Ground pos,Kind kind){
    Enemy e;e.pos=inside(pos);e.kind=kind;
    e.hp=e.maxHp=kind==Kind::Brute?10:kind==Kind::Siren?4:kind==Kind::Runner?2:3;
    field.enemies.push_back(e);
}
void Game::nextWave(){
    auto& f=field;
    f.wave++;
    const bool finale=!f.practice && save.night==3 && f.wave==f.rounds;
    const int count=2+save.night+f.wave+(f.practice?1:0);
    for(int i=0;i<count;i++){
        float lane=(i+.5f)/count;
        Ground pos={-9+18*lane,f.player.z-13-(i%3)*2.1f};
        if(f.player.z<-20)pos.z=f.player.z+13+(i%3)*2;
        if(i==0 && f.wave>1)pos={f.player.x>0?-9.f:9.f,f.player.z-4};
        Kind kind=i==count-1 && f.wave==f.rounds?Kind::Brute:
                  (i+save.night+f.wave)%3==0?Kind::Runner:Kind::Walker;
        if(i==1 && (save.night>=2 || f.practice))kind=Kind::Siren;
        if(finale && kind==Kind::Brute)pos.x=0;
        spawn(pos,kind);
        if(finale && kind==Kind::Brute){
            Enemy& boss=f.enemies.back();
            boss.warden=true;boss.hp=boss.maxHp=20;
        }
    }
    // A false clearance lets a runner slip into each remaining wave.
    if(!f.practice && index>0 && admitted[0] && !line[0].clean())
        spawn({f.player.x>0?-8.f:8.f,f.player.z-6},Kind::Runner);
    if(!finale)f.say("WAVE  "+std::to_string(f.wave)+"  /  "+std::to_string(f.rounds),1.3f);
    cue(Warning);
}
void Game::strike(int index,int amount,float height){
    auto& f=field;auto& e=f.enemies[index];
    e.hp-=amount;e.flash=.11f;e.stagger=std::max(e.stagger,.10f);f.hit=.14f;
    f.bursts.push_back({e.pos,height,0,e.hp<=0});
    if(e.hp<=0){
        f.kills++;f.streak++;cue(Shatter);
        if(f.streak%5==0){f.health=std::min(100,f.health+15);f.say("5 in a row    /    +15 health",1.4f);}
    }
}
// Pick a target in a generous cone, then hop to distinct nearby cores.
// Store the path in world space so it survives the removal of killed enemies.
void Game::chain(){
    auto& f=field;
    if(f.charge<100){f.say("Hit glowing cores to charge the arc",1.3f);return;}
    int first=-1;
    float best=.78f;
    for(int i=0;i<int(f.enemies.size());i++){
        auto d=f.enemies[i].pos-f.player;
        float score=d.unit().dot(f.ahead());
        if(score>best){first=i;best=score;}
    }
    if(first<0){f.say("Face a mimic to release the arc",1.2f);return;}
    f.links.clear();f.arc=.36f;f.charge=0;cue(Thunder);
    std::vector<bool> struck(f.enemies.size());
    for(int id=first;id>=0 && f.links.size()<5;){
        auto& e=f.enemies[id];
        struck[id]=true;
        f.links.push_back({e.pos,e.core()});
        strike(id,f.links.size()==1?4:f.links.size()==2?3:2,e.core());
        e.stagger=1.1f;e.windup=e.lunge=0;
        float distance=6.5f;
        id=-1;
        for(int j=0;j<int(f.enemies.size());j++){
            float hop=(f.enemies[j].pos-e.pos).length();
            if(!struck[j] && hop<distance){distance=hop;id=j;}
        }
    }
}
void Game::advanceEnemies(float dt){
    auto& f=field;
    Ground rally{};
    bool summon=false;
    auto hurt=[&](int damage){
        if(f.damage || f.dash || f.doorGrace)return;
        f.health=std::max(0,f.health-damage);
        f.damage=.65f;f.streak=0;cue(Pain);
        if(!f.health){screen=Screen::Fallen;cue(Death);}
    };
    for(auto& e:f.enemies){
        e.age+=dt;decay(e.flash,dt);decay(e.stagger,dt);decay(e.attack,dt);
        if(e.warden && !e.enraged && e.hp<=e.maxHp/2){
            e.enraged=true;rally=e.pos;summon=true;
            f.bursts.push_back({e.pos,e.core(),0,true});
        }
        if(f.doorGrace || e.stagger || !f.health)continue;
        const bool runner=e.kind==Kind::Runner,brute=e.kind==Kind::Brute,siren=e.kind==Kind::Siren;
        // The warning locks in the attack. Moving clear remains effective even
        // when the mimic is facing a new direction by the time it lands.
        if(e.windup){
            decay(e.windup,dt);
            if(!e.windup){
                if(runner)e.lunge=.32f;
                else{
                    if((e.aim-f.player).length()<=e.radius())hurt(brute?28:18);
                    f.bursts.push_back({e.aim,.18f,0,true});cue(Knock);
                    e.stagger=.62f;
                }
                e.attack=siren?3.5f:2.f;
            }
            continue;
        }
        if(e.lunge){
            Ground path=(e.aim-e.pos)*std::min(1.f,dt/e.lunge);
            float u=std::clamp((f.player-e.pos).dot(path)/std::max(.0001f,path.dot(path)),0.f,1.f);
            if((f.player-e.pos-path*u).length()<e.radius())hurt(16);
            e.pos=e.pos+path;decay(e.lunge,dt);
            if(!e.lunge)e.stagger=.45f;
            continue;
        }
        Ground delta=f.player-e.pos;
        e.angle=std::atan2(delta.x,delta.z);
        float distance=delta.length();
        if(!e.attack && distance<(siren?16.f:brute?e.radius()-.6f:runner?6.f:0.f)){
            e.aim=siren?f.player:brute?e.pos:inside(e.pos+delta.unit()*(distance+2));
            e.windup=e.warning();cue(Howl);
            continue;
        }
        float reach=.69f+.48f*e.scale();
        if(siren || distance>reach){
            float rate=e.enraged?3.27f:e.warden?2.28f:brute?1.57f:runner?3.59f:2.12f;
            Ground dir=delta.unit(),side={-dir.z,dir.x};
            if(siren)dir=dir*std::clamp((distance-9)*.32f,-.7f,1.f)+side*(.73f*std::sin(1.7f*e.age));
            else if(runner)dir=dir+side*(.56f*std::sin(4*e.age));
            for(const auto& other:f.enemies){
                Ground d=e.pos-other.pos;
                if(&other!=&e && d.length()<1.1f)dir=dir+d.unit()*.82f;
            }
            e.pos=inside(e.pos+dir*((rate+.18f*save.night)*dt));
        }else if(!e.attack){
            hurt(14);e.attack=1.1f;
        }
    }
    // Append only after iteration. A vector growth must never invalidate e.
    if(summon){
        for(float side:{-1.f,1.f}){
            spawn(rally+Ground{side*4.2f,0},Kind::Runner);
            f.enemies.back().stagger=.42f;
        }
        cue(Warning);f.say("Warden enraged    /    Runners incoming",2);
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
    for(auto* t:{&f.shot,&f.hit,&f.damage,&f.pulse,&f.noteTime,&f.step,&f.cooldown,&f.arc,&f.critical})decay(*t,dt);
    if(f.vent>0){decay(f.vent,dt);if(!f.vent){f.cells=16;cue(Chime);}}
    for(auto& b:f.bursts)b.age+=dt;
    f.bursts.erase(std::remove_if(f.bursts.begin(),f.bursts.end(),[](Burst b){return b.age>.46f;}),f.bursts.end());
    f.yaw=std::remainder(f.yaw+in.lookX,tau);
    f.pitch=std::clamp(f.pitch+in.lookY,-1.22f,1.22f);
    Ground move=f.ahead()*in.forward+f.right()*in.side;
    f.motion=std::min(1.f,move.length());
    float speed=in.sprint?7.3f:4.45f;
    if(in.dash && !f.cooldown){
        f.dash=.28f;f.cooldown=2.2f;cue(Rush);
        f.drift=f.motion>0?move.unit():f.ahead();
    }
    float dashTime=std::min(dt,f.dash);
    f.player=inside(f.player+f.drift*(15*dashTime)+move.unit()*(speed*(dt-dashTime)));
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
                    spawn({x,f.player.z+(j-1)*5.f},j==0?Kind::Runner:j==2?Kind::Siren:Kind::Walker);
                }
            }else{f.say("Cleared    /    #"+line[id].code,1.8f);cue(Safe);}
        }
    }else{f.scanning=-1;f.progress=0;}

    if(in.vent && !f.vent && f.cells<16){f.vent=1.15f;cue(Sweep);}
    if(in.chain && f.scanning<0)chain();
    if(in.fire && !in.chain && !f.shot && !f.vent && f.scanning<0){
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
            bool height=e.kind==Kind::Siren?std::abs(y-e.core())<.65f:y>0 && y<1.99f*e.scale();
            if(along>.01f && along<range && offset<=radius && height){
                target=i;range=along;hitY=y;
            }
        }
        f.impact=f.player+f.ahead()*range;f.impactY=f.eye()+std::tan(f.pitch)*range;
        if(target>=0){
            const auto& e=f.enemies[target];
            float depth=e.kind==Kind::Siren?.18f:(e.kind==Kind::Brute?.37f:.27f)*e.scale();
            float coreY=hitY-std::tan(f.pitch)*depth;
            bool core=std::abs(coreY-e.core())<.235f*e.scale() &&
                      std::abs((e.pos-f.player).dot(f.right()))<.24f*e.scale()+range*.007f;
            if(core){cue(Core);f.critical=.22f;}
            f.charge=std::min(100,f.charge+(core?20:10));
            strike(target,core?2:1,hitY);
        }
    }
    if(in.burst && !f.pulse){
        f.pulse=7;f.pulseCenter=f.player;cue(PulseWave);
        for(int i=0;i<int(f.enemies.size());i++){
            auto& e=f.enemies[i];
            Ground delta=e.pos-f.player;
            if(e.hp>0 && delta.length()<6.5f){
                strike(i,3,e.core());e.stagger=1.25f;e.windup=e.lunge=0;
                e.pos=inside(e.pos+delta.unit()*3.8f);
            }
        }
    }
    f.enemies.erase(std::remove_if(f.enemies.begin(),f.enemies.end(),[](const Enemy& e){return e.hp<=0;}),f.enemies.end());
    advanceEnemies(dt);decay(f.dash,dt);
    if(!f.health)return;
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
