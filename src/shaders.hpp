#pragma once
namespace gate {
constexpr auto worldVS=R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec3 p;
out vec2 uv;
out vec4 paint;
void main(){
 p=vertexPosition; uv=vertexTexCoord; paint=vertexColor;
 gl_Position=mvp*vec4(p,1.);
})";
constexpr auto worldFS=R"(
#version 330
in vec3 p;
in vec2 uv;
in vec4 paint;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec3 eye;
uniform vec4 threats[12]; // x, z, core height, variant
uniform vec4 streetFx;
uniform vec4 climate; // rain, lightning, interior, infection
uniform vec3 subject;
uniform vec4 state; // time, power, booth, active scan
float sat(float v){return clamp(v,0.,1.);}
float sq(float v){return v*v;}
float hash(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
float lamp(vec3 q, vec3 n, float falloff){
 return (.12+.88*max(0.,dot(normalize(q),n)))/(1.+dot(q,q)*falloff);
}
void main(){
 float t=state.x, power=state.y, booth=state.z;
 vec3 v=eye-p;
 float d=length(v); v/=d;
 vec3 n=normalize(cross(dFdx(p),dFdy(p)));
 if(dot(n,v)<0.)n=-n;
 vec3 an=abs(n);
 vec2 st=an.y>.68?p.xz:an.x>.71?p.zy:p.xy;
 float tag=floor(paint.a*255.+.5);
 bool lit=tag==254., wet=tag==253., label=tag==252. || tag==249., soft=tag==251.;
 vec4 texel=texture(texture0,label?uv:st*.41);
 if(label && texel.a<.1)discard;
 vec3 base=paint.rgb;
 float grain=hash(gl_FragCoord.xy);
 float grit=label?.5:texel.r;
 float stain=label?.5:texture(texture0,st*vec2(.61,.048)).r;
 float patina=clamp(.62+grit*.46+stain*.25+.13*(grain-.5),.25,1.32);
 if(!soft && !label && !lit){
   base*=patina;
   base+=.065*max(0.,grit-.65)*3.;
 }
 if(label)base*=texel.rgb;
 vec3 blue=vec3(.51,.83,.89), gold=vec3(1.,.49,.145);
 float lane=mod(-p.z+4.,8.)-4.;
 vec3 overhead=vec3(0.,5.49,p.z+lane)-p;
 vec3 wall=vec3(sign(p.x)*3.67,2.65,p.z+lane-3.5*sign(lane))-p;
 float variation=.85+.15*sin(floor((-p.z+4.)/8.)*62.5);
 vec3 light=blue*(.175+.1*n.y+.065*n.x+variation*lamp(overhead,n,.30)*2.75);
 light+=gold*lamp(wall,n,.66)*1.85;
 light+=blue*max(0.,-n.z)*.19;
 vec3 rim=vec3(.0,3.,-5.)-p;
 light+=blue*lamp(rim,n,.14)*.68;
 if(booth<-.5){
   vec3 neon=vec3(.42,.68,.69);
   float row=mod(p.z+5.,10.)-5.;
   vec3 streetLamp=vec3(7.75*sign(p.x)-p.x,4.5-p.y,-row);
   vec3 shine=p.x<0.?neon:vec3(.9,.56,.24);
   light=vec3(.12,.18,.28)*(.94+.42*n.y)+shine*lamp(streetLamp,n,.17)*4.6;
   light+=vec3(.22,.43,.58)*pow(1.-sat(dot(n,v)),3.)*(.4+.6*sat(n.y+.4));
   light+=vec3(.06,.68,1.)*(3.*streetFx.y+streetFx.z)/(1.+.22*d*d);
   light+=vec3(.68,.9,1.)*lamp(eye-p,n,.16)*1.05;
   light+=vec3(.28,.51,.58)*max(0.,-n.z)*.42;
   light+=gold*lamp(vec3(.0,2.8,3.62)-p,n,.46)*1.65;
   if(d<1.1)light+=vec3(.44,.59,.68)*(.56+.4*n.y);
 }else if(booth>.1){
   float inside=smoothstep(-.45,.18,p.z);
   vec3 ceiling=vec3(-.41,2.24,.58)-p;
   vec3 task=vec3(.86,1.64,.45)-p;
   vec3 red=vec3(1.,.075,.02);
   vec3 local=vec3(.73,.75,.67)*(.14+.13*n.y+2.2*lamp(ceiling,n,1.8));
   local+=vec3(.77,.92,.77)*lamp(vec3(.0,2.41,3.38)-p,n,.91)*1.63;
   local+=vec3(.25,.69,.39)*lamp(vec3(.0,2.25,4.42)-p,n,3.8)*.68;
   local+=gold*lamp(task,n,3.1)*1.62;
   local+=vec3(.29,.48,.53)*lamp(vec3(0.,1.9,.2)-p,n,1.95)*.65;
   local+=vec3(.13,.93,.82)*lamp(vec3(-.78,1.18,.74)-p,n,13.)*.74;
   local+=vec3(.7,.11,.025)*lamp(vec3(1.19,1.37,.4)-p,n,13.);
   if(state.w>.01) local+=vec3(.44,.12,1.)*2.*lamp(vec3(-.28,1.45,.02)-p,n,1.7);
   light=mix(light, local, inside);
   light+=power*(1.-inside)*(.19*blue+vec3(1.,.78,.54)*1.68*lamp(vec3(-.45,2.14,.14)-p,n,1.55));
   light+=power*(1.-inside)*blue*lamp(vec3(.7,1.9,-1.55)-p,n,2.2)*1.65;
   float outage=(1.-power)*smoothstep(-4.,-.5,p.z);
   light=mix(light, .064*blue+red*(.6+.34*sin(t*8.))*lamp(task,n,.48),outage);
   if(p.y<.91 && p.y>.86 && n.y>.98)light*=.58+.42*smoothstep(.06,.55,p.z);
 }else{
   light+=gold*lamp(vec3(2.3,2.8,1.5)-p,n,1.1)*2.3;
   light+=blue*lamp(vec3(-1.3,2.,.2)-p,n,.45)*.58;
 }
 float room=climate.z;
 vec3 ambient=room==1.?vec3(.53,.95,.86):room==2.?vec3(1.,.6,.29):
              room==3.?vec3(1.,.54,.19):room==4.?vec3(.69,.88,.58):
              room==5.?vec3(1.,.52,.28):vec3(.22,.67,.99);
 float spacing=room==1.?6.45:room==2.?6.33:room==3.?5.:room==4.?6.:5.35;
 float first=room==1.?-2.:room==2.?-3.:1.;
 float laneX=room==1.?1.95:room==2.?7.:4.25;
 if(room>.5){
   float row=mod(p.z-first+spacing*.5,spacing)-spacing*.5;
   vec3 local=vec3(laneX*sign(p.x)-p.x,4.55-p.y,-row);
   float blink=room==1. && p.z< -6. && p.z> -14.? .89+.11*smoothstep(-.6,.6,sin(t*3.)+sin(t*4.7)):1.;
   light=vec3(.115,.16,.23)+ambient*lamp(local,n,.126)*3.67*blink;
   bool upper=room<=2. && p.z< -46.;
   bool suite=room<=2. && (upper?abs(p.x)>2.4:abs(p.x)>10.);
   if(room==2. && !suite)light+=vec3(.26,.39,.59)*sat(n.y+.6);
   if(upper || suite){
      float f=upper?4.:0.;
      float x=upper?8.2:15.;
      float z=upper?(p.z> -58.?-53.:-63.):room==1.?-13.:p.x<0.?-10.:-20.;
      vec3 ceiling=vec3(sign(p.x)*x,3.12+f,z)-p;
      if(!suite)ceiling=vec3(-p.x,7.57-p.y,mod(-p.z+2.2,4.4)-2.2);
      light=vec3(.11,.14,.19)+ambient*lamp(ceiling,n,.22)*2.28;
      if(room==2. && suite){
         vec3 sky=vec3(sign(p.x)*(upper?13.9:19.9),f+1.92,z)-p;
         float slat=.52+.48*smoothstep(.1,.25,fract((p.y+.39*abs(sky.x))/.28));
         light+=vec3(.37,.61,.84)*lamp(sky,n,.17)*2.5*slat;
         if(an.y>.96 && p.y<f+.03)base*=.79+.24*texture(texture0,p.xz*vec2(.17,5.)).r;
      }
   }
   if(room==7.){
      vec3 lamppost=vec3(sign(p.x)*14.-p.x,4.3-p.y,mod(1.-p.z+3.5,7.)-3.5);
      light=vec3(.16,.24,.36)+vec3(1.,.56,.23)*lamp(lamppost,n,.1)*4.6;
      vec3 stringLamp=vec3(mod(p.x+3.,6.)-3.,4.2-p.y,-11.66-p.z);
      light+=vec3(1.,.29,.12)*lamp(stringLamp,n,.14)*2.42;
      light+=vec3(.21,.69,.8)*lamp(vec3(0.,2.,-15.)-p,n,.09)*2.;
   }
   if(room==8.){
      vec3 lampPos=vec3(-1.42,2.7,-3.1)-p;
      vec3 dusk=vec3(-.2,1.9,-5.9)-p;
      float shade=.31+.69*smoothstep(.0,.2,fract((p.y-.39*p.z+.19*p.x)/.24));
      light=vec3(.22,.18,.19)+vec3(1.,.58,.25)*lamp(lampPos,n,.22)*2.88;
      light+=vec3(.45,.62,.92)*lamp(dusk,n,.11)*shade*2.8;
      light+=vec3(1.,.41,.09)*lamp(vec3(2.,1.43,-4.7)-p,n,1.)*1.7;
   }
   if(room==3.)light+=vec3(1.,.54,.27)*lamp(vec3(-10.,1.7,mod(t,21.)*9.-72.)-p,n,.18)*3.;
   if(room==6.)light+=vec3(.06,.38,.56)*sat(1.-p.y*.44);
   light+=vec3(.68,.82,.94)*lamp(eye-p,n,.14)*(suite || room==8.?.54:1.32);
   light+=vec3(.11,.8,1.)*(streetFx.y*2.+streetFx.z)/(1.+.31*d*d);
 }
 vec3 col=base*light;
 if(wet){
   float warp=(texture(texture0,p.xz*vec2(.75,4.)).g-.5);
   float dx=p.x+.53*warp;
   float rough=.35+grit*.62+warp*.38+.23*grain;
   col*=.58;
   if(room>.5){
     vec2 offset=vec2(dx,p.z)-eye.xz;
     vec2 reflected=eye.xz+offset*(1.+4.6/eye.y);
     float z=mod(reflected.y-first+spacing*.5,spacing)-spacing*.5;
     col+=ambient*rough*.69/(1.+sq((abs(reflected.x)-laneX)*.81)+sq(z*1.2));
   }else if(booth<-.5){
     // Rippled, elongated reflections of the lamps and the overhead signs.
     float puddle=smoothstep(.31,.68,texture(texture0,p.xz*.087).r+.15*warp);
     float ripple=texture(texture0,p.xz*vec2(.27,2.7)+vec2(t*.017,0.)).r-.5;
     vec2 surface=p.xz+vec2(warp*.34+ripple*.38,ripple*1.7);
     vec3 reflected=vec3(.016,.048,.086)*sat(d*.24);
     for(int side=-1;side<=1;side+=2){
       float s=float(side);
       vec2 lampPos=vec2(s*7.75,10.*floor((eye.z+(p.z-eye.z)*3.8)*.1+.5));
       lampPos.y=clamp(lampPos.y,-40.,0.);
       vec2 offset=surface-mix(eye.xz,lampPos,eye.y/(eye.y+4.5));
       vec2 axis=normalize(lampPos-eye.xz+vec2(.001));
       float across=dot(offset,vec2(-axis.y,axis.x));
       vec3 tint=side<0?vec3(.27,.54,.61):vec3(.8,.42,.16);
       reflected+=tint*(1.25/(1.+sq(across*5.)+sq(dot(offset,axis)*.6))
                   +.42/(1.+sq(across*1.4)+sq(dot(offset,axis)*.24)));
     }
     vec2 signPos=surface-mix(eye.xz,vec2(0.,-16.55),eye.y/(eye.y+5.2));
     reflected+=gold*.66/(1.+sq(signPos.x*1.1)+sq(signPos.y*2.4));
     col=col*.67+reflected*(.6+puddle)*sat(.73+2.*ripple+warp);
   }else for(int i=0;i<5;i++){
     float z=-8.*float(i);
     float scale=eye.y/(5.49+eye.y);
     vec2 center=mix(eye.xz,vec2(0.,z),scale);
     vec2 a=vec2(dx,p.z)-center;
     col+=blue*rough*.54/(1.+sq(a.x*3.8)+sq(a.y*1.45));
     float k=eye.y/(2.65+eye.y);
     vec2 c=mix(eye.xz,vec2(sign(p.x)*3.67,z-3.5),k);
     col+=gold*rough*.76/(1.+sq((dx-c.x)*5.4)+sq((p.z-c.y)*1.1));
   }
   col+=blue*.07*rough;
 }
 if(booth<-.5 && p.y<.13 && n.y>.85){
   for(int j=0;j<12;j++){
     if(float(j)>=streetFx.x)break;
     vec4 enemy=threats[j];
     vec2 a=p.xz-enemy.xy;
     vec3 tint=enemy.w<.5?vec3(1.,.05,.012):enemy.w<1.5?vec3(1.,.01,.25):
               enemy.w<2.5?vec3(1.,.34,.035):vec3(.57,.12,1.);
     vec2 axis=normalize(enemy.xy-eye.xz+vec2(.001));
     vec2 dr=p.xz-mix(eye.xz,enemy.xy,eye.y/(eye.y+enemy.z));
     float width=dot(dr,vec2(-axis.y,axis.x))+(stain-.5)*.71;
     col+=.45*tint*(.16/(1.+1.32*dot(a,a))+(.22+.84*grit)/(1.+sq(width*6.)+sq(dot(dr,axis)*.92)));
     col*=1.-.92*exp(-dot(a,a)*(enemy.w==2.?1.85:4.));
   }
 }
 if(state.w>2. && abs(p.x-subject.x)<.53 && abs(p.z-subject.z)<.35 && p.y>.78){
   float heat=sat((state.w-2.33)*13.+(p.y-1.)*.27+.21*dot(n,v)+.17*(grit-.5));
   col=mix(vec3(.09,.09,.57),vec3(.97,.09,.19),smoothstep(.09,.7,heat));
   col=mix(col,vec3(1.,.95,.37),smoothstep(.65,1.,heat));
   col*=.83+.17*step(.5,fract(gl_FragCoord.y*.34));
 }
 if(lit)col=base*(1.12+.08*sin(t*32.));
 if(label)col=base*(.53+light*.62);
 if(booth>.1 && p.y>.923 && p.y<.947 && n.y>.95){
   vec2 a=(p.xz-vec2(.236,.596))*vec2(6.8,6.);
   vec2 b=(p.xz-vec2(.514,.596))*vec2(6.8,6.);
   col*=1.-.86*exp(-dot(a,a))-.86*exp(-dot(b,b));
   col*=.39+.61*smoothstep(.02,.38,p.z);
   vec2 mic=(p.xz-vec2(-.45,.49))*vec2(8.,6.);
   vec2 holder=(p.xz-vec2(-.68,.73))*vec2(6.,4.);
   vec2 logbook=(p.xz-vec2(.74,.77))*vec2(6.4,5.);
   col*=1.-.84*exp(-dot(mic,mic))-.8*exp(-dot(holder,holder))-.8*exp(-dot(logbook,logbook));
   float coffee=length((p.xz-vec2(.815,.49))*vec2(1.,.94));
   col*=1.-.43*exp(-sq((coffee-.081)*175.))*(.5+.6*stain);
   col*=.89+.07*sin(580.*p.z+stain*14.)+.14*grit;
 }
 if(booth>.1 && p.z>.1 && !lit && !label){
   vec3 h=normalize(v+normalize(vec3(-.42,2.26,.65)-p));
   col+=vec3(.28,.28,.21)*pow(sat(dot(n,h)),39.)*power*(.45+.55*grit);
   col+=vec3(.075,.082,.095)*pow(1.-sat(dot(n,v)),4.)*power;
 }
 if(tag==249.)col=base*1.18;
 if(p.y<.15)col*=1.-.87*exp(-sq((p.x-subject.x)*2.8)-sq((p.z-subject.z)*1.8));
 float fog=1.-exp(-.044*max(0.,d-2.)-.0015*sq(max(0.,d-4.)));
 vec3 mist=mix(vec3(.10,.19,.21),vec3(.29,.48,.51),sat(1.25-p.y*.23));
 mist*=.86+.14*sin(.44*p.z+.23*t+1.8*p.x);
 if(booth<-.5){
   fog=1.-exp(-.029*max(0.,d-2.)-.00056*sq(max(0.,d-6.)));
   mist=mix(vec3(.031,.07,.123),vec3(.135,.28,.36),sat(1.-p.y*.084));
   float haze=sin(.43*p.z+.41*t+.44*p.x)+.55*sin(.91*p.z-.23*t-.62*p.x);
   mist*=.92+.10*haze;
   mist+=streetFx.w==1.?vec3(.16,.026,0.):streetFx.w==2.?vec3(.015,.08,.03):vec3(.053,0.,.087);
   fog+=.25*(1.-fog)*sat((d-3.)*.084)*exp(-sq((p.y-.43)*1.48))*(.8+.3*haze);
   // Approximate shafts of rain-lit air with the closest point along the view ray.
   if(d>1. && room<.5){
     float side=sign(p.x);
     vec3 lampPos=vec3(side*7.75,3.,floor(p.z*.1+.5)*10.);
     vec3 q=eye-v*clamp(dot(eye-lampPos,v),0.,d)-lampPos;
     float cone=sat(.69-q.y*.24);
     col+=(side<0.?vec3(.034,.54,.94):vec3(1.,.32,.043))*
          (.38*cone*exp(-dot(q.xz,q.xz)/(cone*cone*2.+.05)))*sat(1.55+q.y*.53);
   }
   if(lit || tag==249.)fog*=.52;
 }
 if(room>.5){
    mist=ambient*.16+vec3(.025,.037,.064);
    if(room==6.)fog+=.44*(1.-fog)*exp(-1.4*max(0.,p.y))*sat(d*.24);
    if(room==2.)mist=vec3(.085,.123,.175);
    vec3 scatter=vec3(0.);
    // Sample illuminated fog along the sightline under the ceiling strips.
    float stride=min(26.,d)/10.;
    for(int k=0;k<10;k++){
        vec3 samplePos=eye-v*(float(k)+grain)*stride;
        vec2 off=vec2(abs(samplePos.x)-laneX,mod(samplePos.z-first+spacing*.5,spacing)-spacing*.5);
        scatter+=ambient*stride*.033*exp(-dot(off,off)*.64)*sat(1.32-samplePos.y*.22);
    }
    col+=scatter;
 }else if(booth<-.5){
    fog=sat(fog*(.83+.38*climate.x));
    mist+=vec3(.24,.007,.04)*climate.w;
    float bolt=smoothstep(0.,.43,climate.y);
    col+=vec3(.44,.58,.73)*bolt*sat(.74+n.y*.36);
    mist+=vec3(.37,.46,.6)*bolt;
 }
 col=mix(col,mist,fog);
 if(booth>.1 && p.z<-.05){
   // Intersect the sightline with the window so condensation stays on the
   // reinforced glass as the player leans and zooms.
   vec2 glass=mix(eye.xy,p.xy,eye.z/(eye.z-p.z));
   float seal=min(min(abs(abs(glass.x)-.586),1.23-abs(glass.x)),
                  min(glass.y-1.045,1.938-glass.y));
   if(seal>0.){
     vec2 grime=texture(texture0,glass*vec2(1.8,.26)).rg;
     float frost=(.16+.26*grime.r)*exp(-seal*12.);
     float streak=.028*grime.y+.13*max(0.,grime.r-.64);
     vec3 reflection=mix(vec3(.37,.65,.69),vec3(.96,.52,.21),smoothstep(.65,1.2,glass.x));
     col=mix(col,reflection,(frost+streak)*(.24+.76*power));
     // Thin water trails near the frame stay anchored to the glass when looking around.
     vec2 drip=glass*vec2(54.,5.);
     float seed=hash(vec2(floor(drip.x),3.));
     float path=fract(drip.x)-.5+.08*sin(drip.y*6.+seed*55.);
     float drop=fract(drip.y+t*(.18+.22*seed)+seed*14.);
     float thickness=exp(-sq(path*13.))*exp(-drop*7.);
     col+=reflection*thickness*.4*smoothstep(.18,.65,abs(glass.x))*step(.31,seed);
     col+=reflection*power*.12*exp(-sq((glass.y-.10*glass.x-1.85)*57.))*smoothstep(.28,.85,abs(glass.x));
   }
 }
 if(tag==250.){ // radial glow on a camera-facing plane
    float r=length(uv*2.-1.);
    finalColor=vec4(base, max(0.,exp(-5.*r)-.007)*(1.-fog)*.9);
 }else finalColor=vec4(col,1.);
})";
constexpr auto finalFS=R"(
#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 clockFx;
float hash(vec2 a){return fract(52.982*fract(dot(a,vec2(.06711056,.00583715))));}
void main(){
 vec2 q=fragTexCoord;
 float t=clockFx.x;
 vec2 pix=1./vec2(textureSize(texture0,0));
 float line=hash(vec2(floor(t*24.),floor(q.y*58.)));
 q.x+=clockFx.y*step(.88,line)*line*.024;
 vec3 c=texture(texture0,q).rgb;
 vec3 b=vec3(0.);
 for(int j=0;j<8;j++){
  float a=float(j)*.785398;
  vec2 o=vec2(cos(a),sin(a))*pix;
  b+=max(texture(texture0,q+o*4.).rgb-.64,0.)*.044;
  b+=max(texture(texture0,q+o*12.).rgb-.62,0.)*.022;
 }
 c+=b*.77;
 float lum=dot(c,vec3(.22,.67,.11));
 c=mix(vec3(lum),c,.86);
 c+=vec3(-.012,.003,.003)*(1.-smoothstep(.07,.32,lum));
 c=c*(1.12-.12*c);
 vec2 z=q-.5;
 c*=1.03-.91*dot(z,z);
 c=pow(max(c,vec3(0.)),vec3(.94,.95,.98));
 c+=vec3(.005,.008,.011)+(.034+clockFx.y*.15)*(hash(gl_FragCoord.xy+t*36.)-.5);
 finalColor=vec4(c,1.);
})";
}
