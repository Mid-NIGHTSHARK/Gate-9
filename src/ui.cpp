#include "app.hpp"
#include <random>
namespace gate {
static void logo(float x,float y,float h,C c){
    for(int i=0;i<3;i++)line(x+h*(.31f+i*.43f),y,x+h*i*.43f,y+h,h*.277f,c);
}
bool App::button(R r,const string& s,bool primary,bool enabled){
    bool focus=enabled && hit(r);
    C back=!enabled?rgb(0x20292a):focus?paper:primary?amber:rgb(0x1b292b,235);
    C front=!enabled?rgb(0x83908b):focus || primary?ink:paper;
    DrawRectangleRec(r,back);
    bold(s,r.x+24,r.y+(r.height-27)*.49f,27,front);
    if(enabled){
        float x=r.x+r.width-32,y=r.y+r.height*.5f;
        line(x-11,y-7,x-3,y,2,front);line(x-3,y,x-11,y+7,2,front);
    }
    if(focus && click){g.cue(Tap);click=false;return true;}return false;
}
void App::title(){
    DrawRectangleGradientH(0,0,1100,900,rgb(0x050b0f,250),rgb(0x060d0f,0));
    DrawRectangleGradientV(0,645,1600,255,rgb(0x070c0e,0),rgb(0x070b0d,207));
    logo(115,120,22,amber);mono("NORTH TRANSIT AUTHORITY",166,117,23,paper,0,3);
    float size=std::min(325.f,325*720/fonts.width(fonts.display,"GATE 9",325));
    float width=fonts.width(fonts.display,"GATE",size,-3);
    head("GATE",99,193,size,paper,0,-3);
    head("9",132+width,193,size,amber);
    std::mt19937 wear(202);
    for(int i=0;i<4500;i++){
        float x=106+(wear()%int(width+size*.47f)),y=194+wear()%231;
        rect(x,y,1+wear()%4,1+wear()%2,rgb(0x081515,wear()%76));
    }
    float y=498;
    if(checkpoint){
        if(button({112,y,362,60},"Continue night "+two(checkpoint->night),true) || IsKeyPressed(KEY_ENTER)){begin(*checkpoint);return;}
        y+=69;
    }
    if(button({112,y,362,60},"New shift",!checkpoint) || (!checkpoint && IsKeyPressed(KEY_ENTER))){
        begin({uint32_t(GetRandomValue(1,2147483646))});return;
    }
    if(button({112,y+69,362,60},"Field manual")){manual=true;fieldGuide=false;}
    if(button({112,y+138,362,60},"Quit"))quit=true;
    mono("SECTOR 09   /   UNDERPASS",112,835,20,muted,0,2);
    mono("23:47    +    NIGHT WATCH",1493,835,20,muted,1,2);
}
void App::screenTitle(const string& category,const string& name){
    rect(0,0,1600,900,rgb(0x050c0f,208));
    logo(282,94,22,amber);mono(category,335,91,23,amber,0,2);
    head(name,273,123,110,paper);
    rect(280,248,1040,2,rgb(0x586463));
}
void App::guide(){
    screenTitle("GATE 09     /     OPERATIONS",fieldGuide?"STREET PATROL":"FIELD MANUAL");
    const char* labels[]={"1    ID magnifier","2    Intercom","3    UV scanner","4    Thermal gun","A    /    D     Stamps","SPACE     Shutter"};
    const char* detail[]={"The enlarged security print must read NTA-09.","Match the spoken destination AND pass number to the ID.","Deny any traveler with a red parcel under UV.","Require 36.0 to 38.0 C and a pulse above zero.","Approve only if every check passes. Deny any fault.","If power fails, close it. Wait for clearance to reopen."};
    const char* streetKeys[]={"E    /    Deploy","WASD    /    Shift","Left click    /    R","Q    /    Flash","Hold E    /    Scan","E    /    F"};
    const char* streetInfo[]={"Leave the booth. Dispatch holds the inspection queue.","Move and sprint. Use the mouse to look around.","Hold to fire UV pulses. R recharges the cell early.","Repel nearby mimics. Recharges in seven seconds.","Check each marked resident. Contain any outbreak.","Return at the booth door or start extra waves with F."};
    for(int i=0;i<6;i++){
        if(fieldGuide){labels[i]=streetKeys[i];detail[i]=streetInfo[i];}
        float y=273+63*i;
        bold(labels[i],282,y,27,i==5?coral:amber);
        bold(detail[i],598,y,26,paper);
        rect(280,y+45,1040,1,rgb(0x3a4847));
    }
    mono(fieldGuide?"Green cross    /    E restores health once per outing. Five kills without a hit heal 15.":"Correct  +$16     Wrong denial or timeout  -$24     Bad entry  -$30 / -$35",281,667,21,muted);
    mono(fieldGuide?"Follow the radar back to Gate 09 after each mission. Each call pays $8.":"Finish each night with $0 or more. Survive all three to leave.",281,700,21,muted);
    if(button({280,763,324,62},"Back",true)||IsKeyPressed(KEY_ENTER))manual=false;
    if(button({981,763,339,62},fieldGuide?"Booth controls":"Street controls"))fieldGuide=!fieldGuide;
    mono(fieldGuide?"H   /   Close manual":"E   /   Leave booth",795,782,20,paper,.5);
}
void App::pause(){
    rect(0,0,1600,900,rgb(0x040a0d,209));
    logo(614,168,18,amber);mono("NIGHT "+two(g.save.night),661,165,21,amber,0,3);
    head("PAUSED",604,197,135,paper);
    if(button({610,360,380,61},"Resume",true) || IsKeyPressed(KEY_ENTER))paused=false;
    if(button({610,432,380,61},"Field manual")){manual=true;fieldGuide=g.deployed;}
    if(button({610,504,380,61},audio.muted?"Sound off":"Sound on",false,audio.enabled))audio.muted=!audio.muted;
    if(button({610,576,380,61},"Return to title")){paused=false;g.screen=Screen::Title;}
    mono("Continue restarts this night.",800,687,22,muted,.5);
}
void App::shop(){
    screenTitle("NIGHT "+two(g.save.night)+"   /   SHIFT COMPLETE","REQUISITIONS");
    mono("CORRECT  "+num(g.right)+"     ERRORS  "+num(g.mistakes)+"     DOWN  "+num(g.fieldKills)+"     NET  "+dollars(g.save.cash-g.startCash),281,270,22,muted);
    bold("Balance    "+dollars(g.save.cash),1320,262,34,sea,1);
    for(int i=0;i<4;i++){
        float y=327+93*i;
        rect(280,y,1040,82,rgb(0x152123,236));
        mono(two(i+1),302,y+28,23,amber);
        bold(gearNames[i],366,y+24,30,paper);
        bold(gearInfo[i],640,y+28,23,muted);
        if(button({1135,y+12,171,58},g.owns(i)?"Fitted":dollars(prices[i]),false,!g.owns(i) && g.save.cash>=prices[i])){
            g.buy(i);Save next=g.save;next.night++;store(next);
        }
    }
    int n=g.save.night+1;
    mono("NEXT    "+num(n+4)+" travelers    /    "+num(n==2?44:36)+"s per inspection",280,779,22,paper);
    if(button({969,755,351,67},"Start night "+two(n),true)||IsKeyPressed(KEY_ENTER)){
        Save next=g.save;next.night++;begin(next);
    }
}
void App::ending(){
    bool won=g.screen==Screen::Won,breach=g.screen==Screen::Eaten,fallen=g.screen==Screen::Fallen;
    string name=fallen?"PATROL LOST":won?(g.save.errors?"DAYBREAK":"CLEAN RECORD"):breach?"SIGNAL LOST":"DISMISSED";
    screenTitle(fallen?"CITY DISPATCH    /    NO RESPONSE":won?"06:00    /    DUTY COMPLETE":breach?"EMERGENCY    /    BREACH":"PAYROLL    /    NEGATIVE BALANCE",name);
    bold(fallen?"Your street radio fell silent. Gate 9 is unmanned.":won?"The morning crew unlocks the booth. You step into daylight.":breach?
         "Something outside called your name. The glass gave way.":"Your shift penalties exceeded your pay. Your pass has been revoked.",280,301,32,paper);
    bold(fallen?"Use Q when surrounded. Look for the green medical cache.":won?(g.save.errors?"Three nights on the line. You made it out.":"Eighteen travelers. Every decision correct."):
        breach?"Close the shutter when power fails. Wait for the all-clear.":"Compare all four readings before you stamp the pass.",280,358,28,muted);
    mono("NIGHT   "+two(g.save.night)+"     /     ERRORS   "+two(g.save.errors)+"     /     MIMICS ADMITTED   "+two(g.save.scares),280,486,24,paper);
    head(dollars(g.save.cash),275,527,108,won?sea:coral);
    if(button({280,716,361,67},won?"New shift":"Retry night",true)||IsKeyPressed(KEY_ENTER)){
        begin(won || !checkpoint?Save{uint32_t(GetRandomValue(1,2147483646))}:*checkpoint);
    }
    if(button({655,716,309,67},"Return to title"))g.screen=Screen::Title;
}
void App::card(){
    const Visitor& v=g.person();
    float x=39-466*(1-ease(tween)),y=126;
    C dark=rgb(0x233735),pale=rgb(0xd7ccb0);
    rect(x+6,y+9,426,283,rgb(0x030508,125));
    rect(x,y,426,283,pale);rect(x,y,426,51,dark);
    logo(x+24,y+15,19,amber);mono("TRANSIT PERMIT",x+70,y+12,24,paper,0,2);
    mono("NTA",x+405,y+14,22,paper,1);
    for(int i=0;i<20;i++)DrawEllipseLines(x+216,y+149,90+i*4,28+i*3,alpha(dark,.076f));
    rect(x+21,y+73,104,124,rgb(0x89988b));
    for(int i=0;i<12;i++)rect(x+23,y+77+i*10,100,1,alpha(dark,.23f));
    DrawEllipse(x+73,y+171,42,24,dark);rect(x+63,y+124,20,41,dark);
    DrawEllipse(x+73,y+119,24+v.style%4,30,dark);
    if(v.style%4==0||v.style%4==3)rect(x+41,y+96,64,12,dark);
    bold(v.name,x+148,y+65,37,dark);
    mono("DESTINATION",x+149,y+116,17,dark,0,1);
    mono("PASS NO.",x+403,y+116,17,dark,1,1);
    bold(v.route,x+147,y+139,30,dark);
    bold(v.code,x+402,y+139,31,dark,1);
    for(int i=0;i<51;i++)rect(x+150+i*5,y+180,i%4==0?4:i%3+1,19,dark);
    rect(x+19,y+218,389,44,dark);
    string mark=v.fault==Fault::Ink?"NAT-09":"NTA-09";
    mono("MICROPRINT",x+31,y+229,19,paper,0,1);
    for(int i=0;i<4;i++)mono(mark,x+171+54*i,y+234,13,pale);
    float lens=x+322;
    line(lens+37,y+265,lens+81,y+296,15,ink);
    DrawCircleV({lens,y+241},53,ink);DrawCircleV({lens,y+241},48,rgb(0xacc1aa));
    DrawCircleV({lens,y+241},45,dark);mono(mark,lens,y+228,25,paper,.5);
    DrawCircleLinesV({lens,y+241},49,amber);
}
void App::results(){
    auto& v=g.person();
    float y=126;
    for(int i=Radio;i<=Heat;i++){
        if(g.scan[i]==0)continue;
        bool ready=g.ready(i);
        C c=i==Radio?paper:i==Violet?rgb(0xc7adff):sea;
        string label=i==Radio?"INTERCOM   /   LOG":i==Violet?"UV   /   BAGGAGE":"THERMAL   /   LIVE";
        string value;
        if(i==Radio)value=v.claim+"    #"+v.spoken;
        if(i==Violet)value=v.fault==Fault::Cargo?"Red parcel":"No trace";
        if(i==Heat)value=num(v.temp/10)+"."+num(v.temp%10)+" C     "+num(v.bpm)+" BPM";
        rect(1176,y,385,96,rgb(0x081316,233));
        rect(1176,y,4,96,c);
        mono(label,1200,y+12,19,c,0,1);
        if(ready)mono(value,1200,y+43,31,i==Violet && v.fault==Fault::Cargo?coral:paper);
        else{
            rect(1200,y+61,326,5,rgb(0x435154));
            rect(1200,y+61,326*g.scan[i],5,c);
        }
        y+=103;
    }
}
void App::tools(){
    const char* names[]={"ID LENS","INTERCOM","UV SCAN","THERMAL","APPROVE","DENY","SHUTTER"};
    const char* keys[]={"1","2","3","4","A","D","SPACE"};
    const int keyCodes[]={KEY_ONE,KEY_TWO,KEY_THREE,KEY_FOUR,KEY_A,KEY_D,KEY_SPACE};
    bool interact=!captured && !paused && !manual && !IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    P coords[Total];
    hot=-1;
    float nearest=1e9f;
    for(int i=0;i<Total;i++){
        coords[i]=project(anchors[i]);
        if(i==Lever)coords[i].y+=90*g.shutter;
        if(!interact || (i!=Lever && !g.active()) || mouse.y<78 || mouse.y>826)continue;
        if(tween>.01f && g.active() && CheckCollisionPointRec(mouse,{39,126,426,292}))continue;
        int panels=(g.scan[Radio]>0)+(g.scan[Violet]>0)+(g.scan[Heat]>0);
        if(g.active() && CheckCollisionPointRec(mouse,{1176,126,385,103.f*panels}))continue;
        float d=Vector2Distance(coords[i],mouse);
        if(i==Lever){
            P handle=project({1.058f,1.387f-.295f*g.shutter,.509f});
            if(CheckCollisionPointRec(mouse,{handle.x-102,handle.y-51,204,102}))d=0;
        }
        if(i==Admit || i==Refuse){
            P stamp=project({anchors[i].x,1.133f,.581f});
            d=std::min(d,Vector2Distance(stamp,mouse));
        }
        if(i==Heat)d=std::min(d,Vector2Distance(project({-.66f,1.1f,.718f}),mouse));
        float w=i==Lever?192:160;
        if((CheckCollisionPointRec(mouse,{coords[i].x-w/2,coords[i].y-89,w,163}) || d<76) && d<nearest){
            hot=i;nearest=d;
        }
    }
    if(hot!=-1)hover=true;
    for(int i=0;i<Total;i++){
        if(i!=Lever && (g.danger() || g.closed || g.phase==Phase::Clear))continue;
        float w=i==Lever?192:159;
        float x=std::clamp(coords[i].x-w/2,14.f,1586.f-w),y=coords[i].y+33;
        if(y<78 || y>786 || coords[i].x<0 || coords[i].x>1600){
            if(interact && IsKeyPressed(keyCodes[i]) && g.use(i))break;
            continue;
        }
        bool selected=hot==i;
        bool enabled=g.active() || i==Lever;
        C accent=i==Admit?sea:i==Refuse || (i==Lever && g.danger())?coral:amber;
        if(i<4 && g.ready(i))accent=sea;
        if(!enabled)accent=muted;
        line(x+w*.5f,y,x+w*.5f,y-17,2,accent);
        DrawCircleV({x+w*.5f,y-18},3,accent);
        rect(x,y,w,40,selected?accent:rgb(0x071012,225));
        float k=i==Lever?69:33;
        rect(x+5,y+5,k,30,selected?ink:alpha(accent,enabled?1:.67f));
        mono(keys[i],x+5+k*.5f,y+8,20,selected?accent:ink,.5);
        bold(names[i],x+k+(w-k)*.5f,y+9,20,selected?ink:enabled?paper:muted,.5);
        if(interact && (IsKeyPressed(keyCodes[i]) || (selected && click))){
            if(g.use(i)){click=false;break;}
        }
    }
}
void App::toolbar(){
    rect(0,0,1600,77,rgb(0x061013,218));
    logo(40,27,22,amber);
    mono("GATE 09",98,22,27,paper,0,1);
    mono("NIGHT  "+two(g.save.night)+" / 03",296,24,23,muted);
    mono("FILE  "+two(g.index+1)+" / "+two(g.line.size()),554,24,23,muted);
    bool urgent=g.phase==Phase::Inspect && g.left<=8;
    mono(g.phase==Phase::Inspect?"00:"+two(int(ceilf(g.left))):"--:--",837,18,32,urgent?coral:amber,.5);
    mono(dollars(g.save.cash),1088,20,29,g.save.cash<0?coral:sea,1);
    if(g.phase==Phase::Inspect)rect(0,75,1600*sat(g.left/g.limit()),3,urgent?coral:amber);
    if(paused || manual)return;
    if(hit({1175,12,231,54})){
        rect(1175,12,231,54,alpha(paper,.12f));if(click){manual=true;fieldGuide=false;click=false;}
    }
    mono("[H]  MANUAL",1290,25,21,paper,.5);
    if(hit({1408,12,173,54})){
        rect(1408,12,173,54,alpha(paper,.12f));if(click){paused=true;click=false;}
    }
    mono("[ESC] PAUSE",1494,25,21,paper,.5);
}
void App::equipment(){
    if(g.warning()){
        rect(39,118,349,231,ink);
        DrawTexturePro(scene.feed.texture,{0,0,384,-216},{46,126,335,186},{},0,rgb(0xabffc3));
        for(int i=0;i<47;i++)rect(46,126+i*4,335,1,alpha(ink,.5f));
        mono("CAM 02  /  MOVEMENT",60,317,22,coral);
    }
    if(g.owns(Locks)){
        mono(g.spent?"LOCK SPENT":"LOCK ARMED",1564,850,19,g.spent?coral:sea,1);
    }
}
void App::hud(){
    toolbar();
    if(g.call()!=Call::Patrol){radioCall();return;}
    if(!manual && !paused && g.incident==Incident::Quiet &&
            (g.phase==Phase::Inspect || g.phase==Phase::Walk)){
        if(button({1316,749,260,52},g.defended?"[E]  Leave booth":"[E]  Fight wave",!g.defended) || IsKeyPressed(KEY_E)){
            g.deploy();return;
        }
    }
    if(g.phase==Phase::Inspect && !g.danger() && !g.closed){
        if(g.scan[Violet]>0 || g.scan[Heat]>0){
            auto a=project({-.09f,1.79f,-.61f}),b=project({-.09f,1.04f,-.61f});
            float w=(b.y-a.y)*.45f;
            C col=g.scan[Violet]>0?rgb(0xbc8eff):sea;
            for(int i:{-1,1})for(int j:{-1,1}){
                float x=a.x+i*w,y=j<0?a.y:b.y;
                line(x,y,x-19*i,y,3,col);line(x,y,x,y-19*j,3,col);
            }
            for(int k:{Violet,Heat})if(g.scan[k] && !g.ready(k)){
                float y=mix(a.y,b.y,g.scan[k]);line(a.x-w,y,a.x+w,y,4,k==Violet?rgb(0xc39aff):sea);
            }
            if(g.ready(Violet) && g.person().fault==Fault::Cargo){
                P parcel=project({.037f,1.17f,-.61f});
                R r={parcel.x-w*.25f,parcel.y-w*.19f,w*.5f,w*.38f};
                DrawRectangleRec(r,alpha(coral,.34f));DrawRectangleLinesEx(r,3,coral);
                line(parcel.x,r.y,parcel.x,r.y+r.height,3,coral);
            }
        }
        if(g.speech>0 && g.ready(Radio)){
            const char* lines[]={
                "They shut the west tunnel.","My watch stopped back there.",
                "I came through here yesterday.","Did you hear that knocking?",
                "My ride is waiting.","Are you here alone?",
                "Just let me get home.","I can still hear the train.",
                "Someone else is in the fog.","It knows my name.",
                "We lost the lights again.","Is it morning yet?",
                "The last booth was empty.","I thought I was the last one.",
                "Do you ever leave this place?","I walked the whole way.",
                "The fog smells like pennies.","There's a phone ringing outside.",
                "I saw my brother down there.","The clocks all say midnight."
            };
            string quote=lines[g.person().style];
            float w=fonts.width(fonts.bold,quote,25)+46;
            float opacity=sat(g.speech*3);
            rect(800-w/2,425,w,47,alpha(ink,.88f*opacity));
            bold(quote,800,435,25,alpha(paper,opacity),.5);
        }
        if(tween>0)card();
        results();
    }
    rect(0,827,1600,73,rgb(0x061013,233));
    string hint;
    C accent=paper;
    if(g.danger()){
        float secs=std::max(g.threat,0.f);
        rect(0,78,1600,749,alpha(coral,.055f+.047f*sinf(clock*11)));
        rect(381,558,838,99,rgb(0x2e100b,236));
        head("POWER LOST   /   CLOSE SHUTTER",415,580,58,coral);
        mono(num(int(secs))+"."+num(int(secs*10)%10)+" s",1182,587,35,paper,1);
        hint="PRESS SPACE NOW     /     Seal the window";accent=coral;
    }else if(g.incident==Incident::Blocked){hint="IMPACT    /    Keep shutter closed until clear";accent=coral;}
    else if(g.closed && g.incident==Incident::Tail){hint="MOVEMENT    /    Keep shutter closed";accent=coral;}
    else if(g.warning()){hint="CCTV    /    Movement detected. Close the shutter with SPACE.";accent=coral;}
    else if(g.closed){hint="ALL CLEAR    /    Press SPACE to open the shutter";accent=sea;}
    else if(g.phase==Phase::Leave){hint=g.verdict;accent=hint.find("-$")==string::npos?sea:coral;}
    else if(g.phase==Phase::Walk)hint="Traveler approaching     /     Click desk tools or use their keys";
    else if(g.phase==Phase::Clear)hint="Waiting for tunnel clearance ...";
    else if(!g.ready(Pass))hint="Inspect the ID    /    Security print must read NTA-09";
    else if(!g.ready(Radio))hint="Ask via intercom    /    Match destination and pass number";
    else if(!g.ready(Violet))hint="Run UV    /    Deny red parcels";
    else if(!g.ready(Heat))hint="Read vitals    /    36.0 to 38.0 C with a pulse";
    else hint="NTA-09    /    Matching details    /    No red parcel    /    36-38 C + pulse";
    mono(hint,800,848,24,accent,.5);
    equipment();
    tools();
}
}

