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
    if(job!=Call::Trace || finished || mission!=Case::Passes || room!=Street)return -1;
    int id=-1;
    for(int i=0;i<3;i++)
        if(!(scanned&(1<<i)) && (id<0 || (sites[i]-player).length()<(sites[id]-player).length()))id=i;
    return id;
}
// Calls share the lane's file list. A paused assignment never recreates the street.
Call Game::call()const{
    if(!canLeave())return Call::Patrol;
    if(hasWork() && !field.practice)return field.job;
    if(freeMode)return Call::Patrol;
    if(index>=1 && !defended)return Call::Defense;
    if(index>=3 && !traced)return Call::Trace;
    return Call::Patrol;
}
string Game::caseNote()const{
    if(field.job==Call::Defense){
        if(field.guarding())return "Last bus for "+line.front().name;
        if(field.transit==Transit::Decoy)return "False signal at the curb";
        if(field.practice)return "Optional patrol";
        if(index && admitted[0] && !line[0].clean())return "Runner followed #"+line[0].code;
        if(!index)return "Protect the crossing";
        return "Pass #"+line[0].code+(admitted[0]?" entered.":" denied.");
    }
    if(field.interiorCase())return string(placeName[field.destination])+"   /   #"+line[field.subject].code;
    if(field.job==Call::Trace){
        for(int i=0;i<3;i++)if(admitted[i] && line[i].mimic())return "Breach linked to #"+line[i].code;
        return "Duplicate pass in files 01-03";
    }
    return "Lane clear";
}
void Game::assign(Call job){
    auto& f=field;
    // Health, supplies, UV charge and streak belong to the whole shift.
    f.embers.clear();f.zones.clear();
    f.transit=Transit::None;f.duplicateSeen=false;f.nerve=100;f.peril=0;f.passenger={1,-4};
    f.job=job;f.finished=false;f.practice=false;f.interrupted=false;
    f.ambushed=false;f.still=f.partner.still=0;f.dodges=0;
    f.scanned=0;f.scanning=-1;f.progress=0;f.enemies.clear();f.bursts.clear();
    f.wave=0;f.nestDue=false;f.rounds=0;f.delay=0;
    if(job==Call::Trace){
        for(int i=0;i<3;i++)f.sites[i]=districts[(save.night-1)%3][i];
        // An admitted mimic resurfaces. Otherwise one of the passes was copied.
        f.carrier=int((save.seed/7+save.night)%3);
        for(int i=0;i<3;i++)if(admitted[i] && line[i].mimic()){f.carrier=i;break;}
        f.say("Dispatch    /    Check the first three passes",3);
        planCase();
    }else{
        f.delay=2;f.rounds=save.night==3 || save.night==5 || save.night==7?3:2;
        if(passengerChosen && !defended){
            f.transit=sentCopy?Transit::Decoy:Transit::Running;
            f.say(sentCopy?"That isn't a passenger.":line.front().name+" needs to reach the bus.",2.8f);
        }else f.say("Incoming swarm    /    Protect the crossing",2);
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
    regroup();
    f.damage=0;f.doorBuffer=0;f.doorGrace=f.interrupted?.85f:0;
    if(f.interrupted)f.say("Back on patrol    /    Progress retained",1.8f);
    else if(freeMode && f.finished)f.say("Free patrol    /    T for dispatch    F for waves");
    else if(f.finished)f.say(defended?"Street clear    /    E at the door to return":
        disputed()?"Last bus waiting. Check the ticket inside first.":"[F] Start defense early    /    [E] Back inside");
    f.interrupted=false;
    cue(Clank);
    return true;
}
void Game::settle(){
    auto& f=field;
    if(!f.finished || f.practice || f.job==Call::Patrol)return;
    if(freeMode){
        f.job=Call::Patrol;f.health=std::min(100,f.health+25);
        if(f.duo)f.partner.health=std::min(100,f.partner.health+25);
        for(auto& count:f.pack)count=std::min(count+1,5);
        save.cash+=8;cue(Safe);message("Dispatch closed    /    Supplies delivered");return;
    }
    if(f.job==Call::Defense && !defended){
        defended=true;
        message("Gate secured    +$8    /    Lane reopened");
    }else if(f.job==Call::Trace && !traced){
        traced=true;save.clues|=1<<(save.night-1);
        // Return evidence to the inspection desk, including the current open file.
        for(int i=std::max(index,3);i<int(line.size()) && phase!=Phase::Clear;i++){
            if(!line[i].clean()){watchIndex=i;break;}
        }
        message("Evidence secured    +$8    /    TAB for case log");
    }else return;
    if(f.duo)f.partner.health=std::min(100,f.partner.health+25);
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
    Enemy e;e.pos=field.room==Street?inside(pos):pos;e.kind=kind;
    // Keep arrivals out of the scenery. They can break cover as they advance.
    if(field.room!=Street){
        auto clear=[&](Ground p){
            if(!walkable(field.room,p,.36f))return false;
            if((p-field.player).length()<3 || (field.duo && (p-field.partner.player).length()<3))return false;
            for(int j=0;j<fixtureCount;j++)if(field.fixture(j) && fixtures[field.room][j].contains(p,.55f))return false;
            for(const auto& other:field.enemies)if((other.pos-p).length()<1.4f)return false;
            return true;
        };
        if(!clear(e.pos)){
            for(int ring=1;ring<=15;ring++){
                for(int j=0;j<12;j++){
                    float a=j*tau/12;
                    Ground candidate=pos+Ground{std::sin(a),std::cos(a)}*float(ring);
                    if(clear(candidate)){e.pos=candidate;break;}
                }
                if(clear(e.pos))break;
            }
        }
    }
    if(!walkable(field.room,e.pos))e.pos=field.player;
    e.hp=e.maxHp=kind==Kind::Brute?10:kind==Kind::Siren?4:kind==Kind::Runner?2:3;
    field.enemies.push_back(e);
}
void Game::nextWave(){
    auto& f=field;
    f.wave++;
    f.nestDue=f.job==Call::Defense && (f.endless || save.night>=4 ||
        (save.night>=2 && (f.wave==f.rounds || f.duo)));
    const bool finale=f.endless?f.wave%4==0:!f.practice && (save.night==3 || save.night==5) && f.wave==f.rounds;
    const bool choir=f.endless?f.wave%8==0:save.night==5;
    f.ambushed=false;f.still=f.partner.still=0;
    const int count=f.endless?std::min(13,3+f.wave+(f.duo?2:0)):
        std::min(13,2+std::min(4,save.night)+f.wave+(f.practice?1:0)+save.infection/45+(f.duo?2:0)+(save.night>=4?1:0));
    for(int i=0;i<count;i++){
        float lane=(i+.5f)/count;
        Ground pos={-9+18*lane,f.player.z-13-(i%3)*2.1f};
        if(f.player.z<-20)pos.z=f.player.z+13+(i%3)*2;
        if(i==0 && f.wave>1)pos={f.player.x>0?-9.f:9.f,f.player.z-4};
        Kind kind=i==count-1 && f.wave==f.rounds?Kind::Brute:
                  (i+save.night+f.wave)%3==0?Kind::Runner:Kind::Walker;
        if(i==1 && (save.night>=2 || f.practice) && (!f.endless || f.wave>=2))kind=Kind::Siren;
        if(i==2 && (f.duo || save.night>2 || f.endless)){
            pos={f.player.x<0?8.f:-8.f,f.player.z+4};kind=Kind::Runner;
        }
        if(finale && kind==Kind::Brute)pos.x=0;
        if(f.guarding() && i<2){
            pos=inside(f.passenger+Ground{i?8.f:-8.f,i?-9.f:-5.f});
            kind=Kind::Walker;
        }
        spawn(pos,kind);
        f.enemies.back().hunter=f.guarding() && i<2;
        if(finale && kind==Kind::Brute){
            Enemy& boss=f.enemies.back();
            if(choir){boss.kind=Kind::Siren;boss.choir=true;}
            else boss.warden=true;
            boss.hp=boss.maxHp=choir?16:20;
        }
    }
    // A false clearance lets a runner slip into each remaining wave.
    if(!f.practice && index>0 && admitted[0] && !line[0].clean())
        spawn({f.player.x>0?-8.f:8.f,f.player.z-6},Kind::Runner);
    if(f.transit==Transit::Decoy){
        f.transit=Transit::Lost;
        spawn(f.passenger,Kind::Brute);
        f.enemies.back().stagger=.82f;
        f.bursts.push_back({f.passenger,1.3f,0,true});cue(Cut);
        f.say("The passenger split open.",2);
    }else if(!finale && !f.guarding())f.say("WAVE  "+std::to_string(f.wave)+"  /  "+std::to_string(f.rounds),1.3f);
    cue(Warning);
}
void Game::strike(int index,int amount,float height){
    auto& f=field;auto& e=f.enemies[index];
    if(e.hp<=0)return;
    e.hp-=amount;e.flash=.11f;f.hit=.14f;
    f.bursts.push_back({e.pos,height,0,e.hp<=0});
    if(e.hp<=0){
        if(e.boss())awards|=Slayer;
        f.kills++;f.streak++;cue(Shatter);
        if(f.streak%6==0){
            if(f.health)f.health=std::min(100,f.health+8);
            if(f.duo && f.partner.health)f.partner.health=std::min(100,f.partner.health+8);
            f.say("6 in a row    /    +8 health",1.4f);
        }
    }
}
// Pick a target in a generous cone, then hop to distinct nearby cores.
// Store the path in world space so it survives the removal of killed enemies.
void Game::chain(Agent& a){
    auto& f=field;
    if(a.charge<100){f.say("Hit glowing cores to charge the arc",1.3f);return;}
    int first=-1;
    float best=.78f;
    for(int i=0;i<int(f.enemies.size());i++){
        if(f.enemies[i].hp<=0 || !clearPath(f.room,a.player,f.enemies[i].pos,0))continue;
        auto d=f.enemies[i].pos-a.player;
        float score=d.unit().dot(a.ahead());
        if(score>best){first=i;best=score;}
    }
    if(first<0){f.say("Face a mimic to release the arc",1.2f);return;}
    a.links.clear();a.arc=.36f;a.charge=0;cue(Thunder);
    std::vector<bool> struck(f.enemies.size());
    for(int id=first;id>=0 && a.links.size()<5;){
        auto& e=f.enemies[id];
        struck[id]=true;
        a.links.push_back({e.pos,e.core()});
        strike(id,a.links.size()==1?4:a.links.size()==2?3:2,e.core());
        e.stagger=1.1f;e.windup=e.lunge=0;
        float distance=6.5f;
        id=-1;
        for(int j=0;j<int(f.enemies.size());j++){
            float hop=(f.enemies[j].pos-e.pos).length();
            if(!struck[j] && f.enemies[j].hp>0 && hop<distance && clearPath(f.room,e.pos,f.enemies[j].pos,0)){distance=hop;id=j;}
        }
    }
}
void Game::advanceEnemies(float dt){
    auto& f=field;
    Ground rally{};string summoner;
    bool summon=false;
    Ground nest{};bool hatched=false;
    auto hurt=[&](Agent& a,int damage){
        if(!a.health || a.damage || a.dash || f.doorGrace || f.finisher ||
           (f.dome && (f.domePos-a.player).length()<=3.5f))return;
        a.health=std::max(0,a.health-damage);
        a.damage=.65f;f.streak=0;cue(Pain);
        if(!f.health && (!f.duo || !f.partner.health)){screen=Screen::Fallen;cue(Death);}
    };
    // The second siren pulse and a camping alarm both leave time to move.
    for(auto& z:f.zones){
        decay(z.remaining,dt);
        if(z.remaining>0)continue;
        auto pulse=[&](Agent& a){
            if((a.player-z.center).length()<(z.hunter?3.4f:2.7f))hurt(a,z.hunter?23:17);
        };
        pulse(f);if(f.duo)pulse(f.partner);
        f.bursts.push_back({z.center,.34f,0,true});cue(Knock);
    }
    f.zones.erase(std::remove_if(f.zones.begin(),f.zones.end(),[](PulseZone z){return !z.remaining;}),f.zones.end());
    for(auto& e:f.enemies){
        decay(e.thaw,dt);
        decay(e.chill,dt);
        if(e.chill>0)continue;
        Agent& target=f.duo && f.partner.health && (!f.health ||
            (f.partner.player-e.pos).length()<(f.player-e.pos).length())?f.partner:static_cast<Agent&>(f);
        e.age+=dt;decay(e.flash,dt);decay(e.stagger,dt);decay(e.attack,dt);
        if(e.hatch){
            decay(e.hatch,dt);
            if(!e.hatch){
                nest=e.pos;hatched=true;
                e.kind=Kind::Runner;e.hp=e.maxHp=2;e.stagger=.33f;
                f.bursts.push_back({nest,e.core(),0,true});
            }
            continue;
        }
        if(e.warden && !e.enraged && e.hp<=e.maxHp/2){
            e.enraged=true;rally=e.pos;summon=true;summoner=e.source?"Root":"Warden";
            f.bursts.push_back({e.pos,e.core(),0,true});
        }
        if(e.shadow){
            auto sees=[&](const Agent& viewer){
                Ground sight=e.pos-viewer.player;
                float elevation=std::atan2(e.core()-viewer.eye(),sight.length());
                return viewer.health && std::cos(viewer.pitch)*std::cos(elevation)*sight.unit().dot(viewer.ahead())
                    +std::sin(viewer.pitch)*std::sin(elevation)>.925f;
            };
            bool watching=sees(f) || (f.duo && sees(f.partner));
            if(watching!=e.frozen)cue(watching?Clank:Footfall);
            e.frozen=watching;
            if(watching)continue;
        }
        if(f.doorGrace || e.stagger || !target.health)continue;
        const bool runner=e.kind==Kind::Runner,brute=e.kind==Kind::Brute,siren=e.kind==Kind::Siren;
        // The warning locks in the attack. Moving clear remains effective even
        // when the mimic is facing a new direction by the time it lands.
        if(e.windup){
            decay(e.windup,dt);
            if(!e.windup){
                if(runner)e.lunge=.32f;
                else{
                    if(e.areaHit(f.player))hurt(f,brute?28:18);
                    if(f.duo && e.areaHit(f.partner.player))hurt(f.partner,brute?28:18);
                    if(siren && (save.night>=2 || f.endless))
                        f.zones.push_back({e.aim,1.14f,false});
                    if(e.choir)for(float side:{-1.f,1.f})f.bursts.push_back({e.echoCenter(side),.18f,0,true});
                    f.bursts.push_back({e.aim,.18f,0,true});cue(Knock);
                    if(e.choir || e.source){
                        Ground away=(e.pos-target.player).unit();
                        e.pos=slide(f.room,target.player,target.player+Ground{-away.z,away.x}*7.f);
                        f.bursts.push_back({e.pos,e.core(),0,true});
                    }
                    e.stagger=.62f;
                }
                e.attack=e.choir?1.3f:e.source?1.65f:siren?3.5f:2.f;
            }
            continue;
        }
        if(e.lunge){
            Ground path=(e.aim-e.pos)*std::min(1.f,dt/e.lunge);
            auto contact=[&](Agent& a){
                float u=std::clamp((a.player-e.pos).dot(path)/std::max(.0001f,path.dot(path)),0.f,1.f);
                if((a.player-e.pos-path*u).length()<e.radius())hurt(a,16);
            };
            contact(f);if(f.duo)contact(f.partner);
            e.pos=slide(f.room,e.pos,e.pos+path);decay(e.lunge,dt);
            if(!e.lunge)e.stagger=.45f;
            continue;
        }
        bool intercept=e.hunter && f.guarding() && (target.player-e.pos).length()>2.15f;
        Ground delta=(intercept?f.passenger:target.player)-e.pos;
        e.angle=std::atan2(delta.x,delta.z);
        float distance=delta.length();
        if(!clearPath(f.room,e.pos,target.player)){
            auto walk=waypoint(f.room,e.pos,target.player)-e.pos;
            e.angle=std::atan2(walk.x,walk.z);
            e.pos=slide(f.room,e.pos,e.pos+walk.unit()*std::min(walk.length(),dt*(runner?4.6f:3.f)));
            continue;
        }
        if(!e.attack && distance<(e.source?35.f:siren?16.f:brute?e.radius()-.6f:runner?7.4f:0.f)){
            e.aim=siren || e.source?target.player:brute?e.pos:slide(f.room,e.pos,e.pos+delta.unit()*(distance+2));
            e.windup=e.warning();cue(Howl);
            continue;
        }
        float reach=.69f+.48f*e.scale();
        if(siren || distance>reach){
            float rate=e.shadow?5.8f:e.enraged?3.27f:e.warden?2.28f:brute?1.57f:runner?4.24f:2.44f;
            Ground dir=delta.unit(),side={-dir.z,dir.x};
            if(siren)dir=dir*std::clamp((distance-9)*.32f,-.7f,1.f)+side*(.73f*std::sin(1.7f*e.age));
            else if(runner){
                // Runners split to opposite sides before committing to a lunge.
                float flank=e.pos.x>target.player.x?1.f:-1.f;
                dir=(dir+side*((distance>8?.86f:0.f)*flank+.38f*std::sin(5*e.age))).unit();
            }else if(!brute && !intercept && distance>4){
                dir=dir+side*(.33f*std::sin(e.age*3+e.pos.x));
            }
            for(const auto& other:f.enemies){
                Ground d=e.pos-other.pos;
                if(&other!=&e && d.length()<1.1f)dir=dir+d.unit()*.82f;
            }
            e.pos=slide(f.room,e.pos,e.pos+dir*((rate+.18f*save.night)*dt));
        }else if(!e.attack){
            if(!intercept)hurt(target,14);
            e.attack=1.1f;
        }
    }
    // Append only after iteration. A vector growth must never invalidate e.
    if(hatched){
        spawn(nest+Ground{0,-1},Kind::Siren);
        if(f.duo)spawn(nest+Ground{0,1},Kind::Runner);
        cue(Cut);f.say("Nest hatched    /    Watch the siren",1.7f);
    }
    if(summon){
        for(float side:{-1.f,1.f}){
            spawn(rally+Ground{side*4.2f,0},Kind::Runner);
            f.enemies.back().stagger=.42f;
        }
        cue(Warning);f.say(summoner+" enraged    /    Runners incoming",2);
    }
}
// The passenger follows the lane independently. Intercept a pursuer to draw
// its attention, or put the passenger under a dome while handling a flank.
void Game::crossingTick(float dt,const Input& in){
    auto& f=field;
    if(!f.guarding() || !f.wave || f.doorGrace || screen!=Screen::Duty)return;
    auto nearestGuard=[&](Ground p){
        float d=f.health?(p-f.player).length():100.f;
        return f.duo && f.partner.health?std::min(d,(p-f.partner.player).length()):d;
    };
    if(in.again && (f.wave<f.rounds || !f.enemies.empty())){
        f.transit=f.transit==Transit::Running?Transit::Waiting:Transit::Running;
        cue(Chime);
    }
    if(!f.duplicateSeen && f.passenger.z<-15){
        f.duplicateSeen=true;
        Ground flank=f.passenger+Ground{f.player.x>0?-4.f:4.f,5.f};
        spawn(flank,Kind::Walker);
        Enemy& shadow=f.enemies.back();
        shadow.hunter=shadow.shadow=true;shadow.hp=shadow.maxHp=7;shadow.stagger=.85f;
        shadow.angle=std::atan2(f.player.x-flank.x,f.player.z-flank.z);
        f.say("The copy followed us. Look at it to freeze it!",3.6f);
        cue(Phone);
    }
    bool sheltered=f.dome && (f.passenger-f.domePos).length()<3.5f;
    bool pinned=false;
    for(auto& e:f.enemies)if(e.hunter && e.hp>0 && !e.stagger && !e.frozen && !e.chill &&
         (e.pos-f.passenger).length()<1.9f && nearestGuard(e.pos)>2.15f)pinned=true;
    decay(f.peril,dt);
    if(pinned && !sheltered){
        if(!f.peril){cue(Phone);f.peril=1.4f;}
        f.nerve=std::max(0.f,f.nerve-20*dt);
        if(!f.nerve){
            f.transit=Transit::Lost;infect(9);cue(Cut);
            f.say(line.front().name+" disappeared into the fog.",3);
        }
        return;
    }
    f.peril=0;
    if(nearestGuard(f.passenger)<5 || sheltered)f.nerve=std::min(100.f,f.nerve+12*dt);
    if(f.transit==Transit::Waiting)return;
    Ground delta=busStop-f.passenger;
    bool clear=f.wave==f.rounds && f.enemies.empty();
    float distance=std::min(delta.length(),dt*(clear?5.5f:2.38f));
    f.passenger=f.passenger+delta.unit()*distance;
    if((f.passenger-busStop).length()<.25f){
        f.transit=Transit::Safe;save.rescued++;infect(-5);awards|=Medic;
        f.pack[Shield]=std::min(5,f.pack[Shield]+1);cue(Safe);
        f.say(line.front().name+" made the bus.  +1 dome",3);
    }
}
void Game::setDuo(bool enabled){
    if(field.duo==enabled)return;
    if(!enabled && (!field.health || !field.partner.health)){
        field.say("Revive your partner before switching to solo");return;
    }
    field.duo=enabled;
    regroup();
}
void Game::regroup(){
    auto& f=field;
    if(!f.duo)return;
    auto& a=f.partner;
    a.player=slide(f.room,f.player,f.player+Ground{f.player.x>0?-1.3f:1.3f,0});
    a.still=0;a.yaw=f.yaw;a.pitch=f.pitch;a.dash=a.arc=a.shot=a.revive=0;
}
void Game::assist(float dt){
    auto& f=field;
    Agent& down=f.health?f.partner:static_cast<Agent&>(f);
    if(down.health)return;
    if((f.partner.player-f.player).length()>2.4f){down.revive=0;return;}
    down.revive+=dt;
    if(down.revive>=1.6f){down.health=55;down.damage=.64f;down.revive=0;cue(Safe);}
}
void Game::moveAgent(Agent& a,float dt,const Input& in){
    auto& f=field;
    for(auto* t:{&a.swap,&a.shot,&a.hit,&a.damage,&a.step,&a.cooldown,&a.arc,&a.critical})decay(*t,dt);
    if(a.vent>0){decay(a.vent,dt);if(!a.vent){a.cells=16;cue(Chime);}}
    if(!a.health){a.motion=a.dash=0;return;}
    a.yaw=std::remainder(a.yaw+in.lookX,tau);
    a.pitch=std::clamp(a.pitch+in.lookY,-1.22f,1.22f);
    Ground move=a.ahead()*in.forward+a.right()*in.side;
    a.motion=std::min(1.f,move.length());
    float speed=in.sprint?7.3f:4.45f;
    if(in.dash && !a.cooldown){
        a.dash=.28f;a.cooldown=trained(Bastion)?1.3f:2.2f;f.dodges++;cue(Rush);
        a.drift=a.motion>0?move.unit():a.ahead();
    }
    float dashTime=std::min(dt,a.dash);
    a.player=slide(f.room,a.player,a.player+a.drift*(15*dashTime)+move.unit()*(speed*(dt-dashTime)));
    if(f.pursuit() || f.transit==Transit::Safe)a.player.z=std::max(-33.5f,a.player.z);
    if(f.offDuty())return;
    // Slide along low cover. Dash through it to open a new route.
    for(int j=0;j<fixtureCount;j++)if(f.fixture(j)){
        auto obj=fixtures[f.room][j];
        if(!fragile(f.room,j) || !obj.contains(a.player,.24f))continue;
        if(a.dash){shatter(j);continue;}
        Ground d=a.player-obj.p;
        if(obj.w-std::abs(d.x)<obj.d-std::abs(d.z))a.player.x=obj.p.x+std::copysign(obj.w+.24f,d.x);
        else a.player.z=obj.p.z+std::copysign(obj.d+.24f,d.z);
    }
    for(int j=0;j<4;j++)if(!(f.broken[f.room]&(1<<j))){
        Ground d=a.player-f.crate(j);
        if(d.length()>=.84f)continue;
        if(a.dash)breakCrate(j);
        else if(d.length()>.001f)a.player=slide(f.room,a.player,f.crate(j)+d.unit()*.84f);
    }
    // Keep the camera outside the body of a contact, including on transformation.
    auto separate=[&](Ground p,float radius){
        Ground separation=a.player-p;
        if(separation.length()<radius){
            if(separation.length()<.001f)separation=a.ahead()*-1;
            a.player=slide(f.room,a.player,p+separation.unit()*radius);
        }
    };
    if(f.job==Call::Trace && f.mission==Case::Passes && f.room==Street)for(int j=0;j<3;j++)
        if(!(f.scanned&(1<<j)))separate(f.sites[j],.79f);
    for(const auto& e:f.enemies)if(e.hp>0)separate(e.pos,.67f*e.scale());
    if(a.motion>.1f){
        a.walk+=speed*dt*2.41f;
        if(!a.step){a.step=1.69f/speed;cue(Step);}
    }
}
void Game::patrol(float dt,const Input& input,const Input& second){
    const Input in=field.health?input:Input{};
    if(!deployed || screen!=Screen::Duty)return;
    auto& f=field;
    if(f.offDuty()){rest(dt,input);return;}
    // Interact before movement and crowd separation, even during an attack.
    decay(f.doorBuffer,dt);
    if(f.duo && (!f.health || !f.partner.health))f.doorBuffer=0;
    if(in.pressed && (!f.duo || f.partner.health) && !f.endless && f.room==Street && (door-f.player).length()<5)f.doorBuffer=.28f;
    if(f.doorBuffer>0 && f.atDoor()){extract();return;}
    weather(dt);
    if(f.finisher>0){decay(f.finisher,dt);dt*=.28f;}
    f.coldTime=std::max(0.f,f.coldTime-dt);
    f.clock+=dt;decay(f.doorGrace,dt);
    for(auto* t:{&f.pulse,&f.pulseVisual,&f.noteTime})decay(*t,dt);
    for(auto& b:f.bursts)b.age+=dt;
    f.bursts.erase(std::remove_if(f.bursts.begin(),f.bursts.end(),[](Burst b){return b.age>.46f;}),f.bursts.end());
    moveAgent(f,dt,in);
    if(f.duo){
        moveAgent(f.partner,dt,second);
        assist(dt);
    }
    if(f.doorBuffer>0 && f.atDoor()){extract();return;}
    if(in.pressed && f.duo && !f.partner.health)f.say("Get close to revive your partner");
    else if(explore(dt,in))return;
    if(freeMode && in.contract && f.finished && f.room==Street){
        settle();assign(Call::Trace);cue(Dispatch);return;
    }
    if(in.again && f.finished && f.room==Street){
        settle();
        if(!defended)assign(Call::Defense);
        else{
            assign(Call::Defense);f.practice=true;f.rounds=2;f.delay=1.3f;
            f.say("Extra patrol    /    Two more waves");
        }
        cue(Dispatch);
    }
    if(in.pressed && !f.endless && f.room==Street && !f.interiorCase() && !f.atKit() && (salvage[0]-f.player).length()>2 && (salvage[1]-f.player).length()>2 && (f.nearest()<0 || (f.sites[f.nearest()]-f.player).length()>=2.6f)){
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
    }else if(!f.interiorCase()){f.scanning=-1;f.progress=0;}

    equipment(dt,in);
    updateEmbers(dt);
    if(f.health)fireDevice(f,in);
    if(f.duo && f.partner.health){
        float hit=f.hit;fireDevice(f.partner,second);f.hit=hit;
    }
    if(in.burst && !f.pulse){
        f.pulse=7;f.pulseVisual=.56f;f.pulseCenter=f.player;cue(PulseWave);
        for(int i=0;i<int(f.enemies.size());i++){
            auto& e=f.enemies[i];
            Ground delta=e.pos-f.player;
            if(e.hp>0 && delta.length()<6.5f && clearPath(f.room,f.player,e.pos,0)){
                strike(i,2,e.core());e.stagger=.86f;e.windup=e.lunge=0;
                if(!e.hatch)e.pos=slide(f.room,e.pos,e.pos+delta.unit()*3.8f);
            }
        }
    }
    if(!f.enemies.empty()){
        auto checkMovement=[&](Agent& a){
            if(!a.health){a.still=0;return;}
            if(!a.still || (a.player-a.stillPos).length()>2){a.stillPos=a.player;a.still=0;}
            a.still+=dt;
            if(a.still>3.6f && (save.night>=2 || f.endless)){
                f.zones.push_back({a.player,1.38f,true});a.still=0;
                f.say("Ground pulse    /    Get clear",1.3f);cue(Warning);
            }
        };
        checkMovement(f);
        if(f.duo)checkMovement(f.partner);
        if(!f.ambushed && (save.night>=4 || f.endless) && (f.still>3.1f || f.dodges>=4)){
            Ground p=f.player-f.ahead()*5.f+f.right()*4.f;
            spawn(p,f.dodges>=4?Kind::Siren:Kind::Runner);
            f.enemies.back().stagger=.85f;f.ambushed=true;f.dodges=0;
            f.say("Flank movement    /    Check radar");cue(Footfall);
        }
        if(owns(Floodlights) && f.room==Street)for(int i=0;i<int(f.enemies.size());i++){
            auto& e=f.enemies[i];
            if(e.hp>0 && (e.pos-door).length()<5 && int(e.age+dt)>int(e.age))strike(i,2,e.core());
        }
    }
    f.enemies.erase(std::remove_if(f.enemies.begin(),f.enemies.end(),[](const Enemy& e){return e.hp<=0;}),f.enemies.end());
    if(f.nestDue && f.enemies.size()<=3){
        f.nestDue=false;
        spawn({f.player.x>0?-6.4f:6.4f,f.player.z+(f.player.z<-20?7.f:-7.f)},Kind::Walker);
        auto& pod=f.enemies.back();
        pod.hatch=3.6f;pod.hp=pod.maxHp=6;
        f.say("Burst the nest before it hatches",2.1f);cue(Howl);
    }
    advanceEnemies(dt);crossingTick(dt,in);decay(f.dash,dt);if(f.duo)decay(f.partner.dash,dt);
    for(int j=0;j<fixtureCount;j++)if(f.fixture(j)){
        auto obj=fixtures[f.room][j];
        for(auto& e:f.enemies)if(fragile(f.room,j) && e.kind!=Kind::Siren && obj.contains(e.pos,.21f)){shatter(j);e.stagger=.47f;}
        if(fragile(f.room,j) && f.onSite() && f.escort && obj.contains(f.survivor,.13f))shatter(j);
    }
    if(screen!=Screen::Duty)return;
    if(f.enemies.empty()){f.still=f.partner.still=0;f.zones.clear();}
    if(f.raid && f.enemies.empty()){
        f.raid=false;infect(-4);f.charge=100;
        if(f.duo)f.partner.charge=100;
        f.say("Building clear    /    Full arc    /    Infection -4",3);cue(Safe);
    }
    if(f.finished || !f.enemies.empty() || f.interiorCase())return;
    if(f.endless && f.wave==f.rounds){
        f.wavesCleared=f.wave;f.rounds++;
        if(f.wave>=5)awards|=Veteran;
        if(f.wave%3==0){
            for(int& n:f.pack)n=std::min(5,n+1);
            f.broken[Street]=0;
        }
    }
    if(f.wave<f.rounds){
        if(!f.delay){f.delay=2.8f;f.say("Street clear    /    Next wave in 3",2.4f);cue(Bell);}
        decay(f.delay,dt);if(!f.delay)nextWave();
    }else if(f.job!=Call::Trace || f.scanned==7){
        if(f.guarding()){
            if(f.transit==Transit::Waiting)f.transit=Transit::Running;
            return;
        }
        f.finished=true;cue(Safe);
        if(f.transit!=Transit::Safe || f.noteTime==0)
            f.say(f.practice?"Extra patrol complete":"Sector secure    /    Return to collect $8",3.5f);
    }
}
}
