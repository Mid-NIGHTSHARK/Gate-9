#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <string>
// Rounded enamel sign, built independently of the window system.
int main(){
    SetTraceLogLevel(LOG_WARNING);
    Image base=GenImageColor(1024,1024,BLANK);
    for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){
        int a=std::max(0,abs(x-512)-253),b=std::max(0,abs(y-512)-253);
        float corner=hypotf(a,b);
        if(corner>191)continue;
        Color c=corner>177?Color{122,132,114,255}:Color{19,36,38,255};
        if(y>710 && y<797 && x>212 && x<812 && (x+y*2/3)%100<54)c={254,171,45,255};
        auto rounded=[&](int r,int w,int h,int cy){
            return hypotf(std::max(0,abs(x-512)-w),std::max(0,abs(y-cy)-h))<=r;
        };
        if((rounded(118,32,39,348) && !rounded(44,12,31,348)) ||
            (rounded(141,9,3,528) && x>=512 && x<662 && y>=492 && !rounded(54,4,2,528)) ||
            (x>=568 && x<662 && y>=352 && y<520) ||
            (x<=512 && x>=368 && y>584 && y<670)) c={255,186,67,255};
        ImageDrawPixel(&base,x,y,c);
    }
    for(int n:{16,32,128,256,512})for(int k=1;k<=2;k++){
        Image out=ImageCopy(base);ImageResize(&out,n*k,n*k);
        std::string size=std::to_string(n);
        std::string path="build/Gate9.iconset/icon_"+size+"x"+size+(k==2?"@2x":"")+".png";
        if(!ExportImage(out,path.c_str()))return 1;
        UnloadImage(out);
    }
    UnloadImage(base);
}
