#ifdef NDEBUG
#undef NDEBUG  // The rules tests use assertions even in a Release build.
#endif
#include "game.hpp"
#include "patrol.hpp"
#include <cassert>
#include <iostream>
using namespace gate;
void until(Game& g, Phase p){
    for(int i=0;i<1000 && (g.phase!=p || g.blackout>0) && g.screen==Screen::Duty;i++){
        if(g.call()!=Call::Patrol && !respond(g)){
            const auto& f=g.field;
            std::cerr<<"Stalled seed "<<g.save.seed<<" night "<<g.save.night<<" job "<<int(f.job)
                     <<" mission "<<int(f.mission)<<" room "<<f.room<<" stage "<<f.stage<<" HP "<<f.health
                     <<" position "<<f.player.x<<","<<f.player.z<<" remaining "<<f.enemies.size()<<"\n";
            assert(false);
        }
        g.tick(.02f);
    }
    assert(g.phase==p);
}
void advance(Game& g,float seconds){for(int i=0;i<int(seconds*100);i++)g.tick(.01f);}
bool valid(const Visitor& v){
    if(v.dispute())return v.answer(true)==v.punches;
    return v.claim==v.route && v.spoken==v.code && v.fault!=Fault::Cargo && v.fault!=Fault::Ink && v.temp>=360 && v.temp<=380 && v.bpm>0;
}
void combat(){
    Game g;g.begin({42,3});
    auto& f=g.field;
    until(g,Phase::Inspect);
    assert(f.charge==50);
    g.use(g.person().clean()?Admit:Refuse);
    assert(f.charge==100);
    until(g,Phase::Walk);
    assert(g.deploy());
    Input arc;arc.chain=true;
    g.patrol(.01f,arc);
    assert(f.charge==100 && !f.arc); // Empty street doesn't spend charge.
    for(int j=0;j<6;j++)g.spawn({j*1.5f,-6},Kind::Walker);
    g.patrol(.01f,arc);
    assert(f.charge==0 && f.links.size()==5 && f.kills==2 && f.enemies.size()==4);
    assert(f.enemies.front().hp==1 && f.enemies.back().hp==3);
    f.enemies.clear();
    g.spawn({0,-5},Kind::Walker);
    g.patrol(.015f,pilot(f));
    assert(f.enemies.front().hp==1 && f.critical && f.charge==20);
    // Compare a dash at different display frame rates.
    for(float dt:{.01f,.033f,.075f}){
        Game trial;trial.begin({1});trial.deploy();
        Input dodge;dodge.side=1;dodge.dash=true;
        trial.patrol(dt,dodge);
        for(int i=0;i<30 && trial.field.dash;i++)trial.patrol(dt,{});
        assert(std::abs(trial.field.player.x-4.2f)<.001f);
        trial.patrol(dt,dodge);assert(!trial.field.dash);
    }
    for(Kind type:{Kind::Runner,Kind::Siren,Kind::Brute}){
        Game trial;trial.begin({1});trial.deploy();
        trial.spawn({0,type==Kind::Siren?-10.f:-1.f},type);
        trial.field.enemies.front().attack=0;
        trial.patrol(.01f,{});
        assert(trial.field.enemies.front().windup>0 && trial.field.health==100);
        Game stationary=trial;
        Input dodge;dodge.side=1;dodge.dash=true;
        trial.patrol(.01f,dodge);
        for(int j=0;j<160;j++){
            stationary.patrol(.01f,{});
            trial.patrol(.01f,{});
        }
        assert(stationary.field.health<100 && trial.field.health==100);
    }
    f.enemies.clear();f.wave=2;f.delay=0;
    g.nextWave();
    assert(f.enemies.back().warden && f.enemies.size()==8);
    g.strike(7,10,2);
    g.patrol(.01f,{});
    assert(f.enemies[7].enraged && f.enemies.size()==10);
    Input enter;enter.pressed=true;g.patrol(.01f,enter);
    assert(!g.deployed && g.deploy());
    for(int i=0;i<100;i++)g.patrol(.01f,{});
    assert(f.enemies.size()==10 && f.enemies[7].hp==10 && f.charge==20);
}
void cityRules(){
    Game g;g.begin({19});
    g.line[0].fault=Fault::Clear;
    int known=g.person().style;
    g.decide(true);assert(g.save.infection==23);
    auto save=g.save;save.night=2;
    g.begin(save);
    bool copied=false;
    for(const auto& person:g.line)if(person.copy && person.style==known)copied=true;
    assert(copied);
    g.line[0].fault=Fault::Clear;g.decide(false);
    assert(g.save.infection==29);
    g.screen=Screen::Shop;g.save.points=2;
    assert(!g.train(Prism) && g.train(Lens) && g.train(Prism) && !g.train(Prism));
    g.begin(g.save,Accurate|Medic|Slayer);
    assert(g.field.charge==70 && g.field.pack[Med]==2 && g.field.pack[Shield]==2);
    g.deploy();
    auto& f=g.field;
    Input key;key.pressed=true;
    Input focus;focus.focus=true;g.patrol(.01f,focus);
    assert(f.focus>4.9f && f.charge==20);
    Input item;item.item=Shield;g.patrol(.01f,item);
    assert(f.dome && f.pack[Shield]==1);
    g.spawn({0,.5f},Kind::Walker);f.enemies[0].attack=0;g.patrol(.02f,{});
    assert(f.health==100);
    item.item=Nova;g.patrol(.01f,item);
    assert(f.enemies.empty() && f.pack[Nova]==0);
    f.health=14;item.item=Med;g.patrol(.01f,item);
    assert(f.health==56 && f.pack[Med]==1);
    g.spawn({0,0},Kind::Runner);
    int beforeFinish=f.charge;Input finish;finish.finish=true;g.patrol(.016f,finish);
    assert(f.enemies.empty() && f.finisher && f.charge==beforeFinish+35);
    f.player=f.supply(0);g.patrol(.01f,key);
    auto after=f.pack;assert(f.looted[Street]==1);
    g.patrol(.01f,key);assert(f.pack==after);
    f.player=crates[1]+Ground{0,.7f};g.patrol(.01f,{});
    assert(!(f.broken[Street]&2));
    Input smash;smash.dash=true;g.patrol(.01f,smash);
    assert(f.broken[Street]&2);
    for(int side=0;side<=1;side++){
        Place place=side?Shops:Metro,secret=side?Vault:Archive;
        f.player=entrance[place];g.patrol(.01f,key);
        assert(f.room==place);
        f.player=entrance[secret];g.patrol(.01f,key);
        assert(f.room==secret);
        f.player={0,2};g.patrol(.01f,key);assert(f.room==place);
        f.player={0,2};g.patrol(.01f,key);assert(f.room==Street);
    }
    assert(g.save.secrets==3 && (g.awards&Explorer));
    g.save.clues=127;g.save.infection=12;assert(g.outcome()=="THE TRUTH");
    g.save.infection=52;assert(g.outcome()=="QUARANTINE");
    g.save.infection=81;assert(g.outcome()=="OVERRUN");
    g.begin({12,4});g.defended=true;g.index=3;
    for(int i=0;i<3;i++)g.line[i].fault=Fault::Clear;
    g.deploy();assert(f.mission==Case::Missing);
    auto site=f.destination;
    f.player=entrance[site];g.patrol(.01f,key);
    assert(f.onSite());
    f.player=f.objective();
    Input scan;scan.interact=true;
    for(int i=0;i<55;i++)g.patrol(.02f,scan);
    assert(f.stage==1 && !f.enemies.empty());
    f.player={0,2};g.patrol(.01f,key);assert(f.room==Street && f.enemies.empty() && !f.waiting.empty());
    f.player={0,2};g.patrol(.01f,key);assert(!g.deployed && !g.traced && !f.waiting.empty());
    assert(respond(g) && g.traced && g.save.rescued==1 && f.waiting.empty());
    g.survival(35,0);
    for(int i=0;i<5000 && f.wavesCleared<8 && g.screen==Screen::Duty;i++){
        g.patrol(.033f,pilot(f));g.sounds.clear();
    }
    assert(f.wavesCleared==8 && f.endless && !f.finished && g.deployed && (g.awards&Veteran));
}
void lastBus(){
    bool saw[2]={};
    for(unsigned seed=1;seed<=40;seed++){
        Game g;g.begin({seed});until(g,Phase::Inspect);
        auto& v=g.person();assert(g.splitFeed());
        bool front=v.punches==v.answer(true);
        saw[front]=true;
        assert(front!=bool(v.punches==v.answer(false)));
        Game wrong=g;
        wrong.decide(!front);assert(wrong.sentCopy && wrong.mistakes==1);
        wrong.assign(Call::Defense);assert(wrong.field.transit==Transit::Decoy);
        wrong.nextWave();assert(wrong.field.transit==Transit::Lost && wrong.field.enemies.back().kind==Kind::Brute);
        g.decide(front);g.tick(3.5f);assert(g.deploy());
        auto& f=g.field;
        assert(f.guarding());f.wave=1;
        Input wait;wait.again=true;
        g.patrol(.03f,wait);auto start=f.passenger;
        for(int i=0;i<10;i++)g.patrol(.03f,{});
        assert((start-f.passenger).length()==0);
        g.patrol(.03f,wait);f.passenger.z=-16;g.patrol(.03f,{});
        assert(f.duplicateSeen && f.enemies.size()==1 && f.enemies[0].shadow);
        f.enemies[0].stagger=0;
        auto controls=pilot(f);controls.fire=controls.chain=controls.burst=false;
        g.patrol(.03f,controls);assert(f.enemies.front().frozen);
        Input turn;turn.lookX=3.14f;g.patrol(.03f,turn);assert(!f.enemies.front().frozen);
        f.enemies.front().pos=f.passenger;
        f.domePos=f.passenger;f.dome=1;g.crossingTick(.1f,{});
        assert(f.nerve==100);
        f.dome=0;g.crossingTick(.1f,{});assert(f.nerve<100);
        auto lost=g;lost.field.nerve=1;lost.crossingTick(.1f,{});
        assert(lost.field.transit==Transit::Lost && lost.save.infection>g.save.infection);
        f.enemies.clear();f.passenger=busStop;g.crossingTick(.1f,{});g.crossingTick(.1f,{});
        assert(f.transit==Transit::Safe && g.save.rescued==1 && f.pack[Shield]==2);
    }
    assert(saw[0] && saw[1]);
}
void localPatrol(){
    Game g;g.sandbox(55);auto& f=g.field;
    for(int n=0;n<16;n++){
        g.tick(4);assert(g.active());
        g.tick(85);assert(g.active() && !g.mistakes);
        g.decide(g.person().clean());g.tick(4);
        assert(!g.hasWork());
    }
    assert(g.right==16 && g.index==2);
    g.setDuo(true);assert(g.deploy() && f.duo);
    Input move;move.side=1;move.lookX=.2f;
    auto start=f.partner.player;
    g.patrol(.05f,{},move);
    assert(f.player.x==0 && f.yaw==0 && f.partner.player.x>start.x && f.partner.yaw>.1f);
    f.partner.player=f.player;f.partner.yaw=0;
    g.spawn({0,-3},Kind::Brute);
    g.spawn({4,-3},Kind::Walker);
    f.enemies[0].windup=.2f;
    Input freeze;freeze.fire=true;freeze.cycle=1;
    g.patrol(.03f,{},freeze);freeze.cycle=0;
    for(int k=0;k<6;k++)g.patrol(.03f,{},freeze);
    assert(f.partner.cells==13 && f.cells==16 && f.partner.hit && !f.hit);
    assert(f.enemies[0].chill>2 && !f.enemies[0].windup);
    Input blast;blast.cycle=-1;blast.fire=true;
    g.patrol(.03f,blast);blast.cycle=0;
    for(int k=0;k<6;k++)g.patrol(.03f,blast);
    assert(f.embers.size()==1 && f.kills==0);
    for(int k=0;k<10;k++)g.patrol(.03f,{});
    assert(f.cells==12 && f.kills==2 && f.enemies.empty() && f.charge>=85);
    // Aggro, incapacitation, proximity rescue, then a simultaneous wipe.
    f.partner.player={7,-10};f.partner.health=1;
    g.spawn({7,-11},Kind::Walker);f.enemies[0].attack=0;
    g.patrol(.02f,{});
    assert(!f.partner.health && f.health==100 && g.screen==Screen::Duty);
    g.setDuo(false);assert(f.duo);
    Input key;key.pressed=true;g.patrol(.02f,key);assert(g.deployed);
    f.enemies.clear();f.player=f.partner.player;
    for(int k=0;k<55;k++)g.patrol(.033f,{});
    assert(f.partner.health==55);
    f.partner.damage=f.damage=0;f.health=f.partner.health=1;
    g.spawn({7,-12},Kind::Brute);f.enemies[0].aim=f.player;f.enemies[0].windup=.01f;
    g.patrol(.03f,{});assert(g.screen==Screen::Fallen);
    g.sandbox(27);g.setDuo(true);assert(g.deploy());
    for(int n=0;n<6;n++){
        Input dispatch;dispatch.contract=true;g.patrol(.02f,dispatch);
        assert(f.interiorCase() && f.mission==Case(1+n%3));
        for(int step=0;step<3200 && g.deployed;step++){
            Input partner;partner.fire=true;
            g.patrol(.033f,pilot(f),partner);
            g.sounds.clear();
        }
        assert(!g.deployed && g.screen==Screen::Duty && f.finished && f.room==Street);
        assert(g.deploy());
    }
    assert(g.contracts==6 && g.save.rescued==4);
    g.travel(Flats);f.pack={1,1,1};f.player=f.supply(0);g.patrol(.03f,key);
    assert(f.raid && f.enemies.size()>=2);
    f.player={0,2};g.patrol(.03f,key);assert(!f.raid && f.enemies.empty() && f.room==Street);
    g.travel(Shops);f.player=f.supply(1);g.patrol(.03f,key);
    assert(f.raid);f.enemies.clear();f.charge=0;g.patrol(.03f,{});
    assert(!f.raid && f.charge==100);
}
void fieldLayouts(){
    for(int i=Hospital;i<=Canal;i++){
        auto check=[&](Ground point){
            for(auto unit:fixtures[i])assert(!unit.w || !unit.contains(point,.64f));
        };
        for(int j=0;j<6;j++){
            check(pickups[i][j]);
            for(int k=0;k<j;k++)assert((pickups[i][j]-pickups[i][k]).length()>1.5f);
        }
        if(i<=Shops)for(auto point:caseSites[i]){
            check(point);
            for(auto p:pickups[i])assert((point-p).length()>2.f);
        }
    }
}
void devicesAndWaves(){
    Game g;g.begin({7,2});g.deploy();
    auto& f=g.field;
    Input fire;fire.fire=true;
    f.device=Emitter::Frost;
    for(Ground p:{Ground{-1,-2},Ground{1,-2},Ground{0,-9},Ground{0,3.2f}})g.spawn(p,Kind::Walker);
    g.fireDevice(f,fire);
    assert(f.cells==13 && f.enemies[0].chill && f.enemies[1].chill);
    assert(!f.enemies[2].chill && !f.enemies[3].chill);
    f.enemies.clear();g.travel(Hospital);f.player={0,-6};g.spawn({0,-11},Kind::Brute);
    g.fireDevice(f,fire);
    assert(!f.enemies[0].chill && f.enemies[0].hp==10);
    f.device=Emitter::Flare;f.shot=0;
    g.fireDevice(f,fire);assert(f.embers.size()==1 && f.fixture(4));
    g.updateEmbers(.23f);
    assert(f.embers.empty() && !f.fixture(4) && f.enemies[0].hp<10);
    f.shot=0;g.fireDevice(f,fire);
    int hp=f.enemies[0].hp;
    g.updateEmbers(.05f);
    assert(f.enemies[0].hp==hp && !f.embers.empty());
    Game sidestep=g;
    sidestep.field.enemies[0].pos.x=6;
    sidestep.updateEmbers(1);
    g.updateEmbers(1);
    assert(f.enemies[0].hp==hp-4 && sidestep.field.enemies[0].hp==hp);

    g.begin({7,2});g.deploy();g.assign(Call::Defense);
    f.wave=1;g.nextWave();assert(f.nestDue);
    f.enemies.clear();g.patrol(.01f,{});
    assert(!f.nestDue && f.enemies.size()==1 && f.enemies[0].hatch>3.5f);
    Game early=g;early.strike(0,6,1);
    early.patrol(.01f,{});
    assert(early.field.finished && early.field.enemies.empty());
    f.enemies[0].chill=.5f;
    for(int i=0;i<370;i++)g.patrol(.01f,{});
    assert(f.enemies[0].hatch>0 && f.enemies.size()==1 && !f.zones.empty());
    for(int i=0;i<50;i++)g.patrol(.01f,{});
    assert(f.enemies.size()==2 && f.enemies[0].kind==Kind::Runner && f.enemies[1].kind==Kind::Siren);
    Game still=g;
    Input dodge;dodge.side=1;dodge.dash=true;
    g.patrol(.01f,dodge);
    for(int i=0;i<90;i++){g.patrol(.01f,{});still.patrol(.01f,{});}
    assert(f.health==100 && still.field.health==77);
    // A stationary guard attracts a pulse, their moving partner does not.
    g.begin({7,2});g.deploy();g.setDuo(true);
    g.spawn({0,-30},Kind::Walker);
    Input walk;walk.forward=1;
    for(int i=0;i<365;i++)g.patrol(.01f,{},walk);
    assert(f.zones.size()==1 && (f.zones[0].center-f.player).length()<.01f);
}
void neighborhood(){
    Input use;use.pressed=true;
    for(auto place:{Hospital,Flats}){
        Game g;g.sandbox(35);g.deploy();g.travel(place);
        Field& f=g.field;
        auto walk=[&](Ground to){
            int steps=0;
            while((f.player-to).length()>.48f && steps++<1200){
                Ground dir=waypoint(place,f.player,to)-f.player;
                Input in;in.forward=1;
                in.lookX=std::atan2(dir.x,-dir.z)-f.yaw;
                for(int j=0;j<fixtureCount;j++)if(f.fixture(j) && fragile(place,j) &&
                    fixtures[place][j].contains(f.player+dir.unit()*.61f,.26f))in.dash=true;
                g.patrol(.033f,in);
                g.sounds.clear();
                assert(walkable(place,f.player,.21f));
            }
            if((f.player-to).length()>.49f)
                std::cerr<<"Route stalled in "<<place<<" at "<<f.player.x<<","<<f.player.z<<" heading to "<<to.x<<","<<to.z<<"\n";
            assert((f.player-to).length()<=.49f);
        };
        for(int i=0;i<6;i++){
            auto w=wings(place,i);
            walk({w.side*(i<2?15.f:6.f),w.z});
            assert(elevation(place,f.player)==(i<2?0.f:4.f));
            if(place==Flats)walk({w.side*(i<2?18.f:11.f),w.z-1});
        }
        walk({0,-42});assert(elevation(place,f.player)>1.7f && elevation(place,f.player)<2.3f);
        walk({0,2});assert(f.atExit());
        for(int j=0;j<fixtureCount;j++)if(!fragile(place,j) && fixtures[place][j].w){
            g.shatter(j);assert(f.fixture(j));
        }
        g.begin({51,2});g.deploy();g.assign(Call::Trace);
        f.destination=place;f.mission=Case::Rescue;f.sites[0]=caseSites[place][3];
        for(int k=0;k<4800 && g.deployed;k++){g.patrol(.033f,pilot(f));g.sounds.clear();}
        assert(!g.deployed && g.save.rescued==1 && f.room==Street);
    }
    Game g;g.sandbox(17);g.deploy();auto& f=g.field;
    f.player=entrance[Canal];g.patrol(.03f,use);
    for(int i=Hospital;i<=Shops;i++){
        assert(f.room==Canal);
        f.player=canalGate[i];g.patrol(.02f,use);assert(f.room==i && walkable(f.room,f.player));
        f.player=rearGate(f.room);g.patrol(.02f,use);
    }
    Ground here=f.player;
    g.travel(Canal);g.travel(Vault);
    assert(f.room==Canal && (f.player-here).length()==0);
    int before=g.save.cash;
    for(int i=0;i<3;i++)for(int j=0;j<3;j++){
        auto stop=errands[i][j];
        assert(walkable(stop.room,stop.point));
        g.travel(stop.room);f.player=stop.point;
        assert(f.nearbyJob());g.patrol(.01f,use);
        assert(f.errandsDone[i]==j+1);
    }
    assert(!f.coldTime);
    assert(!f.errand() && g.save.cash==before+64 && g.save.rescued==1);
    g.begin({21,2});g.screen=Screen::Shop;g.quarters();
    assert(f.offDuty() && f.sleep==0);
    f.player={2,-4};g.patrol(.01f,use);g.patrol(.01f,use);
    assert(g.save.cash==25 && f.radioHeard);
    f.player={0,2};g.patrol(.01f,use);assert(g.screen==Screen::Shop);
    g.quarters();f.player={-1,-3};g.patrol(.01f,use);g.patrol(1.7f,{});
    assert(f.sleep>1.65f);
    for(auto fault:{Fault::Clear,Fault::Cargo,Fault::Cold}){
        g.begin({22,2});g.line[0].fault=fault;g.decide(true);g.tick(.6f);
        auto cash=g.save.cash;
        assert(g.recall()==(fault==Fault::Cold));
        assert(!g.recall() && g.save.cash==cash && g.incident==Incident::Quiet);
        assert(g.admitted[0]==(fault!=Fault::Cold));
    }
}
int main(){
    neighborhood();
    fieldLayouts();devicesAndWaves();
    localPatrol();
    lastBus();combat();cityRules();
    for(unsigned seed=0;seed<100;seed++){
        Game g;g.begin({seed});
        for(int n=1;n<=nights;n++){
            assert(g.save.night==n && int(g.line.size())==std::min(7,4+n));
            for(auto& v:g.line){
                if(g.phase==Phase::Leave)until(g,Phase::Walk);
                if(g.incident==Incident::Tail){
                    advance(g,3.1f);assert(g.danger());g.use(Lever);
                    advance(g,2.65f);g.use(Lever);advance(g,.5f);
                }
                until(g,Phase::Inspect);
                assert(v.name==g.person().name && valid(v)==v.clean());
                for(int t=0;t<=Heat;t++)g.use(t);
                advance(g,2);
                for(int t=0;t<=Heat;t++)assert(g.ready(t));
                assert(g.use(valid(v)?Admit:Refuse));
                assert(!g.use(Refuse));
            }
            advance(g,4);
            assert(!g.mistakes && g.right==std::min(7,n+4) && g.defended && g.traced && g.field.kills>10);
            if(n==nights){assert(g.screen==Screen::Won && g.save.clues==127);break;}
            assert(g.screen==Screen::Shop && g.buy(n%GearCount) && !g.buy(n%GearCount));
            auto s=g.save;s.night++;g.begin(s);
        }
    }
    for(int scenario=0;scenario<4;scenario++){
        Game g;g.begin({42,1,100,scenario==2?4:scenario==3?9:0});
        g.defended=g.traced=true;g.index=4;g.line.back().fault=Fault::Pulse;
        until(g,Phase::Inspect);g.use(Admit);
        assert(g.warning()==(scenario==3));
        advance(g,7);assert(g.danger());
        assert(!g.use(Admit));
        if(scenario==1){g.use(Lever);advance(g,1);g.use(Lever);advance(g,.4f);assert(g.danger());g.use(Lever);}
        if(scenario==3){advance(g,5);assert(g.danger());g.use(Lever);}
        advance(g,10);assert(g.spent==(scenario==2));
        assert(g.screen==(scenario==0?Screen::Eaten:Screen::Shop));
    }
    Game deny;deny.begin({7});
    for(int i=0;i<5;i++){until(deny,Phase::Inspect);deny.use(Refuse);}
    advance(deny,4);assert(deny.screen==Screen::Fired);
    Game g;g.begin({7});g.line.front().fault=Fault::Clear;
    until(g,Phase::Inspect);assert(g.use(Refuse) && g.save.cash==-4);
    for(int i=1;i<5;i++){until(g,Phase::Inspect);advance(g,56);}
    advance(g,4);assert(g.screen==Screen::Fired && g.mistakes==5);
    Game outside;outside.begin({29});until(outside,Phase::Inspect);
    float left=outside.left;assert(outside.deploy());
    assert(!outside.use(Admit));outside.tick(4);assert(left==outside.left);
    Input more;more.again=true;outside.patrol(.1f,more);
    for(int i=0;i<550;i++)outside.patrol(.05f,{});
    assert(outside.screen==Screen::Fallen);
    outside.begin({29});outside.index=1;assert(respond(outside));
    assert(outside.defended && outside.field.kills>0 && outside.save.cash==28);
    assert(outside.deploy() && outside.field.finished);
    outside.patrol(.1f,more);
    assert(!outside.field.finished && outside.field.practice);
    outside.extract();assert(!outside.deployed);assert(outside.deploy());
    for(int i=0;i<1800 && outside.deployed;i++)outside.patrol(.033f,pilot(outside.field));
    assert(!outside.deployed && outside.save.cash==28);
    // The same door works before the first file, during waves and in the middle
    // of a trace. Visits cannot refresh supplies, remove enemies or duplicate pay.
    Game gate;gate.begin({83});
    Input doorKey;doorKey.pressed=true;doorKey.interact=true;
    assert(gate.deploy() && gate.field.finished);
    gate.patrol(.016f,doorKey);assert(!gate.deployed && gate.save.cash==20);
    assert(gate.deploy());gate.field.player={0,.15f};
    gate.patrol(.02f,doorKey);assert(gate.deployed);
    Input back;back.forward=-1;
    for(int k=0;k<10;k++)gate.patrol(.02f,back);
    assert(!gate.deployed);
    until(gate,Phase::Inspect);gate.line[0].fault=Fault::Cargo;
    gate.use(Admit);advance(gate,3.3f);
    assert(gate.call()==Call::Defense && gate.deploy());
    gate.patrol(2.1f,{});assert(gate.field.enemies.size()==5);
    gate.field.health=47;gate.field.cells=6;gate.field.medkit=false;
    gate.field.player={2.f,3.1f};gate.patrol(.016f,doorKey);
    assert(!gate.deployed && gate.field.interrupted && !gate.defended);
    advance(gate,3.5f);assert(gate.phase==Phase::Inspect);
    assert(gate.field.health==47 && gate.field.enemies.size()==5);
    assert(!gate.field.medkit && gate.field.cells==6);
    gate.use(Pass);float timer=gate.left;
    assert(respond(gate) && gate.defended && gate.left==timer && gate.showPass);
    assert(gate.save.cash==-2);
    gate.index=3;gate.line[2].fault=Fault::Cold;gate.admitted[2]=true;
    gate.line[3].fault=Fault::Ink;gate.dispatch();
    assert(gate.call()==Call::Trace && gate.deploy() && gate.field.carrier==2);
    gate.field.player=gate.field.sites[0]+Ground{0,1};
    Input scan;scan.interact=true;
    for(int i=0;i<70;i++)gate.patrol(.016f,scan);
    assert(gate.field.scanned==1);
    gate.patrol(.016f,doorKey);assert(gate.deployed);
    gate.field.player={-1.5f,3};gate.patrol(.016f,doorKey);
    assert(!gate.deployed && gate.field.scanned==1 && !gate.traced);
    assert(respond(gate) && gate.traced && gate.watchIndex==3);
    int paid=gate.save.cash;assert(paid==6 && gate.deploy());
    gate.patrol(.01f,doorKey);assert(!gate.deployed && gate.save.cash==paid);
    // Deferring both calls allows desk work but cannot silently end the shift.
    Game late;late.begin({4});late.index=4;late.phase=Phase::Clear;
    late.tick(1);assert(late.screen==Screen::Duty && respond(late));
    assert(late.call()==Call::Trace && respond(late));
    late.tick(.1f);assert(late.screen==Screen::Shop);
    std::cout<<"100 full campaigns, 1400 field missions, dodge, chain, boss, timeout, insolvency, breach and equipment checks passed.\n";
}
