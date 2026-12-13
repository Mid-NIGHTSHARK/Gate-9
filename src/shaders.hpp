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
   vec3 neon=vec3(.09,.75,1.);
   float row=mod(p.z+5.,10.)-5.;
   vec3 streetLamp=vec3(7.75*sign(p.x)-p.x,4.5-p.y,-row);
   vec3 shine=p.x<0.?neon:vec3(1.,.41,.13);
   light=vec3(.18,.26,.39)*(.94+.36*n.y)+shine*lamp(streetLamp,n,.17)*3.7;
   light+=vec3(.68,.9,1.)*lamp(eye-p,n,.124)*1.3;
   light+=vec3(.28,.51,.58)*max(0.,-n.z)*.42;
   light+=gold*lamp(vec3(.0,2.8,3.62)-p,n,.46)*1.65;
   if(d<1.1)light+=vec3(.44,.59,.68)*(.56+.4*n.y);
 }else if(booth>.1){
   float inside=smoothstep(-.45,.18,p.z);
   vec3 ceiling=vec3(-.41,2.24,.58)-p;
   vec3 task=vec3(.86,1.64,.45)-p;
   vec3 red=vec3(1.,.075,.02);
   vec3 local=blue*(.19+.12*n.y+2.6*lamp(ceiling,n,1.8));
   local+=gold*lamp(task,n,3.1)*1.95;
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
 vec3 col=base*light;
 if(wet){
   float warp=(texture(texture0,p.xz*vec2(.75,4.)).g-.5);
   float dx=p.x+.53*warp;
   float rough=.35+grit*.62+warp*.38+.23*grain;
   col*=.58;
   if(booth<-.5){
     for(int j=-1;j<=1;j++){
       float z=10.*floor(p.z*.1+.5)+10.*float(j);
       for(int dir=-1;dir<=1;dir+=2){
         vec2 source=vec2(7.75*float(dir),z);
         vec2 reflected=mix(eye.xz,source,eye.y/(eye.y+4.5));
         vec2 delta=vec2(dx,p.z)-reflected;
         vec2 axis=normalize(source-eye.xz+vec2(.001));
         float across=dot(delta,vec2(-axis.y,axis.x));
         col+=rough*(dir<0?vec3(.06,.63,.92):vec3(1.,.32,.08))*.7/
              (1.+sq(across*3.3)+sq(dot(delta,axis)*.69));
       }
     }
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
 }
 if(tag==249.)col=base*1.18;
 if(p.y<.15)col*=1.-.87*exp(-sq((p.x-subject.x)*2.8)-sq((p.z-subject.z)*1.8));
 float fog=1.-exp(-.044*max(0.,d-2.)-.0015*sq(max(0.,d-4.)));
 vec3 mist=mix(vec3(.10,.19,.21),vec3(.29,.48,.51),sat(1.25-p.y*.23));
 mist*=.86+.14*sin(.44*p.z+.23*t+1.8*p.x);
 if(booth<-.5){
   fog=1.-exp(-.018*max(0.,d-2.)-.00056*sq(max(0.,d-6.)));
   mist=mix(vec3(.031,.07,.123),vec3(.135,.28,.36),sat(1.-p.y*.084));
   mist*=.94+.06*sin(.31*p.z+.39*t+.44*p.x);
   if(lit || tag==249.)fog*=.52;
 }
 col=mix(col,mist,fog);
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
 c+=b;
 vec2 z=q-.5;
 c*=1.03-.91*dot(z,z);
 c=pow(max(c,vec3(0.)),vec3(.94,.95,.98));
 c+=vec3(.005,.008,.011)+(.034+clockFx.y*.15)*(hash(gl_FragCoord.xy+t*36.)-.5);
 finalColor=vec4(c,1.);
})";
}
