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
    float height=flats?14.f:rail?7.7f:room==Shops?6.9f:files?7.f:4.95f;
    box({0,-.12f,-17},28,.22f,44,rgb(flats?0x575248:rail?0x383942:ward?0x859692:0x696863,files || room==Shops?255:253));
    box({0,height+.11f,-17},28,.22f,44,flats?rgb(0x101722):charcoal);
    for(float z:{-38.55f,4.28f})box({0,height*.5f,z},28,height,.33f,wall);
    for(float side:{-1.f,1.f}){
        box({side*12.53f,height*.5f,-17},.28f,height,43,wall);
        box({side*9.98f,.19f,-17},.17f,.34f,43,charcoal);
    }
    // Each site has its own construction, ceiling and light sources.
    if(ward)wardHall();
    if(flats)courtyard();
    if(rail)platform();
    if(room==Shops)market();
    if(files || room==Vault)basement(files);
    for(int j=0;j<fixtureCount;j++){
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
        if(ward && j>=4){
            // Pleated breakaway isolation curtains and narrow observation panes.
            box(p+Y*(h*.5f),w,h,d,rgb(0x448280));
            box(p+Y*1.61f,w,.68f,d+.03f,rgb(0x193641));
            for(int k=0;k<int(w*2.2f);k++){
                float x=k*.45f-unit.w+.12f;
                box(p+v(x,h*.5f,0),.047f,h,d+.06f,pipe);
                box(p+v(x,1.83f,0),.32f,.028f,d+.04f,rgb(0x638985));
            }
            box(p+Y*1.16f,w,.085f,d+.05f,ivory);
            box(p+Y*h,w,.11f,d+.11f,charcoal);
            for(float x:{-1.f,1.f})box(p+X*(unit.w*x)+Y*(h*.5f),.085f,h,d+.08f,ivory);
            if(j==4)poster(p+v(3.3f,1.49f,.217f),X,1.12f);
        }else if(ward){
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
                if(j!=0)for(float k:{-1.f,1.f}){
                    box(p+v(k*.62f,.5f,.66f),.46f,.123f,.03f,glow(0xee3224));
                    box(p+v(k*.62f,.5f,.66f),.123f,.46f,.035f,glow(0xee3224));
                }
                box(p+v(1.21f,h+.19f,0),.52f,.39f,.32f,charcoal);
                box(p+v(1.21f,h+.19f,.17f),.45f,.29f,.02f,neon);
            }
        }else if(flats && j>=4){
            planter(p,w,d,h,j);
        }else if(flats){
            box(p+Y*.47f,w,.65f,d,rgb(0x693635));
            box(p+v(0,.8f,-.42f),w,h-.37f,.31f,rgb(0x7c3935));
            for(int i=0;i<int(w);i++)box(p+v(i+.53f-unit.w,.84f,.12f),.97f,.21f,.94f,rgb(0xa56038));
            for(float k:{-1.f,1.f})box(p+X*(k*(unit.w-.16f))+Y*.71f,.31f,.83f,d,rust);
        }else if(rail && j>=4){
            box(p+Y*(h*.5f),w,h,d,rgb(0x506571));
            box(p+Y*h,w+.05f,.08f,d+.04f,ivory);
            for(int k=0;k<int(w);k++){
                V slot=p+v(.61f-unit.w+k,h,.04f);
                box(slot,.39f,.12f,.42f,charcoal);
                box(slot+Y*.067f,.28f,.02f,.18f,glow(0x7ce2c9));
                box(slot+v(0,-.38f,.36f),.09f,.63f,.05f,pipe);
            }
            box(p+Y*.71f,w+.02f,.12f,d+.02f,rust);
        }else if(rail){
            box(p+Y*.53f,w,.96f,d,rgb(0x755742));
            for(int k=-2;k<=2;k++)box(p+Z*(unit.d*.46f*k)+Y*.62f,w+.09f,1.14f,.13f,charcoal);
            box(p+Y*.75f,w+.12f,.09f,d+.12f,neon);
        }else if(files){
            records(p,w,h);
        }else if(room==Vault){
            tank(p,j);
        }else{
            for(float k:{-1.f,1.f})box(p+Z*(k*unit.d)+Y*(h*.5f),w,h,.09f,pipe);
            if(j>=4)poster(p+v(0,1.28f,unit.d+.055f),X,.9f);
            box(p+v(0,h-.14f,unit.d+.049f),w,.14f,.022f,rust);
            for(int shelf=0;shelf<(j<4?4:5);shelf++){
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
    if(ward || room==Shops)for(int j=0;j<22;j++){
        box({0,-.002f,4-j*2.f},20,.009f,.024f,charcoal);
        box({-10+j*1.f,-.002f,-17},.022f,.008f,43,charcoal);
    }
    for(int j=0;j<(files?120:ward?35:16);j++){
        V p={.01f*(int(rng()%1800)-900),.016f,2.f-.01f*(rng()%3900)};
        float a=float(j)*2.4f;
        face(p,v(.13f*cosf(a),0,.13f*sinf(a)),v(-.18f*sinf(a),0,.18f*cosf(a)),j%3?ivory:rust);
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
}
}

namespace gate {
void Scene::wardHall(){
    const C scrub=rgb(0x326563),white=rgb(0xd0dbcd),fluor=glow(0xd5ffe7);
    for(int i=0;i<23;i++){
        box({0,4.91f,4-2.f*i},23,.08f,.079f,pipe);
        box({-11.f+i,4.908f,-17},.04f,.08f,43,pipe);
    }
    for(float x:{-1.95f,1.95f}){
        box({x,.006f,-17},.095f,.01f,43,scrub);
        for(int k=0;k<6;k++){
            float z=-2.f-6.45f*k;
            box({x,4.75f,z},1.33f,.17f,2.84f,charcoal);
            for(int j=-2;j<=2;j++)box({x+j*.241f,4.642f,z},.172f,.041f,2.62f,fluor);
            light({x,4.512f,z},2.63f,0xb4f3e0);
        }
    }
    for(float z:{-9.f,-19.f}){
        float offset=z==-9?3.41f:-3.08f;
        box({0,3.87f,z},21.1f,2.2f,.4f,scrub);
        box({0,2.76f,z},21.1f,.12f,.59f,white);
        streetSign({offset,3.48f,z+.21f},X,5.88f,z==-9?17:19);
        streetSign({offset,3.47f,z-.21f},X*-1,5,14);
        lampCross({offset-4,3.61f,z+.26f},glow(0xfc493a));
        light({offset-4,3.63f,z+.49f},2.15f,0xff3021);
    }
    for(float side:{-1.f,1.f}){
        for(int k=0;k<7;k++){
            float z=-1.9f-5.51f*k;
            V base={side*10.93f,0,z};
            cot(base+Y*.52f);
            V pole=base+v(-side*.61f,0,.82f);
            tube(pole,pole+Y*2.33f,.027f,pipe);
            box(pole+Y*2.31f,.54f,.04f,.04f,pipe);
            box(pole+v(.161f,2.03f,0),.18f,.43f,.114f,white);
            tube(pole+v(.16f,1.85f,0),base+Y*.85f,.008f,white);
            V screen=base+v(0,1.52f,-.92f);
            box(screen,.8f,.59f,.24f,charcoal);
            for(int j=0;j<19;j++){
                float phase=fmodf(j+t*7,19.f);
                box(screen+v(j*.034f-.32f,phase<4?.154f*sinf(phase*1.8f):.01f,.133f),.032f,.027f,.024f,glow(0x6effa5));
            }
            box({side*11.f,3.56f,z-1.64f},2.47f,.07f,.11f,pipe);
            for(int j=0;j<19;j++){
                float sway=.11f*sinf(t*1.2f+k+j*.1f);
                V top={side*(10.09f+.113f*j),3.56f,z-1.64f+.043f*(j%2)};
                beam(top,top+v(0,-3.24f,sway),.126f,.065f,j%2?scrub:rgb(0x5d9590));
            }
        }
    }
    // Suspended examination light. Its loose swivel shifts with the fan.
    V pivot={-3,3.75f,-4.9f};
    tube(pivot,pivot+Y*1.22f,.064f,pipe);
    V arm=pivot+v(1.21f,-.35f,.42f*sinf(t*.86f));
    tube(pivot,arm,.083f,white);
    tube(arm,arm-Y*.39f,.056f,pipe);
    tube(arm-Y*.39f,arm-Y*.64f,.28f,white,.68f,16);
    for(int i=0;i<9;i++){
        V bulb=arm+v(.43f*sinf(i*.698f),-.651f,.43f*cosf(i*.698f));
        tube(bulb,bulb-Y*.051f,.109f,fluor);
    }
    light(arm-Y*.78f,1.72f,0xbdf2d1);
    streetSign({-3,.55f,-4.32f},X,3.17f,18);
    streetSign({0,3.46f,-37.99f},X,6.8f,16);
}
void Scene::planter(V p,float w,float d,float h,int id){
    box(p+Y*(h*.5f),w,h,d,rgb(0x85523b));
    box(p+Y*h,w+.12f,.12f,d+.12f,ivory);
    box(p+Y*(h+.08f),w-.22f,.08f,d-.22f,rgb(0x392724));
    for(int i=0;i<23;i++){
        float a=i*2.4f;
        V root=p+v(w*.31f*cosf(a),h,d*.31f*sinf(a));
        V end=root+v(.31f*sinf(a),.48f+.23f*sinf(i*5),.16f*cosf(a));
        tube(root,end,.122f,rgb(i%2?0x405d32:0x718340),.006f,5);
    }
    if(id>5)return;
    V branch=p+v(.44f,3.87f,-.33f);
    tube(p,branch,.39f,rgb(0x523625),.15f,8);
    for(int k=0;k<13;k++){
        float a=k*2.4f;
        V end=branch+v(1.7f*cosf(a),.29f*k,1.6f*sinf(a));
        tube(branch,end,.138f,rgb(0x543724),.04f,6);
        oval(end+X*(.075f*sinf(t+k)),{1.15f,.86f,1.23f},rgb(k%2?0x52633c:0x344f34),5,8);
    }
}
void Scene::courtyard(){
    const C brick=rgb(0x875747),wood=rgb(0x643626);
    std::mt19937 rng(929);
    // The residential block opens to a full-height light well.
    for(float side:{-1.f,1.f})for(int floor=0;floor<4;floor++){
        float y=floor*3.29f;
        box({side*10.72f,y+3.21f,-17},4.36f,.23f,43,brick);
        if(floor){
            for(float h:{.08f,.94f})box({side*8.63f,y+h,-17},.09f,.074f,43,charcoal);
            for(int i=0;i<86;i++)box({side*8.63f,y+.48f,4-i*.5f},.035f,.98f,.038f,charcoal);
        }
        for(int j=0;j<8;j++){
            V doorAt={side*12.13f,y+1.33f,1.f-5.3f*j};
            box(doorAt,.39f,2.69f,1.68f,charcoal);
            box(doorAt-X*(side*.232f),.14f,2.56f,1.48f,wood);
            box(doorAt+v(-.31f*side,.29f,0),.061f,.176f,.32f,ivory);
            oval(doorAt+v(-.36f*side,-.21f,.52f),{.082f,.082f,.082f},glow(0xe8ac54),4,6);
            V win=doorAt-Z*2.48f+Y*.41f;
            bool lit=rng()%3==0;
            box(win,.28f,1.68f,2.23f,lit?glow(0xc58c54):rgb(0x172735));
            for(int k=-1;k<=1;k++)box(win+Z*(k*1.04f),.38f,1.83f,.062f,charcoal);
            box(win,.38f,.065f,2.24f,charcoal);
            if(lit)light(win-X*(side*.24f),2.85f,0xf99739);
            if(!floor){
                V mat=doorAt+v(-side*.83f,-1.31f,0);
                box(mat,1.34f,.049f,1.57f,rgb(0x56231b));
                for(int k=0;k<4;k++)box(mat+v(-side*.7f,.24f+.47f*k,-1.05f),.87f,.45f,.56f,k%2?wood:brick);
            }
        }
    }
    for(int i=0;i<6;i++){
        float z=-3-i*6.33f,h=4.51f+(i%2)*1.52f;
        for(int j=-8;j<=8;j++){
            float y=h+.018f*j*j;
            V peg={float(j),y,z};
            beam(peg,{j+1.f,h+.018f*(j+1)*(j+1),z},.025f,.026f,charcoal);
            if((j+i)%3==0){
                V sway={.14f*sinf(t+i),-1.21f,.32f*sinf(t*1.83f+j)};
                for(int k=-3;k<=3;k++){
                    V p=peg+X*(k*.14f);
                    beam(p,p+sway+Z*(.067f*sinf(k+t*3)),.164f,.043f,k==2?brick:i%2?ivory:rgb(0x447289));
                }
            }else{
                oval(peg,{.071f,.123f,.071f},glow(0xffcd7d),4,6);
                light(peg,.58f,0xff9243);
            }
        }
    }
    for(int i=0;i<16;i++)box({0,.006f,2-i*2.64f},6,.012f,2.57f,rgb(0x716457));
    for(int i=0;i<112;i++){
        V leaf={7*sinf(i*72.f),.032f+.06f*std::max(0.f,sinf(i+t)*3-2),2-std::fmod(i*4.37f+.18f*t,39.f)};
        box(leaf,.115f,.016f,.069f,rgb(i%2?0xb76c25:0x685036));
    }
    streetSign({0,5.36f,-37.95f},X,9,20);
    streetSign({0,3.35f,-38.f},X,5.4f,21);
}
void Scene::platform(){
    // Painted platform lip, ribbed brick vault and a train in the east bore.
    for(int j=0;j<32;j++){
        auto rib=[](int k,float z){float a=PI*k/32;return v(12.35f*cosf(a),2.43f+5.12f*sinf(a),z);};
        quad(rib(j,4),rib(j+1,4),rib(j+1,-38),rib(j,-38),rgb(j%2?0x5e4941:0x523c34));
        for(int k=0;k<9;k++)beam(rib(j,2-k*5),rib(j+1,2-k*5),.31f,.41f,pipe);
    }
    for(int k=-2;k<=2;k++)tube({k*.31f,7.02f,4},{k*.31f,7.02f,-38},.11f,k?pipe:rust);
    for(float side:{-1.f,1.f}){
        for(float x:{8.71f,9.06f})box({side*x,.003f,-17},.14f,.01f,43,rgb(0xe4af37));
        for(int j=0;j<84;j++){
            box({side*9.53f,.011f,4-.506f*j},.52f,.023f,.44f,ivory);
            for(float x:{9.42f,9.66f})box({side*x,.04f,4-.506f*j},.14f,.033f,.25f,pipe);
        }
        for(int k=0;k<9;k++){
            V p={side*4.25f,4.35f,1-k*5.f};
            tube(p,p+Y*3,.042f,pipe);
            box(p,.42f,.23f,3,pipe);
            box(p-Y*.14f,.32f,.076f,2.86f,glow(0xf8bd79));
            light(p-Y*.26f,2.18f,0xf58f28);
        }
    }
    auto train=[&](float side,float start){
        V p={side*11.66f,1.58f,start};
        box(p,2.9f,3.25f,12.7f,ivory);
        box(p+Y*1.71f,2.71f,.3f,12.36f,charcoal);
        box(p-Y*.595f,2.94f,.38f,12.72f,rust);
        for(int j=-3;j<=3;j++){
            V w=p+v(-side*1.47f,.45f,j*1.69f);
            if(j%3==0){
                box(w-Y*.37f,.07f,2.79f,1.47f,pipe);
                box(w-Y*.37f,.11f,2.8f,.067f,charcoal);
            }
            for(float k:{-1.f,1.f}){
                V pane=w+v(-side*.059f,0,k*.36f);
                box(pane,.049f,1.06f,.637f,charcoal);
                box(pane-X*(side*.033f),.019f,.951f,.539f,glow(j%2?0xd9ac76:0x5c685c));
                if(j==1 || j==-3){
                    oval(pane-X*(side*.08f),{.08f,.23f,.175f},charcoal,5,8);
                    oval(pane+v(-side*.08f,-.37f,0),{.09f,.268f,.26f},charcoal,5,8);
                }
            }
        }
        for(float s:{-1.f,1.f}){
            V end=p+Z*(6.37f*s);
            box(end+Y*.48f,2.56f,1.36f,.072f,charcoal);
            for(float x:{-1.f,1.f}){
                V head=end+v(.96f*x,-.57f,s*.12f);
                tube(head,head+Z*(s*.083f),.158f,glow(0xffce86));
                light(head+Z*(s*.181f),2.9f,0xf7a761);
            }
        }
    };
    for(int j=0;j<3;j++)train(1,-3.81f-12.98f*j);
    float arrival=fmodf(t,21.f)*9-79;
    for(int j=0;j<4;j++){
        float z=arrival-13*j;
        if(z>-44 && z<11)train(-1,z);
    }
    for(float z:{-6.f,-25.f}){
        box({0,4.17f,z},6.78f,1.94f,.31f,charcoal);
        for(float x:{-2.78f,2.78f})tube({x,5,z},{x,7.5f,z},.061f,pipe);
        streetSign({0,4.56f,z+.164f},X,6.2f,22);
        streetSign({0,3.71f,z+.164f},X,5.21f,z==-6?24:23);
        streetSign({0,4.1f,z-.17f},X*-1,5.65f,14);
    }
}
void Scene::market(){
    const unsigned labels[]={0xa63821,0xc59738,0x528556,0x547d93,0xd2c596};
    std::mt19937 rng(942);
    for(int k=0;k<7;k++){
        float z=1-6.f*k;
        box({0,5.94f,z},24,.44f,.24f,rust);
        for(int i=-4;i<=4;i++)beam({2.44f*i,5.81f,z},{2.44f*i+1.17f,6.93f,z},.098f,.111f,pipe);
        for(int side:{-1,1}){
            V pos={side*10.95f,0,z-1};
            box(pos+Y*1.88f,1.69f,3.75f,5.97f,pipe);
            for(int j=0;j<5;j++){
                V pane=pos+v(-.86f*side,1.91f,1.19f*j-2.38f);
                box(pane,.069f,3.19f,1.12f,rgb(0x19262d));
                box(pane+v(-.045f*side,0,.47f),.074f,1.02f,.04f,ivory);
                for(int row=-2;row<=2;row++)for(int l=-1;l<=1;l++){
                    if(rng()%4==0)continue;
                    box(pane+v(-side*.049f,row*.54f,l*.26f),.031f,.37f,.21f,rgb(labels[rng()%5]));
                }
                box(pane+v(-side*.061f,1.49f,0),.031f,.073f,1.02f,glow(0xdbedd3));
            }
            V a={side*4.2f,4.43f,z};
            box(a,.89f,.23f,3.2f,charcoal);
            for(float off:{-.24f,0.f,.24f})box(a+v(off,-.13f,0),.106f,.067f,3.f,glow(0xf0fce3));
            light(a-Y*.25f,2.63f,0xbef1e2);
        }
    }
    for(int j=0;j<3;j++){
        V sign={j==1?3.2f:-3.2f,3.37f,-6.f-j*11};
        for(float side:{-1.f,1.f})tube(sign+X*(side*1.77f),sign+v(side*1.77f,3,0),.025f,pipe);
        box(sign,4.17f,1.04f,.097f,rgb(labels[j]));
        streetSign(sign+Z*.061f,X,3.82f,25+j);
        streetSign(sign-Z*.061f,X*-1,3.82f,14);
    }
    // Fallen cans and fruit lead away from the stripped shelves.
    for(int j=0;j<47;j++){
        V p={-2.f+3.16f*sinf(j*51),.105f,-6+2.86f*cosf(j*41)};
        if(j%3)oval(p,{.107f,.116f,.097f},rgb(labels[j%3]),4,6);
        else tube(p,p+X*.253f,.097f,rgb(labels[j%5]),-1,9);
    }
    streetSign({0,3.35f,-38.f},X,7,27);
}
void Scene::records(V p,float w,float h){
    box(p+Y*h*.5f,w,h,1.2f,charcoal);
    for(int shelf=0;shelf<5;shelf++){
        float y=.1f+shelf*.525f;
        box(p+Y*y,w,.07f,1.34f,pipe);
        for(int j=0;j<int(w*1.55f);j++){
            if((shelf+j*3)%13==0)continue;
            V folder=p+v(-w*.5f+.43f+.61f*j,y+.247f,0);
            box(folder,.58f,.414f,1.27f,rgb(j%3?0x997653:0x62664d));
            for(float side:{-1.f,1.f}){
                box(folder+Z*(side*.648f),.39f,.124f,.02f,ivory);
                box(folder+v(0,.121f,side*.648f),.18f,.056f,.036f,charcoal);
            }
        }
    }
}
void Scene::tank(V p,int id){
    tube(p,p+Y*.36f,1.24f,charcoal,-1,16);
    tube(p+Y*.36f,p+Y*2.91f,1.15f,rgb(0x21424a),-1,16);
    for(float y:{.39f,1.f,2.74f,2.99f})tube(p+Y*y,p+Y*(y+.13f),1.21f,pipe,-1,16);
    for(int i=0;i<12;i++){
        float a=i*PI/6;
        V d={cosf(a),0,sinf(a)};
        V q=p+d*1.18f;
        tube(q+Y*.55f,q+Y*2.86f,.056f,i%3?pipe:glow(0x59d5c9),-1,5);
    }
    V top=p+Y*3.14f;
    tube(top,top+Y*.25f,1.2f,charcoal,.86f,16);
    tube(top+Y*.23f,top+Y*.29f,.907f,glow(id%3?0xa5f5e7:0xff7547),-1,16);
    light(top+Y*.56f,2.14f,0x6ac2b2);
    for(int k=0;k<14;k++){
        float u=fmodf(t*.41f+k*.074f,1);
        V q=p+v(1.2f*cosf(k*8.f),.67f+u*1.98f,1.2f*sinf(k*8.f));
        oval(q,{.038f,.061f,.038f},glow(0x8fcfcc),3,4);
    }
}
void Scene::basement(bool files){
    for(float side:{-1.f,1.f})for(int i=0;i<8;i++){
        float z=1-5.35f*i;
        if(files){
            for(int j=0;j<2;j++){
                rlPushMatrix();rlTranslatef(side*11.04f,j*2.87f,z);
                rlRotatef(90,0,1,0);
                records({},5.36f,2.81f);
                rlPopMatrix();
            }
        }else{
            for(int j=0;j<6;j++){
                float y=.64f+j*.54f;
                tube({side*10.9f,y,z+2.7f},{side*10.9f,y,z-2.7f},.225f,j%3?pipe:rust);
            }
            box({side*10.34f,2.39f,z},.69f,4.83f,.57f,charcoal);
        }
        V lamp={side*4.25f,4.41f,z};
        tube(lamp,lamp+Y*2.55f,.039f,pipe);
        tube(lamp,lamp-Y*.24f,.19f,charcoal,.55f);
        tube(lamp-Y*.24f,lamp-Y*.28f,.48f,glow(files?0xffb27b:0x74dffd));
        light(lamp-Y*.32f,2.22f,files?0xf48c44:0x53baf7);
    }
    for(int k=0;k<5;k++){
        float z=-3.f-8*k;
        if(files){
            box({0,5.46f,z},23,.62f,.35f,charcoal);
            streetSign({0,4.4f,z},X,6.77f,k%2?29:28);
        }else{
            box({0,4.74f,z},23,.3f,.27f,pipe);
            for(int j=0;j<50;j++){
                V flake={8.8f*sinf(j*53.f),4.51f-fmodf(t*.68f+2.806f*j,4.51f),z+3.8f*cosf(j*11.7f)};
                box(flake,.023f,.039f,.014f,ivory);
            }
        }
    }
    if(!files)streetSign({0,3.9f,-7},X,5.8f,30);
}
}
