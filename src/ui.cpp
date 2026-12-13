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
    if(button({112,y+69,362,60},"Field manual"))manual=true;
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
    screenTitle("GATE 09     /     OPERATIONS","FIELD MANUAL");
    const char* labels[]={"1    ID magnifier","2    Intercom","3    UV scanner","4    Thermal gun","A    /    D     Stamps","SPACE     Shutter"};
    const char* detail[]={"The enlarged security print must read NTA-09.","Match the spoken destination AND pass number to the ID.","Deny any traveler with a red parcel under UV.","Require 36.0 to 38.0 C and a pulse above zero.","Approve only if every check passes. Deny any fault.","If power fails, close it. Wait for clearance to reopen."};
    for(int i=0;i<6;i++){
        float y=273+63*i;
        bold(labels[i],282,y,27,i==5?coral:amber);
        bold(detail[i],598,y,26,paper);
        rect(280,y+45,1040,1,rgb(0x3a4847));
    }
    mono("Correct  +$16     Wrong denial or timeout  -$24     Bad entry  -$30 / -$35",281,667,21,muted);
    mono("Finish each night with $0 or more. Survive all three to leave.",281,700,21,muted);
    if(button({280,763,324,62},"Back",true)||IsKeyPressed(KEY_ENTER))manual=false;
    mono("Right drag to look    /    Scroll to zoom    /    R to reset",1320,784,19,paper,1);
}
void App::pause(){
    rect(0,0,1600,900,rgb(0x040a0d,209));
    logo(614,168,18,amber);mono("NIGHT "+two(g.save.night),661,165,21,amber,0,3);
    head("PAUSED",604,197,135,paper);
    if(button({610,360,380,61},"Resume",true) || IsKeyPressed(KEY_ENTER))paused=false;
    if(button({610,432,380,61},"Field manual"))manual=true;
    if(button({610,504,380,61},audio.muted?"Sound off":"Sound on",false,audio.enabled))audio.muted=!audio.muted;
    if(button({610,576,380,61},"Return to title")){paused=false;g.screen=Screen::Title;}
    mono("Continue restarts this night.",800,687,22,muted,.5);
}
void App::shop(){
    screenTitle("NIGHT "+two(g.save.night)+"   /   SHIFT COMPLETE","REQUISITIONS");
    mono("CORRECT  "+num(g.right)+"     ERRORS  "+num(g.mistakes)+"     NET  "+dollars(g.save.cash-g.startCash),281,270,22,muted);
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
    bool won=g.screen==Screen::Won,breach=g.screen==Screen::Eaten;
    string name=won?(g.save.errors?"DAYBREAK":"CLEAN RECORD"):breach?"SIGNAL LOST":"DISMISSED";
    screenTitle(won?"06:00    /    DUTY COMPLETE":breach?"EMERGENCY    /    BREACH":"PAYROLL    /    NEGATIVE BALANCE",name);
    bold(won?"The morning crew unlocks the booth. You step into daylight.":breach?
         "Something outside called your name. The glass gave way.":"Your shift penalties exceeded your pay. Your pass has been revoked.",280,301,32,paper);
    bold(won?(g.save.errors?"Three nights on the line. You made it out.":"Eighteen travelers. Every decision correct."):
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
    bool interact=!paused && !manual && !IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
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
        rect(1175,12,231,54,alpha(paper,.12f));if(click){manual=true;click=false;}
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
