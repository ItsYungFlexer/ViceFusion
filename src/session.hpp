#pragma once
#include "core.hpp"
#include "activities.hpp"
#include <functional>
namespace vf {
inline bool sameKey(const Key& a,const Key& b){
    volatile unsigned int diff=0;for(size_t i=0;i<a.size();++i)diff=diff|unsigned(a[i]^b[i]);return diff==0;
}
using Emit=std::function<void(size_t,const Message&,bool)>;
struct Member {
    Authority auth{};std::string name;u64 lastTx{},lastRx{};u32 relaySeq{};Rate rate{};
    u64 streetAt{};u32 streetSeq{},pendingCar{};bool transition{};
    u32 id()const{return auth.owner;}
    Message describe(Kind k)const{Message m(k,id());m.name=name;m.host=u8(auth.host);return m;}
};
struct Room {
    Key master,guest;u32 next=1;std::array<Member,6> members{};
    explicit Room(Key a,Key b):master(a),guest(b){}
    Activities games{};u64 sentBoard{};bool moved{};
    void update(u64 t,const Emit& emit){
        if(t<sentBoard+100)return;
        Member* pair[2]{};
        for(auto& a:members)if(a.id())pair[a.auth.host?0:1]=&a;
        if(!pair[0]||!pair[1])return;
        auto fresh=[t](const Member& a){return a.auth.last.id&&t>=a.auth.arrived&&t-a.auth.arrived<=350;};
        games.step(pair[0]->auth.last,pair[1]->auth.last,t,fresh(*pair[0])&&fresh(*pair[1]),moved);
        sentBoard=t;moved=false;
        for(size_t j=0;j<members.size();j++)if(members[j].id()){
            Message m(Board,members[j].id());m.board=games.score;emit(j,m,true);
        }
    }
    size_t count()const{size_t n=0;for(auto& m:members)n+=m.id()!=0;return n;}
    void drop(size_t i,const Emit& emit){
        if(i>=members.size()||!members[i].id())return;
        Message left(Left,members[i].id());members[i]={};games.reset();sentBoard=0;moved=false;
        for(size_t j=0;j<members.size();j++)if(members[j].id())emit(j,left,true);
    }
    // Caller disconnects the connection on false. Sequencing races on datagrams are benign losses.
    bool receive(size_t i,const Message& m,bool stream,u64 t,const Emit& emit){
        if(i>=members.size()||stream==(m.kind==Movement))return false;
        auto& a=members[i];if(!a.rate.take(t)||!t)return false;
        if(!a.id()){
            if(m.kind!=Hello||count()>=2||!next||!nameOK(m.name))return false;
            bool owner=sameKey(m.token,master);if(!owner&&!sameKey(m.token,guest))return false;
            std::string display=m.name;
            for(auto& b:members)if(b.id()){
                if(b.auth.host==owner)return false;
                if(b.name==display)display=display.substr(0,14)+(display.ends_with("_2")?"_1":"_2");
            }
            a.auth.owner=next++;a.auth.host=owner;a.name=display;a.lastRx=t;
            emit(i,a.describe(Welcome),true);
            for(size_t j=0;j<members.size();j++){
                auto& b=members[j];if(j==i||!b.id())continue;
                emit(j,a.describe(Joined),true);emit(i,b.describe(Joined),true);b.relaySeq=0;
                if(b.auth.last.id&&t>=b.auth.arrived&&t-b.auth.arrived<=350){Message snap(Topology);snap.s=b.auth.last;snap.s.stamp=b.auth.arrived;snap.s.seq=++b.relaySeq;emit(i,snap,true);}
            }return true;
        }
        if(m.s.id!=a.id())return false;
        if(m.kind==Ping){Message pong(Pong,a.id());pong.echo=m.echo;pong.s.stamp=t;emit(i,pong,true);a.lastRx=t;return true;}
        if(m.kind==Street){
            if(!m.street.valid())return false;
            if(!a.auth.last.id||games.score.source!=(a.auth.host?1:2)||!(a.auth.last.flags&ShareTraffic)||
               t<a.streetAt+85||t>a.auth.arrived+350||m.street.seq<=a.streetSeq)return true;
            for(const auto& c:m.street.cars)if(c.serial&&(c.p-a.auth.last.active().p).norm()>155)return true;
            a.streetSeq=m.street.seq;a.streetAt=t;
            for(size_t j=0;j<members.size();j++){
                auto& b=members[j];
                if(j!=i&&b.id()&&(b.auth.last.flags&ShareTraffic)&&t<=b.auth.arrived+350&&
                    (b.auth.last.active().p-a.auth.last.active().p).norm()<=240)emit(j,m,true);
            }
            return true;
        }
        if(m.kind!=Topology&&m.kind!=Movement)return false;
        if(!a.auth.host&&(m.s.minutes||m.s.weather))return false;
        const bool retry=a.transition&&a.pendingCar==m.s.car&&m.s.car!=a.auth.last.car;
        auto previous=a.auth.last;
        if(!a.auth.accept(m.s,t,stream||retry)){
            if(stream&&previous.id&&m.s.car!=previous.car&&m.s.seq>previous.seq&&m.s.stamp>previous.stamp&&
               (!m.s.car||m.s.car>a.auth.highestCar)){
                a.transition=true;a.pendingCar=m.s.car;return true;
            }
            return !stream;
        }
        a.transition=false;
        bool warp=previous.id&&(a.auth.jump==t||(m.s.flags&Relocate));
        moved|=warp;
        a.lastRx=t;
        for(size_t j=0;j<members.size();j++){
            auto& b=members[j];if(i==j||!b.id())continue;
            bool far=b.auth.last.id&&(b.auth.last.active().p-m.s.active().p).norm()>220;
            bool baseline=stream||retry||!a.relaySeq;
            if(!baseline&&!warp&&far&&t-a.lastTx<95)continue;
            Message out=m;if(warp)out.s.flags|=Relocate;
            if(baseline)out.kind=Topology;
            out.s.stamp=t;out.s.seq=++a.relaySeq;emit(j,out,baseline);a.lastTx=t;
        }
        return true;
    }
};
struct Stats {
    float rtt{},loss{},jitter{},inBps{},outBps{},hz{},buffer{},correction{},fps{};
    u32 remotes{},cars{};char peer[17]{};
};
struct Replica {
    std::string name;u32 id{},remote{};bool host{},remoteHost{};u32 seq{},car{};u64 ping{},lastSend{},lastRx{},lastLifecycle{};
    Track track{};Clock clock{};u32 since{};u64 measured{};float hz{},inRate{},outRate{};u64 rx{},tx{};
    Message hello(const Key& k)const{Message m;m.name=name;m.token=k;return m;}
    Score board{};StreetView street{};u64 boardAt{},streetAt{},nextSend{};State previous{};
    void clearRemote(){track={};remote=0;remoteHost=false;peer.clear();hz=0;since=0;board={};street={};boardAt=streetAt=0;}
    std::string peer;
    bool receive(const Message& m,bool stream,u64 t){
        if(stream==(m.kind==Movement))return false;
        if(!id){
            if(m.kind==Movement)return true;
            if(m.kind!=Welcome||!nameOK(m.name))return false;
            name=m.name;
            host=m.host!=0;id=m.s.id;lastRx=t;measured=t;return true;
        }
        if(m.kind==Pong){
            if(m.s.id!=id||m.echo>ping||m.echo>t)return false;
            if(m.echo==ping)clock.observe(m.echo,m.s.stamp,t);
            lastRx=t;return true;
        }
        if(m.kind==Joined){
            if(remote||m.s.id==id||host==bool(m.host)||!nameOK(m.name))return false;
            remote=m.s.id;remoteHost=m.host!=0;peer=m.name;return true;
        }
        if(m.kind==Left){if(m.s.id!=remote)return false;clearRemote();return true;}
        if(m.kind==Board){
            if(m.s.id!=id||!remote||!m.board.valid())return false;
            if(board.source!=m.board.source){street={};streetAt=0;}
            board=m.board;boardAt=t;return true;
        }
        if(m.kind==Street){
            if(m.s.id!=remote||!m.street.valid())return false;
            if(board.source==(host?2:1)&&m.street.seq>street.seq){street=m.street;streetAt=t;}
            return true;
        }
        if(m.kind!=Movement&&m.kind!=Topology)return false;
        if(m.s.id!=remote)return !stream;
        if(!remoteHost&&(m.s.minutes||m.s.weather))return false;
        if(!stream&&(!track.n||m.s.car!=track.history[track.n-1].car||m.s.model!=track.history[track.n-1].model))return true;
        if(!stream&&m.s.seq<=track.history[track.n-1].seq)return true;
        if(track.push(m.s,t,clock.ready?double(t)+clock.offset:-1)){++since;return true;}
        return !stream;
    }
    std::optional<Message> publish(State s,u64 t){
        if(!id||t<=lastSend||t*30<nextSend||t-lastSend<18)return {};
        const bool topology=seq==0||car!=s.car;
        if(topology&&seq&&t-lastLifecycle<450)return {};
        if(s.parked&&previous.id&&previous.vehicleId()!=s.parked){
            s.parked=0;s.parkedModel=0;s.parts={};s.vehicle={};
        }
        s.id=id;s.seq=seq+1;s.stamp=t;if(!host){s.minutes=0;s.weather=0;}
        if(!s.valid())return {};
        if(previous.id&&(s.active().p-previous.active().p).norm()>12.f+float(t-lastSend)*(s.car||previous.car?.15f:.018f))
            s.flags|=Relocate;
        previous=s;
        nextSend=(nextSend&&t*30<nextSend+1000?nextSend:t*30)+1000;
        if(topology)lastLifecycle=t;
        seq=s.seq;lastSend=t;car=s.car;Message m(topology?Topology:Movement);m.s=s;return m;
    }
    State draw(u64 t){
        if(!track.n||t<track.arrival||t-track.arrival>1500)return {};
        double offset=clock.ready?clock.offset:double(track.history[track.n-1].stamp)-double(track.arrival);
        return track.render(double(t)+offset);
    }
    Stats stats(u64 t,u64 in,u64 out){
        if(!measured)measured=t;
        if(t>=measured+1000){
            float f=1000.f/float(t-measured);hz=since*f;since=0;inRate=float(in-rx)*f;outRate=float(out-tx)*f;rx=in;tx=out;measured=t;
        }
        Stats s{};s.rtt=float(clock.rtt);s.loss=float(100.*double(track.lost)/double(std::max<u64>(1,track.received+track.lost)));
        s.jitter=float(track.jitter);s.hz=hz;s.inBps=inRate;s.outBps=outRate;s.buffer=float(track.delay);
        s.correction=track.correction;s.remotes=remote?1:0;s.cars=track.n&&track.history[track.n-1].car?1:0;
        std::memcpy(s.peer,peer.data(),std::min<size_t>(16,peer.size()));return s;
    }
};
} // vf
