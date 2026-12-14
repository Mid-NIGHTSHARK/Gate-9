#include "draw.hpp"
namespace gate {
namespace {
const C iron=rgb(0x293137),oak=rgb(0x78513c),trim=rgb(0xc5c1ab),linen=rgb(0xd3cfc0),jade=rgb(0x467674);
void lamp(V p,bool cool){
    box(p,.1f,.63f,.1f,iron);
    tube(p-Y*.26f,p-Y*.43f,.09f,cool?jade:oak,.36f);
    tube(p-Y*.43f,p-Y*.47f,.29f,glow(cool?0xc8fff2:0xffd489));
}
void furniture(Structure s,V p,bool hospital,float t){
    float w=s.w*2,d=s.d*2,h=s.height;
    float dir=p.x>0?-1.f:1.f;
    C wood=hospital?jade:oak;
    C fabric=p.x<0?rgb(0x955340):rgb(0x396054);
    // Dark contact line and an inset base keep objects grounded.
    box(p+Y*.018f,w+.12f,.035f,d+.12f,rgb(0x272523));
    box(p+Y*.083f,w-.08f,.155f,d-.09f,iron);
    switch(s.type){
    case Material::Bed:
        box(p+Y*(h*.46f),w,h*.8f,d,wood);
        box(p+Y*(h-.075f),w+.05f,.28f,d,linen);
        box(p+v(0,h+.07f,.36f),w+.09f,.19f,d-.71f,hospital?jade:fabric);
        for(float side:{-1.f,1.f}){
            oval(p+v(w*.22f*side,h+.16f,-s.d+.38f),{w*.25f,.16f,.36f},linen);
            if(hospital)box(p+v(side*s.w,h+.19f,0),.044f,.23f,d,trim);
        }
        box(p+Z*(-s.d)+Y*.63f,w,1.26f,.1f,wood);
        for(int i=0;i<12;i++)box(p+v((i-5.5f)*w/12,h+.169f,.36f),.028f,.012f,d-.72f,hospital?trim:oak);
        break;
    case Material::Desk:
    case Material::Counter:
        box(p+Y*(h*.48f),w,h*.88f,d,wood);
        box(p+Y*h,w+.095f,.08f,d+.1f,trim);
        for(int k=0;k<int(w);k++){
            float x=k+.5f-s.w;
            box(p+v(x,h*.49f,0),.93f,.71f,d+.041f,hospital?jade:oak);
            box(p+v(x,h*.74f,0),.29f,.045f,d+.1f,iron);
        }
        for(int k=0;k<5;k++)box(p+v(-s.w+.4f+.02f*k,h+.061f+.036f*k,0),.53f,.032f,.42f,k%2?linen:iron);
        tube(p+v(s.w-.32f,h,0),p+v(s.w-.32f,h+.31f,0),.092f,linen);
        if(hospital){
            box(p+Y*(h+.34f),.89f,.59f,.19f,iron);
            for(int j=0;j<20;j++){
                float u=fmodf(j+t*8,20.f);
                box(p+v(.037f*j-.36f,h+.34f+(u<4?.134f*sinf(1.93f*u):0),0),.032f,.029f,.2f,glow(0x58ffc3));
            }
        }
        break;
    case Material::Sofa:
        box(p+Y*.44f,w,.45f,d,fabric);
        box(p+v(0,.87f,-s.d+.14f),w,.64f,.28f,fabric);
        for(int k=-1;k<=1;k++)box(p+v(k*w*.29f,.692f,.084f),w*.283f,.18f,d*.76f,rgb(0x966a4d));
        for(float side:{-1.f,1.f})box(p+v(side*(s.w-.106f),.66f,0),.213f,.67f,d,fabric);
        oval(p+v(.51f,1,-.18f),{.38f,.289f,.18f},trim);
        break;
    case Material::Cabinet:
        box(p+Y*(h*.5f),w,h,d,wood);
        for(int j=0;j<4;j++){
            V row=p+v(dir*s.w,.19f+h*.224f*j,0);
            box(row,.065f,.06f,d,trim);
            for(int k=0;k<int(d*4);k++){
                V item=row+v(dir*.042f,.19f,k*.245f-s.d+.18f);
                if(hospital){
                    tube(item-Y*.16f,item+Y*.114f,.091f,k%3?linen:rgb(0x7b4328),.09f,6);
                    box(item+Y*.15f,.13f,.072f,.13f,k%2?jade:iron);
                }else box(item,.124f,.32f,.21f,(j+k)%3?iron:trim);
            }
        }
        break;
    case Material::Fountain:
        box(p+Y*.44f,w,.84f,d,rgb(0x585961));
        box(p+Y*.89f,w-.34f,.083f,d-.34f,rgb(0x244959,253));
        for(float side:{-1.f,1.f}){
            box(p+v(side*s.w,.9f,0),.23f,.26f,d,trim);
            box(p+v(0,.9f,side*s.d),w,.26f,.23f,trim);
        }
        tube(p,p+Y*3.8f,.8f,iron,.16f,8);
        for(int k=0;k<36;k++){
            float a=k*2.4f,u=fmodf(t*.68f+k*.13f,1.f);
            V r={cosf(a),0,sinf(a)};
            V q=p+r*(u*1.9f)+Y*(3.7f+1.3f*u-4*u*u);
            beam(q,q+r*.046f-Y*(.17f*u),.025f,.025f,rgb(0x9ebacc));
        }
        break;
    default:break;
    }
}
}
void Scene::district(const Game& g){
    auto& f=g.field;
    bool hospital=f.room==Hospital;
    bool home=f.offDuty(),square=f.room==Canal;
    C wall=hospital?rgb(0x829793):rgb(0x977d67);
    auto exit=[&](V p,V axis,int row,bool enabled){
        C sign=glow(enabled?0x72e3c2:0xff5221);
        V front=Vector3CrossProduct(axis,Y);
        box(p+Y*1.4f,axis.x?3.2f:.16f,2.8f,axis.z?3.2f:.16f,iron);
        for(float side:{-1.f,1.f}){
            V panel=p+Y*1.31f+axis*(side*.702f)+front*.104f;
            box(panel,axis.x?1.36f:.05f,2.58f,axis.z?1.36f:.05f,rgb(0x41635e));
            box(panel+front*.03f+Y*.32f,axis.x?.87f:.036f,.51f,axis.z?.87f:.036f,iron);
            box(panel+axis*(side*.746f),.09f,2.74f,.09f,sign);
        }
        streetSign(p+Y*3.07f+front*.11f,axis,4.36f,row);
        if(enabled)light(p+Y*2.67f+front*.18f,1.86f,0x54c6bb);
    };
    if(f.room==Street && !f.endless)exit({0,0,-37.84f},X,45,f.finished || f.interiorCase());
    if(f.room>=Hospital && f.room<=Shops){
        auto p=rearGate(f.room);exit({p.x,0,-37.71f},X,45,true);
    }
    if(multiLevel(f.room)){
        // Two side suites on the intake level and four doors along the upper hall.
        box({0,3.88f,-57},28,.22f,22,rgb(hospital?0x87918d:0x76543c,253));
        box({0,8.24f,-57},28,.16f,22,iron);
        box({0,8.56f,-42},4.24f,.18f,8.4f,iron);
        for(int k=0;k<20;k++){
            float y=.2f*k+.1f,z=-38.2f-.4f*k;
            box({0,y,z},4,.2f,.4f,rgb(0x696858));
            box({0,y+.098f,z+.17f},3.97f,.025f,.063f,k%5?trim:glow(0xffbd51));
            if(k%4==0)for(float side:{-1.f,1.f}){
                V p={side*1.78f,y,z};
                tube(p,p+Y*1.16f,.041f,iron);
                box(p+X*(side*.07f)+Y*.48f,.066f,.13f,.22f,glow(0xffcb83));
            }
        }
        for(float side:{-1.f,1.f})tube({side*1.78f,1.19f,-38},{side*1.78f,5.19f,-46},.065f,trim);
        box({0,4.02f,-38},4.2f,1.8f,.21f,wall);
        streetSign({0,3.74f,-37.875f},X,4.15f,44);
        streetSign({0,7.35f,-46.18f},X*-1,4.19f,53);
        for(int k=0;k<5;k++){
            V p={0,7.9f,-48.f-4.4f*k};
            lamp(p,hospital);light(p-Y*.55f,2.26f,hospital?0xb4fff7:0xffb877);
        }
        for(int i=0;i<6;i++){
            auto w=wings(f.room,i);
            float base=w.upstairs?4.f:0,edge=w.upstairs?2.4f:10.f,width=w.upstairs?11.6f:10.f;
            V origin={w.side*edge,base,w.z};
            V into=X*w.side;
            V center=origin+into*(width*.5f);
            if(!w.upstairs){
                box(center-Y*.11f,width,.2f,10,rgb(hospital?0x7a8d87:0x78543b,253));
                box(center+Y*3.69f,width,.17f,10,iron);
            }
            box(origin+Y*3.56f,.24f,1.79f,3,wall);
            for(float s:{-1.f,1.f}){
                box(origin+v(0,1.33f,s*1.395f),.29f,2.67f,.121f,iron);
                box(origin+v(-w.side*.149f,1.35f,s*1.395f),.026f,2.56f,.061f,glow(hospital?0x6ce3cb:0xffca74));
            }
            streetSign(origin+Y*3.022f-into*.14f,Z*w.side,3.52f,(hospital?32:38)+i);
            box(origin+into*.5f+Y*.013f,1.4f,.024f,2.43f,hospital?jade:rgb(0x633035));
            V lampPos=center+Y*(w.upstairs?3.9f:3.4f);
            lamp(lampPos,hospital);light(lampPos-Y*.53f,2.73f,hospital?0xc4ffe8:0xffb864);
            if(!hospital){
                // Residents left personal effects on the worktops and framed prints
                // on the bedroom dividers. Each unit has a different palette.
                const unsigned paint[]={0xb47747,0x508998,0x477961,0xaf5641,0x716c96,0xd9ac70};
                V picture=origin+into*5.97f+v(0,1.77f,1.97f);
                box(picture,.09f,1.62f,2.28f,iron);
                box(picture-into*.051f,.03f,1.48f,2.14f,trim);
                box(picture-into*.073f,.022f,1.29f,1.98f,rgb(paint[i]));
                for(int j=0;j<12;j++){
                    float h=.26f+.45f*std::abs(sinf(i*5.1f+j*4.8f));
                    box(picture-into*.09f+v(0,h*.5f-.63f,j*.16f-.87f),.025f,h,.164f,iron);
                }
                V sun=picture-into*.1f+v(0,.31f,i%2?.55f:-.55f);
                tube(sun,sun-into*.01f,.192f,trim);
                V work=origin+into*3.42f+v(0,1.12f,i%2?-4.3f:4.3f);
                if(i==2 || i==0){
                    // An interrupted radio broadcast.
                    box(work+Y*.32f,1.12f,.61f,.48f,iron);
                    for(int k=0;k<7;k++)box(work+v(-.44f+.063f*k,.32f,0),.025f,.47f,.5f,trim);
                    box(work+v(.29f,.41f,0),.39f,.09f,.511f,glow(0xf6b748));
                    tube(work+Y*.62f,work+v(.4f,1.35f,0),.016f,iron);
                }else if(i==5 || i==1){
                    tube(work,work+Y*.46f,.18f,jade,.14f);
                    for(int k=0;k<12;k++){
                        V tip=work+v(.34f*cosf(k*2.4f),.68f+.35f*sinf(k*7),.38f*sinf(k*2.4f));
                        tube(work+Y*.36f,tip,.061f,rgb(0x425b32),.012f,6);
                        oval(tip,{.071f,.091f,.071f},rgb(k%2?0xdf965a:0xc15642),4,6);
                    }
                }else{
                    for(int j=0;j<9;j++)
                        box(work+v(j*.119f-.5f,.24f,0),.094f,.47f,.42f,rgb(paint[j%6]));
                }
                box(center+Y*.01f-into*1.9f,4.57f,.026f,3.5f,rgb(i%2?0x664036:0x47525b));
                for(int k=-3;k<=3;k++)box(center+Y*.028f-into*1.9f+Z*(k*.48f),4.4f,.012f,.043f,trim);
                for(int j=0;j<16;j++)box(center+Z*(j*.618f-4.73f)-Y*.001f,width,.012f,.021f,oak);
            }else{
                for(int j=0;j<10;j++){
                    box(center+Z*(j-4.5f),width,.018f,.025f,jade);
                    box(center+X*(j-4.5f),.026f,.018f,10,jade);
                }
                if(i==4){
                    // Cross-sectional scanner around the second stretcher.
                    V heart=origin+into*4.92f+v(0,1.51f,-3.18f);
                    for(int j=0;j<24;j++){
                        float a=j*PI/12;
                        V r=X*cosf(a)+Y*sinf(a),d=Y*cosf(a)-X*sinf(a);
                        block(heart+r*1.25f,r*.259f,d*.173f,Z*.41f,trim);
                        block(heart+r*1.207f+Z*.423f,r*.047f,d*.161f,Z*.021f,j%3?iron:glow(0x7ed9ef));
                    }
                    light(heart,2.1f,0x449dcc);
                }else if(i==2){
                    V pivot=origin+into*4.91f+v(0,3.93f,-2.73f);
                    tube(pivot,pivot-Y*.88f,.064f,iron);
                    for(int j=0;j<8;j++){
                        V bulb=pivot+v(.35f*cosf(j*PI/4),-1,.35f*sinf(j*PI/4));
                        tube(bulb,bulb+Y*.17f,.151f,jade);
                        tube(bulb,bulb-Y*.036f,.132f,glow(0xe6fefe));
                    }
                    light(pivot-Y*1.2f,2.25f,0xaaffff);
                }else if(i==1 || i==5){
                    poster(center+v(1,1.98f,4.83f),X*-1,1.54f);
                    for(int k=0;k<2;k++){
                        V pole=origin+into*(3.1f+k*2.72f)-Z*3;
                        tube(pole,pole+Y*2.45f,.023f,trim);
                        box(pole+Y*2.42f,.43f,.061f,.072f,trim);
                        box(pole+v(.18f,2.12f,0),.21f,.48f,.14f,linen);
                        tube(pole+v(.18f,1.96f,0),pole+v(-.33f,.79f,.48f),.012f,trim);
                    }
                }
                if(i==3 || i==5){
                    for(int k=0;k<18;k++){
                        V top=origin+into*(.7f+k*.17f)+v(0,3,-1.36f);
                        beam(top,top+v(0,-2.61f,.081f*sinf(k+t)),.182f,.062f,k%2?jade:rgb(0x518886));
                    }
                }
            }
            V pane=origin+into*(width-.15f)+Y*1.97f;
            if(!hospital){
                box(pane,.16f,1.9f,3.3f,glow(0x436982));
                for(int j=-2;j<=2;j++)box(pane+Z*(.78f*j),.23f,2,.06f,iron);
                for(int j=-4;j<=4;j++)box(pane+Y*(.19f*j),.24f,.045f,3.4f,oak);
                light(pane-into*.36f,2.83f,0x7394ac);
            }
        }
    }
    if(home){
        box({0,-.11f,-1.5f},8,.2f,9,oak);
        box({0,3.42f,-1.5f},8,.23f,9,iron);
        for(float s:{-1.f,1.f}){
            box({4*s,1.67f,-1.5f},.16f,3.4f,9,wall);
            box({0,1.67f,-1.5f+4.5f*s},8,3.4f,.14f,wall);
        }
        for(int i=0;i<25;i++)box({0,.001f,2.88f-.36f*i},8,.012f,.015f,iron);
        box({0,.01f,-1.83f},2.19f,.02f,4.19f,rgb(0x71352a));
        for(float s:{-1.f,1.f})box({s*.97f,.025f,-1.83f},.06f,.012f,4.14f,trim);
        box({-.2f,1.96f,-5.89f},3.07f,1.97f,.09f,glow(0x406884));
        for(int k=-5;k<=5;k++)box({-.2f,2+k*.159f,-5.78f},3.17f,.063f,.19f,oak);
        for(int k=-1;k<=1;k++)box({-.2f+k*1.54f,1.96f,-5.74f},.061f,2.09f,.16f,iron);
        lamp({-1.42f,3.16f,-3.1f},false);light({-1.42f,2.61f,-3.1f},3.32f,0xffa04c);
        V radio={2.16f,1.22f,-4.79f};
        box(radio,1.07f,.53f,.42f,iron);
        for(int j=0;j<12;j++)box(radio+v(-.44f+j*.049f,0,.222f),.026f,.37f,.032f,trim);
        box(radio+v(.29f,.07f,.23f),.27f,.085f,.025f,glow(0xffb655));
        tube(radio+X*.4f,radio+v(.69f,1.14f,0),.019f,iron);
        streetSign({2.37f,2.13f,-5.88f},X,2.52f,48);
        poster({-3.9f,1.93f,-2.f},Z*-1,1.42f);
        exit({0,0,2.85f},X*-1,46,true);
    }
    if(square){
        bool power=f.errandsDone[2]==3;
        box({0,-.112f,-13},36,.22f,34,rgb(0x444753,253));
        for(int i=0;i<18;i++)box({0,.004f,3-2.f*i},36,.015f,.034f,iron);
        for(float side:{-1.f,1.f}){
            for(int k=0;k<6;k++){
                float z=-27.5f+k*5.5f;
                V roof={side*19.6f,5.4f,z};
                box(roof,3.3f,11,5.42f,k%2?rgb(0x56484a):rgb(0x424853));
                for(int j=0;j<3;j++)for(int r=0;r<3;r++)
                    box({side*17.91f,4.9f+2*r,z+1.34f*(j-1)},.14f,1.29f,.87f,(j+r+k)%3?iron:glow(0xdd9f54));
            }
            for(int i=0;i<5;i++){
                V p={side*14,0,1.f-i*7};
                tube(p,p+Y*4.2f,.099f,iron);
                tube(p+Y*4,p+Y*4.63f,.21f,glow(power?0xffd78a:0x748896),.32f);
                light(p+Y*4.32f,power?4:1,power?0xffae47:0x6bafdc);
            }
        }
        box({0,2.3f,4},36,4.64f,.3f,iron);
        for(int j=-8;j<=8;j++){
            V p={j*2.f,4.51f+.014f*j*j,-11.66f};
            if(j<8)beam(p,{j*2.f+2,4.51f+.014f*(j+1)*(j+1),-11.66f},.031f,.031f,iron);
            tube(p,p-Y*.34f,.018f,iron);
            oval(p-Y*.39f,{.122f,.171f,.12f},glow(power?0xffc678:j%3==0?0xdf633e:0x6b6151),5,9);
            if(power || j%3==0)light(p-Y*.4f,1.46f,0xff753a);
        }
        for(int j=0;j<46;j++){
            float phase=fmodf(t*1.62f+j*1.73f,1.f);
            V center={14.f*sinf(j*23.73f),.021f,-14.f+14.f*cosf(j*4.22f)};
            for(int k=0;k<9;k++){
                V radial={cosf(k*PI/4.5f),0,sinf(k*PI/4.5f)};
                V side={-radial.z,0,radial.x};
                V q=center+radial*(.06f+.21f*phase);
                beam(q-side*.079f,q+side*.079f,.009f,.008f,shade(trim,1-phase));
            }
        }
        box({0,-.46f,-34},60,.2f,9,rgb(0x214059,253));
        for(int i=-9;i<=9;i++){
            tube({i*2.f,0,-30},{i*2.f,1.24f,-30},.049f,iron);
            float h=5.f+std::abs(sinf(i*22.f))*17;
            box({i*4.f,h*.5f,-42},3.99f,h,7,iron);
            for(int j=0;j<9;j++)box({i*4.f+sinf(j)*1.32f,1+(h-2)*j/9,-38.46f},.63f,.36f,.1f,glow(j%3?0xa29069:0x608497));
        }
        tube({-18,1.14f,-30},{18,1.14f,-30},.07f,iron);
        for(int i=0;i<=Shops;i++){
            Ground p=canalGate[i];
            exit({p.x?std::copysign(17.68f,p.x):0,0,p.x?p.z:3.77f},p.x?Z*(p.x>0?1.f:-1.f):X*-1,i?7+i:46,true);
        }
    }
    for(auto s:structures(f.room)){
        V p={s.p.x,elevation(f.room,s.p),s.p.z};
        if(s.type==Material::Wall){
            float height=s.height;
            if(s.p.z==-42)p.y=0;
            box(p+Y*(height*.5f),2*s.w,height,2*s.d,wall);
            box(p+Y*.145f,2*s.w+.036f,.29f,2*s.d+.036f,iron);
            box(p+Y*1.07f,2*s.w+.052f,.1f,2*s.d+.052f,hospital?jade:oak);
        }else if(s.type==Material::Garden)planter(p,s.w*2,s.d*2,s.height,1);
        else furniture(s,p,hospital,t);
    }
    const Errand* job=f.errand();
    if(job && !f.endless && job->room==f.room){
        V p={job->point.x,elevation(f.room,job->point),job->point.z};
        if(f.tracked==1 && f.errandsDone[1]==2)human(p,11,0,0);
        else if(f.tracked==0 && f.errandsDone[0]==1)human(p,7,0,-90);
        else if(f.tracked==0 && !f.errandsDone[0]){
            box(p+Y*.24f,.81f,.49f,.51f,trim);
            box(p+Y*.48f,.83f,.095f,.53f,jade);
            box(p+Y*.23f,.82f,.21f,.095f,glow(0xe64f36));
            box(p+Y*.23f,.824f,.081f,.27f,glow(0xe64f36));
        }
        else{
            box(p+Y*.46f,.61f,.91f,.52f,iron);
            box(p+Y*.91f,.68f,.1f,.56f,glow(0x63dbc9));
            box(p+Y*.67f,.64f,.067f,.55f,trim);
        }
        light(p+Y*1.15f,2.16f,0x3af8cd);
    }
}
}
