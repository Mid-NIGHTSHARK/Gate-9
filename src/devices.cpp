#include "game.hpp"
namespace gate {
namespace {
struct Contact {
    float range;
    int cover=-1,crate=-1;
};
// Clip a segment against the same room geometry used by movement.
Contact trace(const Field& f,Ground start,float y,Ground dir,float slope,float limit){
    Contact result{limit};
    auto solid=[&](Fixture obj,int cover,int crate){
        float enter=0,leave=result.range;
        auto clip=[&](float delta,float speed,float half){
            if(std::abs(speed)<.0001f)return std::abs(delta)<half;
            float a=(delta-half)/speed,b=(delta+half)/speed;
            enter=std::max(enter,std::min(a,b));leave=std::min(leave,std::max(a,b));
            return enter<leave;
        };
        if(clip(obj.p.x-start.x,dir.x,obj.w) && clip(obj.p.z-start.z,dir.z,obj.d) &&
           clip(elevation(f.room,obj.p)+obj.height*.5f-y,slope,obj.height*.5f))result={enter,cover,crate};
    };
    for(int j=0;j<4;j++)if(!(f.broken[f.room]&(1<<j)))solid({f.crate(j),.53f,.53f,1},-1,j);
    for(int j=0;j<fixtureCount;j++)if(f.fixture(j))solid(fixtures[f.room][j],j,-1);
    for(const auto& wall:structures(f.room))solid(wall,-2,-1);
    return result;
}
bool within(const Enemy& e,float y){
    return e.kind==Kind::Siren?std::abs(y-e.core())<.65f:y>0 && y<1.99f*e.scale();
}
}
void Game::fireDevice(Agent& a,const Input& in){
    auto& f=field;
    bool busy=&a==&f && f.scanning>=0;
    if(in.cycle){
        a.last=a.device;a.device=Emitter((int(a.device)+in.cycle+3)%3);
        a.swap=.28f;cue(Tap);
        f.say(a.device==Emitter::UV?"UV pistol    /    Precision hits":a.device==Emitter::Frost?
            "Cryo shotgun    /    Freeze a group within 8 m":"Flare    /    Lead the target or aim at the floor",1.7f);
    }
    if(in.vent && !a.vent && a.cells<16){a.vent=1.15f;cue(Sweep);}
    if(in.chain && !busy && !in.finish && in.item<0)chain(a);
    if(!in.fire || in.item>=0 || in.finish || in.chain || a.shot || a.vent || busy || a.swap>.13f)return;
    int cost=a.device==Emitter::UV?1:a.device==Emitter::Frost?3:4;
    if(a.cells<cost){a.vent=1.15f;cue(Sweep);return;}
    a.fired=a.device;
    a.shot=a.shotDuration=a.recovery()*(a.focus?.55f:1.f);
    a.cells-=cost;
    if(!a.cells){a.vent=1.15f;cue(Sweep);}
    auto dir=a.ahead();
    float eye=a.eye()+elevation(f.room,a.player);
    if(a.device==Emitter::Flare){
        // A moving light that can miss a sidestepping enemy. Carry it across
        // frames even when its owner changes equipment or turns away.
        float speed=18.f;
        f.embers.push_back({a.player,dir*(speed*std::cos(a.pitch)),eye,
                            speed*std::sin(a.pitch)+1.35f,1.6f,&a==&f.partner});
        cue(FlarePop);return;
    }
    if(a.device==Emitter::Frost){
        cue(Crystal);
        int hits=0;
        for(int i=0;i<int(f.enemies.size());i++){
            auto& e=f.enemies[i];Ground d=e.pos-a.player;
            float range=d.length(),height=e.core()+elevation(f.room,e.pos)-eye;
            float dot=(dir.dot(d)*std::cos(a.pitch)+height*std::sin(a.pitch));
            if(e.hp<=0 || range>8 || dot<.874f*std::hypot(range,height))continue;
            if(trace(f,a.player,eye,d.unit(),height/std::max(.01f,range),range).range<range)continue;
            if(!e.thaw){
                e.chill=e.boss()?.38f:2.18f;
                e.thaw=e.chill+1.7f;e.windup=e.lunge=0;
            }
            strike(i,1+(range<3.5f?2:0)+(a.focus && trained(Prism)),e.core());
            hits++;
        }
        if(hits){a.hit=.14f;a.charge=std::min(100,a.charge+5*hits);}
        return;
    }
    cue(Zap);
    float slope=std::tan(a.pitch);
    Contact hit=trace(f,a.player,eye,dir,slope,49);
    int target=-1;
    for(int i=0;i<int(f.enemies.size());i++){
        const auto& e=f.enemies[i];Ground d=e.pos-a.player;
        float along=d.dot(dir);
        if(e.hp<=0 || along<=.01f || along>=hit.range || std::abs(d.dot(a.right()))>e.scale()*.44f+.012f*along)continue;
        if(within(e,eye+slope*along-elevation(f.room,e.pos))){hit.range=along;target=i;}
    }
    a.impact=a.player+dir*hit.range;a.impactY=eye+slope*hit.range-elevation(f.room,a.impact);
    if(target<0){
        if(hit.cover>=0)shatter(hit.cover);
        if(hit.crate>=0)breakCrate(hit.crate);
        return;
    }
    auto& e=f.enemies[target];
    float depth=e.kind==Kind::Siren?.18f:(e.kind==Kind::Brute?.37f:.27f)*e.scale();
    bool core=std::abs(a.impactY-slope*depth-e.core())<.235f*e.scale() &&
              std::abs((e.pos-a.player).dot(a.right()))<.24f*e.scale()+hit.range*.007f;
    if(core){cue(Core);a.critical=.22f;}
    a.charge=std::min(100,a.charge+(core?20:10));
    strike(target,(core?2:1)+(a.focus && trained(Prism)),a.impactY);
    a.hit=.14f;
}

void Game::updateEmbers(float dt){
    auto& f=field;
    for(auto& b:f.embers){
        int direct=-1;
        float time=dt;bool impact=false;
        // Short swept steps keep impacts consistent at low display rates.
        while(time>0 && b.life>0){
            float h=std::min(.012f,time);time-=h;b.life-=h;
            float length=b.velocity.length()*h;
            auto obstacle=trace(f,b.pos,b.y,b.velocity.unit(),b.vy/b.velocity.length(),length);
            b.pos=b.pos+b.velocity.unit()*obstacle.range;
            b.y+=b.vy*h-5*h*h;b.vy-=10*h;
            if(obstacle.cover==-2){impact=true;break;}
            if(obstacle.cover>=0){shatter(obstacle.cover);impact=true;break;}
            if(obstacle.crate>=0){breakCrate(obstacle.crate);impact=true;break;}
            float level=b.y-elevation(f.room,b.pos);
            if(level<.09f || level>5.3f || b.pos.z< -68.f || b.pos.z>3.75f || std::abs(b.pos.x)>20.f){impact=true;break;}
            for(int i=0;i<int(f.enemies.size());i++){
                const auto& e=f.enemies[i];
                if(e.hp>0 && (e.pos-b.pos).length()<.5f*e.scale() && within(e,level)){direct=i;break;}
            }
            if(direct>=0)break;
        }
        if(!impact && b.life>0 && direct<0)continue;
        b.life=0;
        Agent& owner=b.partner?f.partner:static_cast<Agent&>(f);
        bool fracture=direct>=0 && f.enemies[direct].chill>0;
        float previous=f.hit;
        f.bursts.push_back({b.pos,b.y-elevation(f.room,b.pos),0,true,true});cue(Thunder);
        if(fracture){
            cue(Shatter);f.say("Thermal shock    /    +25 arc",1.4f);
            f.pulseVisual=.49f;f.pulseCenter=b.pos;owner.charge=std::min(100,owner.charge+25);
        }
        for(int i=0;i<int(f.enemies.size());i++){
            auto& e=f.enemies[i];
            float d=std::hypot((e.pos-b.pos).length(),e.core()+elevation(f.room,e.pos)-b.y);
            if(e.hp<=0 || (direct!=i && (d>(fracture?6.f:3.6f) || !clearPath(f.room,b.pos,e.pos,0))))continue;
            int amount=direct==i?(fracture?9:4):fracture?5:d<2.6f?3:2;
            strike(i,amount,e.core());owner.hit=.16f;
            if(direct==i)owner.charge=std::min(100,owner.charge+10);
        }
        if(b.partner)f.hit=previous;
    }
    f.embers.erase(std::remove_if(f.embers.begin(),f.embers.end(),[](const Ember& b){return b.life<=0;}),f.embers.end());
}
}
