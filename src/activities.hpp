#pragma once
#include "core.hpp"
namespace vf {
// Pure server state machine. Both participants must choose the same activity.
// Index 0 is room owner, 1 is guest. Network role numbers count from 1.
struct Activities {
    Score score{};
    u64 at{},play{},countdown{},breakTime{},cool{},nextSource{};
    u32 held[2]{},focus[2]{},serial{};
    bool tagged{};
    void reset(){
        auto number=serial;*this=Activities{};serial=number;
    }
    void finish(int who){
        score.stage=Finished;score.winner=u8(who+1);breakTime=8000;
    }
    void step(const State& a,const State& b,u64 t,bool fresh,bool relocated=false){
        auto& v=score;
        u32 dt=at&&t>=at?u32(std::min<u64>(125,t-at)):0;
        at=t;
        v.votes[0]=a.flags&ModeMask;v.votes[1]=b.flags&ModeMask;
        float distance=(a.active().p-b.active().p).norm();
        if(!fresh||!(a.flags&b.flags&ShareTraffic)||distance>240){
            v.source=0;nextSource=0;
        }else{
            u8 desired=a.wanted==b.wanted?(v.source?v.source:u8(1)):(a.wanted>b.wanted?1:2);
            if(!v.source||(desired!=v.source&&t>=nextSource)){v.source=desired;nextSource=t+2500;}
        }
        const u8 mode=v.votes[0]==v.votes[1]?v.votes[0]:0;
        if(mode!=v.mode||!mode){
            const auto source=v.source;
            const u8 left=v.votes[0],right=v.votes[1];
            v={};v.mode=mode;v.votes[0]=left;v.votes[1]=right;v.source=source;
            tagged=false;play=countdown=breakTime=cool=0;held[0]=held[1]=focus[0]=focus[1]=0;
            if(!mode)return;
        }
        if(v.stage==Finished){
            breakTime=breakTime>dt?breakTime-dt:0;
            v.seconds=u16((breakTime+999)/1000);
            if(breakTime)return;
            tagged=false;v.stage=Idle;v.winner=0;play=countdown=cool=0;
            held[0]=held[1]=focus[0]=focus[1]=0;
            v.points[0]=v.points[1]=v.meter[0]=v.meter[1]=0;
        }
        const bool eligible=mode==Pursuit?(a.car&&b.car):mode==Duel?(!a.car&&!b.car):true;
        bool near=distance<=(play?450.f:120.f);
        v.ready=fresh&&eligible&&near;
        if(!v.ready||relocated){
            if(play&&relocated)cool=3000;
            v.stage=Paused;countdown=0;focus[0]=focus[1]=0;v.meter[0]=v.meter[1]=0;return;
        }
        if(v.stage==Idle||v.stage==Paused){v.stage=Prepare;countdown=3000;}
        if(v.stage==Prepare){
            countdown=countdown>dt?countdown-dt:0;
            v.seconds=u16((countdown+999)/1000);
            if(countdown)return;
            if(!play){v.round=++serial;v.holder=mode==Duel?0:u8(1+((serial-1)&1));}
            v.stage=Live;cool=2000;
        }
        play+=dt;cool=cool>dt?cool-dt:0;v.shield=u16(cool);
        if(mode==Duel){
            for(int i=0;i<2;i++){
                const State& s=i==0?a:b;
                bool valid=distance<=55.f&&distance>=1.5f&&(s.flags&OnTarget)&&!cool;
                focus[i]=valid?focus[i]+dt:0;
                v.meter[i]=u16(std::min(1000u,focus[i]*1000/700));
            }
            // Simultaneous locks cancel. No first-packet or owner tie break.
            if(focus[0]>=700||focus[1]>=700){
                int win=focus[0]>=700?0:1;
                if(!(focus[0]>=700&&focus[1]>=700)&&++v.points[win]>=5)finish(win);
                focus[0]=focus[1]=0;cool=1800;
            }
        }else if(mode==Crown){
            int carrier=v.holder-1;
            held[carrier]+=dt;v.points[carrier]=u16(held[carrier]/1000);
            if(held[carrier]>=45000)finish(carrier);
            if(distance>10)tagged=false;
            if(!cool&&!tagged&&distance<=(a.car||b.car?6.f:3.f)){
                v.holder=u8(3-v.holder);tagged=true;cool=3000;
            }
        }else{
            int runner=v.holder-1;
            int hunter=1-runner;
            focus[hunter]=distance<=10.f&&!cool?focus[hunter]+dt:0;
            v.meter[hunter]=u16(std::min(1000u,focus[hunter]/2));
            if(focus[hunter]>=2000)finish(hunter);
            else if(play>=90000)finish(runner);
            if(v.winner)v.points[v.winner-1]=1;
        }
        v.shield=u16(cool);
        if(v.stage==Finished)v.seconds=8;
        else v.seconds=mode==Pursuit?u16((90000-play+999)/1000):0;
    }
};
} // vf
