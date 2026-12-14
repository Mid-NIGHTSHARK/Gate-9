#include "game.hpp"
namespace gate {
bool Game::train(int i){
    if(screen!=Screen::Shop || i<0 || i>=Skills || trained(i) || save.points<1)return false;
    if(i%2 && !trained(i-1))return false;
    save.points--;save.skills|=1<<i;cue(Chime);return true;
}
void Game::sandbox(uint32_t seed){
    Save s{seed,3};s.skills=(1<<Skills)-1;s.stock={4,4,4};
    begin(s);freeMode=true;strayAt=eventAt=-1;
    field.say("Open patrol   /   T for dispatch   F for waves");
}
void Game::survival(uint32_t seed,int medals){
    Save s{seed,3};s.skills=(1<<Skills)-1;begin(s,medals);
    deploy();assign(Call::Defense);
    field.endless=true;field.rounds=1;
    field.say("Endless    /    Supplies every third wave");
}
void Game::weather(float dt){
    weatherTime+=dt;stormTimer-=dt;
    rain=.52f+.46f*std::sin(weatherTime*.085f+float(save.seed%13)+save.night);
    lightning=std::max(0.f,lightning-dt);
    float before=echo;echo=std::max(0.f,echo-dt);
    if((before>1.8f && echo<=1.8f)||(before>1.1f && echo<=1.1f))cue(Footfall);
    if(stormTimer<=0 && rain>.53f){
        lightning=.48f;stormTimer=14+float((save.seed+int(weatherTime))%19);cue(Storm);
    }
}
string Game::outcome()const{
    if(save.infection>=65)return "OVERRUN";
    if(save.secrets==3 && save.infection<35 && save.clues==127)return "THE TRUTH";
    if(save.infection>=35)return "QUARANTINE";
    if(!save.errors)return "CLEAN RECORD";
    return "DAYBREAK";
}
string Game::outcomeStory()const{
    string name=outcome();
    if(name=="OVERRUN")return "You killed the root. Its copies already run the city.";
    if(name=="THE TRUTH")return "You broadcast both tapes. Ward 12 must answer for the copies.";
    if(name=="QUARANTINE")return "The root dies, but the last infected block stays sealed.";
    if(name=="CLEAN RECORD")return "Every file was right. The city opens its gates at dawn.";
    return "The last convoy crosses. For once, the radio is quiet.";
}
Place Field::portal()const{
    if(endless || (!finished && !interiorCase()))return room;
    if(room==Canal){
        for(int j=Street;j<=Shops;j++)if((player-canalGate[j]).length()<2.f)return Place(j);
        return room;
    }
    if(room!=Street){
        if(room<=Shops && (player-rearGate(room)).length()<1.85f)return Canal;
        if(atExit())return room==Archive?Metro:room==Vault?Shops:Street;
        if(room==Metro && (entrance[Archive]-player).length()<2)return Archive;
        if(room==Shops && (entrance[Vault]-player).length()<2)return Vault;
    }else if((player-entrance[Canal]).length()<2)return Canal;
    else for(int i=Hospital;i<=Shops;i++)if((player-entrance[i]).length()<2.3f)return Place(i);
    return room;
}
int Field::cache()const{
    for(int i=0;i<2;i++)if(!(looted[room]&(1<<i)) && (supply(i)-player).length()<2)return i;
    return -1;
}
Ground Field::objective()const{
    if(!onSite())return interiorCase()?routeTo(destination,door):door;
    if(stageDone())return door;
    return sites[stage];
}
string Field::action()const{
    if(!interiorCase())return "";
    if(!onSite())return std::string("Go to ")+placeName[destination];
    if(stageDone())return !enemies.empty()?"Clear the area":escort?"Escort to exit":"Exit to street";
    switch(mission){
        case Case::Missing:return stage==0?"Search the bag":"Find survivor";
        case Case::Grid:return "Restart relay "+std::to_string(stage+1)+"/3";
        case Case::Source:return stage==2?"Sever the root":"Sample culture";
        default:return "Reach survivor";
    }
}
string Field::interaction()const{
    if(portal()!=room)return std::string("[E]  ")+placeName[portal()];
    if(atObjective() && !stageDone())return "Hold [E]  "+action();
    if(nearbyJob())return std::string("[E]  ")+errand()->task;
    if(cache()>=0)return "[E]  Search supply case";
    return "";
}
void Game::planCase(){
    auto& f=field;
    f.mission=Case::Passes;f.destination=Street;f.stage=0;f.escort=false;
    f.subject=f.carrier;
    if(!freeMode && save.night==1)return;
    unsigned roll=save.seed/5+save.night*37u;
    for(int i=0;i<3;i++){
        if(!admitted[i] && line[i].clean()){f.subject=i;roll+=3;break;}
        if(admitted[i] && line[i].clean())f.subject=i;
    }
    if(freeMode){
        f.mission=Case(1+contracts%3);
        f.destination=Place(1+(contracts+save.seed)%4);
        ++contracts;
    }else if(save.night==7){f.mission=Case::Source;f.destination=Metro;}
    else{
        f.mission=Case(1+(roll+save.infection/20)%3);
        if(!admitted[f.subject] && line[f.subject].clean())f.mission=Case::Missing;
        if(admitted[f.carrier] && line[f.carrier].mimic())f.mission=Case::Passes;
        if(f.mission==Case::Passes)return;
        f.destination=Place(1+(save.seed+save.night+save.infection/30)%4);
    }
    const auto& stops=caseSites[f.destination];
    f.sites={stops[0],stops[1],stops[2]};
    if(f.mission==Case::Rescue)f.sites[0]=stops[3];
    f.say(string(caseTitle[int(f.mission)])+"    /    "+placeName[f.destination],3);
}
void Game::completeCase(){
    auto& f=field;
    if(f.escort){save.rescued++;awards|=Medic;f.escort=false;infect(-4);}
    f.finished=true;
    f.say("Evidence recovered    /    Return to Gate 09",3);
    cue(Safe);
}
void Game::travel(Place next){
    auto& f=field;
    Place old=f.room;
    if(next==old || next>=Quarters || old>=Quarters)return;
    if((next==Canal && old>Shops) || (old==Canal && next>Shops))return;
    if(f.raid){
        f.enemies.clear();f.raid=false;
        f.say("Lost them in the stairwell");
    }
    if(f.onSite()){
        if(f.stageDone() && f.enemies.empty() && (next==Street || next==Canal)){
            if(f.escort && (f.survivor-f.player).length()>2.9f){f.say("Wait here for your survivor",1);return;}
            completeCase();
        }
        f.waiting.swap(f.enemies);
    }
    f.embers.clear();f.zones.clear();
    f.room=next;
    if(f.onSite())f.waiting.swap(f.enemies);
    bool back=next<old;
    f.player=back?entrance[old]:Ground{0,.2f};
    if(back)f.player.x*=.65f;
    f.yaw=back?(next==Street?3.14159f:0):0;f.pitch=-.06f;
    if(next==Canal){
        f.player=canalGate[old];
        f.player.x*=.82f;
        if(old==Street)f.player.z=-.8f;
        f.yaw=old==Street?0:canalGate[old].x<0?1.5708f:-1.5708f;
    }else if(old==Canal){
        f.player=next==Street?Ground{0,-34}:rearGate(next)+Ground{0,2.65f};
        f.yaw=3.14159f;
    }
    regroup();
    f.scanning=-1;f.progress=f.shot=f.arc=f.dash=f.dome=f.nova=f.pulseVisual=f.doorBuffer=f.finisher=0;
    f.bursts.clear();f.doorGrace=.7f;f.still=0;cue(Clank);
    if(next==Archive || next==Vault){
        int bit=1<<(next-Archive);
        if(!(save.secrets&bit)){
            save.secrets|=bit;awards|=Explorer;cue(Phone);
            f.say(next==Archive?"TAPE 01    /    The ward grew the first copy.":"TAPE 02    /    Gate 9 supplied the names.",5);
        }
    }
}
bool Game::explore(float dt,const Input& in){
    auto& f=field;
    if(f.onSite() && f.escort){
        auto next=waypoint(f.room,f.survivor,f.player);
        Ground delta=next-f.survivor;
        if((f.player-f.survivor).length()>1.4f)
            f.survivor=slide(f.room,f.survivor,f.survivor+delta.unit()*std::min(delta.length(),dt*4.8f));
    }
    if(in.pressed && f.portal()!=f.room){travel(f.portal());return true;}
    if(in.track && !f.endless)f.cycleJob();
    if(in.pressed && !f.atObjective() && doErrand())return true;
    if(in.pressed && f.cache()>=0 && !f.atObjective()){
        int id=f.cache(),item=(save.seed+save.night+f.room*2+id)%Items;
        if(f.pack[item]>=5){f.say("Pack full    /    "+string(itemName[item]));return false;}
        f.looted[f.room]|=1<<id;
        f.pack[item]=std::min(5,f.pack[item]+(trained(Salvager)?2:1));
        f.say(string("Recovered    /    ")+itemName[item]);cue(Chime);
        if(freeMode && f.finished && f.room!=Street && !f.raid){
            f.raid=true;
            spawn({-6,f.player.z+7},Kind::Runner);
            spawn({5,f.player.z+10},f.room==Hospital?Kind::Brute:Kind::Walker);
            if(save.infection>=40 || f.room>=Archive)spawn({0,f.player.z+14},Kind::Siren);
            for(auto& e:f.enemies)e.stagger=1.4f;
            f.say("The case was wired. They're in the stairwell.",3);
            cue(Howl);
        }
    }
    if(!f.interiorCase())return false;
    if(!f.atObjective() || f.stageDone() || !in.interact){
        f.scanning=-1;f.progress=0;return false;
    }
    if(f.scanning<0){f.scanning=f.stage;cue(Sweep);}
    f.progress+=dt*(owns(Scanner)?1.6f:1);
    if(f.progress<1)return false;
    f.scanning=-1;f.progress=0;
    f.stage++;cue(Dispatch);
    auto& citizen=line[f.subject];
    if(f.mission==Case::Missing && f.stage==1){
        f.say("ID found    /    "+citizen.name+"   #"+citizen.code);
    }else if(f.mission==Case::Missing || f.mission==Case::Rescue){
        f.escort=true;f.survivor=f.sites[f.stage-1];
        f.say(citizen.name+(admitted[f.subject]?"    /    You came back for me.":"    /    Don't leave me outside again."),3);
    }else f.say(f.mission==Case::Grid?"Power restored    /    Relay "+std::to_string(f.stage):"Culture linked to the gate");
    // Intake funnels a heavy through the opening. Courtyard runners flank
    // the garden. Sirens cover the platform. The market has blind corners.
    const Kind waves[][4]={
        {Kind::Brute,Kind::Walker,Kind::Runner,Kind::Siren},
        {Kind::Runner,Kind::Runner,Kind::Siren,Kind::Walker},
        {Kind::Siren,Kind::Runner,Kind::Walker,Kind::Runner},
        {Kind::Runner,Kind::Brute,Kind::Walker,Kind::Runner}
    };
    int count=(f.stageDone()?3:1)+(save.infection>=45);
    for(int i=0;i<count;i++){
        Ground p={i%2?-7.f:7.f,f.player.z+6-6*i};
        if(f.room==Hospital && !i)p={f.player.z<-19?-3.f:3.4f,f.player.z+8};
        if(f.room==Flats && i==1)p.z+=5;
        if(f.room==Shops)p.x=i%2?-3.6f:4.f;
        spawn(p,waves[f.room-Hospital][i]);
        f.enemies.back().stagger=.65f;
    }
    if(f.mission==Case::Source && f.stageDone()){
        spawn({0,-20},Kind::Brute);
        auto& e=f.enemies.back();e.warden=e.source=true;e.hp=e.maxHp=26;
        f.say("THE ROOT    /    Cut the signal",3);
    }
    return false;
}
int Field::finisherTarget()const{
    for(int i=0;i<int(enemies.size());i++){
        auto& e=enemies[i];Ground d=e.pos-player;
        if(e.hp>0 && e.hp<=2 && clearPath(room,player,e.pos,0) && d.length()<3.3f && d.unit().dot(ahead())>.55f)return i;
    }
    return -1;
}
void Game::shatter(int i){
    auto& f=field;
    if(!f.fixture(i) || !fragile(f.room,i))return;
    f.broken[f.room]|=16<<i;
    auto obj=fixtures[f.room][i];
    for(int k=-1;k<=1;k++)
        f.bursts.push_back({obj.p+Ground{obj.w,obj.d}*(k*.65f),obj.height*.68f,0,true});
    cue(Shatter);
}
void Game::breakCrate(int i){
    auto& f=field;
    if(f.broken[f.room]&(1<<i))return;
    f.broken[f.room]|=1<<i;
    f.bursts.push_back({f.crate(i),.55f,0,true});cue(Shatter);
    f.charge=std::min(100,f.charge+15);
    f.say("Capacitor shattered    /    +15 arc",1.1f);
    for(int j=0;j<int(f.enemies.size());j++){
        auto& e=f.enemies[j];
        if(e.hp>0 && (e.pos-f.crate(i)).length()<4.2f && clearPath(f.room,e.pos,f.crate(i),0))strike(j,4,e.core());
    }
}
void Game::equipment(float dt,const Input& in){
    auto& f=field;
    for(float* x:{&f.dome,&f.focus,&f.nova})*x=std::max(0.f,*x-dt);
    if(in.focus && !f.focus){
        if(!trained(Lens))f.say("Train Overdrive between shifts");
        else if(f.charge<50)f.say("Overdrive needs 50 arc");
        else {f.charge-=50;f.focus=5;cue(Rush);}
    }
    if(in.item>=0 && in.item<Items){
        int i=in.item;
        if(!f.pack[i])f.say("Empty    /    Search blue cases");
        else if(i==Med && f.health==100)f.say("Health full");
        else if(i==Shield && f.dome)f.say("Dome already active");
        else{
            f.pack[i]--;
            if(i==Med){f.health=std::min(100,f.health+(trained(Surgeon)?100:42));cue(Safe);}
            if(i==Shield){f.dome=trained(Barrier)?8:5;f.domePos=f.player;cue(Sweep);}
            if(i==Nova){
                f.nova=.62f;f.novaPos=slide(f.room,f.player,f.player+f.ahead()*4.5f);cue(Thunder);
                for(int j=0;j<int(f.enemies.size());j++){
                    auto& e=f.enemies[j];
                    if(e.hp>0 && (e.pos-f.novaPos).length()<6 && clearPath(f.room,e.pos,f.novaPos,0)){
                        strike(j,6,e.core());e.stagger=1;e.windup=e.lunge=0;
                    }
                }
                for(int j=0;j<4;j++){
                    if((f.crate(j)-f.novaPos).length()<6)breakCrate(j);
                }
                for(int j=0;j<fixtureCount;j++){
                    if((fixtures[f.room][j].p-f.novaPos).length()<6)shatter(j);
                }
            }
        }
    }
    int id=f.finisherTarget();
    if(in.finish && id>=0 && !f.finisher){
        auto& e=f.enemies[id];
        f.finisher=.53f;f.finisherPos=e.pos;
        strike(id,e.hp,e.core());f.charge=std::min(100,f.charge+35);cue(Thunder);
    }
}
}
