#include "game.hpp"
#include <queue>

namespace gate {
namespace {
using M=Material;
constexpr int gridWidth=41,gridSize=gridWidth*73;
Ground gridPoint(int i){return {float(i%gridWidth-20),float(i/gridWidth-68)};}
std::vector<Structure> build(Place site){
    std::vector<Structure> result;
    auto add=[&](float x,float z,float w,float d,float h,M type=M::Wall){
        result.push_back({{{x,z},w*.5f,d*.5f,h},type});
    };
    if(multiLevel(site)){
        bool hospital=site==Hospital;
        // The back stair rises four metres into a second corridor.
        for(float side:{-1.f,1.f}){
            add(side*6,-38,8,.22f,4.95f);
            add(side*2,-42,.22f,8,8.8f);
            add(side*8,-46,12,.22f,4.35f);
            add(side*14,-57,.22f,22,4.35f);
            float center=wings(site,side>0).z;
            add(side*10,(4+center+1.45f)/2,.22f,4-center-1.45f,hospital?5:3.18f);
            add(side*10,(center-1.45f-38)/2,.22f,center-1.45f+38,hospital?5:3.18f);
            add(side*20,center,.22f,10,3.85f);
            for(float sign:{-1.f,1.f})add(side*15,center+5*sign,10,.22f,3.85f);
            add(side*2.4f,-48.8f,.22f,5.6f,4.25f);
            add(side*2.4f,-58,.22f,7.2f,4.25f);
            add(side*2.4f,-66.2f,.22f,3.6f,4.25f);
            add(side*8.2f,-58,11.6f,.22f,4.25f);
        }
        add(0,-68,28,.22f,4.25f);
        for(int i=0;i<6;i++){
            auto w=wings(site,i);
            float base=w.upstairs?2.4f:10.f;
            float length=w.upstairs?11.6f:10.f;
            auto prop=[&](float x,float z,float width,float depth,float h,M kind){
                add(w.side*(base+x),w.z+z,width,depth,h,kind);
            };
            if(!hospital){
                prop(6.1f,2.5f,.18f,4.85f,3.6f,M::Wall);
                prop(6.1f,-3.75f,.18f,2.45f,3.6f,M::Wall);
                prop(length-1.55f,2.6f,2.2f,3.3f,.68f,M::Bed);
                prop(2.45f,i%2?2.7f:-2.7f,3.1f,1.14f,1.16f,M::Sofa);
                prop(3.4f,i%2?-4.35f:4.35f,4.3f,1.f,1.03f,M::Counter);
                prop(length-.62f,-3.32f,.8f,2.4f,2.41f,M::Cabinet);
            }else{
                prop(length-.61f,0,.83f,7.6f,2.46f,M::Cabinet);
                prop(3,3.3f,4,1.1f,1.02f,M::Counter);
                for(int j=0;j<(i==0?3:2);j++)
                    prop(2.2f+j*2.72f,-3,1.27f,2.65f,i==0?2.07f:.8f,i==0?M::Cabinet:M::Bed);
                if(i>=2)prop(8,2.8f,2.3f,1.1f,.94f,M::Desk);
            }
        }
    }
    if(site==Canal){
        add(0,-15,6,5,1.02f,M::Fountain);
        for(float side:{-1.f,1.f}){
            add(10*side,-18,5,1.3f,.86f,M::Garden);
            add(6*side,-7,1.5f,4,.86f,M::Garden);
            add(8*side,-24,3.6f,1.1f,1.06f,M::Sofa);
        }
    }
    if(site==Quarters){
        add(-2.49f,-3.7f,2.2f,3.37f,.66f,M::Bed);
        add(2.2f,-5,2.7f,1,.91f,M::Desk);
        add(3.37f,.43f,.87f,2.8f,2.55f,M::Cabinet);
        add(-2.52f,1.93f,2.45f,1,1.14f,M::Sofa);
    }
    return result;
}
bool bounds(Place site,Ground p,float pad){
    float x=std::abs(p.x)+pad,z=p.z;
    if(site==Canal)return x<18 && z<4-pad && z>-30+pad;
    if(site==Quarters)return x<4 && z<3-pad && z>-6+pad;
    if(z>3.8f-pad)return false;
    if(!multiLevel(site))return x<10 && z>-38+pad;
    if(z<=-46)return x<14 && z>-68+pad;
    if(z<-38)return x<2;
    return x<10 || (x<20 && std::abs(z-wings(site,p.x>0).z)<5-pad);
}
bool crosses(Fixture r,Ground start,Ground dir,float pad){
    float lo=0,hi=1;
    auto clip=[&](float delta,float v,float extent){
        if(std::abs(v)<.0001f)return std::abs(delta)<extent;
        float a=(delta-extent)/v,b=(delta+extent)/v;
        lo=std::max(lo,std::min(a,b));hi=std::min(hi,std::max(a,b));
        return lo<hi;
    };
    return clip(r.p.x-start.x,dir.x,r.w+pad) && clip(r.p.z-start.z,dir.z,r.d+pad);
}
}
const std::vector<Structure>& structures(Place site){
    static const auto all=[](){
        std::array<std::vector<Structure>,Places> maps;
        for(int i=0;i<Places;i++)maps[i]=build(Place(i));
        return maps;
    }();
    return all[site];
}
bool walkable(Place site,Ground p,float pad){
    if(!bounds(site,p,pad))return false;
    for(const auto& s:structures(site))if(s.contains(p,pad))return false;
    for(int j=0;j<fixtureCount;j++){
        auto obj=fixtures[site][j];
        if(obj.w && !fragile(site,j) && obj.contains(p,pad))return false;
    }
    return true;
}
Ground slide(Place site,Ground start,Ground end){
    auto delta=end-start;
    int steps=1+int(delta.length()/.16f);
    Ground step=delta*(1.f/steps);
    for(int i=0;i<steps;i++){
        if(walkable(site,{start.x+step.x,start.z}))start.x+=step.x;
        if(walkable(site,{start.x,start.z+step.z}))start.z+=step.z;
    }
    return start;
}
bool clearPath(Place site,Ground a,Ground b,float pad){
    for(const auto& s:structures(site))if(crosses(s,a,b-a,pad))return false;
    for(int j=0;j<fixtureCount;j++){
        auto r=fixtures[site][j];
        if(r.w && !fragile(site,j) && crosses(r,a,b-a,pad))return false;
    }
    return true;
}
// Permanent obstacles form a static grid. Pull the route straight up to the
// furthest visible cell so guards and escorts don't zigzag along tile edges.
Ground waypoint(Place site,Ground from,Ground to){
    if(clearPath(site,from,to))return to;
    static const auto grid=[](){
        std::array<std::array<bool,gridSize>,Places> cells{};
        for(int room=1;room<Places;room++)for(int i=0;i<gridSize;i++)
            cells[room][i]=walkable(Place(room),gridPoint(i),.34f);
        return cells;
    }();
    const auto& cells=grid[site];
    auto nearest=[&](Ground p){
        int best=-1;float dist=10;
        for(int x=-2;x<=2;x++)for(int z=-2;z<=2;z++){
            int id=(int(std::round(p.z))+68+z)*gridWidth+int(std::round(p.x))+20+x;
            if(id<0 || id>=gridSize || !cells[id])continue;
            Ground q=gridPoint(id);
            if((p-q).length()<dist && clearPath(site,p,q,.22f)){dist=(p-q).length();best=id;}
        }
        return best;
    };
    int a=nearest(from),b=nearest(to);
    if(a<0 || b<0)return to;
    std::array<int,gridSize> parent;parent.fill(-1);
    std::queue<int> queue;queue.push(a);parent[a]=a;
    while(!queue.empty() && parent[b]<0){
        int id=queue.front();queue.pop();
        for(int n:{id-1,id+1,id-gridWidth,id+gridWidth}){
            if(n>=0 && n<gridSize && cells[n] && parent[n]<0){parent[n]=id;queue.push(n);}
        }
    }
    if(parent[b]<0)return to;
    while(b!=a && !clearPath(site,from,gridPoint(b),.275f))b=parent[b];
    return gridPoint(b);
}

bool Field::nearbyJob()const{
    auto e=errand();
    return e && !endless && room==e->room && (player-e->point).length()<2.1f && clearPath(room,player,e->point,0);
}
Ground Field::routeTo(Place dest,Ground stop)const{
    if(room==dest)return waypoint(room,player,stop);
    if(room==Street)return entrance[dest];
    if(room==Canal)return canalGate[dest<=Shops?dest:Street];
    if(room>=Hospital && room<=Shops && dest!=Street)return waypoint(room,player,rearGate(room));
    return waypoint(room,player,door);
}
void Field::cycleJob(){
    for(int i=0;i<3;i++){
        tracked=(tracked+1)%3;
        if(errand()){say(errand()->task,3);return;}
    }
    say("All neighborhood calls closed");
}
bool Game::doErrand(){
    auto& f=field;
    if(!f.nearbyJob())return false;
    int id=f.tracked;auto stop=*f.errand();
    bool bonus=id==0 && f.errandsDone[id]==1 && f.coldTime>0;
    if(id==0)f.coldTime=f.errandsDone[id]==0?55.f:0;
    if(bonus)save.cash+=10;
    if(++f.errandsDone[id]==3){
        save.cash+=id==0?18:id==1?20:16;
        if(id==0)infect(-8);
        if(id==1){save.rescued++;awards|=Medic;}
        if(id==2){f.charge=100;if(f.duo)f.partner.charge=100;}
        f.cycleJob();cue(Safe);
    }else{
        cue(Phone);
        if(f.finished && !f.raid && f.enemies.empty() && f.errandsDone[id]==2){
            f.raid=true;
            spawn(f.player+Ground{-4,2},Kind::Runner);
            spawn(f.player+Ground{3,-4},Kind::Walker);
        }
    }
    f.say(bonus?"Cold delivery bonus +$10    /    Return to triage":stop.result,4);return true;
}
void Game::quarters(){
    if(screen!=Screen::Shop)return;
    auto& f=field;
    screen=Screen::Duty;deployed=true;f.room=Quarters;f.player={0,.53f};
    f.yaw=-.12f;f.pitch=-.13f;f.sleep=0;f.enemies.clear();f.embers.clear();
    f.dash=f.damage=f.finisher=0;
    f.say("Off duty    /    Check the radio or sleep",3);cue(Clank);
}
void Game::rest(float dt,const Input& in){
    auto& f=field;
    f.noteTime=std::max(0.f,f.noteTime-dt);
    if(f.sleep>0){f.sleep+=dt;return;}
    Input move=in;move.dash=false;move.sprint=false;
    moveAgent(f,dt,move);
    if(!in.pressed)return;
    if(f.atExit()){screen=Screen::Shop;deployed=false;f.room=Street;cue(Clank);}
    else if((f.player-Ground{-2.49f,-3.7f}).length()<2.55f){f.sleep=.01f;cue(Sweep);}
    else if((f.player-Ground{2.2f,-5}).length()<2.1f){
        if(!f.radioHeard){f.radioHeard=true;save.cash+=5;cue(Phone);}
        f.say(evidence[save.night-1],5);
    }
}
}
