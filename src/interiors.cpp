#include "draw.hpp"
#include <random>
namespace gate {
namespace {
const C charcoal=rgb(0x17232b),pipe=rgb(0x687881),ivory=rgb(0xa4b1a7),rust=rgb(0x894330);
void cot(V c){
    box(c,.98f,.2f,2.32f,pipe);
    box(c+Y*.184f,.94f,.24f,2.26f,ivory);
    box(c+v(0,.344f,-.12f),.98f,.127f,1.35f,rgb(0x418a89));
    oval(c+v(0,.39f,.81f),{.43f,.11f,.21f},rgb(0xdad6bc));
    for(float k:{-1.f,1.f})for(float d:{-1.f,1.f}){
        V leg=c+v(.45f*k,0,d*1.08f);
        box(leg,.06f,.92f,.06f,pipe);
        tube(leg-Y*.43f-X*.04f,leg-Y*.43f+X*.04f,.094f,charcoal);
    }
}
void lampCross(V p,C c){
    box(p,1.45f,.31f,.11f,c);box(p,.31f,1.45f,.12f,c);
}
void climbingVines(V root,float time){
    for(int j=0;j<13;j++){
        V start=root;
        for(int i=1;i<=8;i++){
            V end=start+v(.73f*sinf(j*2.42f+i*.42f),.44f+.14f*sinf(i+j),.42f*cosf(j*2.f+i*.54f+time*.2f));
            tube(start,end,.28f-i*.023f,rgb(0x492030),.26f-i*.023f,6);
            if(i%3==0)oval(end,{.16f,.24f,.14f},glow(0xf42a60),4,6);
            start=end;
        }
    }
}
}
void Scene::interior(const Game& g){
    const auto& f=g.field;
    Place room=f.room;
    bool rail=room==Metro,files=room==Archive,ward=room==Hospital,flats=room==Flats;
    unsigned color=rail?0xff6129:ward?0x4effde:flats?0xffb959:files?0xf65885:0x53c4ff;
    C neon=glow(color),wall=rgb(flats?0x7d6961:ward?0x7c959a:0x404955);
    std::mt19937 rng(room*59);
    box({0,-.12f,-17},28,.22f,44,rgb(rail?0x2b3442:0x657074,253));
    box({0,5.55f,-17},28,.24f,44,charcoal);
    for(float z:{-38.55f,4.28f})box({0,2.64f,z},28,5.68f,.33f,wall);
    for(float side:{-1.f,1.f}){
        box({side*12.53f,2.75f,-17},.28f,5.5f,43,wall);
        box({side*9.98f,.19f,-17},.17f,.34f,43,charcoal);
        for(int i=0;i<6;i++){
            float x=side*(4.31f+i*.24f);
            tube({x,5.18f,4},{x,5.18f,-38},.098f,i==2?rust:pipe);
        }
        for(int k=0;k<8;k++){
            float z=2.f-5.3f*k;
            V p={side*10.4f,2.48f,z};
            box(p,.79f,5.15f,.69f,pipe);
            box(p-Y*1.3f,.82f,.42f,.72f,wall);
            box(p-Y*1.12f,.84f,.073f,.74f,neon);
            box({side*5.23f,4.92f,z},10.63f,.37f,.74f,charcoal);
            box({side*4.25f,4.68f,z},2.9f,.12f,.41f,pipe);
            if(k!=3 || side<0){
                box({side*4.25f,4.59f,z},2.68f,.043f,.29f,neon);
                light({side*4.25f,4.49f,z},3.3f,color);
            }
            box({side*7,.002f,z},.11f,.008f,5.27f,rail?glow(0xef6f22):ivory);
            if(ward){
                cot({side*10.61f,.544f,z-2.26f});
                box({side*12.3f,1.4f,z},.31f,.41f,5.3f,rgb(0x337f86));
                box({side*10.69f,1.86f,z-1},.39f,.48f,.58f,charcoal);
                for(int j=0;j<7;j++)
                    box({side*10.48f,1.86f+.07f*sinf(j*4+t*3),z-1.18f+j*.06f},.04f,.027f,.055f,neon);
                for(int j=0;j<16;j++)
                    box({side*(11.14f+.063f*j),2.41f,z-4+.08f*(j%2)},.082f,3.46f,.114f,rgb(0x649398));
            }else if(flats){
                V d={side*11.46f,1.43f,z-2};
                box(d,.21f,2.87f,1.83f,rgb(0x62342c));
                for(int j:{-1,1})box(d+Z*(j*.92f),.37f,3,.12f,charcoal);
                box(d+Y*1.53f,.42f,.11f,2.1f,charcoal);
                box(d+Y*1.84f,.48f,.12f,.71f,neon);
                oval(d+v(-side*.178f,-.24f,.67f),{.082f,.082f,.082f},glow(0xffb354));
                for(int j=0;j<6;j++)box({side*10.41f,.97f+j*.28f,z-4},.52f,.231f,.67f,j==2?rust:pipe);
                box({side*10.41f,.74f,z-4},.61f,1.4f,.84f,charcoal);
                if(k%2==0){
                    for(int j=0;j<9;j++){
                        V at={side*(.55f+j*1.12f),4.21f-.45f*cosf(j*.17f),z-1};
                        box(at,.09f,.1f,.11f,neon);
                        if(j%3==0)box(at-Y*.5f,.68f,.94f,.043f,j%2?rust:ivory);
                    }
                }
            }else if(rail){
                for(int j=0;j<9;j++){
                    float a=j*PI/18,b=(j+1)*PI/18;
                    beam({side*10*cosf(a),2+3.24f*sinf(a),z},{side*10*cosf(b),2+3.24f*sinf(b),z},.22f,.37f,pipe);
                }
                for(int j=-1;j<=1;j++){
                    box({side*11.71f,1.6f+j*.49f,z},.31f,.31f,5.31f,rust);
                    box({side*11.41f,1.6f+j*.49f,z},.41f,.39f,.23f,charcoal);
                }
                box({side*1.65f,.018f,z},.16f,.044f,5.3f,pipe);
                for(int i=0;i<6;i++)box({side*1.25f,.002f,z+.883f*i},2.47f,.021f,.27f,charcoal);
            }else{
                for(int i=0;i<5;i++){
                    V shelf={side*11.23f,.19f+.67f*i,z-2.6f};
                    box(shelf,1.61f,.09f,4.51f,pipe);
                    for(int j=0;j<10;j++)if(files || rng()%3){
                        V item=shelf+v(-.38f*side,.29f,-1.95f+.43f*j);
                        box(item,.73f,.46f,.36f,files?rgb(0x896e52):rng()%2?rust:ivory);
                        box(item-X*(side*.38f),.03f,.13f,.24f,files?ivory:charcoal);
                    }
                }
            }
        }
    }
    for(int j=0;j<4;j++){
        Fixture unit=fixtures[room][j];if(!unit.w)continue;
        V p={unit.p.x,0,unit.p.z};
        if(!f.fixture(j)){
            for(int k=0;k<23;k++){
                V pos=p+v(sinf(17.f*k)*unit.w,.037f,cosf(1.2f*k)*unit.d);
                beam(pos,pos+v(.21f*sinf(k),.09f,.31f*cosf(k)),.07f,.07f,k%2?pipe:rust);
            }
            continue;
        }
        float w=unit.w*2,d=unit.d*2,h=unit.height;
        box(p+Y*.084f,w,.16f,d,charcoal);
        if(ward){
            if(unit.d>unit.w){
                for(int k:{-1,1})cot(p+v(0,.56f,k*1.34f));
                for(int k:{-1,1}){
                    box(p+v(k*.69f,.64f,0),.06f,1.14f,d,pipe);
                    box(p+v(k*.69f,1.21f,0),.07f,.045f,d,neon);
                }
            }else{
                box(p+Y*(h*.5f),w,h,d,rgb(0x416364));
                box(p+Y*h,w+.09f,.09f,d+.09f,ivory);
                box(p+Y*.93f,w+.02f,.05f,d+.02f,neon);
                for(float k:{-1.f,1.f}){
                    box(p+v(k*.62f,.5f,.66f),.46f,.123f,.03f,glow(0xee3224));
                    box(p+v(k*.62f,.5f,.66f),.123f,.46f,.035f,glow(0xee3224));
                }
                box(p+v(1.21f,h+.19f,0),.52f,.39f,.32f,charcoal);
                box(p+v(1.21f,h+.19f,.17f),.45f,.29f,.02f,neon);
            }
        }else if(flats){
            box(p+Y*.47f,w,.65f,d,rgb(0x693635));
            box(p+v(0,.8f,-.42f),w,h-.37f,.31f,rgb(0x7c3935));
            for(int i=0;i<int(w);i++)box(p+v(i+.53f-unit.w,.84f,.12f),.97f,.21f,.94f,rgb(0xa56038));
            for(float k:{-1.f,1.f})box(p+X*(k*(unit.w-.16f))+Y*.71f,.31f,.83f,d,rust);
        }else if(rail){
            box(p+Y*.53f,w,.96f,d,rgb(0x755742));
            for(int k=-2;k<=2;k++)box(p+Z*(unit.d*.46f*k)+Y*.62f,w+.09f,1.14f,.13f,charcoal);
            box(p+Y*.75f,w+.12f,.09f,d+.12f,neon);
        }else{
            for(float k:{-1.f,1.f})box(p+Z*(k*unit.d)+Y*(h*.5f),w,h,.09f,pipe);
            for(int shelf=0;shelf<4;shelf++){
                V top=p+Y*(.21f+.45f*shelf);
                box(top,w,.081f,d,pipe);
                if(shelf<3)for(int i=0;i<int(d*2);i++){
                    V item=top+v(.25f*cosf(i),.233f,i*.48f-unit.d+.31f);
                    if(i%2)box(item,.48f,.34f,.37f,i%3?rust:ivory);
                    else tube(item-Y*.17f,item+Y*.17f,.12f,i%3?charcoal:neon);
                }
            }
        }
    }
    if(!rail)for(int j=0;j<22;j++){
        box({0,-.002f,4-j*2.f},20,.009f,.024f,charcoal);
        box({-10+j*1.f,-.002f,-17},.022f,.008f,43,charcoal);
    }
    for(int j=0;j<94;j++){
        V p={.01f*(int(rng()%1800)-900),.016f,2.f-.01f*(rng()%3900)};
        float a=float(j)*2.4f;
        face(p,v(.13f*cosf(a),0,.13f*sinf(a)),v(-.18f*sinf(a),0,.18f*cosf(a)),j%3?ivory:rust);
    }
    for(float z:{-10.f,-28.f}){
        box({0,3.99f,z},6.1f,.87f,.22f,charcoal);
        streetSign({0,3.99f,z+.13f},X,5.84f,7+room);
        streetSign({0,3.99f,z-.13f},X*-1,5.84f,14);
    }
    for(float z:{4.f,-38.2f}){
        box({0,1.54f,z},4.3f,3.12f,.15f,charcoal);
        for(int s:{-1,1}){
            box({s*.96f,1.52f,z},1.88f,2.94f,.17f,pipe);
            box({s*1.92f,1.52f,z},.12f,3.04f,.19f,z>0?glow(0x57ffae):neon);
        }
        if(z>0)streetSign({0,3.47f,z-.24f},X*-1,4.69f,14);
    }
    if(ward)lampCross({0,2,-37.97f},glow(0xff3b32));
    if(rail || room==Shops){
        Ground access=entrance[rail?Archive:Vault];
        V p={access.x,.035f,access.z};
        box(p,2.65f,.06f,2.65f,charcoal);
        for(int i=-4;i<=4;i++)box(p+v(.27f*i,.065f,0),.17f,.04f,2.46f,pipe);
        box(p+v(1,.12f,1),.27f,.092f,.12f,glow(0xff68d2));light(p+Y*.16f,1.45f,0xff239f);
    }
    if(rail || room>=Archive)climbingVines({0,0,-37},t);
    if(room>=Archive){
        for(int j=-2;j<=2;j++){
            V p={j*3.f,0,-38.29f};
            tube(p,p+Y*.38f,1,charcoal);tube(p+Y*.38f,p+Y*2.9f,.91f,neon);
            tube(p+Y*2.9f,p+Y*3.28f,1,pipe);
            for(int s:{-1,1})box(p+v(.56f*s,1.62f,.78f),.09f,2.69f,.14f,charcoal);
        }
    }
}
}
