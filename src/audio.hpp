#pragma once
#include "game.hpp"
#include <raylib.h>
#include <cmath>
#include <algorithm>
#include <random>

namespace gate {
struct Audio {
    bool enabled=false,muted=false;
    Sound sounds[CueCount+1]{};
    // Mono PCM. Low-passed noise drives both the ventilation and transient tails.
    void load(){
        InitAudioDevice();enabled=IsAudioDeviceReady();
        if(!enabled)return;
        constexpr unsigned sr=24000;
        constexpr float lengths[]={.105f,.36f,1.25f,1.38f,.48f,.81f,1.89f,.83f,1.24f,.42f,2.41f,1.81f,1.6f,.14f,.19f,.41f,.9f,1.72f,.45f,.38f,.82f,.74f,.18f,1.83f,.57f,3.1f,.55f,.77f,12.f};
        static_assert(sizeof(lengths)/sizeof(*lengths)==CueCount+1);
        std::mt19937 random(9);
        for(int k=0;k<=CueCount;k++){
            unsigned count=unsigned(sr*lengths[k]);
            std::vector<short> samples(count);
            float lo=0,air=0;
            for(unsigned i=0;i<count;i++){
                float t=float(i)/sr, noise=(int(random()%20001)-10000)*.0001f;
                lo+=.052f*(noise-lo); air+=.008f*(lo-air);
                auto sine=[](float x){return sinf(x*2*PI);};
                auto tone=[&](float hz){return sine(t*hz);};
                auto fade=[&](float rate){return expf(-t*rate);};
                float x=0;
                switch(k){
                    case Tap:x=fade(45)*(.4f*noise+.31f*tone(315));break;
                    case Chime:x=.17f*fade(10)*(tone(996)+.54f*tone(1494));break;
                    case Speech:{
                        float f=t*6.1f,env=powf(fabsf(sine(f*.5f)),.52f);
                        float voice=116*t+1.8f*sinf(21*t)+.37f*sinf(43*t);
                        x=.12f*env*(sine(voice*3)+sine(voice*5)+.6f*sine(voice*7))+.066f*noise;
                        break;
                    }
                    case Sweep:x=.094f*sine(390*t+242*t*t)*(.5f+.5f*tone(9))+.073f*lo;break;
                    case Stamp:x=(.52f*noise+.58f*tone(96)+.38f*tone(226))*fade(25)+.19f*lo*fade(7);break;
                    case Clank:x=(.38f*lo+.076f*tone(81)+.027f*tone(610))*(.8f+.2f*tone(18))+
                        (.5f*noise+.55f*tone(72))*expf(-fabsf(t-.39f)*30);break;
                    case Cut:x=(.24f*sine(179*t-42*t*t)+1.2f*lo+.23f*noise*fade(6))*fade(1.87f);break;
                    case Knock:x=(tone(59)*.62f+tone(113)*.2f+1.6f*lo)*fade(8)+noise*.4f*fade(43);break;
                    case Safe:x=.14f*fade(3)*(tone(440)+tone(660));break;
                    case Step:x=(.22f*tone(72)+1.02f*lo+.067f*noise)*fade(13);break;
                    case Death:x=fade(1.32f)*(.38f*tone(42)+.34f*sine(87*t-9*t*t)+1.7f*lo+.14f*noise);break;
                    case Bell:x=(.14f*tone(325)+.13f*tone(489)+.08f*tone(973))*fade(2.3f);break;
                    case Warning:x=.137f*sine(412*t+14*sinf(t*8))*(.5f+.5f*tone(2));break;
                    case Buzz:x=.094f*tone(431)*fade(12);break;
                    case Zap:x=(.25f*sine(720*t-1750*t*t)+.43f*tone(97)+.21f*noise)*fade(24);break;
                    case Shatter:x=(.43f*noise+.24f*tone(346)+.27f*sine(142*t-124*t*t))*fade(14);break;
                    case PulseWave:x=(.46f*sine(178*t-104*t*t)+.65f*lo+.23f*tone(62))*fade(3.35f);break;
                    case Dispatch:x=(.15f*tone(731)+.15f*tone(882))*(tone(2.2f)>0?1:.02f)*(.78f+.22f*tone(16));break;
                    case Pain:x=(1.8f*lo+.37f*tone(58)+.14f*noise)*fade(9);break;
                    case Rush:x=sinf(PI*t/.38f)*(.14f*noise+1.35f*lo+.14f*sine(330*t-338*t*t));break;
                    case Thunder:x=(.5f*noise+2.4f*lo)*(.66f+.34f*tone(27))*fade(6)+.55f*sine(96*t-47*t*t)*fade(4);break;
                    case Howl:x=(.5f*lo+.16f*sine(163*t+183*t*t)+.12f*sine(177*t+180*t*t))*sinf(PI*t/.74f);break;
                    case Core:x=(.24f*tone(1130)+.16f*tone(1695))*fade(21);break;
                    case Phone:x=.15f*(tone(447)+tone(487))*(tone(1.4f)>.16f?1:.014f);break;
                    case Footfall:x=(.24f*tone(49)+2.f*lo+.18f*noise)*fade(9);break;
                    case Storm:x=(4.4f*air+.55f*lo+.17f*noise*fade(6)+.14f*tone(39))*fade(1.3f);break;
                    case Crystal:x=(.32f*sine(930*t+1220*t*t)+.15f*tone(1623)+.25f*noise)*fade(11);break;
                    case FlarePop:x=(.85f*lo+.4f*sine(140*t-123*t*t)+.4f*noise*fade(14))*fade(5);break;
                    case CueCount:x=.067f*tone(49)+.023f*tone(98)+.018f*tone(99)+.41f*air+.104f*lo+.005f*noise+
                        (.026f*tone(73.5f)+.032f*tone(74))*(.5f+.5f*tone(.25f));break;
                }
                float edge=std::min(1.f,std::min(t*620,(lengths[k]-t)*85));
                samples[i]=short(29000*std::clamp(x*edge,-1.f,1.f));
            }
            Wave w{count,sr,16,1,samples.data()};
            sounds[k]=LoadSoundFromWave(w);
        }
    }
    void update(Game& g,bool paused,bool silent){
        if(enabled){
            SetMasterVolume(muted || silent?0.f:paused?.18f:.62f);
            if(!IsSoundPlaying(sounds[CueCount]))PlaySound(sounds[CueCount]);
            SetSoundVolume(sounds[CueCount],g.danger()?.12f:.86f);
            for(Cue c:g.sounds){
                if(c==Step)SetSoundVolume(sounds[c],g.deployed?.42f:g.phase==Phase::Walk?.21f+.17f*g.age:.54f);
                if(c==Speech)SetSoundPitch(sounds[c],.92f+.025f*(g.person().style%8));
                if(c==Footfall)SetSoundPan(sounds[c],g.echo>1.5f?.12f:.88f);
                if(c==Howl || c==Pain || c==Shatter || c==Knock){
                    const auto& f=g.field;
                    Ground d=f.ahead()*30;
                    if(g.deployed){
                        for(auto& e:f.enemies)if((c!=Howl || e.windup || e.hatch) && (e.pos-f.player).length()<d.length())d=e.pos-f.player;
                        if(c==Shatter && !f.bursts.empty())d=f.bursts.back().pos-f.player;
                    }
                    SetSoundPan(sounds[c],.5f-.47f*d.unit().dot(f.right()));
                    SetSoundVolume(sounds[c],g.deployed?1.f/(1+.055f*d.length()):1.f);
                }
                PlaySound(sounds[c]);
            }
        }
        g.sounds.clear();
    }
    void close(){
        if(enabled){for(auto s:sounds)UnloadSound(s); CloseAudioDevice();}
    }
};
}
