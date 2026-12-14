#include "app.hpp"
#include "../tests/patrol.hpp"
#include <fstream>
#include <cstdlib>
#include <iostream>

namespace gate {
void App::load(){
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280,720,"Gate 9");
    SetWindowMinSize(960,540);SetExitKey(KEY_NULL);SetTargetFPS(test?0:60);
    fonts.load();scene.load(fonts);canvas=LoadRenderTexture(1600,900);
    SetTextureFilter(canvas.texture,TEXTURE_FILTER_BILINEAR);
    audio.load();
    if(test)path="build";
    else{
#if defined(_WIN32)
        const wchar_t* local=_wgetenv(L"LOCALAPPDATA");
        if(!local || !*local){saveError=true;return;}
        path=std::filesystem::path(local)/"Gate 9";
#elif defined(__APPLE__)
        const char* home=std::getenv("HOME");
        if(!home || !*home){saveError=true;return;}
        path=std::filesystem::path(home)/"Library/Application Support/Gate 9";
#else
        const char* data=std::getenv("XDG_DATA_HOME");
        const char* home=std::getenv("HOME");
        if(data && *data=='/')path=std::filesystem::path(data)/"gate9";
        else if(home && *home)path=std::filesystem::path(home)/".local/share/gate9";
        else {saveError=true;return;}
#endif
    }
    std::error_code ec;
    std::filesystem::create_directories(path,ec);
    if(ec){path.clear();saveError=true;return;}
    path/=test?"smoke-checkpoint.txt":"shift.txt";
    if(test)return;
    auto file=path;file+=".profile";
    std::ifstream profile(file);
    string tag;int badges,score;
    if(profile>>tag>>badges>>score && tag=="G9P" && badges>=0 && badges<64 && score>=0){
        medals=badges;best=score;
    }
    restore();
}
void App::restore(){
    checkpoint.reset();
    Save s;std::ifstream in(path);string tag;
    if(!(in>>tag>>s.seed>>s.night>>s.cash>>s.gear>>s.errors>>s.scares))return;
    if(tag=="G9v2"){
        if(!(in>>s.infection>>s.welcomed>>s.refused>>s.skills>>s.points>>s.rescued>>s.secrets>>s.clues))return;
        for(auto& item:s.stock)if(!(in>>item) || item<0 || item>5)return;
    }else if(tag=="G9v1" && s.night>=1 && s.night<=3){
        s.clues=(1<<(s.night-1))-1;s.points=s.night-1;
    }else return;
    if(s.night<1 || s.night>nights || s.cash<0 || s.cash>2000 || s.gear<0 || s.gear>=1<<GearCount ||
       s.errors<0 || s.errors>49 || s.scares<0 || s.scares>49 || s.infection<0 || s.infection>100 ||
       s.welcomed<0 || s.refused<0 || (s.welcomed|s.refused)>=1<<20 || s.skills<0 || s.skills>=1<<Skills ||
       s.points<0 || s.points>7 || s.rescued<0 || s.rescued>nights+3 || s.secrets<0 || s.secrets>3 || s.clues<0 || s.clues>127)return;
    checkpoint=s;
}
void App::record(){
    if((medals|g.awards)==medals && best>=g.field.wavesCleared)return;
    medals|=g.awards;best=std::max(best,g.field.wavesCleared);
    if(path.empty())return;
    auto file=path;file+=".profile";
    auto tmp=file;tmp+=".tmp";
    std::ofstream out(tmp);out<<"G9P "<<medals<<' '<<best<<'\n';out.close();
    std::error_code ec;
    if(out)std::filesystem::rename(tmp,file,ec);
    if(!out || ec)saveError=true;
}
void App::store(Save s){
    checkpoint=s;
    if(path.empty())return;
    auto temp=path;temp+=".tmp";
    std::ofstream out(temp);
    out<<"G9v2 "<<s.seed<<' '<<s.night<<' '<<s.cash<<' '<<s.gear<<' '<<s.errors<<' '<<s.scares<<' '
       <<s.infection<<' '<<s.welcomed<<' '<<s.refused<<' '<<s.skills<<' '<<s.points<<' '<<s.rescued<<' '
       <<s.secrets<<' '<<s.clues;
    for(int n:s.stock)out<<' '<<n;
    out<<'\n';out.close();
    std::error_code ec;
    if(out)std::filesystem::rename(temp,path,ec);
    saveError=!out || bool(ec);
}
void App::begin(Save s,bool write){
    walking=briefing=false;
    chapterStart=s;
    if(write)store(s);
    g.begin(s,medals);g.setDuo(twoPlayers);notebook=training=false;paused=manual=doorClick=false;crossing=rise=0;zoom=yaw=pitch=tween=entry=0;
}
void App::endless(){
    g.survival(uint32_t(GetRandomValue(1,2147483646)),medals);
    g.setDuo(twoPlayers);walking=briefing=false;
    paused=manual=notebook=doorClick=false;
    crossing=rise=0;cam={};
}
void App::close(){
    if(captured)EnableCursor();
    audio.close();UnloadRenderTexture(canvas);scene.close();fonts.close();CloseWindow();
}
void App::syncCursor(){
    bool grab=g.screen==Screen::Duty && (g.deployed || walking) && !briefing && !paused && !manual && !notebook && !atlas && !test;
    if(grab==captured)return;
    if(grab)DisableCursor();else EnableCursor();
    captured=grab;click=false;
}
bool App::streetFeed()const{
    return g.screen==Screen::Duty && !walking && !briefing && !g.deployed && !g.splitFeed() && g.incident==Incident::Quiet &&
        !(tween>0 && g.phase==Phase::Inspect && !g.closed) && !paused && !manual;
}
void App::update(const Input* scripted){
    float scale=std::min(GetScreenWidth()/1600.f,GetScreenHeight()/900.f);
    scale=std::max(.01f,scale);
    viewport={(GetScreenWidth()-1600*scale)*.5f,(GetScreenHeight()-900*scale)*.5f,1600*scale,900*scale};
    mouse=(GetMousePosition()-P{viewport.x,viewport.y})/scale;
    dt=std::min(GetFrameTime(),.075f);
    hover=false;click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if((IsKeyPressed(KEY_F2) || (IsGamepadAvailable(0) && IsGamepadButtonPressed(0,GAMEPAD_BUTTON_MIDDLE_RIGHT)))
        && (g.screen==Screen::Title || (g.screen==Screen::Duty && !g.field.offDuty())))join();
    if(IsKeyPressed(KEY_F11))ToggleBorderlessWindowed();
    if(IsKeyPressed(KEY_M))audio.muted=!audio.muted;
    if(IsKeyPressed(KEY_ESCAPE)){
        if(atlas)atlas=false;
        else if(briefing){briefing=false;g.screen=Screen::Title;}
        else if(notebook)notebook=false;
        else if(manual)manual=false;
        else if(g.screen==Screen::Duty)paused=!paused;
        else if(g.screen==Screen::Title)quit=true;
    }
    if(!paused && !manual && !notebook && g.deployed && !g.field.offDuty() && g.screen==Screen::Duty && IsKeyPressed(KEY_N))atlas=!atlas;
    if(!atlas && !briefing && IsKeyPressed(KEY_TAB) && !manual && !paused && (g.screen==Screen::Duty || g.screen==Screen::Title))
        notebook=!notebook;
    if(!atlas && !briefing && !notebook && IsKeyPressed(KEY_H) && (g.screen==Screen::Title || g.screen==Screen::Duty)){
        manual=!manual;fieldGuide=g.deployed && g.screen==Screen::Duty;
    }
    if(!IsWindowFocused() && !test && g.screen==Screen::Duty)paused=true;
    bool duty=g.screen==Screen::Duty;
    bool previous=captured;
    syncCursor();
    bool changed=previous!=captured;
    // Route E exactly once, according to where the frame started. Rendering
    // the desk after a return must never reinterpret that press as an exit.
    const bool wasOutside=g.deployed;
    const bool interact=scripted?scripted->pressed:IsKeyPressed(KEY_E);
    bool leave=interact || doorClick;
    doorClick=false;
    const bool running=!briefing && !paused && !manual && !notebook && !atlas;
    const bool inDoor=crossing>0;
    if(running){
        clock+=dt;entry+=dt;
        if(crossing>0){
            float before=crossing;
            crossing=std::max(0.f,crossing-dt);
            for(float mark:{.61f,.29f})if(before>=mark && crossing<mark)g.cue(Step);
        }
        rise=std::max(0.f,rise-dt);
    }
    if(running && !inDoor){
        if(duty && wasOutside && (!test || scripted)){
            Input i;
            i.forward=int(IsKeyDown(KEY_W))-int(IsKeyDown(KEY_S));
            i.side=int(IsKeyDown(KEY_D))-int(IsKeyDown(KEY_A));
            P delta=(changed || crossing>.16f)?P{}:GetMouseDelta();
            i.lookX=delta.x*.0025f;i.lookY=-delta.y*.0025f;
            i.sprint=IsKeyDown(KEY_LEFT_SHIFT)||(!g.field.duo && IsKeyDown(KEY_RIGHT_SHIFT));
            i.fire=!changed && crossing<=.16f && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            i.interact=IsKeyDown(KEY_E);i.pressed=interact;
            i.vent=IsKeyPressed(KEY_R);i.burst=IsKeyPressed(KEY_Q);
            i.dash=IsKeyPressed(KEY_SPACE);
            i.chain=IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_C);
            i.focus=IsKeyPressed(KEY_X);i.finish=IsKeyPressed(KEY_V);
            for(int slot=0;slot<Items;slot++)if(IsKeyPressed(KEY_ONE+slot))i.item=slot;
            Place before=g.field.room;
            i.again=IsKeyPressed(KEY_F);
            i.contract=IsKeyPressed(KEY_T);i.track=IsKeyPressed(KEY_Y) || (!g.field.duo && IsKeyPressed(KEY_J));
            float wheel=GetMouseWheelMove();
            i.cycle=IsKeyPressed(KEY_G) || wheel<0?1:wheel>0?-1:0;
            int cash=g.save.cash;
            g.patrol(dt,scripted?*scripted:i,g.field.duo?partnerInput():Input{});
            if(before==Quarters && cash!=g.save.cash){
                Save next=g.save;next.night++;store(next);
            }
            if(g.field.sleep>=1.65f){
                Save next=g.save;next.night++;begin(next);briefing=!test;cam={};return;
            }
            if(before!=g.field.room)crossing=test?0:doorTime;
            click=false;
        }else if(duty && !wasOutside && (walking || IsKeyPressed(KEY_B) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_S)) && !g.danger()){
            walkCabin(interact);
        }else if(duty && !wasOutside && leave && g.canLeave()){
            g.deploy();
        }else if(duty && !wasOutside){
            if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)){
                P delta=GetMouseDelta();
                yaw=std::clamp(yaw+delta.x*.002f,-.66f,.66f);
                pitch=std::clamp(pitch-delta.y*.002f,-.55f,.51f);
            }
            zoom=std::clamp(zoom+GetMouseWheelMove()*2.8f,0.f,26.f);
            if(IsKeyPressed(KEY_R) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE))zoom=pitch=yaw=0;
            if(g.field.duo && !test){
                const int keys[]={KEY_I,KEY_J,KEY_K,KEY_L,KEY_SLASH};
                const int buttons[]={GAMEPAD_BUTTON_RIGHT_FACE_DOWN,GAMEPAD_BUTTON_RIGHT_FACE_LEFT,
                    GAMEPAD_BUTTON_RIGHT_FACE_UP,GAMEPAD_BUTTON_RIGHT_FACE_RIGHT,GAMEPAD_BUTTON_LEFT_TRIGGER_1};
                for(int k=0;k<5;k++)if(IsKeyPressed(keys[k]) ||
                    (IsGamepadAvailable(0) && IsGamepadButtonPressed(0,buttons[k])))g.use(k==4?Lever:k);
            }
            g.tick(dt);
            if(g.danger())zoom=pitch=yaw=0;
            tween=std::clamp(tween+dt*(g.showPass && g.phase==Phase::Inspect?5:-7),0.f,1.f);
            if(g.screen==Screen::Shop){Save next=g.save;next.night++;store(next);}
        }
    }
    if(!g.freeMode)record();
    if(wasOutside!=g.deployed){
        walking=false;
        syncCursor();
        click=false;entry=0;zoom=yaw=pitch=0;cam={};rise=0;crossing=test?0:doorTime;
    }
    if(g.deployed && (duty || g.screen==Screen::Fallen)){
        cam=fieldCamera(g.field);
        if(g.field.sleep){
            float k=ease(g.field.sleep/.84f);
            cam.position=Vector3Lerp(cam.position,{-2.45f,1.21f,-3.77f},k);
            cam.target=cam.position+v(0,-.31f+k*1.2f,-1.f);
        }
    }else if(walking && duty){
        V eye{cabin.x,1.62f+.019f*sinf(pace),cabin.z};
        cam={eye,eye+v(sinf(yaw)*cosf(pitch),sinf(pitch),-cosf(yaw)*cosf(pitch)),Y,68,CAMERA_PERSPECTIVE};
    }else if(g.screen==Screen::Title || g.screen==Screen::Won || g.screen==Screen::Fired || g.screen==Screen::Shop){
        V eye={-.22f+.08f*sinf(clock*.27f),1.40f,6.41f};
        cam={eye,eye+v(-.198f,.037f,-1.f),Y,52,CAMERA_PERSPECTIVE};
    }else{
        float wobble=g.noise*.034f;
        V eye={wobble*sinf(clock*59),1.55f+.003f*sinf(clock*1.7f),1.767f+.15f*(1-ease(entry))};
        float p=pitch-.213f+wobble*sinf(clock*68);
        V dir={sinf(yaw)*cosf(p),sinf(p),-cosf(yaw)*cosf(p)};
        float k=1-expf(-dt*14);
        if(cam.position.z>3 || cam.fovy<=0 || test || rise>0)k=1;
        V aim=Vector3Lerp(cam.target-cam.position,dir,k);
        cam={eye,eye+aim,Y,mix(cam.fovy,56-zoom,k),CAMERA_PERSPECTIVE};
    }
    if(rise>0 && duty && !g.deployed && seatFrom.fovy>0){
        float u=ease(1-rise/.42f);
        V start=Vector3Normalize(seatFrom.target-seatFrom.position);
        V end=Vector3Normalize(cam.target-cam.position);
        float from=atan2f(start.x,-start.z);
        float heading=from+u*remainderf(atan2f(end.x,-end.z)-from,2*PI);
        float tilt=mix(asinf(std::clamp(start.y,-1.f,1.f)),asinf(std::clamp(end.y,-1.f,1.f)),u);
        V aim=v(sinf(heading)*cosf(tilt),sinf(tilt),-cosf(heading)*cosf(tilt));
        cam.position=Vector3Lerp(seatFrom.position,cam.position,u)+Y*(.05f*sinf(u*PI));
        cam.target=cam.position+aim;cam.fovy=mix(seatFrom.fovy,cam.fovy,u);
    }
}
void App::render(){
    bool outside=g.screen!=Screen::Duty && g.screen!=Screen::Eaten && g.screen!=Screen::Fallen;
    if(g.screen==Screen::Duty && !g.deployed && tween>0)scene.photograph(g.person().style);
    bool split=g.deployed && !g.field.offDuty() && g.field.duo && g.screen==Screen::Duty;
    scene.passage=g.screen==Screen::Duty?crossing/doorTime:0;
    if(split){
        scene.draw(g,clock,arrival(cam),false,false,0);
        scene.draw(g,clock,arrival(fieldCamera(g.field.partner)),false,false,1);
    }else scene.draw(g,clock,arrival(cam),outside);
    scene.passage=0;
    if(!outside && g.warning())scene.draw(g,clock,Camera{{1.55f,3.2f,0},{0,1,-4},Y,55,CAMERA_PERSPECTIVE},false,true);
    else if(!outside && !g.deployed && g.splitFeed()){
        scene.draw(g,clock,Camera{{.49f,1.88f,.16f},{0,1.52f,-1.25f},Y,33,CAMERA_PERSPECTIVE},false,true);
    }else if(streetFeed()){
        const auto& f=g.field;
        V eye={-1.75f,3.65f,3.36f},aim={0,1,-11};
        if(f.nearest()>=0){auto p=f.sites[f.nearest()];aim={p.x,1,p.z};}
        if(!f.enemies.empty()){auto p=f.enemies.front().pos;aim={p.x,1,p.z};}
        scene.draw(g,clock,Camera{eye,aim,Y,49,CAMERA_PERSPECTIVE},false,true);
    }
    BeginTextureMode(canvas);ClearBackground(BLACK);
    if(split){
        for(int id=0;id<2;id++)scene.composite({800.f*id,0,800,900},0,id);
    }else scene.composite({0,0,1600,900},outside?0:g.deployed?g.field.damage*.17f:g.noise+(g.danger()?.17f:0));
    if(atlas)floorPlan();
    else if(briefing)chapter();
    else if(notebook)journal();
    else if(manual)guide();
    else if(paused)pause();
    else switch(g.screen){
        case Screen::Title:title();break;
        case Screen::Duty:
            if(crossing>0 || rise>0)break;
            if(split){splitHud(0);splitHud(1);rect(798,0,4,900,ink);}
            else if(g.deployed)fieldHud();
            else if(walking)cabinHud();
            else hud();
            break;
        case Screen::Shop:shop();break;
        default:ending();break;
    }
    if(saveError)mono("Checkpoint unavailable on disk",800,872,18,coral,.5);
    EndTextureMode();
    BeginDrawing();ClearBackground(BLACK);
    DrawTexturePro(canvas.texture,{0,0,1600,-900},viewport,{},0,WHITE);
    EndDrawing();
    syncCursor();
    if(!captured)SetMouseCursor(hover?MOUSE_CURSOR_POINTING_HAND:MOUSE_CURSOR_DEFAULT);
    audio.update(g,paused||manual||notebook||atlas,test);
}
void App::frame(){update();render();}
void App::demo(int shot){
    const char* labels[]={"title","duty","permit","scans","attack","shop","manual","won","camera","shut","pause","lost"};
    if(shot==1){begin({42});g.tick(4);entry=4;}
    if(shot==2){g.use(Pass);tween=1;g.tick(1);}
    if(shot==3){g.use(Radio);g.use(Violet);g.use(Heat);g.tick(2);}
    if(shot==4){g.line[0].fault=Fault::Cold;g.use(Admit);g.tick(6.45f);g.tick(1);}
    if(shot==5){g.screen=Screen::Shop;g.save.cash=65;g.right=4;g.mistakes=1;}
    if(shot==6)manual=true;
    if(shot==7){manual=false;g.save.night=7;g.screen=Screen::Won;}
    if(shot==8){begin({42,2,120,1});g.tick(4);g.line[0].fault=Fault::Cold;g.use(Admit);g.tick(2);entry=4;}
    if(shot==9){g.use(Lever);g.tick(4.5f);}
    if(shot==10)paused=true;
    if(shot==11){paused=false;g.use(Lever);g.tick(.6f);g.tick(3);}
    for(int i=0;i<2;i++)frame();
    TakeScreenshot(("build/"+string(labels[shot])+".png").c_str());
}
}
int main(int argc,char** argv){
    using namespace gate;
    App app;
    const bool textTest=argc==2 && string(argv[1])=="--text-test";
    app.test=textTest || (argc==2 && string(argv[1])=="--smoke");
    SetTraceLogLevel(LOG_WARNING);
    app.load();
    if(app.test){
        if(!textTest)for(int i=0;i<12;i++)app.demo(i);
        auto shot=[&](const char* name){
            app.frame();app.frame();
            TakeScreenshot(("build/"+string(name)+".png").c_str());
        };
        auto doorPress=[&](){
            Input e;e.pressed=e.interact=true;
            app.update(&e);app.render();
        };
        auto verifyReturn=[&](){
            doorPress();
            if(app.g.deployed || app.doorClick)std::exit(13);
            Input held;held.interact=true;
            app.update(&held);app.render();
            if(app.g.deployed)std::exit(14);
        };
        if(!app.fonts.legible())return 22;
        app.begin({42});app.g.tick(4);app.g.use(Pass);app.tween=1;app.g.use(Radio);
        app.g.tick(1.6f);shot("last-bus");
        if(textTest){
            app.begin({42,2});app.g.tick(4);app.entry=4;app.frame();
            for(int id:{Radio,Violet,Heat}){
                // Present twice so the front and back buffers agree at capture.
                for(int frame=0;frame<2;frame++){
                    app.update();app.mouse=app.project(anchors[id]);app.render();
                }
                if(app.hot!=id)return 23;
                TakeScreenshot(("build/label-"+std::to_string(id)+".png").c_str());
            }
            std::cout<<"Embedded fonts and three instrument labels passed.\n";
            app.close();return 0;
        }
        app.g.decide(app.g.person().clean());app.g.tick(3.5f);app.g.deploy();
        app.g.patrol(2.1f,{});
        for(int i=0;i<42;i++)app.g.patrol(.03f,{});
        shot("crossing");
        float frozenAt=app.g.field.clock;
        app.crossing=.83f;shot("lock");doorPress();
        if(!app.g.deployed || app.g.field.clock!=frozenAt)return 27;
        app.crossing=.58f;shot("threshold");app.crossing=0;
        verifyReturn();
        app.crossing=.58f;shot("return");doorPress();
        if(app.g.deployed)return 28;
        app.begin({42});app.briefing=true;shot("chapter");
        app.freePlay();app.yaw=PI;app.cabin={0,1.78f};shot("cabin");
        app.cabin={0,4.04f};doorPress();
        if(!app.g.deployed || app.walking)return 25;
        app.g.spawn({-.81f,-1.91f},Kind::Walker);
        app.g.spawn({.92f,-2.52f},Kind::Brute);
        app.g.spawn({2.47f,-1.84f},Kind::Runner);
        app.g.spawn({-2.67f,-3.35f},Kind::Siren);
        app.g.field.noteTime=0;app.g.field.device=Emitter::Frost;
        app.g.field.pitch=-.13f;shot("infected");
        app.join();app.g.field.partner.device=Emitter::Flare;
        app.g.field.partner.yaw=-.39f;shot("duo");
        Input attack;attack.fire=true;
        app.g.patrol(.03f,attack,attack);
        for(int k=0;k<4;k++)app.g.patrol(.03f,{});
        shot("volley");
        app.join();verifyReturn();app.restore();
        if(!app.checkpoint || app.checkpoint->seed!=42 || app.checkpoint->night!=1)return 26;
        app.begin({77});doorPress();verifyReturn();
        app.begin({77,3});app.g.index=1;
        shot("dispatch");
        app.g.deploy();
        app.g.patrol(2.1f,{});
        for(int i=0;i<62;i++)app.g.patrol(.03f,{});
        shot("warning");
        for(int i=0;i<24;i++)app.g.patrol(.03f,{});
        shot("field");verifyReturn();shot("resumed");
        doorPress();if(!app.g.deployed || app.g.field.enemies.empty())return 15;
        app.g.field.yaw=PI;app.g.field.player={0,-3.9f};
        shot("door");
        app.g.field.yaw=0;app.g.field.player={0,1.6f};app.g.field.charge=100;
        Input arc;arc.chain=true;app.update(&arc);
        if(app.g.field.links.size()<2 || app.g.field.charge)return 16;
        shot("lightning");
        Input dodge;dodge.dash=true;dodge.side=1;app.update(&dodge);
        if(!app.g.field.dash)return 17;
        shot("dash");
        app.begin({77,3});app.g.index=1;app.g.deploy();
        auto& arena=app.g.field;
        arena.delay=0;arena.wave=2;arena.noteTime=0;
        app.g.nextWave();
        for(int i=0;i<102;i++)app.g.patrol(.03f,{});
        shot("warden");
        app.begin({77,1});app.g.defended=true;app.g.index=3;
        shot("city-call");
        app.g.deploy();app.g.field.player={-4.4f,-10.86f};
        Input scan;scan.interact=true;scan.lookX=-.262f;
        app.g.patrol(.46f,scan);shot("scan");
        scan.lookX=0;app.g.patrol(.58f,scan);
        Input fire;fire.fire=true;app.g.patrol(.04f,fire);shot("outbreak");
        if(app.g.field.enemies.empty() || app.g.field.cells!=15)return 10;
        app.fieldGuide=true;app.manual=true;shot("field-guide");
        // Exercise the same projected hit areas used by the left mouse button.
        auto clickAt=[&](P point){
            app.update();app.mouse=point;app.click=true;app.render();
            if(app.click){
                std::cerr<<"Unhandled click at "<<point.x<<", "<<point.y<<"\n";
                std::exit(4);
            }
        };
        auto toolClick=[&](int id){
            auto p=app.project(anchors[id]);
            clickAt({p.x,p.y+53+(id==Lever?90*app.g.shutter:0)});
        };
        app.begin({77});
        clickAt({1430,772});app.frame();
        if(!app.g.deployed || app.g.field.job!=Call::Patrol)return 12;
        verifyReturn();
        app.begin({77});
        app.g.index=3;app.g.defended=true;app.g.deploy();
        app.g.field.mission=Case::Rescue;app.g.field.destination=Hospital;
        app.g.field.sites[0]=caseSites[Hospital][3];
        const char* shots[]={"street","hospital","flats","metro","shops","archive","vault"};
        for(int i=Hospital;i<=Vault;i++){
            app.g.travel(Place(i));app.g.field.player={0,.15f};app.g.field.yaw=0;app.g.field.noteTime=0;
            if(i<=Shops){
                app.g.field.destination=Place(i);app.g.field.sites[0]=caseSites[i][3];
            }else app.g.field.finished=true;
            shot(shots[i]);
        }
        auto viewRoom=[&](Place p,Ground point,float yaw,const char* name){
            auto& f=app.g.field;f.room=p;f.player=point;f.yaw=yaw;f.pitch=-.09f;f.finished=true;
            shot(name);
        };
        viewRoom(Hospital,{-.75f,-33},0,"stairs");
        app.atlas=true;shot("map");app.atlas=false;
        viewRoom(Hospital,{0,-50},-.45f,"upper");
        viewRoom(Hospital,{-10,-13},-1.57f,"pharmacy");
        viewRoom(Flats,{3,-63},1.57f,"flat204");
        viewRoom(Canal,{0,1},0,"canal");
        app.notebook=true;shot("journal");app.notebook=false;
        app.g.screen=Screen::Title;app.notebook=true;shot("record");app.notebook=false;
        app.begin({37,5});app.g.index=1;app.g.deploy();app.g.field.wave=2;app.g.field.delay=0;
        app.g.nextWave();
        for(int i=0;i<72;i++)app.g.patrol(.03f,{});
        shot("choir");
        app.g.field.enemies.clear();
        app.g.field.nestDue=true;
        app.g.patrol(.02f,{});
        app.g.field.yaw=.74f;
        shot("nest");
        app.begin({33,7});app.g.index=3;app.g.defended=true;app.g.deploy();app.g.travel(Metro);
        app.g.field.player={0,-12};app.g.field.stage=2;
        app.g.spawn({0,-19},Kind::Brute);
        app.g.field.enemies.back().warden=app.g.field.enemies.back().source=true;
        app.g.patrol(.1f,{});shot("root");
        auto campaign=app.checkpoint.value();
        app.endless();app.g.patrol(2.1f,{});shot("endless");
        app.restore();
        if(!app.checkpoint || app.checkpoint->night!=campaign.night || app.checkpoint->seed!=campaign.seed)return 20;
        {std::ofstream legacy(app.path);legacy<<"G9v1 17 3 123 7 1 0";}
        app.restore();
        if(!app.checkpoint || app.checkpoint->night!=3 || app.checkpoint->gear!=7 || app.checkpoint->clues!=3)return 21;
        Save rescueRun{77,7};rescueRun.rescued=8;app.store(rescueRun);app.restore();
        if(!app.checkpoint || app.checkpoint->rescued!=8)return 24;
        app.begin({43,2});app.g.tick(4);app.g.line[0].fault=Fault::Cold;
        app.g.use(Admit);app.g.tick(.6f);shot("intercept");
        clickAt(app.project(app.scene.visitor+Y*1.34f));
        if(!app.g.recalled)return 31;
        app.begin({77});
        for(int n=1;n<=nights;n++){
            for(size_t i=0;i<app.g.line.size();i++){
                if(app.g.incident==Incident::Tail){
                    app.g.tick(3.1f);app.frame();toolClick(Lever);
                    app.g.tick(.5f);app.frame();app.g.tick(2.1f);
                    toolClick(Lever);
                }
                if(app.g.call()!=Call::Patrol){
                    app.frame();
                    clickAt({1430,772});app.frame();
                    if(!app.g.deployed)return 9;
                    for(int step=0;step<3000 && app.g.deployed;step++){
                        auto controls=pilot(app.g.field);
                        if(controls.pressed && app.g.field.atDoor())verifyReturn();
                        else app.g.patrol(.033f,controls);
                        if(step%90==0)app.frame();
                    }
                    if(app.g.deployed || app.g.screen!=Screen::Duty)return 11;
                }
                app.g.tick(3.5f);if(app.g.blackout>0)app.g.tick(2.7f);
                app.entry=4;app.frame();
                for(int tool=0;tool<=Heat;tool++){
                    if(tool==Heat && app.g.owns(Scanner))continue;
                    toolClick(tool);
                }
                app.g.tick(1.6f);app.frame();
                for(int i=0;i<=Heat;i++)if(!app.g.ready(i)){std::cerr<<"Tool "<<i<<" failed on night "<<n<<" at file "<<app.g.index<<"\n";return 5;}
                toolClick(app.g.person().clean()?Admit:Refuse);app.g.tick(3.3f);
            }
            app.g.tick(.1f);app.frame();
            if(n<nights){
                clickAt({1200,380.f+61*(n%GearCount)});
                if(!app.g.owns(n%GearCount))return 2;
                clickAt({405,785});
                if(n==1)shot("training");
                clickAt({1200,380.f+61*(n-1)});
                if(!app.g.trained(n-1))return 19;
                app.restore();
                if(!app.checkpoint || app.checkpoint->night!=n+1 ||
                    app.checkpoint->skills!=app.g.save.skills || app.checkpoint->clues!=app.g.save.clues || app.checkpoint->stock!=app.g.save.stock || app.checkpoint->gear!=app.g.save.gear || app.checkpoint->cash!=app.g.save.cash)return 7;
                Game resumed;resumed.begin(*app.checkpoint);
                clickAt({1100,777});
                if(!app.g.field.offDuty())return 29;
                if(n==1)shot("quarters");
                app.g.field.player={-1.f,-3.4f};doorPress();
                if(!app.g.field.sleep)return 30;
                app.g.field.sleep=1.7f;
                Input empty;app.update(&empty);
                if(app.g.save.night!=n+1)return 6;
                for(size_t j=0;j<resumed.line.size();j++){
                    const auto &a=resumed.line[j],&b=app.g.line[j];
                    if(a.code!=b.code || a.name!=b.name || a.fault!=b.fault)return 8;
                }
            }
        }
        if(app.g.screen!=Screen::Won || app.g.save.errors)return 3;
        shot("final");
        std::cout<<"Rendered seven-night campaign, door transitions, projected clicks and checkpoint reloads passed. Audio device: "<<(app.audio.enabled?"ready":"unavailable")<<"\n";
    }else while(!WindowShouldClose() && !app.quit)app.frame();
    app.close();
}
