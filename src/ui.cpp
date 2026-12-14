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
    head("GATE",99,133,size,paper,0,-3);
    head("9",132+width,133,size,amber);
    std::mt19937 wear(202);
    for(int i=0;i<4500;i++){
        float x=106+(wear()%int(width+size*.47f)),y=212+wear()%188;
        rect(x,y,1+wear()%4,1+wear()%2,rgb(0x081515,wear()%76));
    }
    float y=423;
    auto story=[&](Save save){begin(save,false);briefing=true;};
    if(checkpoint){
        if(button({112,y,362,56},"Continue story   /   Night "+two(checkpoint->night),true) || IsKeyPressed(KEY_ENTER)){story(*checkpoint);return;}
        y+=64;
    }
    if(button({112,y,362,56},"Story mode",!checkpoint) || (!checkpoint && IsKeyPressed(KEY_ENTER))){
        story({uint32_t(GetRandomValue(1,2147483646))});return;
    }
    if(button({112,y+64,362,56},"Free mode")){freePlay();return;}
    if(button({112,y+128,362,56},"Endless survival")){endless();return;}
    if(button({112,y+192,362,56},"Field manual")){manual=true;fieldGuide=false;}
    if(button({112,y+256,362,56},"Quit"))quit=true;
    rect(898,660,610,138,alpha(ink,.92f));
    if(button({912,672,582,57},twoPlayers?"F2    Local co-op    /    2 players":"F2    Add a second player",twoPlayers))join();
    mono(twoPlayers?"Shared desk   /   Split-screen patrols":"One keyboard or a controller for P2",937,750,21,muted);
    if(hit({107,824,365,48}) && click){notebook=true;click=false;}
    mono("[TAB]   SERVICE RECORD",112,835,20,sea,0,2);
    mono("LOCKDOWN    /    MARCH 2020",1493,835,20,muted,1,2);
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
    const char* streetKeys[]={"WASD    /    Shift","Space    /    Dash","Left click    /    R","Right click    /    C","Q    /    Flash","E    /    Interact"};
    const char* streetInfo[]={"Move and sprint. Look around with the mouse.","Dash out of marked attacks. Use WASD to steer.","Hold to fire. Hit bright cores for double damage. R refills.","Chain lightning at full arc. Hits and good stamps charge it.","Push back nearby mimics and interrupt attacks.","Enter the booth, heal, or hold to scan a contact."};
    for(int i=0;i<6;i++){
        if(fieldGuide){labels[i]=streetKeys[i];detail[i]=streetInfo[i];}
        float y=273+63*i;
        bold(labels[i],282,y,27,i==5?coral:amber);
        bold(detail[i],598,y,26,paper);
        rect(280,y+45,1040,1,rgb(0x3a4847));
    }
    mono(fieldGuide?"1 Med    2 Nova    3 Dome    V Takedown    X Overdrive    TAB Pack":"Correct  +$16     Wrong denial or timeout  -$24     Bad entry  -$30 / -$35",281,667,21,muted);
    mono(fieldGuide?"F starts waves. During escort, F calls stop or run. Look at the copy to freeze it.":"Last Bus    Match the ticket (1) to a caller (2). A picks window, D picks rear.",281,700,21,amber);
    mono(fieldGuide?"G Cycle    T Free dispatch    F Waves    F2 Co-op    P2 IJKL + arrows, U fire":"B Walk cabin    E Street    F2 Co-op    P2 I J K L for tools, / shutter",281,730,19,muted);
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
    mono("TAB opens your case log and field pack.",800,687,22,muted,.5);
}
void App::journal(){
    bool title=g.screen==Screen::Title;
    auto& f=g.field;
    screenTitle("GATE 09    /    TAB TO CLOSE",title?"SERVICE RECORD":"CASE LOG");
    if(title){
        const char* awards[]={"Perfect shift","First rescue","Hidden tape","Boss hunter","Daybreak","Five waves"};
        const char* bonus[]={"Finish a night without an error   /   +20 starting arc","Extract a survivor   /   +1 first aid per shift","Find a hidden room   /   +1 nova per shift","Defeat a boss   /   +1 dome per shift","Complete the campaign   /   +1 training on new runs","Clear five endless waves   /   Start with full arc"};
        for(int i=0;i<6;i++){
            float y=274+i*65;C c=medals&(1<<i)?sea:muted;
            mono(medals&(1<<i)?"EARNED":"LOCKED",283,y+5,19,c);
            bold(awards[i],404,y,27,c);bold(bonus[i],644,y+2,22,paper);
        }
        mono("ENDLESS BEST     "+two(best)+"  WAVES",283,690,23,amber);
    }else{
        mono("CITY INFECTION  "+num(g.save.infection)+"%      RESCUED  "+num(g.save.rescued)+"      TAPES  "+num((g.save.secrets&1)+(g.save.secrets>>1))+"/2",282,273,23,amber);
        if(g.freeMode){
            bold("FREE PATROL",282,326,30,amber);
            bold("T    Take a city call from the street",282,392,26,paper);
            bold("F    Request a wave defense",282,441,26,paper);
            bold("G    UV pistol, cryo shotgun, flare",282,490,26,paper);
            bold("N    Map and neighborhood jobs     Y    Track next",282,539,24,sea);
            bold("Indoor supplies attract hunters. Escape or fight.",282,588,24,coral);
        }else for(int i=0;i<nights;i++){
            float y=326+45*i;bool found=g.save.clues&(1<<i);
            mono(two(i+1),282,y,21,found?sea:muted);
            bold(found?evidence[i]:i==g.save.night-1?"Close the city call to recover evidence.":"Sealed",334,y-2,21,found?paper:muted);
        }
        rect(1014,319,310,324,alpha(ink,.94f));
        mono("FIELD PACK",1035,338,22,sea);
        for(int i=0;i<Items;i++){
            bold("["+num(i+1)+"]   "+itemName[i],1035,382+40*i,23,paper);
            mono("x"+num(f.pack[i]),1301,382+40*i,22,amber,1);
        }
        mono(g.trained(Lens)?"X   Overdrive":"X   Untrained",1035,518,20,muted);
        mono("V   Finish weak foe",1035,554,20,muted);
        mono("E   Loot blue cases",1035,590,20,muted);
        bold("City entrances    /    Hospital and underground on the left. Apartments and shops on the right.",282,665,22,paper);
        mono("N opens the district map. Y switches neighborhood jobs. Rear exits lead to Canal Square.",282,704,19,muted);
    }
    if(button({282,763,320,61},"Back",true))notebook=false;
}
void App::shop(){
    screenTitle("NIGHT "+two(g.save.night)+"   /   SHIFT COMPLETE",training?"TRAINING":"HEADQUARTERS");
    mono("CITY  "+num(g.save.infection)+"%     CORRECT  "+num(g.right)+"     ERRORS  "+num(g.mistakes)+"     DOWN  "+num(g.field.kills),281,266,21,muted);
    bold(training?num(g.save.points)+(g.save.points==1?" skill point":" skill points"):"Balance    "+dollars(g.save.cash),1318,260,31,sea,1);
    bold(evidence[g.save.night-1],281,303,22,amber);
    for(int i=0;i<6;i++){
        float y=353+61*i;
        rect(280,y,1040,55,rgb(0x152123,236));
        mono(training?(i%2?"II":"I"):two(i+1),302,y+16,21,amber);
        bold(training?skillName[i]:gearNames[i],358,y+12,26,paper);
        bold(training?skillInfo[i]:gearInfo[i],621,y+16,21,muted);
        bool have=training?g.trained(i):g.owns(i);
        bool locked=training && i%2 && !g.trained(i-1);
        bool enabled=!have && !locked && (training?g.save.points>0:g.save.cash>=prices[i]);
        string label=have?"Fitted":training?(locked?"Locked":"Train"):dollars(prices[i]);
        if(button({1122,y+4,184,47},label,false,enabled)){
            if(training)g.train(i);else g.buy(i);
            Save next=g.save;next.night++;store(next);
        }
    }

    if(button({280,755,352,67},training?"Headquarters":"Training   +"+num(g.save.points)))training=!training;
    mono(training?"I unlocks II":"Gear lasts this run",802,774,21,muted,.5);
    if(button({969,755,351,67},"Staff quarters",true)||IsKeyPressed(KEY_ENTER)){
        g.quarters();training=false;crossing=test?0:doorTime;cam={};
    }
}
void App::ending(){
    bool won=g.screen==Screen::Won,breach=g.screen==Screen::Eaten,fallen=g.screen==Screen::Fallen;
    if(g.freeMode){
        screenTitle("GATE 09    /    FREE MODE","OFF DUTY");
        bold(num(g.field.kills)+" copies cleared     /     "+num(g.save.rescued)+" residents rescued",282,335,32,paper);
        mono("Your story checkpoint is unchanged.",282,420,22,muted);
        if(button({280,716,361,67},"New patrol",true)||IsKeyPressed(KEY_ENTER))freePlay();
        if(button({655,716,309,67},"Return to title"))g.screen=Screen::Title;
        return;
    }
    bool endlessRun=g.field.endless;
    string name=endlessRun?"LAST STAND":fallen?"PATROL LOST":won?g.outcome():breach?"SIGNAL LOST":"DISMISSED";
    screenTitle(endlessRun?"GATE 09    /    ENDLESS":fallen?"CITY DISPATCH    /    NO RESPONSE":won?"06:00    /    DUTY COMPLETE":breach?"EMERGENCY    /    BREACH":"PAYROLL    /    NEGATIVE BALANCE",name);
    bold(endlessRun?"The last radio falls silent. The street belongs to them.":fallen?"Your street radio fell silent. Gate 9 is unmanned.":won?g.outcomeStory():breach?
         "Something outside called your name. The glass gave way.":"Your shift penalties exceeded your pay. Your pass has been revoked.",280,301,29,paper);
    bold(fallen?"Use Q when surrounded. Look for the green medical cache.":won?evidence[nights-1]:
        breach?"Close the shutter when power fails. Wait for the all-clear.":"Compare all four readings before you stamp the pass.",280,358,25,muted);
    mono(endlessRun?"DOWN   "+num(g.field.kills)+"     /     BEST   "+num(best):"CITY   "+num(g.save.infection)+"%     /     ERRORS   "+two(g.save.errors)+"     /     RESCUED   "+two(g.save.rescued),280,486,24,paper);
    head(endlessRun?num(g.field.wavesCleared)+" WAVES":dollars(g.save.cash),275,527,108,won?sea:coral);
    if(won){
        string response=g.save.secrets==3 && g.save.infection<35?
            "Lena signs off. On the tape, her sister finishes the sentence.":
            g.save.rescued>=3?"Lena reads out the convoy list. Her sister answers from the last seat.":
            "At dawn the radio rings again. Two voices ask for Lena.";
        bold(response,282,422,25,amber);
    }
    if(button({280,716,361,67},endlessRun?"Play again":won?"New shift":"Retry night",true)||IsKeyPressed(KEY_ENTER)){
        if(endlessRun)endless();
        else{begin(won || !checkpoint?Save{uint32_t(GetRandomValue(1,2147483646))}:*checkpoint,false);briefing=true;}
    }
    if(button({655,716,309,67},"Return to title"))g.screen=Screen::Title;
}
// The same punched shapes appear on the card and the two intercom transcripts.
// Different silhouettes keep the comparison readable without relying on color.
static void stops(int pattern,float x,float y,float pitch,C c){
    for(int i=0;i<3;i++,x+=pitch){
        switch((pattern>>(i*2))&3){
            case 0:DrawCircleV({x,y},10,c);break;
            case 1:rect(x-9,y-9,18,18,c);break;
            case 2:DrawTriangle({x,y-12},{x-12,y+9},{x+12,y+9},c);break;
            default:rect(x-11,y-3,22,6,c);rect(x-3,y-11,6,22,c);
        }
    }
}
void App::dispute(){
    const Visitor& v=g.person();
    const C ivory=rgb(0xe3d9b9),print=rgb(0x262b29);
    // An impossible second face at the service entrance.
    rect(1165,99,402,248,rgb(0x070d10,249));
    DrawTexturePro(scene.feed.texture,{0,0,384,-216},{1174,108,384,214},{},0,rgb(0xb3debe));
    for(int j=0;j<54;j++)rect(1174,108+j*4,384,1,alpha(ink,.33f));
    rect(1174,108,384,33,alpha(ink,.77f));
    DrawCircleV({1193,124},5,coral);
    mono("REAR DOOR   02",1211,112,20,paper,0,1);
    mono("LIVE",1542,112,19,sea,1);
    mono(v.name+"    #"+v.code,1191,301,20,paper);
    if(g.scan[Violet] || g.scan[Heat]){
        rect(1174,260,384,35,alpha(ink,.9f));
        mono(g.ready(Heat)?"Same pulse on both lines":g.ready(Violet)?"Matching UV signatures":"Comparing signals...",1191,266,20,sea);
    }
    if(!g.showPass && tween<.02f){
        rect(37,103,416,170,alpha(ink,.95f));
        rect(37,103,6,170,amber);
        mono("LAST BUS     /     ONE SEAT",62,122,21,amber);
        bold("\"That's my face at your window.\"",61,157,29,paper);
        bold("Ask both callers for the stops on the ticket.",62,212,22,muted);
    }
    if(g.scan[Radio]>0){
        float y=349;
        rect(1173,y,382,114,ivory);
        for(int j=0;j<38;j++)DrawTriangle({1173.f+j*10,y+114},{1178.f+j*10,y+120},{1183.f+j*10,y+114},ivory);
        for(int i=0;i<2;i++){
            float row=y+28+i*51;
            mono(i?"D   REAR":"A   WINDOW",1196,row-14,23,print);
            if(g.ready(Radio))stops(v.answer(!i),1386,row,55,print);
            else for(int j=0;j<36;j++)rect(1361+4*j,row-3,2,6+13*sinf(j+clock*31),print);
        }
        for(int i=0;i<44;i++)rect(1191+i*8,y+54,4,1,alpha(print,.6f));
    }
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
    rect(x+18,y+70,110,130,dark);
    DrawTexturePro(scene.photo.texture,{0,0,208,-248},{x+21,y+73,104,124},{},0,rgb(0xf4eacb));
    for(int i=0;i<30;i++)rect(x+21,y+74+i*4,104,1,alpha(dark,.2f));
    bold(v.name,x+148,y+65,37,dark);
    mono("DESTINATION",x+149,y+116,17,dark,0,1);
    mono("PASS NO.",x+403,y+116,17,dark,1,1);
    bold(v.route,x+147,y+139,30,dark);
    bold(v.code,x+402,y+139,31,dark,1);
    if(g.splitFeed()){
        rect(x+148,y+176,256,34,rgb(0xf8e9bf));
        mono("STOPS",x+157,y+181,19,dark);
        stops(v.punches,x+260,y+193,54,dark);
    }else for(int i=0;i<51;i++)rect(x+150+i*5,y+180,i%4==0?4:i%3+1,19,dark);
    rect(x+19,y+218,389,44,dark);
    string mark=v.fault==Fault::Ink?"NAT-09":"NTA-09";
    mono("MICROPRINT",x+31,y+229,19,paper,0,1);
    for(int i=0;i<4;i++)mono(mark,x+171+54*i,y+234,13,pale);
    if(g.splitFeed())return;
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
    if(g.splitFeed()){names[Admit]="WINDOW";names[Refuse]="REAR";}
    const char* keys[]={"1","2","3","4","A","D","SPACE"};
    const int keyCodes[]={KEY_ONE,KEY_TWO,KEY_THREE,KEY_FOUR,KEY_A,KEY_D,KEY_SPACE};
    bool interact=(test || crossing<=0) && !captured && !paused && !manual && !IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    P coords[Total];
    hot=-1;
    float nearest=1e9f;
    for(int i=0;i<Total;i++){
        coords[i]=project(anchors[i]);
        if(i==Lever)coords[i].y+=90*g.shutter;
        if(!interact || (i!=Lever && !g.active()) || mouse.y<78 || mouse.y>826)continue;
        if(tween>.01f && g.active() && CheckCollisionPointRec(mouse,{39,126,426,292}))continue;
        if(streetFeed() && CheckCollisionPointRec(mouse,{38,111,371,301}))continue;
        if(g.splitFeed() && CheckCollisionPointRec(mouse,{1165,99,402,g.scan[Radio]?366.f:247.f}) && i!=Lever)continue;
        int panels=(g.scan[Radio]>0)+(g.scan[Violet]>0)+(g.scan[Heat]>0);
        if(!g.splitFeed() && g.active() && CheckCollisionPointRec(mouse,{1176,126,385,103.f*panels}))continue;
        float d=Vector2Distance(coords[i],mouse);
        if(i==Lever){
            P handle=project({1.058f,1.387f-.295f*g.shutter,.509f});
            if(CheckCollisionPointRec(mouse,{handle.x-102,handle.y-51,204,102}))d=0;
            if(g.splitFeed() && CheckCollisionPointRec(mouse,{coords[i].x-96,coords[i].y+82,192,39}))d=0;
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
        float y=coords[i].y+33+(g.splitFeed() && i==Lever?49:0);
        if(y<78 || y>786 || coords[i].x<0 || coords[i].x>1600){
            if(interact && IsKeyPressed(keyCodes[i]) && g.use(i))break;
            continue;
        }
        bool selected=hot==i;
        bool enabled=g.active() || i==Lever;
        C accent=i==Admit?sea:i==Refuse || (i==Lever && g.danger())?coral:amber;
        if(i<4 && g.ready(i))accent=sea;
        if(!enabled)accent=muted;
        // A small brass number plate stays over the actual device. Only the
        // focused control, the current tutorial step and stamp choices expand.
        bool suggest=g.active() && (i==Pass?!g.showPass:i==Radio?g.showPass && !g.scan[Radio]:
                     !g.splitFeed() && i==Violet?g.ready(Radio) && !g.scan[Violet]:
                     !g.splitFeed() && i==Heat && g.ready(Violet) && !g.scan[Heat]);
        bool full=selected || suggest || i==Admit || i==Refuse || (i==Lever && g.danger());
        if(!enabled && !full && i!=Lever)continue;
        float k=i==Lever?74:34;
        float span=full?w:k+8;
        float x=std::clamp(coords[i].x-span/2,14.f,1586.f-span);
        C base=selected?accent:rgb(0x0e1618,235);
        rect(x+2,y+3,span,39,rgb(0x020405,155));
        rect(x,y,span,39,base);
        rect(x+4,y+4,k,31,selected?ink:accent);
        mono(keys[i],x+4+k*.5f,y+6,21,selected?accent:ink,.5);
        if(full)bold(names[i],x+k+(span-k)*.5f,y+5,24,selected?ink:enabled?paper:muted,.5);
        if(interact && (IsKeyPressed(keyCodes[i]) || (selected && click))){
            if(g.use(i)){click=false;break;}
        }
    }
}
void App::toolbar(){
    rect(0,0,1600,77,rgb(0x061013,218));
    logo(40,27,22,amber);
    mono("GATE 09",98,22,27,paper,0,1);
    mono(g.freeMode?"FREE MODE":"NIGHT  "+two(g.save.night)+" / 07",296,24,23,muted);
    mono("FILE  "+two(g.index+1)+" / "+two(g.line.size()),554,24,23,muted);
    bool urgent=g.phase==Phase::Inspect && g.left<=8;
    mono(g.freeMode?"OPEN":g.phase==Phase::Inspect?"00:"+two(int(ceilf(g.left))):"--:--",837,18,32,urgent?coral:amber,.5);
    mono(dollars(g.save.cash),1088,20,29,g.save.cash<0?coral:sea,1);
    if(!g.freeMode && g.phase==Phase::Inspect)rect(0,75,1600*sat(g.left/g.limit()),3,urgent?coral:amber);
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
    if(g.canRecall()){
        float u=ease((g.age-.23f)/2.65f);
        P target=project({-.09f+.57f*sinf(PI*u),1.34f,-.61f-5.8f*u});
        float radius=std::clamp(177.f/(cam.position.z+.61f+5.8f*u),38.f,83.f);
        DrawRing(target,radius,radius+3,0,360,52,coral);
        rect(target.x-77,target.y-radius-21,154,7,ink);
        rect(target.x-77,target.y-radius-21,154*sat((3.05f-g.age)/2.86f),7,coral);
        if((click && CheckCollisionPointCircle(mouse,target,radius)) || IsKeyPressed(KEY_F)){
            g.recall();click=false;
        }
    }
    if(!paused && !manual && !g.danger() && !g.closed){
        rect(1291,696,285,45,alpha(ink,.87f));
        bold("[B]  Walk cabin",1315,704,24,paper);
        if(hit({1291,696,285,45}) && click){walkCabin(false);return;}
    }
    if(g.canLeave() && !manual && !paused && (test || crossing<=0)){
        string label=g.field.interrupted?"[E]  Resume patrol":g.hasWork()?"[E]  Respond":"[E]  Leave booth";
        if(button({1291,749,285,52},label,g.hasWork())){doorClick=true;return;}
    }
    if(g.field.duo && !g.splitFeed() && g.reportTime<=0){
        rect(38,77,666,33,alpha(ink,.95f));
        mono("P2   I Pass   J Radio   K UV   L Heat   / Shutter",54,81,19,sea);
    }
    if(streetFeed())radioCall();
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
        if(!g.splitFeed() && g.speech>0 && g.ready(Radio)){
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
            string quote=g.person().memory>0?"You remember letting me in, right?":
                         g.person().memory<0?"Last time you made me walk back.":lines[g.person().style];
            float w=fonts.width(fonts.bold,quote,25)+46;
            float opacity=sat(g.speech*3);
            rect(800-w/2,425,w,47,alpha(ink,.88f*opacity));
            bold(quote,800,435,25,alpha(paper,opacity),.5);
        }
        if(tween>0)card();
        if(g.splitFeed())dispute();else results();
    }
    if(g.incident==Incident::Quiet && g.phase!=Phase::Leave){
        bool watch=g.watchIndex>=0 && g.index<=g.watchIndex && g.phase!=Phase::Clear;
        if(g.reportTime>0 || watch){
            bool current=watch && g.index==g.watchIndex;
            string text=current || g.reportTime<=0
                ?"CITY TRACE    /    Flagged pass #"+g.line[g.watchIndex].code
                :g.report;
            float w=fonts.width(fonts.bold,text,22)+40;
            rect(800-w/2,91,w,42,alpha(ink,.94f));
            bold(text,800,101,22,current?coral:sea,.5f);
        }
    }
    rect(0,827,1600,73,rgb(0x061013,233));
    string hint;
    C accent=paper;
    if(g.blackout){
        rect(0,78,1600,749,rgb(0x020508,197));
        head("GRID OFFLINE",800,352,90,amber,.5);
        hint="Backup starting    /    Inspection clock paused";
    }else if(g.danger()){
        float secs=std::max(g.threat,0.f);
        rect(0,78,1600,749,alpha(coral,.055f+.047f*sinf(clock*11)));
        rect(381,558,838,99,rgb(0x2e100b,236));
        head("POWER LOST   /   CLOSE SHUTTER",415,580,58,coral);
        mono(num(int(secs))+"."+num(int(secs*10)%10)+" s",1182,587,35,paper,1);
        hint="PRESS SPACE NOW     /     Seal the window";accent=coral;
    }else if(g.incident==Incident::Blocked){hint="IMPACT    /    Keep shutter closed until clear";accent=coral;}
    else if(g.closed && g.incident==Incident::Tail){hint="MOVEMENT    /    Keep shutter closed";accent=coral;}
    else if(g.canRecall()){hint="MIMIC    /    Click the moving ring or press F to fire through the glass";accent=coral;}
    else if(g.warning()){hint="CCTV    /    Movement detected. Close the shutter with SPACE.";accent=coral;}
    else if(g.closed){hint="ALL CLEAR    /    Press SPACE to open the shutter";accent=sea;}
    else if(g.phase==Phase::Leave){hint=g.verdict;accent=hint.find("-$")==string::npos?sea:coral;}
    else if(g.phase==Phase::Walk && g.field.interrupted)hint="Patrol paused    /    Press E to resume or keep checking passes";
    else if(g.phase==Phase::Walk)hint=g.hasWork()?"Dispatch calling    /    Press E now or keep checking passes":"Traveler approaching     /     Click desk tools or use their keys";
    else if(g.phase==Phase::Clear)hint=g.hasWork()?"Last file closed    /    Press E to finish the street call":"Waiting for tunnel clearance ...";
    else if(g.splitFeed()){
        if(!g.showPass)hint="[1]   Lift the ticket. Check the three punched stops.";
        else if(!g.scan[Radio])hint="[2]   Ask both callers to name their stops.";
        else if(!g.ready(Radio))hint="Listening to both lines...";
        else hint="Match the ticket to the call.    [A] Window     [D] Rear door";
    }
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
    const Field& f=g.field;
    bool work=g.hasWork(), trace=work && f.job==Call::Trace;
    C accent=work?amber:sea;
    rect(38,111,371,301,rgb(0x061114,232));
    rect(38,111,4,301,accent);
    DrawTexturePro(scene.feed.texture,{0,0,384,-216},{50,123,347,168},{},0,rgb(0xbddfd3));
    for(int k=0;k<42;k++)rect(50,123+4*k,347,1,alpha(ink,.34f));
    rect(50,123,347,32,alpha(ink,.82f));
    DrawCircleV({67,139},4,accent);
    mono(locations[g.save.night-1],82,128,18,paper);
    mono("HP "+num(f.health),385,128,18,f.health<35?coral:sea,1);
    rect(50,259,347,32,alpha(ink,.79f));
    mono("ARC  "+num(f.charge)+"%",63,264,18,sea);
    mono(f.charge==100?"Ready":"Correct stamp +50%",384,264,18,paper,1);
    rect(38,412,371,38,alpha(ink,.92f));
    mono("INFECTION   "+num(g.save.infection)+"%     [TAB] LOG",59,419,19,g.save.infection>=45?coral:amber);
    string title=f.interiorCase()?caseTitle[int(f.mission)]:work?(trace?"Trace passes":"Street defense"):g.traced?"Calls complete":g.defended?"Waiting for file 03":"Awaiting first crossing";
    string progress=f.interiorCase()?"":trace?num(f.contactsCleared())+"/3":work?num(f.wave)+"/"+num(f.rounds):num(g.defended+g.traced)+"/2";
    if(g.freeMode && !work){title="Open patrol";progress="";}
    bold(title,59,300,26,accent);
    mono(progress,386,300,24,accent,1);
    string detail=work?g.caseNote():g.traced?"All contacts accounted for":g.defended?"Dispatch is checking the log":"Stamp a pass or patrol early";
    if(g.freeMode && !work)detail="T Dispatch    /    F Waves";
    if(work && f.interrupted)detail=f.enemies.empty()?"Call paused at the door":num(f.enemies.size())+" mimics at the crossing";
    mono(detail,59,339,19,paper);
    mono(f.guarding()?"E   /   Escort to the bus":f.interiorCase()?"E   /   Follow amber marker":work?(trace?"Hold E near each contact":"Clear the street with UV"):"E  /  Rear door",59,373,18,muted);

}
void App::fieldHud(){
    if(g.field.offDuty()){
        auto& f=g.field;
        rect(37,38,394,87,alpha(ink,.87f));mono("STAFF QUARTERS    /    06:10",59,51,21,amber);
        bold("Night "+two(g.save.night)+" complete",59,79,27,paper);
        string hint="WASD   Walk to bed    /    Radio by the window";
        if(f.atExit())hint="[E]    Return to headquarters";
        if((f.player-Ground{2.2f,-5}).length()<2.1f)hint=f.radioHeard?"[E]    Replay message":"[E]    Log night report    +$5";
        if((f.player-Ground{-2.49f,-3.7f}).length()<2.55f)hint="[E]    Sleep until night "+two(g.save.night+1);
        rect(368,776,864,66,alpha(ink,.86f));bold(hint,800,793,26,paper,.5f);
        if(f.noteTime>0){rect(264,650,1072,61,alpha(ink,.86f));bold(f.note,800,665,24,amber,.5f);}
        if(f.sleep>0){
            float h=450*ease(f.sleep/.84f);
            rect(0,0,1600,h,BLACK);rect(0,900-h,1600,h,BLACK);
            if(f.sleep>.84f)mono("18:00    /    NIGHT "+two(g.save.night+1),800,435,28,amber,.5);
        }
        return;
    }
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
        P q=facing>.2f?project({p.x,h+elevation(f.room,p),p.z}):P{};
        if(facing<.2f || q.x<120 || q.x>1480){q.x=f.right().dot(delta)<0?112:1488;q.y=430;}
        q.y=std::clamp(q.y,151.f,691.f);
        string s=name+"  "+num(int(delta.length()+.5f))+"m";
        float w=fonts.width(fonts.mono,s,19)+20;
        rect(q.x-w*.5f,q.y-17,w,32,alpha(ink,.88f));
        mono(s,q.x,q.y-13,19,color,.5);
        DrawTriangle({q.x-6,q.y+19},{q.x,q.y+26},{q.x+6,q.y+19},color);
    };
    if(f.interiorCase() && f.enemies.empty() && !f.atObjective() && (f.portal()==f.room || (f.onSite() && !f.stageDone())))
        tag(waypoint(f.room,f.player,f.objective()),1.82f,amber,!f.onSite()?placeName[f.destination]:f.stageDone()?"EXIT":"SITE");
    else if(!f.endless && !f.atDoor() && !f.interiorCase() && f.portal()==f.room)
        tag(door,3.48f,sea,f.room==Street?"BOOTH":f.room==Canal?"GATE 09":"EXIT");
    if(!f.endless && f.finished && f.errand() && !f.raid){
        auto job=*f.errand();Ground p=f.routeTo(job.room,job.point);
        rect(36,207,455,69,alpha(ink,.85f));
        mono("[Y]  "+string(placeName[job.room])+"    "+num(f.errandsDone[f.tracked]+1)+"/3",58,213,19,sea);
        bold(job.task,58,237,22,paper);
        if(!f.nearbyJob() && f.portal()==f.room)tag(p,1.51f,sea,"JOB");
    }
    if(f.coldTime>0){
        rect(36,279,455,40,alpha(ink,.88f));
        mono("COLD DELIVERY   +$10    "+num(int(ceilf(f.coldTime)))+"s",57,286,20,amber);
    }
    if(f.atDoor()){
        rect(36,326,232,46,alpha(ink,.86f));
        bold("[E]  Enter booth",61,336,23,sea);
    }
    if(target>=0 && f.enemies.empty() && f.scanning<0)tag(f.sites[target],2.28f,amber,"#"+g.line[target].code);
    if(f.room==Street && f.medkit && f.health<=60 && !f.atKit())tag(supplies,1.4f,sea,"MED");
    auto tint=[](const Enemy& e){
        if(e.shadow)return e.frozen?sea:rgb(0xff3652);
        return e.kind==Kind::Runner?rgb(0xff699e):e.kind==Kind::Brute?amber:e.kind==Kind::Siren?rgb(0xd79aff):coral;
    };
    const Enemy* danger=nullptr;
    for(auto& e:f.enemies){
        if(e.boss()){
            rect(542,21,516,39,alpha(ink,.85f));
            mono(e.source?"THE ROOT":e.choir?"THE CHOIR":e.enraged?"WARDEN   /   ENRAGED":"WARDEN   /   WARD 12",800,26,21,paper,.5,2);
            rect(542,54,516.f*e.hp/e.maxHp,6,e.enraged?coral:amber);
        }
        if(e.windup && (!danger || e.windup<danger->windup)){
            Ground path=e.aim-e.pos;
            float u=e.kind==Kind::Runner?std::clamp((f.player-e.pos).dot(path)/std::max(.0001f,path.dot(path)),0.f,1.f):1;
            if(e.kind==Kind::Runner?(e.pos+path*u-f.player).length()<e.radius():e.areaHit(f.player))danger=&e;
        }
        Ground delta=e.pos-f.player;
        if(e.hatch){tag(e.pos,2.57f,amber,"NEST  "+num(int(ceilf(e.hatch)))+"s");continue;}
        if(e.shadow)tag(e.pos,3.12f,tint(e),e.frozen?"FROZEN":"COPY");
        if(e.boss() || f.ahead().dot(delta)<.15f || (!e.shadow && e.kind==Kind::Walker && e.hp==e.maxHp))continue;
        P q=project({e.pos.x,e.core()+elevation(f.room,e.pos)+.97f*e.scale(),e.pos.z});
        if(q.x<0 || q.x>1600 || q.y<93 || q.y>800)continue;
        C color=tint(e);
        rect(q.x-32,q.y,64,5,ink);rect(q.x-32,q.y,64.f*e.hp/e.maxHp,5,color);
        if(e.kind!=Kind::Walker){
            rect(q.x-44,q.y-23,88,23,alpha(ink,.75f));
            mono(e.kind==Kind::Runner?"RUNNER":e.kind==Kind::Siren?"SIREN":"BRUTE",q.x,q.y-22,17,color,.5,1);
        }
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
    if(f.guarding())ping(f.passenger,amber,7);
    if(!f.endless)ping(door,sea,5);
    if(f.room==Street && !f.endless){
        for(int i=Hospital;i<=Shops;i++)ping(entrance[i],muted,3);
        ping(entrance[Canal],sea,5);
    }
    if(f.room==Canal)for(int i=Street;i<=Shops;i++)ping(canalGate[i],sea,4);
    if(f.room>=Hospital && f.room<=Shops)ping(rearGate(f.room),sea,4);
    for(int j=0;j<2;j++)if(!(f.looted[f.room]&(1<<j)))ping(f.supply(j),rgb(0x4daaff),4);
    if(f.interiorCase())ping(f.objective(),amber,6);
    if(f.onSite() && f.escort)ping(f.survivor,sea,5);
    if(f.room==Street && f.medkit)ping(supplies,rgb(0x5be858),4);
    if(trace && f.mission==Case::Passes)for(int i=0;i<3;i++)if(!(f.scanned&(1<<i)))ping(f.sites[i],amber,5);
    for(auto& e:f.enemies)ping(e.pos,tint(e),e.windup?8:5);
    DrawTriangle({1456,133},{1449,151},{1463,151},WHITE);
    rect(36,37,455,111,rgb(0x081317,220));rect(36,37,5,111,amber);
    mono(f.endless?"ENDLESS   /   BEST "+num(best):(g.freeMode?string("FREE"):"NIGHT "+two(g.save.night))+"    /    "+(f.room==Street?locations[g.save.night-1]:placeName[f.room]),62,52,21,amber,0,1);
    string task;
    if(f.guarding())task="Protect "+g.line[0].name;
    else if(f.interiorCase())task=f.action();
    else if(f.raid)task="Ambush    /    "+num(f.enemies.size())+" left";
    else if(f.finished)task=f.room!=Street?(multiLevel(f.room)?(f.player.z<-46?"Second floor":f.player.z<-38?"Stairwell":"Ground floor"):"Exploring"):f.job==Call::Patrol?"Street patrol":"Sector clear";
    else if(f.delay>0)task="Wave "+num(f.wave+1)+" in "+num(int(ceilf(f.delay)))+"s";
    else if(f.wave || f.rounds)task="Wave "+num(f.wave)+(f.endless?"":" / "+num(f.rounds))+"     Hostiles  "+num(f.enemies.size());
    else if(!f.enemies.empty())task="Contain the outbreak";
    else task="Contacts  "+num(f.contactsCleared())+" / 3";
    bold(task,60,88,34,paper);
    rect(36,148,455,45,alpha(ink,.86f));
    if(f.guarding()){
        mono(f.peril?"PINNED":f.transit==Transit::Waiting?"HOLDING":"TO BUS",61,158,19,f.peril?coral:amber);
        rect(167,169,190,6,alpha(paper,.24f));rect(167,169,1.9f*f.nerve,6,f.peril?coral:sea);
        mono(num(int((f.passenger-busStop).length()))+"m",457,158,19,paper,1);
        tag(f.passenger,2.38f,f.peril?coral:amber,g.line[0].name);
    }
    else if(f.interiorCase())mono(string(caseTitle[int(f.mission)])+"   /   "+g.line[f.subject].name,61,158,19,amber);
    else if(f.endless)mono("SURVIVED    "+num(f.wavesCleared)+"  WAVES",61,158,20,sea);
    else if(target>=0){
        string record=g.admitted[target]?g.line[target].name:"Pass contact";
        mono(record+"    #"+g.line[target].code,61,158,22,amber);
    }else{
        mono("GATE 09   /   "+two(g.right+g.mistakes)+" FILES   "+dollars(g.save.cash),61,158,20,sea);
    }
    if(f.noteTime>0){
        float size=std::min(25.f,25*543/fonts.width(fonts.bold,f.note,25));
        float w=fonts.width(fonts.bold,f.note,size)+51;
        rect(800-w/2,62,w,53,rgb(0x071216,209));
        bold(f.note,800,75,size,paper,.5);
    }
    // Reticle, hit marker, scan and recharge progress.
    DrawCircleV({800,450},3,WHITE);
    float gap=10+sat(f.flashTime())*11;
    if(f.device==Emitter::Frost){
        for(int side:{-1,1})DrawRing({800,450},42,44,side<0?147:-33,side<0?213:33,20,sea);
    }else if(f.device==Emitter::Flare){
        for(int i=1;i<=3;i++)line(800-4*i,450+19*i,800+4*i,450+19*i,2,amber);
    }
    for(const auto& zone:f.zones)if((zone.center-f.player).length()<(zone.hunter?3.4f:2.7f))
        bold("PULSE    /    MOVE",800,551,27,coral,.5);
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
    const C ice=rgb(0x79eaff);
    if(f.critical)mono("CORE",800,386,18,amber,.5,2);
    if(f.arc)mono("ARC  x"+num(f.links.size()),800,355,24,ice,.5,2);
    if(danger){
        C c=tint(*danger);
        float progress=1-danger->windup/danger->warning();
        string action=danger->kind==Kind::Siren?"SIREN":danger->kind==Kind::Runner?"LUNGE":"SLAM";
        rect(652,596,296,49,alpha(ink,.89f));
        mono(action+(f.cooldown?"   /   MOVE":"   /   SPACE  DODGE"),800,607,21,c,.5);
        rect(652,641,296*progress,4,c);
    }
    if(f.dash){
        C edge=alpha(ice,.34f*sinf(PI*f.dash/.28f));
        DrawRectangleGradientH(0,0,250,900,edge,BLANK);
        DrawRectangleGradientH(1350,0,250,900,BLANK,edge);
    }
    DrawRectangleGradientV(0,736,1600,164,BLANK,rgb(0x030b10,239));
    string hint;
    if(auto action=f.interaction();!action.empty())hint=action;
    else if(f.guarding() && f.peril)hint="Get close to draw them off, or put a dome over the passenger.";
    else if(f.guarding())hint=f.transit==Transit::Waiting?"[F]   Tell them to run":"[F]   Tell them to wait     [3]   Shield the curb";
    else if(f.finisherTarget()>=0)hint="[V]   Core takedown   /   +35 arc";
    else if(f.atKit())hint="[E]  Use medical cache";
    else if(f.interiorCase() && f.enemies.empty())hint=f.action()+(f.onSite() && !f.stageDone()?"    /    Hold E at the marker":"    /    E at the door");
    else if(f.raid)hint="Escape to the exit or clear the room for a bonus";
    else if(f.finished && f.room==Canal)hint="Side doors lead to all four districts    /    Y   Cycle jobs";
    else if(f.finished && f.room!=Street)hint="Rear exit to canal    /    Y   Cycle jobs    /    N   Map";
    else if(f.finished && g.freeMode)hint="[T]   Dispatch      [F]   Waves      [E]   Interact";
    else if(f.finished)hint=f.atDoor()?(g.defended?"[F]  Extra waves":g.disputed()?"[E]  Check ticket    [F]  Skip escort and fight":"[F]  Start defense early"):"Return to the green door";
    else if(target>=0 && (f.sites[target]-f.player).length()<2.6f)hint="Hold [E]  Scan resident";
    else if(target>=0 && f.enemies.empty())hint="Approach the marked resident and hold [E]";
    else if(f.charge==100)hint="Right click or C   /   Chain lightning";
    else hint="Hit glowing cores to charge your arc";
    C hp=f.health<34?coral:sea;
    mono("HP",44,794,22,hp);
    bold(num(f.health),86,780,42,paper);
    mono(two(f.kills)+" DOWN    x"+num(f.streak),378,795,20,muted,1);
    for(int j=0;j<10;j++){
        rect(44+34*j,831,30,8,alpha(muted,.31f));
        rect(44+34*j,831,30*sat(f.health*.1f-j),8,hp);
    }
    auto ability=[&](float x,string name,float time){
        mono(name+(time>0?" "+num(int(ceilf(time)))+"s":""),x,849,19,time>0?muted:sea);
    };
    ability(44,"SPACE Dash",f.cooldown);ability(248,"Q Flash",f.pulse);
    bold(hint,800,793,24,f.charge==100 && !f.enemies.empty()?ice:paper,.5);
    mono("[1] Med "+num(f.pack[Med])+"   [2] Nova "+num(f.pack[Nova])+"   [3] Dome "+num(f.pack[Shield])+"   [TAB] Pack",800,842,18,paper,.5);
    string abilities=f.focus?"OVERDRIVE  "+num(int(ceilf(f.focus)))+"s":g.trained(Lens)?"[X] Overdrive":"R Refill   H Guide";
    if(f.dome)abilities+=(f.domePos-f.player).length()<3.5f?"    SHIELDED":"    OUTSIDE DOME";
    mono("[N] Map   [G] Cycle   "+abilities,800,757,18,sea,.5);
    if(f.finisher){
        float h=54*sinf(f.finisher*PI/.53f);
        rect(0,0,1600,h,BLACK);rect(0,900-h,1600,h,BLACK);
    }
    rect(1202,777,370,98,alpha(ink,.62f));
    mono("ARC   "+num(f.charge)+"%",1220,797,21,ice);
    bold(string(deviceNames[int(f.device)])+"  "+two(f.cells),1556,789,24,paper,1);
    for(int j=0;j<16;j++)rect(1220+21*j,831,17,8,j<f.cells?ice:alpha(muted,.26f));
    rect(1220,854,332,5,alpha(muted,.33f));
    rect(1220,854,3.32f*f.charge,5,ice);
}
}

