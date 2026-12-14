#pragma once
#include "game.hpp"

// Drive the same movement, scanning, aim and firing inputs as the live game.
namespace gate {
inline Input pilot(const Field& f){
    Input i;
    Ground goal=door;
    float height=1.17f;
    if(!f.enemies.empty()){
        const Enemy* e=&f.enemies.front();
        for(const auto& other:f.enemies)
            if((other.pos-f.player).length()<(e->pos-f.player).length())e=&other;
        goal=e->pos;
        height=e->core();
        i.fire=true;
        if(f.enemies.size()>=4 && f.charge==100)i.chain=true;
        if(f.health<55 && f.pack[Med])i.item=Med;
        i.burst=(goal-f.player).length()<4;
    }else if(f.interiorCase()){
        goal=f.objective();
        if(f.portal()!=f.room && (f.onSite()?f.atExit():f.portal()==f.destination))i.pressed=true;
        i.interact=f.atObjective() && !f.stageDone();
        i.forward=i.interact || i.pressed?0:1;
    }else if(f.nearest()>=0){
        goal=f.sites[f.nearest()];
        i.interact=(goal-f.player).length()<2;
        i.forward=i.interact?0:1;
    }else if(f.finished && f.room!=Street){
        i.pressed=f.atExit();i.forward=i.pressed?0:1;
    }else if(f.finished){
        i.pressed=f.atDoor();i.forward=i.pressed?0:1;
    }
    if(i.forward)goal=waypoint(f.room,f.player,goal);
    if(i.fire){
        height+=elevation(f.room,goal)-elevation(f.room,f.player);
        if(!clearPath(f.room,f.player,goal)){i.forward=1;goal=waypoint(f.room,f.player,goal);}
    }
    Ground dir=goal-f.player;
    if(i.forward>0)for(int j=0;j<fixtureCount;j++)
        if(f.fixture(j) && fixtures[f.room][j].contains(f.player+dir.unit()*.52f,.25f))i.dash=true;
    if(i.forward>0)for(int j=0;j<4;j++)
        if(!(f.broken[f.room]&(1<<j)) && (f.player+dir.unit()*.48f-f.crate(j)).length()<.9f)i.dash=true;
    i.lookX=std::atan2(dir.x,-dir.z)-f.yaw;
    i.lookY=std::atan2(height-f.eye(),dir.length())-f.pitch;
    return i;
}
inline bool respond(Game& g){
    if(!g.deploy())return false;
    for(int i=0;i<3300 && g.deployed && g.screen==Screen::Duty;i++){
        g.patrol(.033f,pilot(g.field));g.sounds.clear();
    }
    return !g.deployed && g.screen==Screen::Duty;
}
}
