#include "draw.hpp"
#include <random>
namespace gate {
namespace {
const C dark=rgb(0x18202a),steel=rgb(0x465564),zinc=rgb(0x839090),stripe=rgb(0xe29b36);
V atHeight(Ground p,float y=0){return {p.x,y,p.z};}
void cable(V a,V b,float sag){
    V prev=a;
    for(int i=1;i<=12;i++){
        float u=i/12.f;
        V next=a+(b-a)*u-Y*(4*sag*u*(1-u));
        beam(prev,next,.032f,.032f,dark);prev=next;
    }
}
void barricade(V center,float w){
    box(center,w,1.1f,.42f,steel);
    box(center-Y*.35f,w,.4f,.68f,dark);
    for(int i=0;i<int(w);i++){
        V pt=center+X*(i+.5f-.5f*w);
        for(float s:{-1.f,1.f})
            beam(pt+v(-.21f,-.1f,s*.223f),pt+v(.16f,.48f,s*.223f),.36f,.023f,stripe);
    }
    for(float s:{-1.f,1.f})box(center+v(s*(w*.5f-.3f),.6f,0),.18f,.11f,.19f,glow(0xff4831));
}
}
void Scene::streetSign(V center,V axis,float width,int row){
    V a=axis*(width*.5f),b=Y*(width*.0625f);
    float low=1-(row+1)*.125f;
    rlEnd();rlSetTexture(signs.texture.id);rlBegin(RL_QUADS);
    rlColor4ub(255,255,255,249);
    vertex(center-a-b,0,low);vertex(center+a-b,1,low);
    vertex(center+a+b,1,low+.125f);vertex(center-a+b,0,low+.125f);
    rlEnd();rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
}
void Scene::city(const Game& g){
    const auto& f=g.field;
    std::mt19937 rng(804);
    box({0,-.115f,-17},34,.22f,55,rgb(0x414959,253));
    for(int s:{-1,1}){
        float side=float(s);
        box({side*9.6f,.036f,-17},5.45f,.08f,53,rgb(0x535e65));
        box({side*6.84f,.078f,-17},.119f,.149f,52,zinc);
        box({side*.16f,.002f,-17},.083f,.006f,45,stripe);
        for(int m=0;m<16;m++){
            box({side*5.97f,.002f,4.f-m*3},.1f,.005f,1.74f,rgb(0xe3d9ae));
            box({side*9.6f,.078f,4.f-m*3},5.4f,.006f,.036f,dark);
        }
        // Recessed storefronts and tenements run along the playable sidewalks.
        for(int j=0;j<8;j++){
            float z=4-j*7.1f,h=11.f+float(rng()%13);
            box({side*14.12f,h/2,z},7.6f,h,7.04f,rgb(j%2?0x5c595d:0x46525d));
            box({side*10.23f,2,z},.15f,4,6.8f,dark);
            box({side*10.1f,3.84f,z},1.1f,.26f,7.08f,steel);
            box({side*10.09f,3.58f,z},.18f,.06f,6.7f,glow(s<0?0x25c9e4:0xff7848));
            for(int k=-2;k<=2;k++)
                box({side*10.12f,1.43f,z+k*1.22f},.06f,2.71f,1.13f,rgb(k==0?0x111b26:0x224655));
            if(j%2==1){
                for(int r=0;r<13;r++)box({side*10.05f,.28f+r*.195f,z},.08f,.17f,6.1f,steel);
            }
            for(float y=5.25f;y<h-1;y+=2.56f){
                box({side*10.24f,y-.95f,z},.43f,.18f,7,steel);
                for(int k=-2;k<=2;k++){
                    unsigned value=rng()%8;
                    V p={side*10.29f,y,z+k*1.28f};
                    box(p,.16f,1.39f,.91f,value>2?dark:glow(value?0x947251:0x487d92));
                    box(p-X*(side*.09f),.03f,.084f,.92f,dark);
                }
            }
            box({side*13.85f,h+.28f,z},8.34f,.55f,7.1f,dark);
            if(j>0 && j<7)streetSign({side*9.999f,3.17f,z},Z*side,5.9f,4+(j+(s>0))%4);
        }
        for(int j=0;j<5;j++){
            float z=-10.f*j,x=side*9.95f;
            box({x,2.55f,z},.19f,5.1f,.2f,dark);
            box({x,.57f,z},.33f,1.14f,.32f,steel);
            box({x,.87f,z},.35f,.21f,.34f,stripe);
            beam({x,4.1f,z},{side*8.19f,4.82f,z},.115f,.11f,steel);
            box({side*8.73f,4.86f,z},2.77f,.13f,.17f,dark);
            box({side*7.75f,4.74f,z},.95f,.18f,.54f,steel);
            box({side*7.75f,4.61f,z},.86f,.085f,.45f,glow(s<0?0xb3faff:0xffad50));
            light({side*7.75f,4.45f,z},3.9f,s<0?0x2bb8ff:0xff691b);
            if(j<4)cable({x,5,z},{x,5,z-10},.68f);
            if(s==1 && j%2==0)cable({x,5,z},{-x,5,z-.8f},1.2f);
        }
        // High-rise silhouettes on the far side of the checkpoint.
        for(int i=-4;i<=4;i++){
            float h=12.f+rng()%22,z=s<0?-45.f-rng()%9:11.f+rng()%6;
            V p={i*6.04f,h*.5f,z};
            box(p,6.01f,h,5,steel);
            for(int j=0;j<30;j++){
                float y=2+float(rng()%int(h-3));
                box({p.x+(int(rng()%5)-2)*1.1f,y,z-2.51f*s},.61f,.52f,.08f,glow(j%3?0x958a6b:0x6d9eac));
            }
            box({p.x,h+.53f,z},.1f,1.1f,.1f,steel);box({p.x,h+1.15f,z},.21f,.22f,.21f,glow(0xff4025));
        }
        for(float z:{-8.f,-25.f})for(int k=0;k<6;k++)
            box({side*(.68f+k*1.1f),.006f,z},.57f,.007f,2.6f,rgb(0xa5aeac));
        barricade({side*7.69f,.55f,-38.3f},5);
        barricade({side*2.56f,.55f,-38.3f},5);
        barricade({side*6.87f,.55f,4.08f},7);
        box({side*5,3,-37.98f},.27f,6,.28f,steel);
    }
    box({0,5.5f,-38},10.44f,1.54f,.43f,dark);
    streetSign({0,5.5f,-37.76f},X,9.74f,6);
    for(int k=-1;k<2;k++){
        box({k*2.f,4.62f,-37.85f},.75f,.17f,.12f,glow(0xff321e));
        light({k*2.f,4.53f,-37.64f},3.6f,0xff2607);
    }
    // Landmarks are outside the traversable road and sidewalks.
    if(g.save.night==1){
        for(int side:{-1,1})for(int i=0;i<4;i++){
            float z=-6-i*7.f;
            for(int j=0;j<12;j++){
                V a={10.f*side,3.46f,z+j*.47f};
                beam(a,a+v(-2.52f*side,-.68f,0),.076f,.47f,j%2?rgb(0xa74732):rgb(0xd0b793));
                box(a+v(-side*2.52f,-.78f,0),.095f,.23f,.46f,j%2?rgb(0x98352a):rgb(0xd8bd97));
            }
            for(int j=0;j<5;j++){
                V p={side*8.26f,2.59f,z+.56f+j*1.13f};
                oval(p,{.114f,.21f,.114f},glow(0xff7334),5,8);
                light(p-Y*.184f,1.12f,0xff4821);
            }
        }
    }else if(g.save.night==2){
        float x=fmodf(t*5,59.f)-29.5f;
        for(int car=0;car<3;car++){
            V center={x+7.f*(car-1),8.12f,-18};
            box(center,6.86f,2.9f,2.67f,steel);
            for(int side:{-1,1}){
                box(center+Z*(side*1.348f)-Y*.56f,6.84f,.19f,.061f,stripe);
                for(int j=-2;j<=2;j++)
                    box(center+v(1.27f*j,.36f,1.36f*side),1.05f,1.06f,.081f,glow(j%2?0x909065:0xe2c083));
            }
        }
    }else{
        for(int s:{-1,1})for(int k=0;k<3;k++){
            V p={s*8.66f,5.62f,-7.f-11.f*k};
            box(p+X*(s*.83f),.12f,1.54f,.1f,steel);
            box(p,2.17f,2.17f,.34f,dark);
            box(p,1.81f,.52f,.4f,glow(0xff4540));
            box(p,.52f,1.81f,.41f,glow(0xff4540));
            for(int front:{-1,1})light(p+Z*(front*.24f),3.6f,0xff2413);
        }
    }
    // Elevated line and district identifier.
    for(float x:{-9.98f,9.98f})box({x,3,-18},.6f,6,.55f,steel);
    box({0,6.18f,-18},21,.74f,3.12f,dark);
    for(float z:{-19.45f,-16.55f})box({0,5.9f,z},21,.14f,.24f,zinc);
    box({0,5.23f,-16.59f},8.1f,1.19f,.32f,dark);
    streetSign({0,5.23f,-16.4f},X,8,g.save.night-1);
    streetSign({0,5.23f,-16.78f},X*-1,8,7);
    for(int j=-3;j<=3;j++)box({j*2.9f,5.7f,-18},1.35f,.06f,.26f,glow(0x90ecfe));
    for(int k=0;k<4;k++)cable({-10,8.f+k*.63f,-5.f-k},{10,7.f+k*.57f,-9.f-k},1.4f+.35f*k);
    // The rear door of the security cabin.
    box({0,1.88f,6.21f},6.7f,3.76f,4.24f,steel);
    box({0,3.96f,6},7.2f,.42f,5.32f,dark);
    box({0,3.76f,3.36f},7.21f,.086f,.11f,stripe);
    for(int s:{-1,1}){
        box({s*2.12f,1.75f,4},1.94f,1.48f,.25f,dark);
        for(int i=0;i<5;i++)box({s*2.12f,1.18f+i*.27f,3.845f},1.79f,.238f,.11f,zinc);
        box({s*3.27f,1.9f,4.01f},.23f,3.81f,.27f,dark);
        box({s*1.015f,1.29f,3.82f},.087f,2.57f,.12f,glow(0x55ffd1));
    }
    box({0,1.33f,3.98f},1.95f,2.68f,.32f,dark);
    box({0,1.29f,3.79f},1.64f,2.5f,.084f,steel);
    box({.61f,1.28f,3.73f},.14f,.42f,.12f,stripe);
    streetSign({0,3.12f,3.72f},X*-1,5.83f,3);
    label({0,1.65f,3.738f},-.93f,.93f);
    light({0,2.71f,3.65f},3,0x54ffd5);
    if(f.medkit){
        V base=atHeight(supplies,.49f+.09f*sinf(t*3));
        oval(base,{.42f,.42f,.42f},rgb(0x183537));
        for(int i=0;i<2;i++){
            V dir=i?Z:X;
            face(base+dir*.421f,(i?X:Z)*.253f,Y*.063f,glow(0x56ffad));
            face(base+dir*.422f,(i?X:Z)*.063f,Y*.253f,glow(0x56ffad));
        }
        light(base+Y*.26f,2,0x51ffbb);
    }
    // Rain drifts through the pools of light.
    for(int i=0;i<440;i++){
        float y=6.f-fmodf(t*(5+(i%7)*.3f)+i*3.14f,6);
        V a={float(int(rng()%2200)-1100)*.01f,y,4-float(rng()%4300)*.01f};
        beam(a,a+v(.032f,.19f,0),.008f,.008f,rgb(0x8d9fa9));
    }
    if(f.job==Call::Trace)for(int i=0;i<3;i++)if(!(f.scanned&(1<<i))){
        V p=atHeight(f.sites[i]);
        human(p,g.admitted[i] || i==f.carrier?g.line[i].style:(g.line[i].style+5)%20,0,atan2f(cam.position.x-p.x,cam.position.z-p.z)*RAD2DEG);
        tube(p+Y*.008f,p+Y*.015f,.75f,rgb(0x367d88));
        if(i==f.scanning)tube(p+Y*(.14f+1.7f*f.progress),p+Y*(.17f+1.7f*f.progress),.54f,glow(0x5effee));
    }
    for(auto& e:f.enemies){
        V p=atHeight(e.pos);
        float s=e.scale(),speed=e.kind==Kind::Runner?14.f:8.f;
        unsigned aura=e.flash>0?0x9cffff:e.kind==Kind::Brute?0xff7027:e.kind==Kind::Runner?0xfb2c77:0xff3222;
        tube(p+Y*.008f,p+Y*.014f,.49f*s,dark);
        rlPushMatrix();rlTranslatef(p.x,0,p.z);rlRotatef(e.angle*RAD2DEG,0,1,0);
        rlScalef(s,s,s);
        float swing=std::sin(e.age*speed+e.pos.x*.58f);
        if(e.stagger>0)rlRotatef(-10,1,0,0);
        else if(e.attack>.72f)rlRotatef(11,1,0,0);
        human({0,0,0},2,e.stagger?0:swing,0,true);
        oval({0,1.318f,.265f},{.113f,.128f,.067f},glow(aura));
        for(int side:{-1,1}){
            for(int k=0;k<3;k++)beam({0,1.32f-.085f*k,.271f},{side*.186f,1.43f-k*.093f,.198f},.012f,.018f,glow(aura));
            if(e.kind==Kind::Brute){
                oval({side*.31f,1.44f,0},{.199f,.21f,.205f},steel);
                for(int j=0;j<3;j++)tube({side*.29f,1.56f,j*.08f-.08f},{side*(.48f+.06f*j),1.91f-.07f*j,0},.061f,glow(aura),0,6);
            }
        }
        rlPopMatrix();
        light(p+v(.41f*s*sinf(e.angle),1.32f*s,.41f*s*cosf(e.angle)),1.34f*s,aura);
    }
    for(auto& b:f.bursts){
        float u=b.age/.46f;
        for(int i=0;i<(b.killed?36:12);i++){
            V offset=v(cosf(i*2.4f),sinf(i*13.2f)+.46f,sinf(i*2.4f));
            V p=atHeight(b.pos,b.height)+offset*(u*(b.killed?1.8f:.68f))-Y*(u*u);
            beam(p,p+offset*(.21f*(1-u)),.027f,.027f,glow(i%3?0x62f5ff:0xff8c3a));
        }
    }
    if(f.pulse>6.44f){
        float r=(7-f.pulse)*12;
        auto pt=[&](int j){return atHeight(f.pulseCenter,.22f)+v(cosf(j*PI/32),0,sinf(j*PI/32))*r;};
        for(int j=0;j<64;j++)beam(pt(j),pt(j+1),.097f,.085f,glow(0x72faff));
    }
    if(g.deployed)emitter(f);
}
void Scene::emitter(const Field& f){
    V dir=Vector3Normalize(cam.target-cam.position),right=Vector3Normalize(Vector3CrossProduct(dir,Y));
    V up=Vector3CrossProduct(right,dir);
    float kick=f.shot/.155f;
    float swing=f.vent>0?sinf(PI*f.vent/1.15f):0;
    V base=cam.position+dir*(.432f-.035f*kick)+right*(.223f+.012f*f.motion*sinf(f.walk*.5f))
            -up*(.174f+.006f*f.motion*cosf(f.walk)-.028f*kick+.095f*swing);
    V axis=Vector3Normalize(dir-right*.166f+up*(.094f+.085f*kick+.45f*swing));
    right=Vector3Normalize(Vector3CrossProduct(axis,up));up=Vector3CrossProduct(right,axis);
    auto piece=[&](float x,float y,float z,float w,float h,float d,C c){
        block(base+right*x+up*y+axis*z,right*(w*.5f),up*(h*.5f),axis*(d*.5f),c);
    };
    C energy=glow(f.vent?0xff6928:0x54f6fc);
    piece(0,0,0,.158f,.136f,.251f,dark);
    piece(0,0,-.119f,.173f,.139f,.055f,steel);
    piece(0,.028f,-.149f,.128f,.043f,.01f,dark);
    for(int j=0;j<8;j++)if(j*2<f.cells)piece(-.05f+.0143f*j,.028f,-.155f,.01f,.021f,.006f,energy);
    for(float side:{-1.f,1.f}){
        piece(.065f*side,.029f,.016f,.04f,.091f,.19f,stripe);
        piece(.065f*side,.06f,.008f,.021f,.039f,.173f,steel);
        for(int j=0;j<4;j++)piece(.066f*side,.081f,.011f+j*.024f,.014f,.003f,.012f,energy);
        piece(.054f*side,.014f,.226f,.021f,.066f,.245f,steel);
        piece(.054f*side,.054f,.226f,.012f,.012f,.208f,energy);
    }
    tube(base+axis*.093f,base+axis*.36f,.049f,energy);
    for(int i=0;i<6;i++){
        V p=base+axis*(.123f+.041f*i);tube(p,p+axis*.017f,.062f,dark);
    }
    piece(0,-.093f,-.079f,.104f,.082f,.136f,rgb(0x272a2d));
    piece(0,.064f,-.033f,.074f,.016f,.131f,steel);
    piece(0,.074f,-.033f,.019f,.007f,.10f,energy);
    V tip=base+axis*.366f;
    if(f.shot>.07f){
        beam(tip,atHeight(f.impact,f.impactY),.021f,.021f,glow(0x7bfcff));
        light(tip,.72f,0x42faff);
    }
}
}
