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
        i.burst=(goal-f.player).length()<4;
    }else if(f.nearest()>=0){
        goal=f.sites[f.nearest()];
        i.interact=(goal-f.player).length()<2;
        i.forward=i.interact?0:1;
    }else if(f.finished){
        i.pressed=f.atDoor();i.forward=i.pressed?0:1;
    }
    Ground dir=goal-f.player;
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
