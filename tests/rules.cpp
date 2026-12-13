#ifdef NDEBUG
#undef NDEBUG  // The rules tests use assertions even in a Release build.
#endif
#include "game.hpp"
#include <cassert>
#include <iostream>
using namespace gate;
void until(Game& g, Phase p){
    for(int i=0;i<1000 && g.phase!=p && g.screen==Screen::Duty;i++)g.tick(.02f);
    assert(g.phase==p);
}
void advance(Game& g,float seconds){for(int i=0;i<int(seconds*100);i++)g.tick(.01f);}
bool valid(const Visitor& v){
    return v.claim==v.route && v.spoken==v.code && v.fault!=Fault::Cargo && v.fault!=Fault::Ink && v.temp>=360 && v.temp<=380 && v.bpm>0;
}
int main(){
    for(unsigned seed=0;seed<100;seed++){
        Game g;g.begin({seed});
        for(int n=1;n<=3;n++){
            assert(g.save.night==n && int(g.line.size())==4+n);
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
            assert(!g.mistakes && g.right==n+4);
            if(n==3){assert(g.screen==Screen::Won);break;}
            assert(g.screen==Screen::Shop && g.buy(n) && !g.buy(n));
            auto s=g.save;s.night++;g.begin(s);
        }
    }
    for(int scenario=0;scenario<4;scenario++){
        Game g;g.begin({42,1,100,scenario==2?4:scenario==3?9:0});
        g.index=4;g.line.back().fault=Fault::Pulse;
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
    advance(g,300);assert(g.screen==Screen::Fired && g.mistakes==5);
    std::cout<<"100 full campaigns, timeout, insolvency, breach and equipment checks passed.\n";
}
