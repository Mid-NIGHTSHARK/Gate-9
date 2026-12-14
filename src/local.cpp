#include "app.hpp"

namespace gate {
void App::join(){
    if(g.screen==Screen::Title){twoPlayers=!twoPlayers;return;}
    g.setDuo(!twoPlayers);
    if(twoPlayers==g.field.duo)return;
    twoPlayers=g.field.duo;
    string text=twoPlayers?"Two on duty    /    Split screen outside":"Solo duty";
    if(g.deployed)g.field.say(text);else g.message(text);
}
void App::freePlay(){
    g.sandbox(uint32_t(GetRandomValue(1,2147483646)));
    g.setDuo(twoPlayers);
    paused=manual=notebook=doorClick=briefing=false;
    walking=true;cabin={0,3.2f};yaw=zoom=pace=tween=0;pitch=-.1f;
    cam={};crossing=rise=0;
}
void App::chapter(){
    // One thread across all seven dispatches, read over the booth radio.
    static const char* names[]={"THE LAST BUS","A SECOND PULSE","WARD TWELVE","PAPER TRAIL","THE CHOIR","NO ADMITTANCE","UNDER THE LINE"};
    static const char* calls[]={
        "My sister took the last bus home. Ten minutes later she called me from your gate.",
        "The clinic has two patients with her fingerprints. One knows what we buried in the yard.",
        "I found her admission slip. They moved her below Ward 12 before the lockdown.",
        "The tram driver kept every ticket. Half the passengers have the same signature.",
        "I unplugged the switchboard. The voices kept answering through the walls.",
        "Every stamp sends a name downstairs. Mine just came back on a fresh permit.",
        "I'm under the platform. Cut the growth off the rails. Even if it sounds like me."
    };
    int n=g.save.night-1;
    screenTitle("NORTH TRANSIT    /    "+num(23+n)+" MAR 2020    /    NIGHT "+two(n+1),names[n]);
    mono("23:47   /   DISPATCHER LENA KERR",282,313,23,sea);
    bold(calls[n],282,376,25,paper);
    bold(n==0?"Check the ticket and question both callers. Only one can board.":"Check every file. Secure the crossing and follow the city call.",282,478,26,amber);
    mono("E  Street     B  Stand up     H  Manual     F2  Local co-op",282,590,22,muted);
    if(button({282,717,353,66},"Begin watch    [Enter]",true)||IsKeyPressed(KEY_ENTER)){
        store(chapterStart);briefing=false;entry=0;g.cue(Dispatch);
    }
}
Camera App::arrival(Camera to)const{
    if(crossing<=0 || g.screen!=Screen::Duty)return to;
    float u=1-crossing/doorTime;
    float step=ease((u-.28f)/.72f);
    V forward=Vector3Normalize(to.target-to.position);
    float walk=g.deployed?(g.field.room==Street?1.32f:2.48f):2.41f;
    // Keep the camera in the actual destination while it clears the sill.
    V offset=Vector3Normalize(v(forward.x,0,forward.z))*(-walk*(1-step));
    offset.y=.039f*sinf(step*4*PI)+.055f*(1-step);
    to.position+=offset;to.target+=offset;
    to.target.y-=.081f*sinf(PI*u);
    to.fovy+=4*sinf(PI*step);
    return to;
}
Camera App::fieldCamera(const Agent& a)const{
    V eye{a.player.x,elevation(g.field.room,a.player)+(a.health?a.eye():.53f),a.player.z};
    V dir{a.ahead().x*cosf(a.pitch),sinf(a.pitch),a.ahead().z*cosf(a.pitch)};
    float fov=(g.field.duo?82:71)+7*sinf(PI*a.dash/.28f)-14*sinf(PI*g.field.finisher/.53f);
    return {eye,eye+dir,Y,fov,CAMERA_PERSPECTIVE};
}
Input App::partnerInput()const{
    Input i;
    i.forward=IsKeyDown(KEY_I)-IsKeyDown(KEY_K);
    i.side=IsKeyDown(KEY_L)-IsKeyDown(KEY_J);
    i.lookX=(IsKeyDown(KEY_RIGHT)-IsKeyDown(KEY_LEFT))*dt*2.35f;
    i.lookY=(IsKeyDown(KEY_UP)-IsKeyDown(KEY_DOWN))*dt*1.65f;
    i.sprint=IsKeyDown(KEY_RIGHT_SHIFT);
    i.fire=IsKeyDown(KEY_SLASH)||IsKeyDown(KEY_U);
    i.chain=IsKeyPressed(KEY_O);i.dash=IsKeyPressed(KEY_COMMA);
    i.cycle=IsKeyPressed(KEY_PERIOD);
    if(IsGamepadAvailable(0)){
        auto axis=[](int a){
            float x=GetGamepadAxisMovement(0,a);
            return std::abs(x)<.18f?0.f:std::copysign((std::abs(x)-.18f)/.82f,x);
        };
        i.forward-=axis(GAMEPAD_AXIS_LEFT_Y);i.side+=axis(GAMEPAD_AXIS_LEFT_X);
        i.lookX+=axis(GAMEPAD_AXIS_RIGHT_X)*dt*3.1f;
        i.lookY-=axis(GAMEPAD_AXIS_RIGHT_Y)*dt*2;
        i.sprint|=IsGamepadButtonDown(0,GAMEPAD_BUTTON_LEFT_THUMB);
        i.fire|=IsGamepadButtonDown(0,GAMEPAD_BUTTON_RIGHT_TRIGGER_2) || axis(GAMEPAD_AXIS_RIGHT_TRIGGER)>.2f;
        i.chain|=IsGamepadButtonPressed(0,GAMEPAD_BUTTON_LEFT_TRIGGER_1);
        i.dash|=IsGamepadButtonPressed(0,GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        if(IsGamepadButtonPressed(0,GAMEPAD_BUTTON_RIGHT_TRIGGER_1))i.cycle=1;
    }
    // A small amount of aim assistance keeps digital look controls usable.
    if(i.fire){
        auto& a=g.field.partner;
        float best=.965f;
        for(auto& e:g.field.enemies){
            auto d=e.pos-a.player;
            float pitchTo=atan2f(e.core()-a.eye(),d.length());
            float score=d.unit().dot(a.ahead())*cosf(a.pitch-pitchTo);
            if(score<=best)continue;
            best=score;
            float limit=dt*2.4f;
            i.lookX=std::clamp(atan2f(d.dot(a.right()),d.dot(a.ahead())),-limit,limit);
            i.lookY=std::clamp(pitchTo-a.pitch,-limit,limit);
        }
    }
    return i;
}
namespace {
bool byLocker(Ground p){return p.x<-.72f && p.z>3.18f;}
bool byDoor(Ground p){return p.z>3.55f && std::abs(p.x)<=.72f;}
}
void App::walkCabin(bool interact){
    click=false;
    if(!walking){
        seatFrom=cam;rise=.41f;
        walking=true;cabin={0,1.89f};yaw=zoom=pace=0;pitch=-.15f;
        g.cue(Step);return;
    }
    // Keep emergencies live. Give back the shutter controls on a breach.
    if(g.incident!=Incident::Quiet || g.phase==Phase::Leave || g.blackout)g.tick(dt);
    else {g.weather(dt);g.reportTime=std::max(0.f,g.reportTime-dt);}
    bool sit=IsKeyPressed(KEY_B) || g.danger() || (interact && cabin.z<2.31f);
    if(sit || g.screen!=Screen::Duty){
        seatFrom=cam;rise=g.danger()?0.f:.42f;walking=false;cam={};zoom=pitch=yaw=0;entry=1;g.cue(Tap);return;
    }
    P delta=GetMouseDelta();
    yaw+=delta.x*.0025f;
    pitch=std::clamp(pitch-delta.y*.0025f,-1.25f,1.25f);
    Ground ahead{sinf(yaw),-cosf(yaw)};
    Ground move=ahead*float(IsKeyDown(KEY_W)-IsKeyDown(KEY_S))+
                Ground{-ahead.z,ahead.x}*float(IsKeyDown(KEY_D)-IsKeyDown(KEY_A));
    Ground old=cabin;cabin=cabin+move.unit()*(2.24f*dt);
    cabin.z=std::clamp(cabin.z,1.43f,4.47f);
    cabin.x=std::clamp(cabin.x,-1.28f,1.28f);
    if(cabin.z>2.67f)cabin.x=std::clamp(cabin.x,-.98f,1.03f);
    int step=int(pace/PI);pace+=(old-cabin).length()*5.4f;
    if(step!=int(pace/PI))g.cue(Step);
    if(interact && byLocker(cabin)){
        if(g.lockerUsed)g.message("Empty until next shift");
        else if(g.field.pack[Med]>=5)g.message("First aid pack full");
        else{g.field.pack[Med]++;g.lockerUsed=true;g.message("First aid packed");g.cue(Chime);}
    }else if(interact && byDoor(cabin) && g.canLeave())g.deploy();
}
void App::cabinHud(){
    string text=byLocker(cabin)?"E    First aid locker":byDoor(cabin)?"E    Street":cabin.z<2.31f?"E    Sit at desk":"WASD    Move";
    if(cabin.z<2.31f && cosf(yaw)<0)text="Walk to the green door";
    if(g.reportTime>0)text=g.report;
    if(g.incident!=Incident::Quiet)text="Movement at the window. Return to the desk.";
    rect(315,793,970,65,alpha(ink,.9f));
    bold(text,350,809,26,paper);mono("B   Desk",1240,812,22,amber,1);
    mono(g.freeMode?"FREE MODE   /   Rear door to city":"GATE 09    /    Inspection on hold",48,38,21,paper);
    DrawCircle(800,450,2,paper);
}
void App::splitHud(int id){
    auto& f=g.field;
    const Agent& a=id?f.partner:static_cast<const Agent&>(f);
    const Agent& other=id?static_cast<const Agent&>(f):f.partner;
    int x=id*800,mid=x+400;
    C tint=id?amber:sea;
    BeginScissorMode(x,0,800,900);
    if(a.damage || !a.health)DrawRectangleGradientV(x,0,800,435,alpha(coral,.38f),alpha(ink,0));
    rect(x,0,800,85,alpha(ink,.91f));
    mono(id?"P2":"P1",x+22,15,24,tint);
    string task=f.guarding()?"Protect "+g.line[0].name:f.interiorCase()?f.action():f.finished?
        placeName[f.room]:f.job==Call::Trace?"Check contacts":"Wave "+num(f.wave)+"    /    "+num(f.enemies.size())+" left";
    bold(task,x+85,12,27,paper);
    mono("HP "+num(a.health),x+770,16,23,a.health<35?coral:tint,1);
    rect(x+23,57,754,5,alpha(muted,.3f));rect(x+23,57,7.54f*a.health,5,tint);
    auto marker=[&](Ground p,const string& label,C col,float y){
        auto d=p-a.player;
        float dx=d.dot(a.right()),front=d.dot(a.ahead());
        float pos=front>.1f?std::clamp(518*dx/front,-259.f,259.f):dx<0?-259.f:259.f;
        string text=label+"  "+num(int(d.length()+.5f))+"m";
        float w=fonts.width(fonts.mono,text,20)+22;
        rect(mid+pos-w*.5f,y,w,35,alpha(ink,.86f));
        mono(text,mid+pos,y+4,20,col,.5);
    };
    marker(other.player,other.health?(id?"P1":"P2"):"REVIVE",other.health?tint:coral,192);
    if(!f.endless && f.finished && f.errand()){
        auto stop=*f.errand();
        marker(f.routeTo(stop.room,stop.point),f.room==stop.room?"JOB":placeName[stop.room],amber,238);
    }else if(f.guarding())marker(f.passenger,f.peril?"PINNED":"BUS",amber,238);
    else if(f.interiorCase())marker(f.objective(),f.room==Street?placeName[f.destination]:"SITE",amber,238);
    else if(f.nearest()>=0)marker(f.sites[f.nearest()],"CONTACT",amber,238);
    else if(f.finished && !f.endless)marker(door,f.room==Street?"BOOTH":"EXIT",sea,238);
    for(const auto& e:f.enemies)if(e.shadow)marker(e.pos,e.frozen?"FROZEN":"COPY",e.frozen?sea:coral,306);
    for(const auto& e:f.enemies)if(e.hatch)marker(e.pos,"NEST "+num(int(ceilf(e.hatch)))+"s",amber,347);
    if(f.guarding()){
        rect(x+240,286,320,5,alpha(ink,.75f));
        rect(x+240,286,3.2f*f.nerve,5,f.peril?coral:sea);
    }
    for(const auto& zone:f.zones)if((zone.center-a.player).length()<(zone.hunter?3.4f:2.7f))
        bold("PULSE    /    MOVE",mid,560,27,coral,.5);
    if(f.noteTime>0){
        rect(x+10,99,780,46,alpha(ink,.88f));bold(f.note,mid,108,23,paper,.5);
    }
    for(auto& e:f.enemies)if(e.windup && e.areaHit(a.player)){
        bold("DODGE",mid,520,32,coral,.5);break;
    }
    if(!a.health){
        rect(x+100,371,600,134,alpha(ink,.91f));
        bold("Stay close to revive",mid,398,34,paper,.5);
        rect(x+150,468,500*sat(a.revive/1.6f),6,sea);
    }else{
        DrawCircle(mid,450,3,WHITE);
        for(float s:{-1.f,1.f})line(mid+s*10,450,mid+s*20,450,2,a.hit?sea:paper);
    }
    rect(x,779,800,121,alpha(ink,.89f));
    string hint=id?"IJKL Move    Arrows Look    U Fire    . Cycle    O Arc":
        f.atDoor()?"E Return    F Waves    G Cycle":!f.interaction().empty()?f.interaction():"G Cycle    Q Flash    Space Dash    Tab Pack";
    if(!id && !f.interaction().empty())hint=f.interaction();
    if(!id && f.coldTime && f.interaction().empty())hint="Delivery bonus +$10   "+num(int(ceilf(f.coldTime)))+"s";
    if(!id && f.raid)hint="Clear the ambush or escape";
    if(!id && f.guarding())hint="F Stop / run    3 Dome    G Cycle";
    if(!id && f.finished && g.freeMode && f.room==Street && f.interaction().empty())hint="T Dispatch    F Waves    E Interact    G Cycle";
    if(!id && f.nearest()>=0)hint="Hold E near the marked contact";
    if(id && IsGamepadAvailable(0))hint="RT Fire    RB Cycle    LB Arc    A Dash";
    if(a.vent)hint="Recharging";
    mono(hint,mid,848,21,paper,.5);
    bold(string(deviceNames[int(a.device)])+"   "+two(a.cells),x+29,798,26,tint);
    mono("ARC "+num(a.charge)+"%",x+768,800,22,sea,1);
    if(!id && f.scanning>=0)rect(x+230,819,340*f.progress,6,amber);
    EndScissorMode();
}
}
