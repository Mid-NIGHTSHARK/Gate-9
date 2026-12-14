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
unsigned aura(const Enemy& e){
    if(e.flash)return 0x8effff;
    if(e.source)return 0x8cff23;
    if(e.choir)return 0xff30dd;
    if(e.warden)return e.enraged?0xff143b:0xffc83d;
    switch(e.kind){
        case Kind::Siren:return 0xbc61ff;
        case Kind::Brute:return 0xff8a21;
        case Kind::Runner:return 0xff226b;
        default:return 0xff3014;
    }
}
void ring(V p,float radius,float width,C c,int count=48){
    V last=p+X*radius;
    for(int i=1;i<=count;i++){
        float a=2*PI*i/count;
        V next=p+v(cosf(a),0,sinf(a))*radius;
        beam(last,next,width,width,c);last=next;
    }
}
void warningZone(const Enemy& e){
    if(!e.windup)return;
    float progress=1-e.windup/e.warning();
    C c=glow(aura(e));
    V end=atHeight(e.aim,.115f);
    if(e.kind==Kind::Runner){
        V start=atHeight(e.pos,.115f);
        V across=Vector3Normalize(Vector3CrossProduct(Y,end-start))*e.radius();
        for(float s:{-1.f,1.f}){
            beam(start+across*s,end+across*s,.036f,.036f,c);
            for(int i=0;i<5;i++){
                V a=start+(end-start)*(.2f*i+.19f*progress);
                beam(a+across*(.38f*s),a+(end-start)*.05f,.061f,.061f,c);
            }
        }
    }else{
        if(e.choir)for(float side:{-1.f,1.f}){
            V echo=atHeight(e.echoCenter(side),.115f);
            ring(echo,e.radius(),.066f,c);
            ring(echo,e.radius()*(1-progress),.039f,c);
        }
        ring(end,e.radius(),.065f,c);
        ring(end,e.radius()*(1-progress),.039f,c);
        for(int j=0;j<16;j++){
            V d=v(cosf(j*PI/8),0,sinf(j*PI/8));
            beam(end+d*(e.radius()-.28f),end+d*e.radius(),.05f,.05f,c);
        }
        if(e.kind==Kind::Siren){
            V source=atHeight(e.pos,e.core());
            for(int j=0;j<19;j+=2)
                beam(source+(end-source)*(j*.05f),source+(end-source)*((j+1)*.05f),.023f,.023f,c);
        }
    }
}
// Each infected body grows from the same exposed core, including the
// floating siren. Strike animation and hit tests use the same core height.
void mimic(const Enemy& e){
    bool heavy=e.kind==Kind::Brute,fast=e.kind==Kind::Runner;
    C shell=rgb(0x252333),joint=rgb(0x10131f),ivory=rgb(0xb6b5ab),hot=glow(aura(e));
    float charge=e.windup?1-e.windup/e.warning():0;
    float stride=e.stagger || e.windup?0:sinf(e.age*(fast?14.f:heavy?5.f:8.f)+e.pos.x*.58f);
    float s=e.scale();
    rlPushMatrix();rlTranslatef(e.pos.x,0,e.pos.z);rlRotatef(e.angle*RAD2DEG,0,1,0);
    rlScalef(s,s,s);
    V chest=Y*(e.core()/s);
    if(e.kind==Kind::Siren){
        rlTranslatef(0,e.core(),0);
        if(e.choir)for(int j=0;j<12;j++){
            float a=j*PI/6-e.age;
            V root=v(cosf(a),sinf(a),0);
            tube(root*.69f,root*.97f-Z*.21f,.075f,hot,0,5);
        }
        for(int j=0;j<7;j++){
            float a=j*2*PI/7+e.age*1.5f;
            V dir=v(cosf(a),sinf(a),0),side=v(-sinf(a),cosf(a),0);
            V root=dir*(.28f+.1f*charge);
            tube(root,dir*.68f+side*.33f-Z*.17f,.146f,shell,.018f,5);
            tube(root+Z*.073f,dir*.48f+side*.28f+Z*.07f,.073f,ivory,0,4);
            tube(root+Z*.135f,dir*.61f+side*.18f,.044f,hot,0,4);
        }
        for(int i=-2;i<=2;i++){
            V a=v(i*.11f,-.24f,0);
            for(int j=1;j<7;j++){
                V b=a+v(.06f*sinf(j+e.age*4+i),-.16f,.05f*cosf(j+e.age*4));
                tube(a,b,.037f,j==6?hot:shell,.024f,5);a=b;
            }
        }
        oval({},v(.27f,.27f,.24f),hot);
        oval(Z*.205f,v(.138f,.146f,.082f),joint);
        oval(Z*.29f,v(.035f,.087f,.023f),glow(0xfff2ff));
        rlPopMatrix();return;
    }
    float bulk=heavy?1.37f:1.f;
    V hip=chest-v(0,fast?.48f:.51f,fast?.38f:.1f);
    float lift=heavy?charge:e.lunge?.55f:0;
    float swipe=e.kind==Kind::Walker && e.attack>.65f?sinf((1.1f-e.attack)*PI/.45f):0;
    if(e.lunge)rlRotatef(13,1,0,0);
    else if(e.stagger)rlRotatef(-5,1,0,0);
    V skull=chest+v(.05f*stride,fast?.196f:.372f-.088f*charge,e.stagger?-.12f:.127f);
    tube(hip,chest,.137f*bulk,joint,.28f*bulk,7);
    tube(chest,skull,.154f,shell,.102f,7);
    oval(skull,v(.172f,.216f,.169f),joint,5,7);
    tube(skull+v(0,.092f,.079f),skull+v(0,-.223f,.207f),.159f,ivory,.042f,5);
    for(float side:{-1.f,1.f}){
        float phase=stride*side;
        V thigh=hip+X*(side*.116f*bulk);
        V foot=v(side*(fast?.36f:.225f)*bulk,.054f+.173f*std::max(0.f,phase),-.15f+phase*.43f);
        V knee=(thigh+foot)*.5f+v(.11f*side,.04f,.22f);
        tube(thigh,knee,.128f*bulk,shell,.087f*bulk,6);
        tube(knee,foot,.114f*bulk,joint,.056f,6);
        tube(foot,foot+Z*.232f,.091f*bulk,shell,.014f,5);
        tube(knee+Z*.11f,foot+Z*.055f,.024f,hot,.003f,4);
        V shoulder=chest+v(.314f*bulk*side,.128f+.19f*lift,0);
        V elbow=shoulder+v(side*.186f*bulk,-.39f+.49f*lift,-.15f-phase*.19f);
        V hand=elbow+v(side*.051f,-.429f+.61f*lift+.51f*swipe,.27f-phase*.29f+.3f*charge+.53f*swipe);
        tube(chest,shoulder,.18f*bulk,shell,.138f*bulk,6);
        tube(shoulder,elbow,.13f*bulk,shell,.073f*bulk,6);
        tube(elbow,hand,.151f*bulk,shell,.062f*bulk,6);
        tube(elbow+Z*(.146f*bulk),hand+Z*.061f,.03f,hot,.008f,5);
        for(int j=-1;j<=1;j++){
            V claw=hand+X*(j*.055f);
            tube(claw,claw+v(-side*.096f,-.2f+j*.027f,.25f),.039f,ivory,0,4);
        }
        // Rib cage and jagged backward swept spines.
        for(int j=0;j<4;j++){
            V a=chest+v(side*.043f,.051f-.114f*j,.247f*bulk);
            V b=chest+v(side*(.32f-.038f*j)*bulk,.19f-.14f*j,.089f);
            tube(a,b,.046f,j%2?shell:ivory,.075f,4);
            tube(a-Y*.045f,b-Y*.055f,.017f,hot,.023f,4);
            V root=shoulder+v(.036f*j*side,-.076f*j,-.04f);
            V tip=root+v(side*(.16f+.073f*j),(.48f-.104f*j)*bulk,-.27f);
            tube(root,tip,heavy?.189f:.089f,shell,0,5);
            tube(root+Z*(heavy?.16f:.061f),tip,.023f,hot,0,4);
        }
        tube(skull+v(.028f*side,-.034f,.239f),skull+v(.172f*side,.046f,.166f),.039f,hot,.022f,4);
        tube(skull+v(side*.13f,.06f,0),skull+v(side*.251f,.32f,-.17f),.077f,shell,0,5);
        if(heavy)oval(shoulder,v(.25f,.23f,.24f),shell,4,6);
    }
    if(e.source)for(int j=0;j<8;j++){
        float side=j%2?-1:1;
        V p=chest-Z*.24f;
        for(int i=1;i<=7;i++){
            float phase=j*2.32f+i*.76f+e.age*3.1f;
            V next=p+v(side*(.18f+.11f*cosf(phase)),.09f*(j/2-1.5f)+.14f*sinf(phase),-.12f*cosf(phase*.41f));
            tube(p,next,.14f-.015f*i,i%2?hot:joint,.125f-.015f*i,6);
            p=next;
        }
    }
    if(e.warden){
        for(int k=-5;k<=5;k++){
            V radial=v(sinf(k*.38f),cosf(k*.38f),0);
            V root=skull+radial*.37f-Z*.27f;
            V tip=root+radial*(.19f+(k%2?.1f:.28f)+.04f*sinf(e.age*7+k));
            tube(root,tip,.092f,shell,0,5);
            tube(root+Z*.084f,tip+radial*.074f,.043f,hot,0,4);
        }
    }
    V core=chest+Z*(.269f*bulk);
    oval(core,v(.157f,.182f,.107f),hot,5,8);
    oval(core+Z*.091f,v(.059f,.113f,.039f),glow(0xffebbf),4,6);
    rlPopMatrix();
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
    float low=1-(row+1)*.0625f;
    rlEnd();rlSetTexture(signs.texture.id);rlBegin(RL_QUADS);
    rlColor4ub(255,255,255,249);
    vertex(center-a-b,0,low);vertex(center+a-b,1,low);
    vertex(center+a+b,1,low+.0625f);vertex(center-a+b,0,low+.0625f);
    rlEnd();rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
}
void Scene::city(const Game& g){
    const auto& f=g.field;
    std::mt19937 rng(804);
    if(f.room!=Street)interior(g);
    else{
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
    streetSign({0,5.23f,-16.4f},X,8,(g.save.night-1)%3);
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
    if(f.pursuit() || f.transit==Transit::Safe){
        // The overnight shuttle waits just beyond the end of the pedestrian lane.
        V c={-1.6f,0,-36.1f};
        C ochre=rgb(0xb86b25),porcelain=rgb(0xc9c8b1);
        box(c+Y*1.81f,10.6f,2.55f,2.62f,ochre);
        box(c+Y*2.4f,10.68f,1.51f,2.69f,dark);
        box(c+Y*3.18f,10.56f,.21f,2.81f,porcelain);
        box(c+Y*.74f,10.73f,.22f,2.71f,dark);
        for(int j=-4;j<=4;j++){
            V p=c+v(j*1.16f,2.43f,1.35f);
            if(j){
                box(p,1.02f,1.14f,.058f,glow(j%3?0xa97741:0x634437));
                box(p+Z*.04f,1.07f,.041f,.06f,steel);
                if(j%2){
                    oval(p+v(.14f,-.24f,.06f),{.18f,.23f,.035f},dark);
                    oval(p+v(.14f,-.53f,.06f),{.34f,.18f,.039f},dark);
                }
            }else{
                box(p-Y*.61f,1.26f,2.52f,.13f,dark);
                for(int s:{-1,1})box(p+v(.54f*s,-.61f,.08f),.043f,2.41f,.05f,glow(0xffcd68));
                for(int k=0;k<3;k++)box(p+v(0,-1.91f-.2f*k,.12f+.18f*k),1.15f,.065f,.25f,porcelain);
            }
        }
        for(float sign:{-1.f,1.f}){
            V wheel=c+v(sign*3.62f,.57f,1.36f);
            tube(wheel-Z*.27f,wheel+Z*.15f,.61f,dark,-1,20);
            tube(wheel+Z*.14f,wheel+Z*.17f,.32f,steel);
            V brake=c+v(sign*5.12f,1.16f,1.35f);
            box(brake,.24f,.31f,.11f,glow(0xff3210));
            light(brake+Z*.1f,2.5f,0xfc2607);
        }
        streetSign(c+v(0,3.58f,1.35f),X,5.8f,15);
        light(c+v(0,1.7f,1.46f),3.5f,0xfba335);
        if(f.pursuit()){
            bool run=f.transit==Transit::Running && f.wave && !f.peril;
            human(atHeight(f.passenger),g.line.front().style,run?sinf(f.clock*10):0,run?187.f:0);
            ring(atHeight(f.passenger,.09f),.64f,.039f,glow(f.peril?0xff480a:0xffcc62));
        }
    }
    if(!g.deployed && g.splitFeed()){
        human({0,0,-1.25f},g.person().style,0,19);
    }
    // Rain drifts through the pools of light.
    for(int i=0;i<int(780*g.rain);i++){
        float y=6.f-fmodf(t*(5+(i%7)*.3f)+i*3.14f,6);
        V a={float(int(rng()%2200)-1100)*.01f,y,4-float(rng()%4300)*.01f};
        if(Vector3Distance(a,cam.position)>1.65f)
            beam(a,a+v(.032f,.19f,0),.008f,.008f,rgb(0x8d9fa9));
    }
    for(int j=0;j<int(99*g.rain);j++){
        float phase=fmodf(t*2.9f+j*.731f,1);
        V impact={float(int(rng()%1300)-650)*.01f,.014f,3-float(rng()%3900)*.01f};
        if(Vector3Distance(impact,cam.position)<13)
            ring(impact,.02f+.169f*phase,.006f,shade(zinc,1-.44f*phase),9);
    }
    if(g.owns(Floodlights)){
        for(float side:{-1.f,1.f}){
            V a={side*2.76f,3.2f,3.48f};
            box(a,1.15f,.26f,.17f,glow(0x55eeff));light(a-Z*.11f,3.1f,0x38bbff);
        }
        ring(atHeight(door,.1f),5,.021f,glow(0x54c2ea));
    }
    // Residents cross between lit doors and hurry out of view during alarms.
    if(!f.endless && !g.splitFeed() && !f.pursuit() && f.enemies.empty() && f.job!=Call::Trace){
        for(int i=0;i<3;i++){
            float side=i==1?1.f:-1.f;
            float u=fmodf(f.clock*.089f+i*.31f,1);
            float z=-9-i*10.f-4.5f*cosf(PI*u);
            V p={side*(9.2f-1.38f*sinf(u*PI)),.08f,z};
            human(p,g.line[i].style,sinf(f.clock*6+i),-side*41*cosf(PI*u));
        }
    }
    if(!f.endless)for(int j=Hospital;j<=Shops;j++){
        auto loc=entrance[j];float side=loc.x>0?1.f:-1.f;
        V p={side*9.97f,1.43f,loc.z};
        unsigned tint=f.interiorCase() && f.destination==j?0xffae32:0x4edbff;
        box(p,.16f,2.8f,3.14f,dark);
        for(int k:{-1,1}){
            box(p+Z*(k*1.41f),.21f,2.73f,.091f,glow(tint));
            box(p+Z*(k*.68f)-X*(side*.11f),.08f,2.56f,1.31f,steel);
            box(p+v(-side*.16f,.44f,k*.68f),.08f,.57f,.86f,dark);
        }
        streetSign(p+v(-side*.25f,1.54f,0),Z*side,4.8f,7+j);
        light(p-X*(side*.41f),2.85f,tint);
        ring(atHeight(loc,.12f),1.14f,.049f,glow(tint));
    }
    }
    for(int i=0;i<2;i++)if(!(f.looted[f.room]&(1<<i))){
        V p=atHeight(salvage[i],.34f);
        box(p,1.18f,.62f,.72f,dark);box(p+Y*.25f,1.22f,.15f,.76f,steel);
        for(float side:{-1.f,1.f})box(p+X*(side*.41f),.072f,.68f,.787f,glow(0x268fe5));
        box(p+Y*.36f,.28f,.042f,.18f,glow(0xb4ffff));light(p+Y*.47f,1.5f,0x288aff);
    }
    for(int j=0;j<4;j++)if(!(f.broken[f.room]&(1<<j))){
        V p=atHeight(crates[j],.49f);
        box(p,1.05f,.98f,1.05f,steel);
        for(float s:{-1.f,1.f}){
            box(p+Y*(s*.378f),1.07f,.11f,1.07f,dark);
            box(p+Y*(s*.28f),1.08f,.042f,1.08f,glow(0xff6323));
            for(float d:{-1.f,1.f})beam(p+v(-.32f,d*.26f,.54f*s),p+v(.32f,-d*.26f,.54f*s),.073f,.067f,stripe);
        }
        light(p+Y*.53f,1.4f,0xff4110);
    }
    if(f.onSite()){
        V survivor=atHeight(f.survivor);
        if(f.escort)human(survivor,g.line[f.subject].style,(f.player-f.survivor).length()>1.5f?sinf(9*t):0,
             atan2f(f.player.x-f.survivor.x,f.player.z-f.survivor.z)*RAD2DEG);
        if(!f.stageDone()){
            V p=atHeight(f.objective());
            ring(p+Y*.05f,1.13f,.042f,glow(0xffc13a));
            if(f.mission==Case::Rescue || (f.mission==Case::Missing && f.stage>0)){
                human(p,g.line[f.subject].style,0,atan2f(f.player.x-p.x,f.player.z-p.z)*RAD2DEG);
            }else if(f.mission==Case::Missing){
                oval(p+Y*.29f,v(.5f,.31f,.32f),stripe);
                box(p+Y*.58f,.27f,.055f,.17f,glow(0xeeeeac));
            }else{
                box(p+Y*.87f,.97f,1.73f,.72f,steel);
                for(int j=0;j<6;j++)box(p+Y*(.34f+.13f*j),1.f,.056f,.74f,dark);
                for(int j:{-1,1})box(p+v(0,1.39f,.38f*j),.73f,.39f,.054f,glow(0xf8a235));
                if(f.mission==Case::Source)oval(p+Y*1.98f,v(.48f,.49f,.49f),glow(0xff1753));
            }
            light(p+Y*1.58f,2.17f,0xff9314);
        }
    }
    if(f.job==Call::Trace && f.mission==Case::Passes)for(int i=0;i<3;i++)if(!(f.scanned&(1<<i))){
        V p=atHeight(f.sites[i]);
        human(p,g.admitted[i] || i==f.carrier?g.line[i].style:(g.line[i].style+5)%20,0,atan2f(cam.position.x-p.x,cam.position.z-p.z)*RAD2DEG);
        tube(p+Y*.008f,p+Y*.015f,.75f,rgb(0x367d88));
        if(i==f.scanning)tube(p+Y*(.14f+1.7f*f.progress),p+Y*(.17f+1.7f*f.progress),.54f,glow(0x5effee));
    }
    for(const auto& e:f.enemies){
        warningZone(e);
        if(e.shadow){
            // The stolen coat is still intact. Long dark fingers and a pale
            // outline distinguish the double even without the HUD.
            V feet=atHeight(e.pos);
            human(feet,g.line.front().style,e.frozen?0:sinf(e.age*13),e.angle*RAD2DEG,true);
            unsigned edge=e.frozen?0xa8f5ff:0xe03249;
            for(int j=0;j<14;j++){
                float a=j*2.4f;
                V p=feet+v(.45f*cosf(a),fmodf(j*.45f+(e.frozen?0:e.age),2.03f),.42f*sinf(a));
                beam(p,p+Y*(e.frozen?.21f:.09f),.014f,.014f,glow(edge));
            }
            light(feet+Y*1.52f,2.1f,edge);
            continue;
        }
        mimic(e);
        float reach=(e.kind==Kind::Brute?.56f:.43f)*e.scale();
        V core=atHeight(e.pos,e.core())+v(sinf(e.angle),0,cosf(e.angle))*reach;
        light(core,(e.windup?2.48f:1.46f)*e.scale(),aura(e));
        if(e.windup)light(atHeight(e.aim,.26f),3,aura(e));
    }
    for(auto& b:f.bursts){
        float u=b.age/.46f;
        if(b.killed){
            light(atHeight(b.pos,b.height),3*(1-u),0x199bef);
            for(int i=0;i<14;i++){
                V dir=v(cosf(i*2.4f),sinf(i*7.71f)+.55f,sinf(i*2.4f));
                V p=atHeight(b.pos,b.height)+dir*(1.16f*u)-Y*(u*u*1.36f);
                tube(p,p+dir*(.35f*(1-u)),.095f*(1-u),i%3?dark:glow(0x88fbff),0,4);
            }
        }
        for(int i=0;i<(b.killed?36:12);i++){
            V offset=v(cosf(i*2.4f),sinf(i*13.2f)+.46f,sinf(i*2.4f));
            V p=atHeight(b.pos,b.height)+offset*(u*(b.killed?1.8f:.68f))-Y*(u*u);
            beam(p,p+offset*(.21f*(1-u)),.027f,.027f,glow(i%3?0x62f5ff:0xff8c3a));
        }
    }
    if(f.pulseVisual>0){
        float r=(.56f-f.pulseVisual)*12;
        auto pt=[&](int j){return atHeight(f.pulseCenter,.22f)+v(cosf(j*PI/32),0,sinf(j*PI/32))*r;};
        for(int j=0;j<64;j++)beam(pt(j),pt(j+1),.097f,.085f,glow(0x72faff));
    }
    if(f.dome>0){
        V p=atHeight(f.domePos,.13f);
        ring(p,3.5f,.051f,glow(0x44ffca));
        for(int i=0;i<20;i++){
            float a=i*PI*.1f+.23f*t;
            V d=v(cosf(a),0,sinf(a));
            beam(p+d*3.5f,p+d*3.5f+Y*(.4f+.28f*sinf(a*6)),.048f,.048f,glow(0x57ffbf));
        }
    }
    if(f.nova>0){
        V p=atHeight(f.novaPos,.49f);
        for(int i=0;i<4;i++)
            ring(p+Y*(i*.33f),(.63f-f.nova)*(10-i),f.nova*.17f,glow(0xfa54fa));
        light(p,f.nova*10,0xb532ff);
    }
    if(f.finisher>0){
        V p=atHeight(f.finisherPos,1);
        for(int j=0;j<3;j++)ring(p+Y*(j*.49f-.55f),f.finisher*(2+j),.037f,glow(0xa2fcff));
        light(p,f.finisher*7,0x19eaff);
    }
    if(g.deployed)emitter(f);
}
void Scene::emitter(const Field& f){
    V dir=Vector3Normalize(cam.target-cam.position),right=Vector3Normalize(Vector3CrossProduct(dir,Y));
    V up=Vector3CrossProduct(right,dir);
    float kick=f.shot/.155f;
    float swing=f.vent>0?sinf(PI*f.vent/1.15f):0;
    V base=cam.position+dir*(.49f-.035f*kick)+right*(.248f+.012f*f.motion*sinf(f.walk*.5f))
            -up*(.201f+.006f*f.motion*cosf(f.walk)-.028f*kick+.095f*swing+.073f*sinf(PI*f.dash/.28f));
    V axis=Vector3Normalize(dir-right*.227f+up*(.094f+.085f*kick+.45f*swing));
    right=Vector3Normalize(Vector3CrossProduct(axis,up));up=Vector3CrossProduct(right,axis);
    auto piece=[&](float x,float y,float z,float w,float h,float d,C c){
        block(base+right*x+up*y+axis*z,right*(w*.5f),up*(h*.5f),axis*(d*.5f),c);
    };
    auto local=[&](float x,float y,float z){return base+right*x+up*y+axis*z;};
    auto sleeve=[&](float a,float b,float r,float end,C c){
        tube(local(0,0,a),local(0,0,b),r,c,end,12);
    };
    C energy=glow(f.vent?0xff6422:f.charge==100?0x57ffff:0x55ccff);
    C carbon=rgb(0x171a21),graphite=rgb(0x303847),ceramic=rgb(0x8d9a9d);
    // Rotating induction rings around a UV crystal.
    sleeve(-.118f,.078f,.083f,.069f,graphite);
    sleeve(-.128f,-.109f,.079f,.087f,carbon);
    sleeve(-.132f,-.129f,.055f,.055f,steel);
    sleeve(-.136f,-.132f,.05f,.05f,carbon);
    sleeve(.073f,.31f,.03f,.018f,energy);
    sleeve(.067f,.09f,.074f,.064f,carbon);
    sleeve(.09f,.096f,.064f,.064f,energy);
    sleeve(.096f,.123f,.064f,.047f,steel);
    for(int i=0;i<3;i++){
        float z=.161f+.064f*i+.016f*kick;
        float radius=.062f+.006f*sinf(f.clock*4+i);
        for(int j=0;j<12;j++){
            float a=j*PI/6+f.clock*(i==1?-1:1)+f.arc*7;
            V radial=right*cosf(a)+up*sinf(a),tangent=up*cosf(a)-right*sinf(a);
            V center=base+axis*z+radial*radius;
            block(center,radial*.009f,tangent*(.27f*radius),axis*.013f,carbon);
            block(center+radial*.009f,radial*.003f,tangent*(.26f*radius),axis*.009f,j%3?steel:energy);
        }
    }
    piece(0,-.064f,.036f,.121f,.052f,.32f,carbon);
    piece(0,-.103f,-.054f,.093f,.062f,.147f,graphite);
    for(float s:{-1.f,1.f}){
        piece(.073f*s,0,-.011f,.027f,.083f,.183f,carbon);
        piece(.082f*s,.003f,-.03f,.016f,.064f,.112f,ceramic);
        piece(.082f*s,.003f,.034f,.017f,.064f,.01f,stripe);
        for(int j=0;j<5;j++)piece(.09f*s,.002f,-.06f+.013f*j,.004f,.03f,.006f,carbon);
        piece(.052f*s,.057f,-.014f,.022f,.025f,.148f,graphite);
        piece(.052f*s,.071f,-.012f,.006f,.003f,.116f,energy);
    }
    piece(0,.076f,-.024f,.07f,.012f,.154f,carbon);
    for(int j=0;j<8;j++)piece(0,.084f,-.076f+.015f*j,.037f,.004f,.008f,j*2<f.cells?energy:steel);
    for(int i=0;i<24;i++){
        float a=i*PI/12;
        V radial=right*sinf(a)+up*cosf(a),tangent=right*cosf(a)-up*sinf(a);
        block(local(0,0,-.134f)+radial*.063f,radial*.004f,tangent*.005f,axis*.003f,
              i*100<24*f.charge?energy:steel);
    }
    for(float s:{-1.f,1.f})piece(.012f*s,0,-.137f,.007f,.036f,.003f,energy);
    piece(0,0,-.137f,.035f,.006f,.003f,energy);
    V tip=base+axis*.32f;
    light(tip,.27f,0x1ccdee);
    if(f.shot>.07f){
        beam(tip,atHeight(f.impact,f.impactY),.016f,.016f,glow(0x7bfcff));
        light(tip,.58f,0x42faff);
    }
    if(f.arc>0){
        V start=tip;
        for(auto link:f.links){
            V end=atHeight(link.pos,link.height),prev=start;
            for(int j=1;j<=19;j++){
                float u=j/19.f,seed=37*j+floorf(f.arc*42);
                V offset=(right*sinf(seed*5.721f)+up*sinf(seed*15.41f))*(.21f*sinf(u*PI));
                V next=start+(end-start)*u+offset;
                float width=.049f*sqrtf(f.arc/.36f);
                beam(prev,next,width,width,glow(0xaaffff));
                if(j%3==0){
                    light(next,1.5f,0x148cff);
                    beam(next,next+offset*2,width*.33f,width*.33f,glow(0x46afff));
                }
                prev=next;
            }
            light(end,2.76f,0x33cfff);start=end;
        }
    }
}
}
