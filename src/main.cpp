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
    restore();
}
void App::restore(){
    checkpoint.reset();
    Save s;std::ifstream in(path);string tag;
    if(in>>tag>>s.seed>>s.night>>s.cash>>s.gear>>s.errors>>s.scares &&
        tag=="G9v1" && s.night>=1 && s.night<=3 && s.cash>=0 && s.cash<=400 &&
        s.gear>=0 && s.gear<=15 && s.errors>=0 && s.errors<=18 && s.scares>=0 && s.scares<=18)
        checkpoint=s;
}
void App::store(Save s){
    checkpoint=s;
    if(path.empty())return;
    auto temp=path;temp+=".tmp";
    std::ofstream out(temp);
    out<<"G9v1 "<<s.seed<<' '<<s.night<<' '<<s.cash<<' '<<s.gear<<' '<<s.errors<<' '<<s.scares<<'\n';
    out.close();
    std::error_code ec;
    if(out)std::filesystem::rename(temp,path,ec);
    saveError=!out || bool(ec);
}
void App::begin(Save s){
    store(s);g.begin(s);paused=manual=doorClick=false;crossing=0;zoom=yaw=pitch=tween=entry=0;
}
void App::close(){
    if(captured)EnableCursor();
    audio.close();UnloadRenderTexture(canvas);scene.close();fonts.close();CloseWindow();
}
void App::syncCursor(){
    bool grab=g.screen==Screen::Duty && g.deployed && !paused && !manual && !test;
    if(grab==captured)return;
    if(grab)DisableCursor();else EnableCursor();
    captured=grab;click=false;
}
bool App::streetFeed()const{
    return g.screen==Screen::Duty && !g.deployed && g.incident==Incident::Quiet &&
        !(tween>0 && g.phase==Phase::Inspect && !g.closed) && !paused && !manual;
}
void App::update(const Input* scripted){
    float scale=std::min(GetScreenWidth()/1600.f,GetScreenHeight()/900.f);
    scale=std::max(.01f,scale);
    viewport={(GetScreenWidth()-1600*scale)*.5f,(GetScreenHeight()-900*scale)*.5f,1600*scale,900*scale};
    mouse=(GetMousePosition()-P{viewport.x,viewport.y})/scale;
    dt=std::min(GetFrameTime(),.075f);
    hover=false;click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if(IsKeyPressed(KEY_F11))ToggleBorderlessWindowed();
    if(IsKeyPressed(KEY_M))audio.muted=!audio.muted;
    if(IsKeyPressed(KEY_ESCAPE)){
        if(manual)manual=false;
        else if(g.screen==Screen::Duty)paused=!paused;
        else if(g.screen==Screen::Title)quit=true;
    }
    if(IsKeyPressed(KEY_H) && (g.screen==Screen::Title || g.screen==Screen::Duty)){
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
    if(!paused && !manual){
        clock+=dt;entry+=dt;crossing=std::max(0.f,crossing-dt);
        if(duty && wasOutside && (!test || scripted)){
            Input i;
            i.forward=int(IsKeyDown(KEY_W))-int(IsKeyDown(KEY_S));
            i.side=int(IsKeyDown(KEY_D))-int(IsKeyDown(KEY_A));
            P delta=(changed || crossing>.16f)?P{}:GetMouseDelta();
            i.lookX=delta.x*.0025f;i.lookY=-delta.y*.0025f;
            i.sprint=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
            i.fire=!changed && crossing<=.16f && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            i.interact=IsKeyDown(KEY_E);i.pressed=interact;
            i.vent=IsKeyPressed(KEY_R);i.burst=IsKeyPressed(KEY_Q);
            i.dash=IsKeyPressed(KEY_SPACE);
            i.chain=IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_C);
            i.again=IsKeyPressed(KEY_F);
            g.patrol(dt,scripted?*scripted:i);
            click=false;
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
            g.tick(dt);
            if(g.danger())zoom=pitch=yaw=0;
            tween=std::clamp(tween+dt*(g.showPass && g.phase==Phase::Inspect?5:-7),0.f,1.f);
            if(g.screen==Screen::Shop){Save next=g.save;next.night++;store(next);}
        }
    }
    if(wasOutside!=g.deployed){
        syncCursor();
        click=false;entry=0;zoom=yaw=pitch=0;cam={};crossing=.24f;
    }
    if(g.deployed && (duty || g.screen==Screen::Fallen)){
        const auto& f=g.field;
        V eye={f.player.x,f.eye(),f.player.z};
        V dir={f.ahead().x*cosf(f.pitch),sinf(f.pitch),f.ahead().z*cosf(f.pitch)};
        cam={eye,eye+dir,Y,71+7*sinf(PI*f.dash/.28f),CAMERA_PERSPECTIVE};
    }else if(g.screen==Screen::Title || g.screen==Screen::Won || g.screen==Screen::Fired || g.screen==Screen::Shop){
        V eye={-.22f+.08f*sinf(clock*.27f),1.40f,6.41f};
        cam={eye,eye+v(-.198f,.037f,-1.f),Y,52,CAMERA_PERSPECTIVE};
    }else{
        float wobble=g.noise*.034f;
        V eye={wobble*sinf(clock*59),1.55f+.003f*sinf(clock*1.7f),1.767f+.15f*(1-ease(entry))};
        float p=pitch-.213f+wobble*sinf(clock*68);
        V dir={sinf(yaw)*cosf(p),sinf(p),-cosf(yaw)*cosf(p)};
        float k=1-expf(-dt*14);
        if(cam.position.z>3 || cam.fovy<=0 || test)k=1;
        V aim=Vector3Lerp(cam.target-cam.position,dir,k);
        cam={eye,eye+aim,Y,mix(cam.fovy,56-zoom,k),CAMERA_PERSPECTIVE};
    }
}
void App::render(){
    bool outside=g.screen!=Screen::Duty && g.screen!=Screen::Eaten && g.screen!=Screen::Fallen;
    scene.draw(g,clock,cam,outside);
    if(!outside && g.warning())scene.draw(g,clock,Camera{{1.55f,3.2f,0},{0,1,-4},Y,55,CAMERA_PERSPECTIVE},false,true);
    else if(streetFeed()){
        const auto& f=g.field;
        V eye={-1.75f,3.65f,3.36f},aim={0,1,-11};
        if(f.nearest()>=0){auto p=f.sites[f.nearest()];aim={p.x,1,p.z};}
        if(!f.enemies.empty()){auto p=f.enemies.front().pos;aim={p.x,1,p.z};}
        scene.draw(g,clock,Camera{eye,aim,Y,49,CAMERA_PERSPECTIVE},false,true);
    }
    BeginTextureMode(canvas);ClearBackground(BLACK);
    scene.composite({0,0,1600,900},outside?0:g.deployed?g.field.damage*.17f:g.noise+(g.danger()?.17f:0));
    if(manual)guide();
    else if(paused)pause();
    else switch(g.screen){
        case Screen::Title:title();break;
        case Screen::Duty:if(g.deployed)fieldHud();else hud();break;
        case Screen::Shop:shop();break;
        default:ending();break;
    }
    if(crossing>0 && !test && !paused && !manual){
        float extent=800*ease(crossing/.24f);
        rect(0,0,extent,900,ink);rect(1600-extent,0,extent,900,ink);
        rect(extent-4,0,4,900,amber);rect(1600-extent,0,4,900,amber);
    }
    if(saveError)mono("Checkpoint unavailable on disk",800,872,18,coral,.5);
    EndTextureMode();
    BeginDrawing();ClearBackground(BLACK);
    DrawTexturePro(canvas.texture,{0,0,1600,-900},viewport,{},0,WHITE);
    EndDrawing();
    syncCursor();
    if(!captured)SetMouseCursor(hover?MOUSE_CURSOR_POINTING_HAND:MOUSE_CURSOR_DEFAULT);
    audio.update(g,paused||manual,test);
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
    if(shot==7){manual=false;g.save.night=3;g.screen=Screen::Won;}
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
    app.test=argc==2 && string(argv[1])=="--smoke";
    SetTraceLogLevel(LOG_WARNING);
    app.load();
    if(app.test){
        for(int i=0;i<12;i++)app.demo(i);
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
        for(int n=1;n<=3;n++){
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
                        if(controls.pressed)verifyReturn();
                        else app.g.patrol(.033f,controls);
                        if(step%90==0)app.frame();
                    }
                    if(app.g.deployed || app.g.screen!=Screen::Duty)return 11;
                }
                app.g.tick(3.5f);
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
            if(n<3){
                clickAt({1200,360.f+93*n});
                if(!app.g.owns(n))return 2;
                app.restore();
                if(!app.checkpoint || app.checkpoint->night!=n+1 ||
                    app.checkpoint->gear!=app.g.save.gear || app.checkpoint->cash!=app.g.save.cash)return 7;
                Game resumed;resumed.begin(*app.checkpoint);
                clickAt({1100,777});
                if(app.g.save.night!=n+1)return 6;
                for(size_t j=0;j<resumed.line.size();j++){
                    const auto &a=resumed.line[j],&b=app.g.line[j];
                    if(a.code!=b.code || a.name!=b.name || a.fault!=b.fault)return 8;
                }
            }
        }
        if(app.g.screen!=Screen::Won || app.g.save.errors)return 3;
        std::cout<<"Rendered campaign, door transitions, projected clicks and checkpoint reloads passed. Audio device: "<<(app.audio.enabled?"ready":"unavailable")<<"\n";
    }else while(!WindowShouldClose() && !app.quit)app.frame();
    app.close();
}
