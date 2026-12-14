#include "draw.hpp"
#include "shaders.hpp"
#include "typefaces.hpp"
#include <random>
#include <cstdlib>
#include <stdexcept>

namespace gate {
// Bake the same faces everywhere. A shared Raylib fallback used to inherit
// the compressed title width when Fedora had none of our expected fonts.
template<size_t N>
static Font faceFromBytes(const unsigned char (&ttf)[N],int size){
    Font f=LoadFontFromMemory(".ttf",ttf,int(N),size,nullptr,95);
    if(!f.texture.id || f.texture.id==GetFontDefault().texture.id || f.glyphCount!=95)
        throw std::runtime_error("Embedded transit typeface failed to load");
    SetTextureFilter(f.texture,TEXTURE_FILTER_BILINEAR);
    return f;
}
void Fonts::load(){
    mono=faceFromBytes(typefaces::mono,48);
    bold=faceFromBytes(typefaces::bold,64);
    display=faceFromBytes(typefaces::display,208);
    displayScale=std::min(1.f,144.f/MeasureTextEx(display,"GATE",100,0).x);
}
void Fonts::close(){
    for(Font f:{mono,display,bold})UnloadFont(f);
}
void Scene::load(Fonts& f){
    world=LoadShaderFromMemory(worldVS,worldFS);
    post=LoadShaderFromMemory(nullptr,finalFS);
    if(world.id==rlGetShaderIdDefault() || post.id==rlGetShaderIdDefault())throw std::runtime_error("OpenGL 3.3 shader unavailable");
    eyeLoc=GetShaderLocation(world,"eye");subLoc=GetShaderLocation(world,"subject");
    climateLoc=GetShaderLocation(world,"climate");
    threatLoc=GetShaderLocation(world,"threats[0]");fxLoc=GetShaderLocation(world,"streetFx");
    stateLoc=GetShaderLocation(world,"state");clockLoc=GetShaderLocation(post,"clockFx");
    constexpr int N=512;
    Image im=GenImageColor(N,N,WHITE);
    std::mt19937 random(233);
    std::vector<float> field(N*N);
    for(float& x:field)x=float(random()%10001)/10000;
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        auto layer=[&](int s){
            int a=x/s,b=y/s,w=N/s;
            auto l=[&](int i,int j){return field[(j%w)*N+i%w];};
            float u=ease(float(x%s)/s),h=ease(float(y%s)/s);
            return mix(mix(l(a,b),l(a+1,b),u),mix(l(a,b+1),l(a+1,b+1),u),h);
        };
        float a=.29f*layer(1)+.21f*layer(4)+.24f*layer(16)+.26f*layer(64);
        ((C*)im.data)[y*N+x]={(unsigned char)(255*sat(1.8f*a-.4f)),(unsigned char)(255*(.5f*layer(2)+.5f*layer(8))),0,255};
    }
    noiseTex=LoadTextureFromImage(im);UnloadImage(im);GenTextureMipmaps(&noiseTex);
    SetTextureFilter(noiseTex,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(noiseTex,TEXTURE_WRAP_REPEAT);
    photo=LoadRenderTexture(208,248);SetTextureFilter(photo.texture,TEXTURE_FILTER_BILINEAR);
    for(auto& rt:views)rt=LoadRenderTexture(800,900);
    frame=LoadRenderTexture(1600,900);feed=LoadRenderTexture(384,216);plate=LoadRenderTexture(512,512);
    SetTextureFilter(frame.texture,TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(plate.texture,TEXTURE_FILTER_BILINEAR);
    signs=LoadRenderTexture(2048,4096);
    SetTextureFilter(signs.texture,TEXTURE_FILTER_BILINEAR);
    BeginTextureMode(signs);
    ClearBackground(rgb(0x101b23));
    const char* names[]={"SOUTH MARKET","TRAM DEPOT","WARD 12","GATE  09   /   ENTRY","NIGHT PHARMACY","HOTEL  LUNA","QUARANTINE","EVACUATION  >>",
       "SAINT ORA  /  HOSPITAL","APARTMENTS  /  C","UNDERGROUND  09","MARKET  /  CLOSED","RECORDS  /  B2","COLD STORE","EXIT   /   09","LAST BUS  /  00:09",
        "EMERGENCY","ISOLATION   >","NURSE STATION","<   WARD  12","BLOCK  C","LIFT OUT OF ORDER","NORTH LINE","PLATFORM   2",
        "LAST TRAIN  23:10","FRESH PRODUCE","DAIRY","CHECKOUT   03","CENTRAL RECORDS","FILES   A - F","COLD STORAGE","STAND CLEAR",
        "PHARMACY","TRIAGE","SURGERY","WARD   21","RADIOLOGY","WARD   23","FLAT   101","FLAT   102",
        "FLAT   201","FLAT   202","FLAT   203","FLAT   204","STAIRS    /    2F","CANAL SQUARE","GATE   09","STAFF QUARTERS",
        "RADIO   06","WARD   12","WEST PIER","DUTY FREE","NIGHT SERVICE","DOWN    /    1F","CLINIC","VISITING HOURS"};
    for(int i=0;i<int(sizeof(names)/sizeof(names[0]));i++){
        int x=i/32*1024,y=i%32*128;
        C color=i==16 || i==21 || i==31?rgb(0xff5738):i>=17?rgb(0xffedbf):rgb(i==6 || i==5?0xff5839:i==4 || i==7?0x48ffde:0xffbe54);
        float size=std::min(133.f,133*946/f.width(f.display,names[i],133,4));
        f.text(f.display,names[i],x+512,y-2+(133-size)*.5f,size,color,4,.5f);
        DrawRectangle(x+23,y+4,978,3,color);
        DrawRectangle(x+23,y+120,978,3,color);
    }
    EndTextureMode();
    notice=LoadRenderTexture(512,704);
    SetTextureFilter(notice.texture,TEXTURE_FILTER_BILINEAR);
    BeginTextureMode(notice);
    C print=rgb(0x1c3837),red=rgb(0x9f341f),stock=rgb(0xe8e0bf);
    ClearBackground(stock);
    DrawRectangle(19,20,474,87,red);
    f.text(f.display,"CITY LOCKDOWN",256,20,80,stock,2,.5);
    f.text(f.mono,"ORDER  17    23 MAR 2020",256,125,28,print,1,.5);
    DrawCircle(256,313,128,print);
    DrawCircle(256,310,119,stock);
    DrawCircle(256,304,91,print);
    DrawRectangle(181,294,150,67,stock);
    for(int k=0;k<3;k++)DrawRectangle(194,304+k*16,124,4,print);
    for(float x:{190.f,322.f})DrawLineEx({x,300},{256+(x-256)*1.38f,270},7,stock);
    f.text(f.display,"MASK REQUIRED",256,460,68,print,1,.5);
    f.text(f.bold,"WAIT BEHIND THE LINE",256,545,39,print,1,.5);
    DrawRectangle(30,615,452,4,red);
    f.text(f.mono,"NORTH TRANSIT AUTHORITY",256,636,25,red,1,.5);
    for(int i=0;i<5000;i++)DrawRectangle(random()%512,random()%704,1+random()%4,1+random()%4,rgb(0x38342d,35));
    EndTextureMode();
    BeginTextureMode(plate);
    ClearBackground(rgb(0x283434));
    DrawRectangleLinesEx({13,13,486,486},5,rgb(0xbcbda7));
    f.text(f.bold,"NORTH  /  TRANSIT",256,39,43,rgb(0xffba50),4,.5);
    f.text(f.display,"09",256,102,416,rgb(0xf9f5d9),0,.5);
    for(int i=0;i<12;i++)DrawLineEx({40.f+37*i,467},{58.f+37*i,439},16,rgb(0xf8ad3e));
    for(int i=0;i<3000;i++)DrawRectangle(random()%512,random()%512,1+random()%4,1+random()%6,rgb(0x222724,55));
    EndTextureMode();
}
void Scene::close(){
    for(auto rt:{photo,frame,feed,plate,signs,views[0],views[1],notice})UnloadRenderTexture(rt);
    UnloadTexture(noiseTex);UnloadShader(world);UnloadShader(post);
}
void Scene::label(V p,float w,float h){
    rlEnd();rlSetTexture(plate.texture.id);rlBegin(RL_QUADS);
    face(p,X*(w*.5f),Y*(h*.5f),rgb(0xffffff,252));
    rlEnd();rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
}
static const C black=rgb(0x151c20),iron=rgb(0x455152),metal=rgb(0x849090),yellow=rgb(0xe89a32),rubber=rgb(0x212629);
static void stripes(V p,float w,float h,int count){
    face(p,X*(w*.5f),Y*(h*.5f),black);
    for(int i=0;i<count;i++){
        V a=p+v(-w*.5f+i*w/count,-h*.5f,.001f),b=a+v(w*.39f/count,h,0);
        quad(a,a+X*(w*.48f/count),b+X*(w*.48f/count),b,yellow);
    }
}
static void wire(V a,V b,float sag,float width,C c){
    V old=a;
    for(int i=1;i<=14;i++){
        float u=i/14.f;
        V pt=a+(b-a)*u-Y*(sag*4*u*(1-u));
        beam(old,pt,width,width,c);old=pt;
    }
}
void Scene::tunnel(){
    box({0,3,-46},9,7,.4f,black);
    box({0,-.105f,-22},8.6f,.2f,64,rgb(0x697477,253));
    for(int s:{-1,1}){
        float x=s*4.f;
        box({x,1,-22},.15f,2.2f,62,rgb(0x636660));
        box({x*.99f,1.38f,-22},.17f,.17f,62,rgb(0xd79540));
        box({x*.94f,.14f,-22},.73f,.28f,62,iron);
        box({x*.59f,.001f,-22},.094f,.005f,62,rgb(0xceb97c));
        for(int i=0;i<3;i++)box({x*.948f,1.63f+.12f*i,-22},.12f,.075f,62,i==1?rgb(0x955637):iron);
        for(int i=0;i<15;i++){
            float z=4.f-i*3.5f;
            box({x*.76f,.52f,z},.088f,1.04f,.088f,metal);
            box({x*.76f,.86f,z},.1f,.16f,.1f,yellow);
            box({x*.68f,.007f,z},.085f,.008f,1.6f,metal);
        }
        for(float h:{.46f,1.f})box({x*.76f,h,-20},.066f,.067f,49,iron);
        for(int i=0;i<7;i++){
            float z=-3.5f-i*8;
            box({x*.96f,2.65f,z},.15f,.42f,.58f,black);
            box({x*.936f,2.65f,z},.1f,.23f,.4f,glow(0xffbd61));
            light({x*.91f,2.65f,z+.16f},2.45f,0xff741c);
            box({x*.935f,2.65f,z},.14f,.052f,.42f,iron);
            wire({x*.91f,3.1f,z},{x*.91f,3.1f,z-8},.6f,.033f,black);
        }
    }
    for(int i=0;i<24;i++){
        auto arch=[](int k,float r,float z){float a=k*PI/24;return v(cosf(a)*r,2+sinf(a)*r,z);};
        quad(arch(i,4,8),arch(i+1,4,8),arch(i+1,4,-52),arch(i,4,-52),rgb(i%3==0?0x515957:0x616662));
        for(int j=0;j<13;j++){
            float z=1.5f-4*j;
            beam(arch(i,3.91f,z),arch(i+1,3.91f,z),.17f,.28f,iron);
            if(i==0 || i==23)box({i==0?3.9f:-3.9f,1,z},.18f,2,.31f,iron);
        }
    }
    for(float x:{-1.28f,-1.09f,1.09f,1.28f})box({x,5.57f,-21},.092f,.14f,56,iron);
    for(int i=0;i<7;i++){
        float z=-i*8.f;
        box({0,5.64f,z},2.56f,.2f,.66f,black);
        box({0,5.51f,z},1.85f,.071f,.34f,glow(0xd8fcff));
        light({0,5.31f,z+.1f},4.2f,0x75e6fa);
        for(float x:{-2.f,2.f}){
            box({x,.48f,z-2.1f},.145f,.96f,.145f,iron);
            for(int k=0;k<3;k++)box({x,.84f-.19f*k,z-2.1f},.16f,.09f,.16f,yellow);
        }
    }
    for(int i=0;i<19;i++)box({0,.004f,2.5f-i*3.f},.075f,.004f,1.25f,rgb(0x97987a));
    for(float side:{-1.f,1.f}){
        float x=side*1.12f;
        box({x,.49f,-3.3f},.085f,.98f,6.6f,iron);
        box({x,1.f,-3.3f},.111f,.076f,6.6f,yellow);
        for(int i=0;i<6;i++){
            box({x,.48f,-i*1.28f},.14f,1.04f,.14f,black);
            box({x,1,-i*1.28f},.15f,.095f,.15f,metal);
        }
        box({side*.79f,.008f,-3.5f},.045f,.004f,7,rgb(0xe4be73));
    }
    // An overhead lane signal and its support.
    for(float x:{-1.76f,1.76f})
        box({x,1.72f,-7.5f},.18f,3.44f,.2f,iron);
    box({0,3.3f,-7.5f},3.65f,.31f,.23f,iron);
    for(int i=-1;i<2;i++){
        box({i*.42f,3.3f,-7.356f},.31f,.17f,.044f,glow(0xf66332));
        light({i*.42f,3.3f,-7.26f},1.0f,0xff3010);
    }
    for(int i=0;i<95;i++){
        float a=std::fmod(t*.19f+i*4.373f,6.f);
        V p={sinf(i*185.f+t*.1f)*2.5f,3-a*.5f,-1.4f-std::fmod(i*3.123f,11.f)};
        face(p,X*.003f,Y*.006f,rgb(0xb7c9b8));
    }
}
void Scene::poster(V p,V axis,float width){
    rlEnd();rlSetTexture(notice.texture.id);rlBegin(RL_QUADS);
    face(p,axis*(width*.5f),Y*(width*.6875f),rgb(0xffffff,252));
    rlEnd();rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
}
void Scene::outside(){
    poster({2.74f,.98f,.401f},X,.61f);
    box({2.83f,1.72f,-1.42f},2.53f,3.64f,3.3f,rgb(0x4b5a57));
    box({2.78f,3.57f,-1.32f},2.96f,.23f,3.94f,black);
    box({2.78f,3.47f,.57f},2.97f,.051f,.12f,yellow);
    for(int i=0;i<10;i++)box({1.59f+.26f*i,1.74f,.246f},.023f,3.42f,.044f,iron);
    for(float x:{1.58f,3.95f})box({x,1.71f,.315f},.12f,3.45f,.2f,black);
    box({2.71f,2.15f,.322f},1.94f,1.94f,.11f,black);
    label({2.71f,2.15f,.38f},1.89f,1.89f);
    box({2.72f,3.21f,.54f},1.1f,.11f,.38f,black);
    box({2.72f,3.15f,.55f},.97f,.03f,.28f,glow(0xffd28c));
    light({2.72f,3.08f,.65f},1.94f,0xff9d38);
    stripes({2.7f,.81f,.32f},2.1f,.21f,12);
    box({1.34f,.88f,.14f},.16f,1.76f,.16f,iron);
    box({1.34f,1.53f,.2f},.35f,.78f,.24f,black);
    for(int i=0;i<2;i++){
        tube({1.34f,1.7f-i*.33f,.32f},{1.34f,1.7f-i*.33f,.36f},.128f,i?iron:glow(0xff3821));
        if(!i)light({1.34f,1.7f,.39f},1.95f,0xff2507);
    }
    for(int i=0;i<4;i++)wire({-3.6f,4.21f,i*.19f-1.95f},{2.4f,3.81f,.1f},.96f+i*.12f,.023f+i*.005f,black);
    for(float x:{-1.49f,1.37f}){
        box({x,.48f,1.5f},.31f,.96f,.3f,black);
        for(float h:{.31f,.71f})box({x,h,1.5f},.315f,.17f,.31f,rgb(0xf89931));
    }
}
void Scene::human(V p,int style,float stride,float turn,bool monster){
    unsigned coats[]={0x914735,0x546a67,0xb18743,0x34445a,0x785b52,0x38443e,0x78453f};
    unsigned skins[]={0xc48664,0xe8b892,0x995943,0xe4ac87,0xb97c58};
    C cloth=monster?black:rgb(coats[style%7]),trim=shade(cloth,.53f),skin=monster?rgb(0xb1b2a1,251):rgb(skins[style%5],251);
    C hair=monster?black:rgb(style%3==0?0x604436:style%4==0?0x817565:0x2d2523,251);
    float breath=.006f*sinf(3*t+style);
    rlPushMatrix();
    rlTranslatef(p.x,p.y,p.z);
    rlRotatef(turn,0,1,0);
    float h=monster?1.09f:.973f+.015f*(style%5);
    rlScalef(1,h,1);
    for(int s:{-1,1}){
        V hip={s*.104f,.88f,0},foot={s*.125f,.112f,s*stride*.294f},knee={s*.12f,.48f,foot.z*.5f+.054f};
        foot.y+=fabsf(stride)*.06f;
        tube(hip,knee,.111f,rgb(0x333638),.094f);
        tube(knee,foot,.094f,rgb(0x2a3034),.072f);
        box(foot+v(0,-.049f,.044f),.155f,.122f,.285f,rubber);
    }
    rlTranslatef(0,breath+.024f*fabsf(stride),0);
    tube({0,.78f,0},{0,1.348f,0},.242f,cloth,.257f,12);
    oval({0,1.344f,0},{.274f,.145f,.214f},cloth);
    oval({0,1.401f,0},{.24f,.107f,.199f},trim);
    tube({0,1.33f,.017f},{0,1.57f,.02f},.088f,shade(skin,.68f));
    for(int s:{-1,1}){
        V shoulder={s*.243f,1.325f,0},elbow={s*.325f,1.08f,-s*stride*.14f},hand={s*.307f,.836f,.07f-s*stride*.29f};
        if(monster){
            for(int j=0;j<3;j++){
                V root=shoulder+v(s*.025f*j,-j*.046f,0);
                V tip=root+v(s*(.17f+.067f*j),.38f-.095f*j,-.14f);
                tube(root,tip,.083f,black,0,5);
                tube(root+Z*.084f,tip,.012f,glow(0xff3214),0,4);
                beam({s*.04f,1.31f-.065f*j,.261f},{s*.18f,1.42f-.085f*j,.195f},.012f,.012f,glow(0xee3512));
            }
            float reach=s*stride;
            elbow={s*(.43f-.079f*reach),1.18f-.11f*reach,.18f+.14f*reach};
            hand={s*(.333f-.162f*reach),1.47f-.34f*fabsf(reach),.39f+.29f*reach};
        }
        oval(shoulder,{.112f,.107f,.134f},cloth);
        tube(shoulder,elbow,.115f,cloth,.092f);
        tube(elbow,hand,.096f,cloth,.069f);
        tube(hand,hand+(elbow-hand)*.17f,.079f,trim);
        oval(hand+Y*(monster?.074f:-.07f),{.066f,.104f,.071f},monster?skin:rubber);
        if(monster)for(int j=0;j<5;j++){
            V a=hand+v((j-2)*.025f,.097f,0);
            tube(a,a+v((j-2)*.036f,.199f-.031f*abs(j-2),.012f),.016f,skin,.009f);
        }
        beam({s*.137f,1.44f,.147f},{s*.018f,1.262f,.253f},.067f,.034f,trim);
        box({s*.126f,1.164f,.213f},.138f,.1f,.032f,shade(cloth,.81f));
        box({s*.126f,1.207f,.233f},.145f,.029f,.015f,cloth);
        if(!monster){
            // Stitched sleeves, clasps and a transit badge unique to this coat.
            tube(elbow,elbow+(hand-elbow)*.19f,.104f,trim,.096f,8);
            for(int j=0;j<4;j++)box({s*.124f,1.172f-j*.014f,.236f},.081f,.004f,.008f,trim);
            if(s==1){
                box({.146f,1.298f,.224f},.125f,.066f,.014f,rgb(0xc1c4af));
                box({.11f,1.301f,.233f},.033f,.046f,.006f,trim);
                for(int j=0;j<5;j++)box({.14f+j*.012f,1.305f,.234f},.007f,.016f+.012f*((j+style)%2),.006f,black);
            }
            if(style%3==2)tube(shoulder+(elbow-shoulder)*.49f,shoulder+(elbow-shoulder)*.63f,.118f,yellow,.112f,8);
        }
        if(style%3==1)beam(shoulder+v(0,.018f,.128f),{s*.164f,1.09f,.232f},.043f,.018f,black);
    }
    if(monster){
        oval({0,1.313f,.266f},{.076f,.084f,.05f},glow(0xff421e));
        oval({0,1.313f,.31f},{.025f,.045f,.017f},glow(0xffc187));
    }
    box({0,1.056f,.249f},.012f,.464f,.017f,metal);
    for(int i=0;i<5;i++)box({.031f,1.235f-.082f*i,.251f},.014f,.014f,.012f,black);
    if(style%2==0){
        oval({0,1.435f,.029f},{.185f,.074f,.183f},rgb(0x655344));
        oval({0,1.458f,.033f},{.156f,.049f,.178f},rgb(0x897258));
    }
    rlPushMatrix();
    rlTranslatef(0,1.622f,.045f);
    rlRotatef(monster?24.f+8*sinf(t*15):2.5f*sinf(t*1.72f+style),0,0,1);
    rlRotatef(monster?4.f:6*sinf(t*.93f+style),0,1,0);
    // Faceted skull, cheek planes, jaw and chin
    float heights[]={-.155f,-.135f,-.076f,-.009f,.071f,.139f,.17f};
    float widths[]={.041f,.073f,.107f,.124f,.125f,.096f,.032f};
    float depths[]={.062f,.095f,.106f,.116f,.123f,.101f,.055f};
    auto ring=[&](int i,int j){
        float a=j*PI/7;
        return v(widths[i]*sinf(a),heights[i],depths[i]*cosf(a)+(i<2?.047f:i<4?.022f:.01f));
    };
    for(int i=0;i<6;i++)for(int j=0;j<14;j++)quad(ring(i,j),ring(i+1,j),ring(i+1,j+1),ring(i,j+1),skin);
    oval({0,.057f,-.042f},{.137f,.136f,.138f},hair);
    for(int s:{-1,1}){
        oval({s*.122f,-.016f,.002f},{.024f,.045f,.023f},skin);
        oval({s*.113f,.065f,-.006f},{.025f,.082f,.085f},hair);
        if(style%4==1)oval({s*.126f,-.052f,-.044f},{.042f,.177f,.083f},hair);
        if(style%4==2)oval({s*.081f,-.097f,.066f},{.035f,.063f,.05f},hair);
        V eye={s*.051f,.003f,.132f};
        oval(eye,{.036f,.019f,.009f},monster?black:shade(skin,.55f));
        if(monster || std::fmod(t+style,4.93f)>.13f){
            oval(eye+Z*.006f,{.024f,.009f,.006f},monster?glow(0xffda8f):rgb(0xdfd6c7,251));
            oval(eye+Z*.012f-X*(s*.003f),{.009f,.009f,.004f},black);
            oval(eye+v(-.003f,.003f,.016f),{.002f,.002f,.002f},glow(0xffeed9),4,5);
        }
        beam({s*.018f,.026f,.14f},{s*.088f,.035f,.115f},.012f,.013f,hair);
        if(!monster && style%3==0)for(int k=0;k<6;k++)
            oval({s*(.048f+.008f*k),-.037f+.005f*sinf(k*16),.125f-.004f*k},v(.0023f,.0023f,.0015f),shade(skin,.64f),3,4);
        if(style%5==2 && !monster){
            for(int i=0;i<10;i++){
                auto rim=[&](int k){return eye+v(cosf(k*PI/5)*.043f,sinf(k*PI/5)*.031f,.024f);};
                beam(rim(i),rim(i+1),.0045f,.0045f,black);
            }
            beam(eye+v(s*.043f,0,.024f),{s*.129f,.012f,.005f},.005f,.006f,black);
        }
    }
    tube({0,.022f,.129f},{0,-.036f,.153f},.009f,skin,.016f,6);
    if(monster){
        oval({0,-.105f,.136f},{.068f,.083f,.029f},black);
        for(int j=-4;j<=4;j++)tube({j*.012f,-.071f,.16f},{j*.012f,-.107f,.168f},.005f,rgb(0xded6bd),.001f);
    }else{
        // A folded cloth mask wraps from the nose to the ears.
        C mask=rgb(style%3==1?0x839b92:0x9fc4c2,251);
        for(float side:{-1.f,1.f}){
            V nose={0,-.024f,.181f},chin={0,-.15f,.159f};
            V edge={side*.109f,-.047f,.077f},low={side*.09f,-.119f,.073f};
            V ridge={side*.068f,-.037f,.151f},fold={side*.058f,-.145f,.126f};
            quad(nose,ridge,fold,chin,mask);quad(ridge,edge,low,fold,mask);
            for(int j=1;j<4;j++){
                float u=j*.22f;
                V bend=Vector3Lerp(ridge,fold,u)+Z*.003f;
                beam(Vector3Lerp(nose,chin,u)+Z*.003f,bend,.004f,.005f,shade(mask,.77f));
                beam(bend,Vector3Lerp(edge,low,u)+Z*.003f,.004f,.005f,shade(mask,.77f));
            }
            beam(edge,{side*.127f,-.01f,.018f},.006f,.006f,mask);
            beam(low,{side*.129f,-.031f,.012f},.005f,.006f,mask);
        }
    }
    if(style%5==2)box({0,.009f,.158f},.02f,.004f,.004f,black);
    if(style%4==0 || style%4==3){
        C cap=style%4==0?rgb(0xb36a34):rgb(0x3c454b);
        oval({0,.121f,-.008f},{.153f,.135f,.168f},cap);
        tube({0,.066f,-.006f},{0,.128f,-.006f},.164f,shade(cap,.78f),.163f,20);
        if(style%4==3)oval({0,.074f,.12f},{.154f,.012f,.133f},cap);
        else box({.066f,.097f,.15f},.04f,.036f,.01f,rgb(0xe4ce9c));
    }else for(int j=-3;j<=3;j++)oval({j*.033f,.134f+.017f*sinf(j+style),.063f},{.048f,.059f,.071f},hair,5,8);
    rlPopMatrix();rlPopMatrix();
}
void Scene::booth(const Game& g){
    C enamel=rgb(0x51615d),brass=rgb(0xb89358),ivory=rgb(0xe0ceb1);
    bool dark=g.danger() || g.incident==Incident::Blocked;
    box({0,.46f,.03f},3.2f,.92f,.17f,iron);
    box({0,2.36f,0},3.3f,.6f,.24f,enamel);
    box({0,2.69f,2.48f},3.4f,.12f,5.2f,iron);
    // Rear airlock, steel lockers, cork board and fluorescent tubes.
    box({0,1.34f,4.92f},3.3f,2.7f,.13f,enamel);
    box({0,.44f,.96f},3.18f,.88f,.16f,rubber);
    for(int k=0;k<12;k++)box({0,.008f,.3f+k*.4f},3.2f,.03f,.395f,rgb(k%2?0x49504d:0x444c49));
    for(float x:{-.65f,.65f})box({x,.027f,3.06f},.048f,.004f,3.57f,yellow);
    box({0,1.13f,4.81f},1.39f,2.31f,.13f,black);
    box({0,1.105f,4.72f},1.21f,2.19f,.1f,rgb(0x2e6959));
    box({0,1.62f,4.648f},.73f,.51f,.08f,black);
    box({0,1.62f,4.6f},.61f,.395f,.018f,rgb(0x517774));
    for(int k=-2;k<=2;k++)box({k*.119f,1.62f,4.58f},.014f,.411f,.03f,metal);
    box({0,1.04f,4.59f},1.16f,.075f,.064f,brass);
    box({0,2.39f,4.74f},.72f,.108f,.19f,glow(0x84ffbd));
    light({0,2.39f,4.62f},.97f,0x4dce97);
    poster({1.103f,1.59f,4.83f},X*-1,.72f);
    for(float x:{-1.52f,1.52f})for(int j=0;j<5;j++)
        box({x,1.22f+j*.23f,4.83f},.062f,.052f,.025f,brass);
    box({0,2.55f,3.38f},1.25f,.16f,.41f,rubber);
    for(float z:{3.29f,3.47f})tube({-.56f,2.441f,z},{.56f,2.441f,z},.029f,glow(0xe4ffe3));
    for(int i=0;i<3;i++){
        float z=3.21f+.53f*i;
        box({-1.38f,1.06f,z},.39f,2.13f,.516f,black);
        box({-1.17f,1.08f,z},.045f,2.04f,.47f,i==1?rgb(0xcae0d1):enamel);
        for(int k=0;k<6;k++)box({-1.142f,1.79f+.029f*k,z},.01f,.014f,.3f,black);
        box({-1.122f,.96f,z+.143f},.072f,.157f,.038f,brass);
    }
    C cross=g.lockerUsed?iron:rgb(0xb72823);
    box({-1.137f,1.43f,3.74f},.02f,.31f,.098f,cross);
    box({-1.135f,1.43f,3.74f},.02f,.098f,.31f,cross);
    box({1.39f,.47f,3.72f},.34f,.93f,1.51f,black);
    box({1.354f,.97f,3.72f},.43f,.063f,1.6f,rgb(0x865637));
    box({1.53f,1.65f,3.66f},.083f,1.02f,1.67f,rgb(0x926447));
    for(int k=0;k<6;k++){
        V a={1.47f,1.41f+.46f*(k%2),3.13f+.53f*(k/2)};
        box(a,.02f,.372f,.306f,k==3?yellow:ivory);
        for(int j=0;j<5;j++)box(a+v(-.011f,.088f-.034f*j,0),.006f,.009f,.231f,iron);
        oval(a+v(-.024f,.15f,0),{.014f,.014f,.014f},rgb(0xb0311e));
    }
    for(int i=0;i<3;i++){
        V p={1.3f,1.005f,3.26f+i*.163f};
        tube(p,p+Y*.249f,.06f,ivory);
        tube(p+Y*.234f,p+Y*.291f,.022f,brass);
        tube(p+Y*.05f,p+Y*.14f,.061f,rgb(0x45817f));
    }
    for(int s:{-1,1}){
        box({1.446f*s,1.57f,0},.32f,1.44f,.26f,enamel);
        box({1.631f*s,1.4f,2.46f},.11f,2.8f,5.2f,iron);
        for(float z:{.24f,.59f,.94f,1.29f})box({1.56f*s,1.44f,z},.069f,2.34f,.035f,black);
        box({1.248f*s,1.53f,.035f},.105f,1.13f,.18f,black);
        box({1.237f*s,1.53f,.115f},.064f,1.13f,.064f,metal);
        for(int i=0;i<7;i++)tube({s*1.24f,1.08f+i*.15f,.145f},{s*1.24f,1.08f+i*.15f,.159f},.014f,black,-1,6);
        box({s*.586f,1.55f,-.021f},.034f,1.07f,.041f,iron);
        box({s*.586f,1.55f,.004f},.009f,1.07f,.015f,metal);
        for(int i=0;i<4;i++){
            float x=s*(.665f+i*.147f);
            beam({x,1.03f,-.043f},{x+s*.48f,2.05f,-.043f},.004f,.004f,iron);
            beam({x,2.05f,-.044f},{x+s*.48f,1.03f,-.044f},.004f,.004f,iron);
        }
    }
    box({0,1.98f,0},2.56f,.1f,.21f,iron);
    box({0,1.934f,.11f},2.55f,.033f,.044f,black);
    box({0,1.012f,0},2.66f,.082f,.28f,iron);
    box({0,.961f,.06f},2.7f,.041f,.29f,black);
    box({0,1.049f,.035f},2.5f,.014f,.225f,metal);
    for(int i=0;i<8;i++)box({0,.904f,.19f+i*.135f},3.26f,.062f,.132f,rgb(i%2?0x645443:0x6c5c49));
    box({0,.936f,.601f},1.21f,.009f,.68f,rubber);
    for(float x:{-.56f,.56f})box({x,.942f,.581f},.003f,.002f,.633f,metal);
    for(int i=0;i<23;i++)box({-.55f+i*.05f,.943f,.89f},.002f,.002f,i%5?.012f:.02f,ivory);
    if(g.owns(Floodlights))for(float s:{-1.f,1.f}){
        box({.84f*s,1.89f,.027f},.43f,.057f,.06f,black);
        for(int j=-3;j<=3;j++)box({.84f*s+.053f*j,1.89f,.063f},.036f,.025f,.02f,glow(0x63eaff));
    }
    if(g.owns(Generator)){
        box({1.32f,1.26f,.21f},.17f,.5f,.22f,metal);
        for(int j=0;j<6;j++)box({1.32f,1.13f+j*.05f,.327f},.112f,.025f,.017f,glow(0x58ffaf));
    }
    // Riveted steel blind
    if(g.shutter>.001f){
        float bottom=1.963f-g.shutter*1.02f;
        for(int i=0;i<9;i++){
            float y=bottom+.06f+i*.119f;
            box({0,y,-.108f},2.59f,.122f,.06f,i%2?iron:rgb(0x556060));
            box({0,y+.049f,-.072f},2.58f,.014f,.022f,metal);
            for(float x:{-1.12f,-.38f,.38f,1.12f})box({x,y,-.069f},.024f,.024f,.021f,black);
        }
        stripes({0,bottom+.064f,-.064f},2.46f,.105f,19);
        label({0,bottom+.52f,-.04f},.44f,.44f);
    }
    // Inspection tray and permit
    box({-.115f,.957f,.341f},.542f,.036f,.257f,iron);
    box({-.115f,.982f,.341f},.512f,.018f,.23f,black);
    if(g.phase==Phase::Inspect||g.phase==Phase::Leave){
        float f=g.phase==Phase::Inspect?ease(g.age*2):1-ease((g.age-.81f)*1.45f);
        float z=.609f-.28f*(1-f);
        V p={-.118f,.954f+.053f*(1-f),z};
        box(p,.369f,.013f,.233f,ivory);box(p+v(0,.007f,-.081f),.369f,.002f,.038f,iron);
        box(p+v(-.118f,.008f,.021f),.086f,.002f,.107f,metal);
        oval(p+v(-.118f,.012f,.007f),{.024f,.001f,.032f},iron);
        for(int i=0;i<5;i++)box(p+v(.047f,.008f,-.032f+.023f*i),i%2?.117f:.185f,.002f,.007f,iron);
        if(g.phase==Phase::Leave)box(p+v(.081f,.013f,.048f),.104f,.008f,.039f,g.allowed?rgb(0x158561):rgb(0xbb3023));
    }
    // Intercom microphone and speaker
    box({-.445f,.979f,.474f},.18f,.08f,.234f,black);
    tube({-.446f,1.003f,.443f},{-.469f,1.186f,.38f},.018f,metal);
    tube({-.469f,1.186f,.38f},{-.438f,1.225f,.47f},.026f,rubber);
    tube({-.438f,1.225f,.47f},{-.429f,1.214f,.531f},.064f,black,.073f);
    tube({-.429f,1.214f,.532f},{-.429f,1.214f,.541f},.071f,brass,-1,24);
    tube({-.429f,1.214f,.541f},{-.429f,1.214f,.543f},.063f,rubber,-1,24);
    for(int i=-4;i<=4;i++){
        float w=2*sqrtf(.061f*.061f-i*i*.013f*.013f);
        box({-.429f,1.214f+i*.013f,.544f},w,.0035f,.006f,metal);
    }
    for(int i=0;i<4;i++)box({-.509f+.045f*i,.979f,.591f},.023f,.006f,.007f,g.speech>0?glow(0xefba50):iron);
    box({-.442f,1.024f,.541f},.1f,.018f,.059f,g.scan[Radio]>0?glow(0xfbc859):yellow);
    wire({-.47f,.963f,.44f},{-.792f,1.08f,.45f},.048f,.015f,black);
    // UV station
    box({-.873f,1.103f,.33f},.48f,.352f,.345f,enamel);
    box({-.873f,1.115f,.502f},.438f,.299f,.038f,rubber);
    box({-.878f,1.158f,.528f},.361f,.149f,.034f,black);
    for(float s:{-1.f,1.f}){
        box({-.878f+.19f*s,1.158f,.546f},.012f,.17f,.02f,metal);
        for(float k:{-1.f,1.f}){
            V p={-.873f+.199f*s,1.115f+.125f*k,.524f};
            tube(p,p+Z*.009f,.01f,metal,-1,8);
            box(p+Z*.01f,.014f,.002f,.002f,rubber);
        }
    }
    for(int i=0;i<4;i++)box({-.878f,1.113f+i*.031f,.548f},.32f,.017f,.01f,dark?iron:glow(g.scan[Violet]>0?0xcb83ff:0x7953c4));
    if(!dark)light({-.875f,1.16f,.566f},.57f,0x7641fe);
    for(int i=0;i<10;i++)box({-1.046f+i*.025f,1.015f,.528f},.016f,.047f,.014f,
                             !dark && i*10<g.field.charge?glow(0x56eaff):metal);
    tube({-.743f,1.012f,.515f},{-.743f,1.012f,.557f},.033f,metal);
    for(int i=0;i<9;i++)box({-1.034f+i*.041f,1.281f,.347f},.016f,.005f,.191f,black);
    // Thermal reader, cradle and coiled cable
    box({-.65f,.966f,.747f},.24f,.053f,.354f,black);
    beam({-.635f,.987f,.881f},{-.683f,1.12f,.716f},.087f,.081f,rubber);
    tube({-.66f,1.094f,.58f},{-.66f,1.094f,.762f},.067f,iron,.083f,8);
    for(float side:{-1.f,1.f}){
        box({-.66f+.063f*side,1.093f,.701f},.019f,.084f,.143f,brass);
        for(int j=0;j<5;j++)box({-.66f+.074f*side,1.097f,.654f+j*.018f},.006f,.034f,.009f,black);
    }
    box({-.66f,1.167f,.716f},.076f,.013f,.084f,black);
    box({-.66f,1.176f,.732f},.055f,.005f,.026f,glow(0xee6731));
    box({-.66f,1.094f,.789f},.146f,.118f,.053f,black);
    box({-.66f,1.099f,.818f},.102f,.058f,.008f,dark?iron:glow(0x67caaa));
    for(int i=0;i<5;i++){
        float height=g.scan[Heat]>0?.008f+.024f*fabsf(sinf(7*t+i*2)):i==2?.019f:.006f;
        box({-.693f+.016f*i,1.099f,.824f},.009f,height,.002f,black);
    }
    tube({-.66f,1.1f,.6f},{-.66f,1.1f,.548f},.061f,metal);
    V lead={-.767f,.967f,.54f};
    for(int i=1;i<=144;i++){
        float u=i/144.f,angle=u*24*PI;
        V p={-.767f-.064f*sinf(PI*u)+.022f*cosf(angle),.967f+.022f*sinf(angle),.54f+.335f*u};
        beam(lead,p,.009f,.009f,rubber);lead=p;
    }
    wire(lead,{-.637f,.987f,.877f},.014f,.012f,black);
    // Stamps and ink pads
    for(int i=0;i<2;i++){
        float x=anchors[Admit+i].x;
        C ink=rgb(i?0xc43c2a:0x279776);
        float down=g.phase==Phase::Leave && g.allowed==!i?.046f*sat(1-g.age*4):0;
        box({x,.971f,.592f},.212f,.056f,.261f,black);
        box({x,1.f,.592f},.185f,.018f,.223f,ink);
        box({x,1.036f-down,.581f},.153f,.054f,.117f,brass);
        tube({x,1.058f-down,.581f},{x,1.126f-down,.581f},.03f,black,.046f);
        tube({x,1.079f-down,.581f},{x,1.111f-down,.581f},.037f,iron,.065f);
        oval({x,1.133f-down,.581f},{.079f,.039f,.069f},ink,12,20);
        tube({x,1.164f-down,.581f},{x,1.172f-down,.581f},.043f,brass,-1,20);
        V mark={x,1.174f-down,.581f};
        if(i)for(float s:{-1.f,1.f})beam(mark+v(-.018f,0,s*.017f),mark+v(.018f,0,-s*.017f),.006f,.006f,black);
        else{
            beam(mark-X*.022f,mark+Z*.017f,.006f,.006f,black);
            beam(mark+Z*.017f,mark+v(.023f,0,-.022f),.006f,.006f,black);
        }
        box({x,.975f,.725f},.166f,.022f,.004f,glow(i?0xff5836:0x64f4b8));
    }
    // Shutter switch with status lamps
    box({1.058f,1.268f,.208f},.336f,.561f,.181f,enamel);
    box({1.058f,1.268f,.303f},.292f,.52f,.039f,black);
    stripes({1.058f,1.498f,.324f},.284f,.059f,7);
    box({1.058f,1.244f,.327f},.058f,.36f,.024f,iron);
    V pivot={1.058f,1.24f,.33f},handle=pivot+v(0,.147f-.295f*g.shutter,.179f);
    tube(pivot,handle,.026f,metal);
    tube(handle-X*.123f,handle+X*.123f,.042f,rgb(0xd1381a));
    box({1.058f,1.58f,.234f},.13f,.063f,.116f,black);
    oval({1.058f,1.642f,.234f},{.066f,.082f,.066f},glow(dark?0xff2510:0xff9f2c));
    light({1.052f,1.654f,.34f},dark?.91f:.47f,dark?0xff1808:0xff901d);
    // Thermos, pencil, logbook and overhead cable
    tube({.784f,.94f,.385f},{.784f,1.205f,.385f},.064f,iron);
    tube({.784f,1.2f,.385f},{.784f,1.266f,.385f},.059f,black);
    box({.739f,.958f,.785f},.245f,.044f,.311f,rgb(0x995334));
    box({.739f,.984f,.785f},.239f,.014f,.3f,ivory);
    for(int j=0;j<12;j++)box({.739f,.9915f,.66f+j*.022f},.204f,.001f,.002f,metal);
    box({.661f,.992f,.785f},.002f,.001f,.293f,rgb(0x974941));
    for(int j=0;j<g.index;j++){
        for(int k=0;k<6;k++){
            V p={.693f+.018f*k,.993f,.656f+.022f*j};
            beam(p,p+v(.018f,0,.008f*sinf(j+21*k)),.002f,.002f,iron);
        }
        box({.82f,.993f,.656f+.022f*j},.019f,.002f,.008f,rgb(g.admitted[j]?0x2b5749:0x983a2c));
    }
    for(int k=0;k<3;k++)tube({.784f,1.017f+.014f*k,.385f},{.784f,1.023f+.014f*k,.385f},.065f,brass,-1,20);
    beam({.689f,.998f,.891f},{.774f,.998f,.688f},.012f,.013f,yellow);
    wire({-1.45f,2.1f,.48f},{-.637f,2.15f,.06f},.28f,.022f,black);
    wire({-1.45f,2.1f,.41f},{-.49f,2.12f,.06f},.24f,.014f,black);
}
// Freeze a portrait in the same lighting rig as the checkpoint. This is a
// separate camera so leaning or zooming never changes the printed photo.
void Scene::photograph(int style){
    if(photoStyle==style)return;
    photoStyle=style;
    float h=.973f+.015f*(style%5);
    V focus={0,1.55f*h,-.57f};
    Camera lens{focus+Z*1.14f,focus,Y,34,CAMERA_PERSPECTIVE};
    Vector4 state{0,1,1,0},climate{};
    SetShaderValue(world,stateLoc,&state,SHADER_UNIFORM_VEC4);
    SetShaderValue(world,climateLoc,&climate,SHADER_UNIFORM_VEC4);
    SetShaderValue(world,eyeLoc,&lens.position,SHADER_UNIFORM_VEC3);
    SetShaderValue(world,subLoc,&focus,SHADER_UNIFORM_VEC3);
    t=.4f;
    BeginTextureMode(photo);ClearBackground(rgb(0xa3ada1));
    BeginMode3D(lens);BeginShaderMode(world);rlDisableBackfaceCulling();
    rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
    human({0,0,-.61f},style,0,0);
    rlEnd();rlDrawRenderBatchActive();rlSetTexture(0);rlEnableBackfaceCulling();
    EndShaderMode();EndMode3D();EndTextureMode();
}
void Scene::draw(const Game& g,float clock,Camera camera,bool menu,bool cctv,int player){
    view=player;
    cam=camera;t=clock;title=menu;halos.clear();
    float stride=0,turn=0;bool monster=false,visible=true;
    int style=7;
    visitor={-.09f,0,-.61f};
    if(cctv){
        visitor={0,0,-1.9f-g.threat*.84f};style=g.intruder;monster=true;stride=sinf(t*9);
    }else if(menu){visitor={-.16f,0,-5.5f};}
    else{
        style=g.person().style;
        if(g.phase==Phase::Walk){
            float f=sat(g.age/3.45f);
            visitor.z-=5.65f*(1-f)*(1-f*.2f);stride=sinf(g.age*7.31f)*sat(4-4*f);
        }else if(g.phase==Phase::Leave){
            float f=ease((g.age-.23f)/2.65f);
            visitor.z-=f*5.8f;visitor.x+=sinf(PI*f)*(g.allowed?.57f:-.57f);
            stride=sinf(g.age*8)*sat(f*6);turn=(g.allowed?1:-1)*ease(g.age*1.75f)*180;
            if(g.recalled)visible=false;
            else if(g.canRecall())monster=true;
        }else if(g.phase==Phase::Clear)visible=false;
        if(g.danger() || g.incident==Incident::Blocked || g.screen==Screen::Eaten){
            monster=true;visible=true;style=g.intruder;
            visitor={.035f*sinf(t*6),-.145f,-.626f-.63f*sat(g.threat-(g.owns(Alarm)?7:4)+.5f*(g.save.night-1))};turn=stride=0;
        }
    }
    float power=g.blackout>0?0.f:monster && !cctv && !g.canRecall()?0.f:.986f+.014f*sinf(t*37);
    float mode=0;
    if(!menu && !cctv && g.active()){
        if(g.scan[Violet]>0 && !g.ready(Violet))mode=1;
        if(g.scan[Heat]>0 && !g.ready(Heat))mode=2+g.person().temp*.001f;
    }
    bool street=!menu && (g.deployed || (cctv && !g.warning()));
    if(street){
        visitor=cam.position;mode=0;
        const Field& f=g.field;
        Vector4 threats[12]{};
        int count=0;
        for(const auto& e:f.enemies){
            if(count==12)break;
            threats[count++]={e.pos.x,e.pos.z,e.core()+elevation(f.room,e.pos),float(e.kind)};
        }
        if(count)SetShaderValueV(world,threatLoc,threats,SHADER_UNIFORM_VEC4,count);
        const Agent& agent=view==1?f.partner:static_cast<const Agent&>(f);
        Vector4 fx{float(count),agent.arc/.36f,agent.flashTime(),float(g.save.night)};
        SetShaderValue(world,fxLoc,&fx,SHADER_UNIFORM_VEC4);
    }
    Vector4 state{t,power,street?-1.f:menu||cctv?0.f:1.f,mode};
    Vector4 climate{g.rain,g.lightning,street?float(g.field.room):0.f,float(g.save.infection)/100};
    SetShaderValue(world,climateLoc,&climate,SHADER_UNIFORM_VEC4);
    SetShaderValue(world,eyeLoc,&cam.position,SHADER_UNIFORM_VEC3);
    SetShaderValue(world,subLoc,&visitor,SHADER_UNIFORM_VEC3);
    SetShaderValue(world,stateLoc,&state,SHADER_UNIFORM_VEC4);
    BeginTextureMode(cctv?feed:view<0?frame:views[view]);
    ClearBackground(rgb(street?0x0b1827:0x56828a));
    BeginMode3D(cam);BeginShaderMode(world);rlDisableBackfaceCulling();
    rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
    if(street)city(g);
    else{
        tunnel();
        if(menu)outside();
        else if(!cctv)booth(g);
        if(visible && (menu || cctv || g.shutter<.999f))human(visitor,style,stride,turn,monster);
        if(!menu && !cctv && g.phase==Phase::Leave && g.recalled && g.noise>0){
            V point=visitor+Y*1.33f;
            beam({.45f,1.15f,.33f},point,.025f,.025f,glow(0x70edff));
            for(int i=0;i<29;i++){
                V dir={cosf(i*2.4f),sinf(i*2.4f),sinf(i*37.f)};
                beam(point+dir*(.79f-2*g.noise),point+dir*(.95f-2*g.noise),.031f,.022f,glow(0x83ffff));
            }
            light(point,3,0x68d5ff);
        }
    }
    if(passage>0)airlock(g);
    rlEnd();rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADDITIVE);rlDisableDepthMask();
    V right=Vector3Normalize(Vector3CrossProduct(cam.target-cam.position,Y));
    rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
    for(auto& l:halos)face(l.p,right*(l.size*.5f),Y*(l.size*.5f),l.color);
    rlEnd();rlDrawRenderBatchActive();rlSetTexture(0);rlEnableDepthMask();
    EndBlendMode();rlEnableBackfaceCulling();EndShaderMode();EndMode3D();EndTextureMode();
}
void Scene::composite(R dest,float glitch,int player){
    Texture texture=player<0?frame.texture:views[player].texture;
    P fx={t,glitch};SetShaderValue(post,clockLoc,&fx,SHADER_UNIFORM_VEC2);
    BeginShaderMode(post);
    DrawTexturePro(texture,{0,0,float(texture.width),-900},dest,{},0,WHITE);
    EndShaderMode();
}
}