namespace gate {
void App::radioCall(){
    bool trace=g.call()==Call::Trace;
    rect(0,77,1600,823,rgb(0x041015,154));
    rect(378,225,844,430,rgb(0x071317,244));
    rect(378,225,844,5,trace?sea:coral);
    DrawCircleV({425,283},7+2*sinf(clock*9),trace?sea:coral);
    mono(trace?"CITY DISPATCH    /    INFECTION REPORT":"PERIMETER    /    SWARM ALERT",449,268,24,trace?sea:coral);
    for(int j=0;j<24;j++){
        float h=3+fabsf(sinf(clock*5+j*.72f)*cosf(clock*9-j*.14f))*32;
        rect(1034+6*j,283-h*.5f,3,h,trace?sea:coral);
    }
    head(trace?locations[g.save.night-1]:"Defend Gate 9",411,323,95,paper);
    bold(trace?"A resident tested positive. Scan all three contacts.":"Mimics are closing in. Clear the street before they reach us.",419,425,27,paper);
    bold(trace?"Hold E nearby to scan. Watch for a sudden change.":"Hold left click to fire. Use Q if they surround you.",419,467,26,muted);
    mono("QUEUE HELD    /    +$8",1171,566,22,sea,1);
    if(!paused && !manual && (button({420,544,372,67},"[E]  Answer and deploy",true)||IsKeyPressed(KEY_E)))g.deploy();
}
void App::fieldHud(){
    auto& f=g.field;
    bool trace=f.job==Call::Trace;
    int target=f.nearest();
    if(f.damage>0){
        C red=alpha(coral,f.damage*.9f);
        DrawRectangleGradientV(0,0,1600,224,red,BLANK);
        DrawRectangleGradientV(0,676,1600,224,BLANK,red);
    }
    // Bearing and distance stay visible when a target moves behind the player.
    auto tag=[&](Ground p,float h,C color,const string& name){
        Ground delta=p-f.player;
        float facing=f.ahead().dot(delta);
        auto q=project({p.x,h,p.z});
        if(facing<.2f || q.x<120 || q.x>1480){q.x=f.right().dot(delta)<0?112:1488;q.y=430;}
        q.y=std::clamp(q.y,151.f,691.f);
        string s=name+"  "+num(int(delta.length()+.5f))+"m";
        float w=fonts.width(fonts.mono,s,19)+20;
        rect(q.x-w*.5f,q.y-17,w,32,alpha(ink,.88f));
        mono(s,q.x,q.y-13,19,color,.5);
        DrawTriangle({q.x-6,q.y+19},{q.x,q.y+26},{q.x+6,q.y+19},color);
    };
    if(f.finished && !f.atDoor())tag(door,3.7f,sea,"GATE 09");
    if(target>=0 && f.enemies.empty() && f.scanning<0)tag(f.sites[target],2.28f,amber,"SCAN");
    if(f.medkit && f.health<=60 && !f.atKit())tag(supplies,1.4f,sea,"MED");
    for(auto& e:f.enemies){
        Ground delta=e.pos-f.player;
        if(f.ahead().dot(delta)<.15f)continue;
        P q=project({e.pos.x,e.scale()*2.22f,e.pos.z});
        if(q.x<0 || q.x>1600 || q.y<93 || q.y>800)continue;
        C color=e.kind==Kind::Runner?rgb(0xff699e):e.kind==Kind::Brute?amber:coral;
        rect(q.x-32,q.y,64,6,ink);rect(q.x-32,q.y,64.f*e.hp/e.maxHp,6,color);
        if(e.kind!=Kind::Walker)mono(e.kind==Kind::Runner?"RUNNER":"BRUTE",q.x,q.y-23,17,color,.5,1);
    }
    // Heading-up street radar.
    P center={1456,143};
    DrawCircleV(center,106,rgb(0x071519,214));
    for(float radius:{49.f,98.f})DrawCircleLinesV(center,radius,alpha(sea,.42f));
    line(1456,45,1456,241,1,alpha(sea,.36f));line(1358,143,1554,143,1,alpha(sea,.36f));
    auto ping=[&](Ground p,C c,float radius){
        Ground delta=p-f.player;
        float k=std::min(4.5f,92.f/std::max(.01f,delta.length()));
        P pt=center+P{delta.dot(f.right())*k,-delta.dot(f.ahead())*k};
        DrawCircleV(pt,radius+3,alpha(c,.21f));DrawCircleV(pt,radius,c);
    };
    ping(door,sea,5);
    if(f.medkit)ping(supplies,rgb(0x5be858),4);
    if(trace)for(int i=0;i<3;i++)if(!(f.scanned&(1<<i)))ping(f.sites[i],amber,5);
    for(auto& e:f.enemies)ping(e.pos,coral,5);
    DrawTriangle({1456,133},{1449,151},{1463,151},WHITE);
    rect(36,37,455,111,rgb(0x081317,220));rect(36,37,5,111,amber);
    mono("NIGHT "+two(g.save.night)+"    /    "+locations[g.save.night-1],62,52,21,amber,0,1);
    string task;
    if(f.finished)task="Return to Gate 09";
    else if(f.delay>0)task="Wave "+num(f.wave+1)+" in "+num(int(ceilf(f.delay)))+"s";
    else if(f.wave || f.rounds)task="Wave "+num(f.wave)+" / "+num(f.rounds)+"     Hostiles  "+num(f.enemies.size());
    else if(!f.enemies.empty())task="Contain the outbreak";
    else task="Contacts  "+num((f.scanned&1)+((f.scanned>>1)&1)+(f.scanned>>2))+" / 3";
    bold(task,60,88,34,paper);
    if(f.noteTime>0){
        float w=fonts.width(fonts.bold,f.note,25)+51;
        rect(800-w/2,62,w,53,rgb(0x071216,209));
        bold(f.note,800,75,25,paper,.5);
    }
    // Reticle, hit marker, scan and recharge progress.
    DrawCircleV({800,450},3,WHITE);
    float gap=10+f.shot*54;
    for(float s:{-1.f,1.f}){
        line(800+s*gap,450,800+s*(gap+10),450,2,WHITE);
        line(800,450+s*gap,800,450+s*(gap+10),2,WHITE);
        if(f.hit>0)for(float z:{-1.f,1.f})line(800+s*12,450+z*12,800+s*23,450+z*23,3,sea);
    }
    if(f.vent>0 || f.scanning>=0){
        float progress=f.scanning>=0?f.progress:1-f.vent/1.15f;
        rect(701,517,198,6,ink);rect(701,517,198*sat(progress),6,sea);
        mono(f.scanning>=0?"SCANNING":"RECHARGING",800,533,20,paper,.5,1);
    }
    string hint;
    if(f.atKit())hint="[E]  Use medical cache";
    else if(f.finished)hint=f.atDoor()?"[E]  Enter booth     /     [F]  More waves":"Return to the green door     /     [F]  More waves";
    else if(target>=0 && (f.sites[target]-f.player).length()<2.6f)hint="Hold [E]  Scan resident";
    else if(target>=0 && f.enemies.empty())hint="Approach the marked resident and hold [E]";
    else hint="Hold LMB to fire    /    [R] Recharge    /    [Q] Flash";
    rect(0,785,1600,115,rgb(0x061116,226));
    mono("HEALTH  "+num(f.health),44,805,24,f.health<34?coral:paper);
    rect(44,847,238,10,alpha(muted,.31f));rect(44,847,238*sat(f.health*.01f),10,f.health<34?coral:sea);
    mono(f.pulse>0?"Q  "+num(int(ceilf(f.pulse)))+"s":"Q  READY",326,808,21,f.pulse>0?muted:sea);
    mono(two(f.kills)+" DOWN",326,842,19,muted);
    bold(hint,800,805,25,paper,.5);
    mono("WASD  Move    SHIFT  Sprint    H  Guide    ESC  Pause",800,846,19,muted,.5);
    mono("UV  /  "+two(f.cells)+" / 16",1556,802,26,sea,1);
    for(int j=0;j<16;j++)rect(1316+15*j,847,11,12,j<f.cells?sea:alpha(muted,.26f));
}
}