namespace gate {
void App::floorPlan(){
    auto& f=g.field;
    if(IsKeyPressed(KEY_Y))f.cycleJob();
    rect(0,0,1600,900,rgb(0x051115,236));
    rect(108,64,5,771,amber);
    mono("GATE 09    /    MUNICIPAL SURVEY",149,69,20,amber,0,2);
    head(placeName[f.room],146,97,71,paper);
    bool high=multiLevel(f.room);
    float scale=high?8.83f:13.15f;
    auto pos=[&](Ground p){return P{488+p.x*scale,775+p.z*scale};};
    auto room=[&](float x,float z,float w,float d,C col){
        auto p=pos({x-w/2,z-d/2});rect(p.x,p.y,w*scale,d*scale,col);
    };
    auto mark=[&](Ground p,const string& name,C color){
        auto q=pos(p);DrawCircleV(q,5,color);
        if(!name.empty())mono(name,q.x,q.y-23,16,color,.5);
    };
    auto grid=rgb(0x20383e);
    room(0,f.room==Canal?-13:-17,f.room==Canal?36:20,f.room==Canal?34:42,grid);
    if(high){
        room(0,-42,4,8,grid);room(0,-57,28,22,grid);
        for(int j=0;j<2;j++){
            auto w=wings(f.room,j);room(15*w.side,w.z,10,10,grid);
        }
        mono("STAIRS",542,pos({0,-42}).y-9,17,amber);
        mono("2F",292,230,22,sea);mono("1F",292,481,22,sea);
    }
    for(auto s:structures(f.room))room(s.p.x,s.p.z,2*s.w,2*s.d,s.type==Material::Wall?paper:rgb(0x456067));
    for(int j=0;j<fixtureCount;j++)if(f.fixture(j)){
        auto s=fixtures[f.room][j];room(s.p.x,s.p.z,2*s.w,2*s.d,fragile(f.room,j)?rgb(0x966741):rgb(0x627477));
    }
    if(high)for(int j=0;j<6;j++){
        const char* ward[]={"Pharmacy","Triage","Surgery","Ward 21","Radiology","Ward 23"};
        auto w=wings(f.room,j);
        auto p=pos({w.side*(j<2?15.f:8.f),w.z});
        mono(f.room==Hospital?ward[j]:num(j<2?101+j:199+j),p.x,p.y-21,15,paper,.5);
    }
    if(!f.endless){
        if(f.room==Street){
            for(int i=Hospital;i<=Shops;i++)mark(entrance[i],placeName[i],sea);
            mark(entrance[Canal],"Canal",sea);
        }
        if(f.room==Canal)for(int i=1;i<=Shops;i++)mark(canalGate[i],placeName[i],sea);
        if(f.room>=Hospital && f.room<=Shops)mark(rearGate(f.room),"Canal",sea);
        mark(door,f.room==Street?"Booth":f.room==Canal?"Gate 09":"Exit",sea);
        if(f.errand() && f.errand()->room==f.room)mark(f.errand()->point,"",amber);
        if(f.interiorCase())mark(f.objective(),"",amber);
    }
    for(int j=0;j<2;j++)if(!(f.looted[f.room]&(1<<j)))mark(f.supply(j),"",rgb(0x53a4ff));
    auto agent=[&](const Agent& a,C color){
        auto q=pos(a.player);
        DrawCircleV(q,8,color);
        line(q.x,q.y,q.x+a.ahead().x*20,q.y+a.ahead().z*20,4,color);
    };
    if(f.duo)agent(f.partner,coral);
    agent(f,WHITE);
    mono("NEIGHBORHOOD CALLS",860,151,23,amber,0,2);
    const char* names[]={"Cold chain","The spare key","Lights on the water"};
    for(int i=0;i<3;i++){
        int n=f.errandsDone[i];float y=210+119*i;
        auto color=n==3?muted:i==f.tracked?amber:paper;
        rect(860,y,595,104,rgb(0x12282e));rect(860,y,4,104,color);
        bold(names[i],886,y+12,27,color);mono(n==3?"CLOSED":num(n+1)+" / 3",1423,y+17,20,color,1);
        if(n<3){
            auto task=errands[i][n];
            mono(string(placeName[task.room])+"  /  "+task.task,886,y+59,19,paper);
        }else mono(errands[i][2].result,886,y+59,18,muted);
    }
    bold("Canal Square links all four districts.",860,589,25,paper);
    mono("Use the rear doors or the north end of Gate 09.",860,632,20,muted);
    mono("Blue   Supplies       Amber   Objective",860,670,19,muted);
    mono("N   Close map          Y   Change tracked call",860,772,21,sea);
}
}