namespace gate {
// The same interlock sits just inside each entrance. Local +Z faces the guard.
void Scene::airlock(const Game& g){
    float u=1-passage,open=ease((u-.275f)/.45f);
    float press=ease(u/.23f)*(1-ease((u-.25f)/.17f));
    float depth=.99f-.125f*press-1.64f*ease((u-.38f)/.62f);
    if(depth<-.12f)return;
    V forward=Vector3Normalize(cam.target-cam.position);
    V center=cam.position+Vector3Normalize(v(forward.x,0,forward.z))*depth;
    rlPushMatrix();rlTranslatef(center.x,center.y,center.z);
    rlRotatef(atan2f(-forward.x,-forward.z)*RAD2DEG,0,1,0);
    C panel=rgb(g.deployed?0x445452:0x375c56),lip=rgb(0x21272a);
    C signal=glow(u<.215f?0xff7134:0x8bf7b2);
    for(float side:{-1.f,1.f}){
        rlPushMatrix();rlTranslatef(side*(.02f+open*1.65f),0,0);
        box({side*1.32f,-.18f,0},2.68f,3.8f,.12f,panel);
        box({side*.055f,-.18f,.072f},.104f,3.7f,.055f,lip);
        box({side*.09f,.07f,.103f},.012f,1.48f,.021f,signal);
        box({side*.78f,.32f,.071f},1.08f,.38f,.047f,lip);
        box({side*.78f,.32f,.099f},1.01f,.31f,.011f,rgb(0x172f38));
        for(int k=0;k<8;k++)box({side*(.31f+.13f*k),.32f,.123f},.018f,.36f,.022f,metal);
        for(int k=0;k<7;k++){
            V a={side*.17f,.95f-.36f*k,.061f};
            tube(a,a+Z*.025f,.017f,metal,-1,6);
        }
        box({side*.91f,-.24f,.084f},1.22f,.12f,.055f,lip);
        for(int i=0;i<9;i++){
            V p={side*(.37f+.135f*i),-.291f,.115f};
            beam(p,p+v(side*.053f,.102f,0),.056f,.007f,yellow);
        }
        if(side<0)label({-.49f,-.025f,.086f},.246f,.246f);
        else{
            box({.266f,-.033f,.12f},.177f,.252f,.084f,black);
            box({.266f,.046f,.166f},.123f,.021f,.021f,signal);
            tube({.266f,-.062f,.158f},{.266f,-.062f,.204f-.033f*press},.051f,signal);
        }
        rlPopMatrix();
    }
    if(u<.43f){
        V palm={.294f+.16f*(1-press),-.118f-.64f*(1-press),.256f+.18f*(1-press)};
        V wrist=palm+v(.052f,-.123f,.103f);
        tube(wrist+v(.125f,-.24f,.19f),wrist,.118f,rgb(0x425d56),.081f);
        tube(wrist,palm,.084f,black,.064f);
        oval(palm,{.086f,.116f,.065f},rubber);
        for(int j=0;j<4;j++){
            V knuckle=palm+v(-.046f+.036f*j,.068f,0);
            V bend=knuckle+v(-.008f,.068f-.011f*j,-.022f);
            tube(knuckle,bend,.022f,rubber,.018f);
            tube(bend,bend+v(.005f,-.003f-j*.011f,-.052f),.02f,black,.016f);
        }
        tube(palm-X*.049f,palm+v(-.092f,.053f,-.052f),.034f,rubber,.023f);
    }
    rlPopMatrix();
}
}
