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
    if(e.flash || e.chill)return 0x8effff;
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
// Folded skin, sunken sockets and a split jaw. The same face grows inside
// the siren's bell and out of the necks of former passengers.
void husk(V p,float tilt,float gape,C skin,C eye){
    rlPushMatrix();rlTranslatef(p.x,p.y,p.z);rlRotatef(tilt,0,0,1);
    C hollow=rgb(0x170f15),scar=rgb(0x71362d),bone=rgb(0xd7c8a2);
    oval({0,.037f,0},{.141f,.177f,.143f},skin,9,13);
    oval({0,-.074f,.067f},{.105f,.125f,.084f},hollow);
    for(float side:{-1.f,1.f}){
        V orbit={.057f*side,.036f,.127f};
        oval(orbit,{.057f,.047f,.032f},hollow,6,10);
        oval(orbit+v(-.008f*side,0,.028f),{.013f,.014f,.007f},eye,4,6);
        tube({side*.007f,.07f,.138f},{side*.127f,.094f,.068f},.022f,skin,.036f,7);
        V cheek={side*.086f,-.019f,.121f};
        V lip=cheek+v(side*(.019f+.034f*gape),-.116f-.065f*gape,.043f);
        tube(cheek,lip,.036f,skin,.016f,8);
        tube(cheek-X*(side*.032f),lip-X*(side*.018f),.016f,scar,.009f,6);
        for(int k=0;k<4;k++){
            V tooth=Vector3Lerp(cheek,lip,k*.22f);
            tube(tooth,tooth+v(-side*.047f,-.013f,.022f),.009f,bone,.001f,5);
        }
        for(int k=0;k<3;k++){
            V a={side*(.048f+.018f*k),.145f,.086f-k*.014f};
            tube(a,a+v(.019f*side,.029f*k,.006f),.013f,scar,.004f,5);
        }
    }
    tube({0,.068f,.124f},{0,-.027f,.153f},.013f,skin,.024f,6);
    rlPopMatrix();
}
void mimic(const Enemy& e,float floor){
    bool heavy=e.kind==Kind::Brute,fast=e.kind==Kind::Runner;
    C shell=rgb(0x394448),joint=rgb(0x271f24),ivory=rgb(0xb6b5ab),hot=glow(aura(e));
    C skin=e.chill?rgb(0x9ddddd):rgb(0xb6aa8f),raw=rgb(0x763e32);
    C cloth=e.chill?rgb(0x5c8fa7):heavy?rgb(0xac6c30):fast?rgb(0x4e3932):rgb(0x4a665e);
    C tape=rgb(0xb7b899);
    float charge=e.windup?1-e.windup/e.warning():0;
    float time=e.age;
    float stride=e.stagger || e.windup || e.chill?0:sinf(time*(fast?13.f:heavy?5.f:7.f));
    float breath=.5f+.5f*sinf(time*3.4f);
    float s=e.scale();
    rlPushMatrix();rlTranslatef(e.pos.x,floor,e.pos.z);rlRotatef(e.angle*RAD2DEG,0,1,0);
    rlScalef(s,s,s);
    V chest=Y*(e.core()/s);
    if(e.kind==Kind::Siren){
        // An inverted bell of gills expands in time with the warning sound.
        rlTranslatef(0,e.core()/s,0);
        for(int j=0;j<11;j++){
            float a=j*2*PI/11+.13f*sinf(time);
            V d=v(cosf(a),sinf(a),0),side=v(-sinf(a),cosf(a),0);
            V rim=d*(.47f+.16f*charge+.07f*sinf(j*7+time*3));
            V bend=d*.34f-Z*.22f;
            V tip=rim+Z*(.12f+.19f*charge)+side*.1f;
            tube(Z*(-.18f),bend,.172f,raw,.118f,9);
            tube(bend,tip,.113f,j%2?skin:rgb(0x967361),.025f,8);
            tube(bend+Z*.11f,tip+Z*.013f,.03f,raw,.009f,6);
            if(e.choir && j%2==0)husk(tip,a*RAD2DEG,charge,skin,hot);
        }
        for(int i=-2;i<=2;i++){
            V a=v(i*.108f,-.24f,-.12f);
            for(int j=1;j<8;j++){
                V b=a+v(.062f*sinf(j+time*3+i),-.157f-.021f*i,.068f*cosf(j+time*4));
                tube(a,b,.059f-j*.006f,j<3?cloth:raw,.052f-j*.006f,6);a=b;
            }
        }
        oval({},v(.26f,.27f,.207f),joint);
        oval(Z*.175f,v(.205f,.205f,.071f),hot);
        husk(Z*.286f,15*sinf(time*2),charge,skin,hot);
        rlPopMatrix();return;
    }
    float bulk=heavy?1.3f:1.f;
    V hip=chest-v(0,fast?.27f:.47f,fast?.51f:.15f);
    float swipe=e.kind==Kind::Walker && e.attack>.65f?sinf((1.1f-e.attack)*PI/.45f):0;
    float lurch=e.lunge?.34f:swipe*.31f;
    chest+=v(.044f*stride,.024f*breath-.04f*charge,e.stagger?-.107f:.04f);
    V skull=chest+v(.038f*stride,fast?.108f:.37f-.085f*charge,fast?.34f:.197f);
    oval(hip,{.226f*bulk,.17f,.187f},shell);
    tube(hip,chest,.185f*bulk,cloth,.242f*bulk,12);
    oval(chest,{.304f*bulk,.271f,.236f*bulk},cloth,8,12);
    tube(chest,skull,.127f,skin,.081f,8);
    if(heavy){
        // The remains of a municipal recovery suit, with a broken visor.
        oval(skull-Z*.102f,v(.237f,.257f,.198f),cloth,8,12);
        oval(skull-Z*.028f,v(.2f,.206f,.17f),joint);
        tube(hip+v(0,0,-.306f),chest+v(0,.23f,-.36f),.191f,shell,.167f,12);
        for(float side:{-1.f,1.f})tube(skull+X*(side*.15f),skull+v(side*.196f,-.068f,.145f),.064f,shell,.047f);
    }
    float twitch=std::pow(std::max(0.f,sinf(2.9f*time)),16.f);
    husk(skull+Z*(heavy?.12f:0),heavy?4.f:fast?-17.f:23.f-41*twitch,charge+breath*.45f,skin,glow(0xffdda3));
    for(float side:{-1.f,1.f}){
        float phase=stride*side;
        V thigh=hip+X*(side*.113f*bulk);
        V foot=v(side*(fast?.34f:.175f)*bulk,.078f+.15f*std::max(0.f,phase),(fast?-.53f:-.12f)+phase*.38f);
        V knee=(thigh+foot)*.5f+v((fast?.28f:.074f)*side,.026f,.213f);
        tube(thigh,knee,.137f*bulk,shell,.099f*bulk,8);
        tube(knee,foot,.112f*bulk,heavy?cloth:shell,.067f,8);
        tube(foot,foot+Z*.188f,.088f*bulk,joint,.072f,8);
        V shoulder=chest+v(.247f*bulk*side,.126f+.04f*phase,0);
        V elbow=shoulder+v(side*(fast?.31f:.145f)*bulk,-.344f+.56f*charge,-.14f-phase*.14f);
        V hand=elbow+v(side*.038f,-.433f+.57f*charge+.41f*swipe,.315f-phase*.28f+lurch);
        if(fast)hand=v(side*.42f,.087f+.23f*std::max(0.f,-phase)+.58f*lurch,.39f-phase*.38f+lurch);
        float mass=heavy && side>0?1.72f:1.f;
        oval(shoulder,v(.154f,.153f,.168f)*mass,cloth,6,9);
        tube(shoulder,elbow,.14f*mass,cloth,.089f*mass,9);
        tube(Vector3Lerp(shoulder,elbow,.45f),Vector3Lerp(shoulder,elbow,.62f),.126f*mass,tape,.121f*mass,9);
        tube(elbow,hand,.1f*mass,skin,.049f*mass,9);
        oval(hand,{.069f*mass,.079f*mass,.062f*mass},skin,5,8);
        for(int j=-2;j<=2;j++){
            V a=hand+X*(j*.025f*mass);
            V b=a+v(j*.026f,fast?-.038f:-.141f+.021f*abs(j),.123f);
            tube(a,b,.02f*mass,skin,.014f,5);
            tube(b,b+v(-side*.022f,fast?-.016f:-.061f,.049f),.014f,joint,.002f,5);
        }
        // A torn coat parts around the breathing core.
        for(int j=0;j<5;j++){
            V a=chest+v(side*(.072f+.012f*breath),.121f-.065f*j,.227f*bulk);
            V b=chest+v(side*(.266f-.014f*j)*bulk,.158f-.079f*j,.095f);
            tube(a,b,.029f,raw,.056f,7);
            tube(a+Z*.033f,b+Z*.035f,.013f,ivory,.026f,6);
        }
        beam(chest+v(side*.185f,.135f,.208f*bulk),hip+v(side*.133f,0,.156f),.041f,.021f,joint);
        if(side<0){
            V badge=chest+v(-.2f*bulk,-.037f,.207f*bulk);
            box(badge,.112f,.138f,.023f,tape);
            box(badge+Y*.035f+Z*.013f,.093f,.031f,.005f,raw);
        }
        if(side>0 || heavy)for(int j=0;j<(heavy?10:6);j++){
            float a=j*2.4f;
            V growth=shoulder+v(.137f*side*cosf(a),.118f+.024f*j,.138f*sinf(a)-.135f);
            tube(shoulder,growth,.071f,raw,.037f,7);
            oval(growth,v(.132f,.048f,.126f),j%2?skin:rgb(0x8d583d),4,8);
        }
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
    V core=chest+Z*(.222f*bulk);
    oval(core,v(.083f,.115f,.081f),hot,5,8);
    oval(core+Z*.091f,v(.026f,.059f,.019f),glow(0xffebbf),4,6);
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
    float low=1-(row%32+1)*.03125f,left=row/32*.5f;
    rlEnd();rlSetTexture(signs.texture.id);rlBegin(RL_QUADS);
    rlColor4ub(255,255,255,249);
    vertex(center-a-b,left,low);vertex(center+a-b,left+.5f,low);
    vertex(center+a+b,left+.5f,low+.03125f);vertex(center-a+b,left,low+.03125f);
    rlEnd();rlSetTexture(noiseTex.id);rlBegin(RL_QUADS);
}
void Scene::city(const Game& g){
    const auto& f=g.field;
    std::mt19937 rng(804);
    auto atHeight=[&](Ground p,float h=0){return v(p.x,h+elevation(f.room,p),p.z);};
    district(g);
    if(f.offDuty())return;
    if(f.room==Canal){}
    else if(f.room!=Street)interior(g);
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
            box({side*10.09f,3.58f,z},.18f,.06f,6.7f,glow(s<0?0x7aafaf:0xc28c4e));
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
            if(j%2)poster({side*9.97f,1.65f,z+1.12f},Z*side,1.06f);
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
            light({side*7.75f,4.45f,z},3.9f,s<0?0x79b3c0:0xca7c34);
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
        V p=atHeight(f.supply(i),.34f);
        box(p,1.18f,.62f,.72f,dark);box(p+Y*.25f,1.22f,.15f,.76f,steel);
        for(float side:{-1.f,1.f})box(p+X*(side*.41f),.072f,.68f,.787f,glow(0x268fe5));
        box(p+Y*.36f,.28f,.042f,.18f,glow(0xb4ffff));light(p+Y*.47f,1.5f,0x288aff);
    }
    for(int j=0;j<4;j++)if(!(f.broken[f.room]&(1<<j))){
        V p=atHeight(f.crate(j),.49f);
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
        if(e.hatch){
            V base=atHeight(e.pos,.06f),center=atHeight(e.pos,e.core());
            float opened=1-e.hatch/3.6f;
            float beat=.5f+.5f*sinf(7*e.age+2*e.age*e.age);
            unsigned tint=e.chill?0x68eaff:e.flash?0xffefbc:0xff4721;
            ring(base,1.6f*(1-opened)+.35f,.057f,glow(tint));
            tube(center-Y*.28f,center+Y*.24f,.29f+.06f*beat,glow(tint),.19f);
            for(int i=0;i<8;i++){
                float angle=i*2*PI/8;
                V dir=v(cosf(angle),0,sinf(angle));
                V knee=base+dir*(.53f+.1f*beat)+Y*.63f;
                V tip=center+dir*(.44f+.35f*opened+.045f*beat)+Y*(.66f-.48f*opened+.11f*sinf(4*angle));
                tube(base+dir*(i%2?.9f:1.27f),knee,.042f,rgb(0x7c342c),.19f);
                tube(knee,tip,.14f,e.chill?rgb(0x93bdc4):rgb(0x52282b),.014f);
                tube(knee+dir*.12f,tip,.041f,glow(tint),.009f);
            }
            light(center,2.1f+.55f*beat,tint);
            continue;
        }
        rlPushMatrix();rlTranslatef(0,elevation(f.room,e.aim),0);warningZone(e);rlPopMatrix();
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
        mimic(e,elevation(f.room,e.pos));
        float reach=(e.kind==Kind::Brute?.56f:.43f)*e.scale();
        V core=atHeight(e.pos,e.core())+v(sinf(e.angle),0,cosf(e.angle))*reach;
        light(core,(e.windup?1.76f:.68f)*e.scale(),aura(e));
        if(e.windup)light(atHeight(e.aim,.26f),3,aura(e));
    }
    for(const auto& z:f.zones){
        float ratio=sat(z.remaining/(z.hunter?1.38f:1.14f));
        float r=z.hunter?3.4f:2.7f;
        V center=atHeight(z.center,.108f);
        ring(center,r,.061f,glow(0xff4930));
        ring(center,r*ratio,.056f,glow(0xffbb76));
        for(int k=0;k<20;k++){
            float a=k*PI*.1f+t;
            V p=center+v(cosf(a),0,sinf(a))*r;
            beam(p,p+Y*(.68f*(1-ratio)),.037f,.037f,glow(0xff5020));
        }
        light(center,4*(1-ratio),0xff3e10);
    }
    for(const auto& b:f.embers){
        V point={b.pos.x,b.y,b.pos.z};
        V tail={b.velocity.x,b.vy,b.velocity.z};
        if(Vector3Distance(point,cam.position)<.45f)continue;
        float trail=std::min(.058f,(1.6f-b.life)*.54f);
        oval(point,{.128f,.128f,.128f},glow(0xffed8a),5,8);
        tube(point,point-tail*trail,.104f,glow(0xff7d18),0,7);
        light(point,1.85f,0xff6712);
        light(atHeight(b.pos,.1f),2.2f,0xf6530c);
        for(int i=0;i<13;i++){
            float u=i*.14f*trail;
            V a=point-tail*u+v(sinf(i*11),cosf(i*3),sinf(i*6))*u*1.48f;
            if(Vector3Distance(a,cam.position)>.63f)beam(a,a-tail*.006f,.012f,.012f,glow(0xffcb62));
        }
    }
    for(auto& b:f.bursts){
        float u=b.age/.46f;
        if(b.flare){
            V p=atHeight(b.pos,b.height);
            light(p,5.8f*(1-u),0xff6823);
            ring(atHeight(b.pos,.13f),3.54f*sqrtf(u),.14f*(1-u),glow(0xff9336));
            for(int j=0;j<23;j++){
                float a=j*2.4f;
                V dir=v(cosf(a),sinf(a*6)*.68f,sinf(a));
                V v0=p+dir*sqrtf(u)*2.9f;
                tube(v0,v0-dir*.36f,.122f*(1-u),glow(j%2?0xff661e:0xffca76),0,5);
            }
            continue;
        }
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
    const Agent& a=view==1?f.partner:static_cast<const Agent&>(f);
    if(view>=0){
        const Agent& other=view==1?static_cast<const Agent&>(f):f.partner;
        if((a.player-other.player).length()>.58f){
            V foot=atHeight(other.player);
            human(foot-Y*(other.health?0.f:.84f),view?3:7,other.motion*sinf(other.walk),180-other.yaw*RAD2DEG);
            ring(foot+Y*.092f,.51f,.033f,glow(other.health?0x5cd6b5:0xff6941));
            if(other.device==Emitter::UV && other.flashTime()>.61f)beam(foot+Y*1.27f,atHeight(other.impact,other.impactY),.014f,.014f,glow(0xcdf4de));
        }
    }
    if(g.deployed && a.health && passage<.26f)emitter(a,f.room);
}
void Scene::emitter(const Agent& f,Place site){
    auto atHeight=[&](Ground p,float h){return v(p.x,h+elevation(site,p),p.z);};
    V dir=Vector3Normalize(cam.target-cam.position),right=Vector3Normalize(Vector3CrossProduct(dir,Y));
    V up=Vector3CrossProduct(right,dir);
    Emitter device=f.swap>.14f?f.last:f.device;
    float kick=f.swap?0:sat(f.flashTime());
    float lift=sinf(PI*sat(f.swap/.28f))+ease(passage/.26f);
    float recoil=kick*kick*(device==Emitter::UV?.54f:device==Emitter::Frost?1.16f:1.68f);
    float swing=f.vent>0?sinf(PI*f.vent/1.15f):0;
    V base=cam.position+dir*(.49f-.042f*recoil)+right*(.248f+.012f*f.motion*sinf(f.walk*.5f))
            -up*(.201f+.006f*f.motion*cosf(f.walk)-.023f*recoil+.39f*lift+.095f*swing+.073f*sinf(PI*f.dash/.28f));
    V axis=Vector3Normalize(dir-right*.227f+up*(.094f+.10f*recoil+.45f*swing-.52f*lift));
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
    if(device==Emitter::UV){
        // Compact dark service sidearm with a luminous UV sight.
        piece(0,.006f,.013f,.115f,.108f,.31f,graphite);
        piece(0,.05f,.019f-.047f*recoil,.119f,.067f,.348f,steel);
        piece(0,-.099f,-.071f,.103f,.179f,.117f,carbon);
        for(float side:{-1.f,1.f}){
            for(int i=0;i<7;i++)piece(.06f*side,.05f,-.121f+.012f*i-.047f*recoil,.008f,.047f,.005f,carbon);
            piece(.033f*side,.094f,-.116f,.024f,.024f,.029f,carbon);
            piece(.033f*side,.094f,-.132f,.011f,.01f,.003f,energy);
        }
        piece(0,.093f,.162f,.014f,.026f,.018f,energy);
        piece(0,.007f,-.151f,.063f,.019f,.012f,energy);
        oval(local(-.015f,-.144f,-.06f),{.094f,.13f,.104f},carbon);
        tube(local(.007f,-.169f,-.075f),local(.101f,-.35f,-.23f),.089f,rgb(0x42544f),.132f);
    }else if(device==Emitter::Frost){
        energy=glow(0x91e1ff);
        sleeve(-.14f,.106f,.082f,.079f,graphite);
        for(float s:{-1.f,1.f}){
            tube(local(.044f*s,.032f,.056f),local(.044f*s,.032f,.568f),.044f,carbon);
            tube(local(.044f*s,.032f,.55f),local(.044f*s,.032f,.573f),.046f,steel);
            piece(.077f*s,.013f,.163f,.009f,.013f,.295f,energy);
        }
        float cycle=.111f*sinf(PI*kick);
        piece(0,-.057f,.29f-cycle,.153f,.098f,.269f,rgb(0x84482c));
        for(int j=0;j<9;j++)piece(0,-.057f,.18f+.026f*j-cycle,.158f,.102f,.01f,rgb(0x492a21));
        oval(local(-.036f,-.106f,.23f-cycle),{.115f,.077f,.126f},carbon);
        tube(local(-.09f,-.106f,.206f-cycle),local(-.31f,-.297f,-.065f),.074f,rgb(0x40554d),.11f);
    }else{
        energy=glow(0xff993f);
        sleeve(-.13f,.31f,.092f,.097f,carbon);
        for(int j=0;j<6;j++){
            float z=.014f+.048f*j-.033f*recoil;
            sleeve(z,z+.026f,.101f,.101f,j==4?energy:rgb(0xa95226));
        }
        for(float side:{-1.f,1.f})piece(side*.06f,.077f,.134f,.028f,.018f,.34f,steel);
        sleeve(.31f,.326f,.102f,.105f,steel);
    }
    if(device!=Emitter::UV){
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
    }
    if(f.vent){
        // Slide the spent power cell out, then seat a fresh one.
        float phase=1-f.vent/1.15f;
        float slide=ease(phase/.42f)*(1-ease((phase-.56f)/.33f));
        float x=-.102f-.19f*slide,y=.041f+.081f*sinf(phase*PI);
        float z=-.013f-.037f*slide;
        piece(x,y,z,.048f,.069f,.172f,graphite);
        piece(x-.026f,y,z,.009f,.037f,.142f,phase<.5f?glow(0xff5123):glow(0x67f6d8));
        V palm=local(x-.071f,y-.069f,z);
        oval(palm,{.074f,.078f,.066f},graphite);
        for(int k=0;k<4;k++){
            V knuckle=local(x-.062f,y-.019f,z-.055f+k*.036f);
            tube(palm,knuckle,.024f,graphite);
            tube(knuckle,knuckle+up*.058f+right*.033f,.021f,carbon,.018f);
        }
        tube(palm,palm-up*.24f-right*.1f-axis*.21f,.065f,rgb(0x415954),.102f);
    }
    if(device!=Emitter::UV){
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
    }
    V tip=base+axis*(device==Emitter::UV?.19f:device==Emitter::Frost?.57f:.32f);
    light(tip,.27f,device==Emitter::Flare?0xff802a:0x1ccdee);
    if(device==Emitter::Frost && kick>.38f){
        float progress=(1-kick)/.62f;
        for(int j=0;j<82;j++){
            float a=j*2.4f,r=.51f*sqrtf((j+1)/83.f);
            V travel=dir+(right*cosf(a)+up*sinf(a))*r;
            V point=tip+travel*(.14f+progress*(4.5f+.38f*(j%9)));
            float width=.065f*(1-progress)+.005f;
            tube(point,point-travel*(.13f+j%6*.075f),width,glow(j%4?0xa9e3fb:0x379ddc),.001f,4);
        }
        light(tip+dir*progress*4,2.83f*(1-progress),0x72cafe);
    }else if(device==Emitter::Flare && kick>.86f)light(tip,.86f,0xffa747);
    else if(device==Emitter::UV && kick>.54f){
        beam(tip,atHeight(f.impact,f.impactY),.016f,.016f,energy);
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
