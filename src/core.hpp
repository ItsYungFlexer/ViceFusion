#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <optional>
#include <limits>

namespace vf {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
using Bytes=std::span<const u8>;
static_assert(std::endian::native==std::endian::little && sizeof(float)==4 && std::numeric_limits<float>::is_iec559);
inline u64 now(){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct Vec {
    float x{},y{},z{};
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float f)const{return {x*f,y*f,z*f};}
    float norm()const{return std::sqrt(x*x+y*y+z*z);}
    bool bounded(float n)const{return std::abs(x)<n && std::abs(y)<n && std::abs(z)<n;}
};
struct Quat {
    float x{},y{},z{},w{1};
    float dot(Quat b)const{return x*b.x+y*b.y+z*b.z+w*b.w;}
    Quat operator*(float t)const{return {x*t,y*t,z*t,w*t};}
    Quat operator+(Quat b)const{return {x+b.x,y+b.y,z+b.z,w+b.w};}
    Quat unit()const{float d=dot(*this);return d>0 ? *this*(1/std::sqrt(d)) : Quat{};}
    static Quat fromDegrees(Vec a){
        a=a*0.00872664626f;
        float cx=cosf(a.x),cy=cosf(a.y),cz=cosf(a.z),sx=sinf(a.x),sy=sinf(a.y),sz=sinf(a.z);
        return {sx*cy*cz-cx*sy*sz,cx*sy*cz+sx*cy*sz,cx*cy*sz-sx*sy*cz,cx*cy*cz+sx*sy*sz};
    }
    Vec degrees()const{
        return Vec{atan2f(2*(w*x+y*z),1-2*(x*x+y*y)),asinf(std::clamp(2*(w*y-z*x),-1.f,1.f)),
                   atan2f(2*(w*z+x*y),1-2*(y*y+z*z))}*57.29577951f;
    }
};
inline Quat slerp(Quat a,Quat b,float t){
    float d=a.dot(b); if(d<0){b=b*(-1);d=-d;}
    if(d>.9995f)return (a*(1-t)+b*t).unit();
    float angle=acosf(d);
    return (a*sinf((1-t)*angle)+b*sinf(t*angle)).unit();
}
struct Pose {
    Vec p{},v{}; Quat q{};
    bool valid(float speed)const{
        float d=q.dot(q);return p.bounded(30000)&&v.norm()<=speed&&d>.998f&&d<1.002f;
    }
};
static_assert(sizeof(Pose)==40 && std::is_trivially_copyable_v<Pose>);
enum Activity:u8 {Roam,Crown,Duel,Pursuit,ModeMask=3,ShareTraffic=4,OnTarget=8,Relocate=16};
constexpr u8 modelCount=160;
enum Motion:u8 {Regular,Jumping,Climbing,Swimming,Ducking,Fallen,Entering};
struct Parts {
    // Observations only. The protocol never supplies a native, handle or raw model to invoke.
    u8 known{},open{},damaged{},flat{},glass{},body{},engine{},signals{};
    bool valid()const{
        return known<=63&&!(open&~known)&&!(damaged&~known)&&!(open&damaged)&&
            flat<=15&&glass<=15&&body<=101&&engine<=101&&signals<=3;
    }
    bool empty()const{return !(known|open|damaged|flat|glass|body|engine|signals);}
};
static_assert(sizeof(Parts)==8);
struct State {
    u32 id{},seq{}; u64 stamp{}; // milliseconds on the sender's monotonic clock
    u8 gait{},weather{},model{},wanted{},flags{}; u16 minutes{}; u32 car{};
    Pose ped{},vehicle{};Parts parts{};u32 parked{};u8 parkedModel{},motion{};
    u32 vehicleId()const{return car?car:parked;}
    u8 vehicleModel()const{return car?model:parkedModel;}
    const Pose& active()const{return car?vehicle:ped;}
    bool valid()const{
        if(!id||!seq||!stamp||stamp>(1ull<<53)||gait>3||weather>6||minutes>=1440||model>modelCount||
           wanted>5||flags>31||((flags&OnTarget)&&((flags&ModeMask)!=Duel||car))||
           (!!model!=!!car)||!ped.valid(car?150.f:18.f)||!vehicle.valid(150))return false;
        if(!parts.valid()||motion>Entering||parkedModel>modelCount||!!parked!=!!parkedModel)return false;
        if(car)return !motion&&!parked&&gait==0&&(ped.p-vehicle.p).norm()<12;
        if(parked)return (vehicle.p-ped.p).norm()<=125.f&&vehicle.v.norm()==0;
        return parts.empty()&&vehicle.p.norm()==0&&vehicle.v.norm()==0&&vehicle.q.w==1;
    }
};
inline bool nameOK(std::string_view s){
    if(s.empty()||s.size()>16)return false;
    for(char c:s)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    return true;
}
// Syntax only. A 25/8 candidate still needs the real Hamachi adapter at socket open.
inline bool addressOK(std::string_view s,bool includeHamachi=false){
    int parts[4]{};
    for(int i=0;i<4;i++){
        auto pos=s.find('.'); if((i==3)!=(pos==s.npos))return false;
        auto v=s.substr(0,pos);
        if(v.empty()||v.size()>3||(v.size()>1&&v[0]=='0'))return false;
        for(char c:v){if(c<'0'||c>'9')return false;parts[i]=parts[i]*10+c-'0';}
        if(parts[i]>255)return false;
        if(i<3)s.remove_prefix(pos+1);
    }
    if(includeHamachi&&parts[0]==25)
        return (parts[1]||parts[2]||parts[3])&&(parts[1]!=255||parts[2]!=255||parts[3]!=255);
    return s.size() && ((parts[0]==127&&parts[1]==0&&parts[2]==0&&parts[3]==1)
        ||parts[0]==10||(parts[0]==192&&parts[1]==168)||(parts[0]==172&&parts[1]>=16&&parts[1]<=31));
}
inline bool hamachiAddress(std::string_view ip){return ip.starts_with("25.")&&addressOK(ip,true);}
inline bool peerAllowed(bool tunnel,std::string_view ip){return tunnel?hamachiAddress(ip):addressOK(ip);}
struct Config {
    std::string ip="127.0.0.1",name="Driver"; u16 port=37941;
    bool valid()const{return nameOK(name)&&addressOK(ip,true)&&port>=1024;}
};
using Key=std::array<u8,16>;
using Hash=std::array<u8,32>;
template<size_t N> std::string hex(const std::array<u8,N>& a){
    const char digits[]="0123456789abcdef";std::string s;
    for(u8 b:a){s+=digits[b>>4];s+=digits[b&15];}return s;
}
template<size_t N> bool unhex(std::string_view s,std::array<u8,N>& a){
    if(s.size()!=2*N)return false;
    for(size_t i=0;i<N;i++){
        int n=0;
        for(int j=0;j<2;j++){char c=s[2*i+j];int k=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
            if(k<0)return false;n=16*n+k;}
        a[i]=u8(n);
    }return true;
}
struct Invite {
    Hash pin{};Key token{};
    std::string str()const{return hex(pin)+hex(token);}
    bool parse(std::string_view s){return s.size()==96&&unhex(s.substr(0,64),pin)&&unhex(s.substr(64),token);}
};
inline std::string ticket(const Config& cfg,const Invite& inv){
    return "VF2|"+cfg.ip+"|"+std::to_string(cfg.port)+"|"+inv.str();
}
inline bool parseTicket(std::string_view text,Config& cfg,Invite& inv){
    if(!text.starts_with("VF2|"))return false;
    text.remove_prefix(4);
    auto split=text.find('|');if(split==text.npos||split>15)return false;
    Config test;test.ip=text.substr(0,split);text.remove_prefix(split+1);
    auto end=text.find('|');if(end==text.npos||end<1||end>5||text.front()=='0')return false;
    unsigned port=0;for(char c:text.substr(0,end)){if(c<'0'||c>'9')return false;port=port*10+unsigned(c-'0');}
    if(port>65535)return false;test.port=u16(port);
    Invite decoded;if(!test.valid()||!decoded.parse(text.substr(end+1)))return false;
    cfg=test;inv=decoded;return true;
}
enum Kind:u8 { Hello=1,Welcome,Joined,Left,Topology,Movement,Ping,Pong,Board,Street };
enum Stage:u8 {Idle,Prepare,Live,Finished,Paused};
struct Score {
    u8 mode{},stage{},holder{},winner{},source{},votes[2]{},ready{};
    u16 points[2]{},meter[2]{},seconds{},shield{};
    u32 round{};
    bool valid()const{
        return mode<=Pursuit&&stage<=Paused&&holder<=2&&winner<=2&&source<=2&&ready<=1&&
            votes[0]<=Pursuit&&votes[1]<=Pursuit&&points[0]<=100&&points[1]<=100&&
            meter[0]<=1000&&meter[1]<=1000&&seconds<=180&&shield<=5000;
    }
};
constexpr int roadCapacity=24;
// IDs are local serials, never game handles.
struct CarView {
    Vec p{},angles{};
    u32 serial{};u8 model{},siren{};u16 reserved{};Parts parts{};
    bool valid()const{
        return !reserved&&siren<=1&&model<=modelCount&&p.bounded(30000)&&angles.bounded(721)&&
            parts.valid()&&(serial?model!=0:(!model&&!siren&&parts.empty()&&p.norm()==0&&angles.norm()==0));
    }
};
static_assert(sizeof(CarView)==40&&sizeof(Score)==24);
struct StreetView {
    u32 seq{};CarView cars[roadCapacity]{};
    bool valid()const{
        if(!seq)return false;
        for(int i=0;i<roadCapacity;i++){
            if(!cars[i].valid())return false;
            for(int j=0;j<i;j++)if(cars[i].serial&&cars[i].serial==cars[j].serial)return false;
        }
        return true;
    }
};
constexpr size_t wireSize=128,roadSize=12+sizeof(StreetView);
static_assert(roadSize==976);
constexpr size_t payloadSize(u8 kind){return kind==Street?roadSize:wireSize;}
using Frame=std::array<u8,roadSize>;
inline size_t readGoal(const Frame& f,size_t used){return used<wireSize?wireSize:payloadSize(f[4]);}
inline Bytes payload(const Frame& f){return Bytes(f).first(payloadSize(f[4]));}
template<class T> inline T read(Bytes b,size_t at){
    static_assert(std::is_trivially_copyable_v<T>);
    T t{};if(at<=b.size()&&sizeof t<=b.size()-at)std::memcpy(&t,b.data()+at,sizeof t);return t;
}
template<class T,size_t N> inline void put(std::array<u8,N>& b,size_t at,T t){
    static_assert(std::is_trivially_copyable_v<T>);
    if(at<=N&&sizeof t<=N-at)std::memcpy(b.data()+at,&t,sizeof t);
}
struct Message {
    Kind kind{};State s{};Key token{};std::string name;u64 echo{};u8 host{};
    Score board{};StreetView street{};
    explicit Message(Kind k=Hello,u32 id=0):kind(k){s.id=id;}
    Frame encode()const{
        Frame b{'V','F',2,0,u8(kind)};put(b,8,s.id);
        if(kind==Topology||kind==Movement){
            b[5]=s.gait;b[6]=s.weather;b[7]=s.model;put(b,12,s.seq);put(b,16,s.stamp);
            put(b,24,s.minutes);b[26]=s.wanted;b[27]=s.flags;put(b,28,s.car);put(b,32,s.ped);put(b,72,s.vehicle);
            put(b,112,s.parts);put(b,120,s.parked);b[124]=s.parkedModel;b[125]=s.motion;
        }else if(kind==Board){put(b,12,board);
        }else if(kind==Street){put(b,12,street);
        }else if(kind==Ping||kind==Pong){put(b,16,s.stamp);put(b,24,echo);}
        else if(kind==Hello||kind==Joined||kind==Welcome){
            b[5]=host;b[6]=u8(std::min<size_t>(16,name.size()));
            std::memcpy(b.data()+12,name.data(),b[6]);if(kind==Hello)put(b,28,token);
        }
        return b;
    }
    // Only used with fixed-capacity storage after transport framing.
    static std::optional<Message> parse(const Frame& stored){return parse(payload(stored));}
    static std::optional<Message> parse(Bytes b){
        if(b.size()<wireSize||b.size()!=payloadSize(b[4])||b[4]<Hello||b[4]>Street)return {};
        Message m(Kind(b[4]),read<u32>(b,8));auto& s=m.s;
        if((m.kind==Hello)!=(s.id==0))return {};
        switch(m.kind){
            case Topology: case Movement:
                s.gait=b[5];s.weather=b[6];s.model=b[7];s.seq=read<u32>(b,12);s.stamp=read<u64>(b,16);
                s.minutes=read<u16>(b,24);s.wanted=b[26];s.flags=b[27];s.car=read<u32>(b,28);s.ped=read<Pose>(b,32);s.vehicle=read<Pose>(b,72);
                s.parts=read<Parts>(b,112);s.parked=read<u32>(b,120);s.parkedModel=b[124];s.motion=b[125];
                if(!s.valid())return {};break;
            case Hello: case Welcome: case Joined:
                if(b[6]>16||b[5]>1||(m.kind==Hello&&b[5]))return {};
                m.name.assign(reinterpret_cast<const char*>(b.data()+12),b[6]);
                if(!nameOK(m.name))return {};
                m.host=b[5];if(m.kind==Hello)m.token=read<Key>(b,28);break;
            case Ping: case Pong:
                s.stamp=read<u64>(b,16);m.echo=read<u64>(b,24);
                if(!m.echo||m.echo>(1ull<<53)||s.stamp>(1ull<<53)||((m.kind==Ping)!=(s.stamp==0)))return {};break;
            case Board:m.board=read<Score>(b,12);if(!m.board.valid())return {};break;
            case Street:m.street=read<StreetView>(b,12);if(!m.street.valid())return {};break;
            case Left:break;
        }
        auto canonical=m.encode();if(!std::equal(b.begin(),b.end(),canonical.begin()))return {};
        return m;
    }
};
struct Rate {
    double tokens=90;u64 at{};
    bool take(u64 t,double cost=1){
        if(t<at)return false;tokens=std::min(90.,tokens+double(t-at)*.075);at=t;
        if(tokens<cost)return false;tokens-=cost;return true;
    }
};
struct Authority {
    u32 owner{};bool host{};State last{};u64 arrived{},change{},jump{};u32 highestCar{};
    bool accept(const State& s,u64 t,bool lifecycle){
        if(!s.valid()||s.id!=owner||(!host&&(s.minutes||s.weather))||s.seq<=last.seq||s.stamp<=last.stamp||t<arrived)return false;
        bool changed=!last.id||s.car!=last.car;
        if(changed!=lifecycle||(!changed&&s.model!=last.model))return false;
        if(changed&&last.id&&t-change<250)return false;
        if(changed&&s.car&&s.car<=highestCar)return false;
        if(s.parked&&last.id&&(s.parked!=last.vehicleId()||s.parkedModel!=last.vehicleModel()))return false;
        if(s.parked&&last.id&&(s.vehicle.p-last.vehicle.p).norm()>15.f+150.f*std::min(1.f,float(t-arrived)*.001f))return false;
        if(last.id){
            float dt=std::min(1.f,float(t-arrived)*.001f);
            float d=(s.active().p-last.active().p).norm();
            if(d>12+dt*((s.car||last.car)?150.f:18.f)||(s.flags&Relocate)){
                if(jump&&t-jump<1500)return false;
                jump=t;
            }
        }
        if(changed){change=t;highestCar=std::max(highestCar,s.vehicleId());}
        last=s;arrived=t;return true;
    }
};
struct Clock {
    double offset{},rtt{};bool ready{};
    void observe(u64 tx,u64 remote,u64 rx){
        if(rx<tx||rx-tx>2000)return;double d=double(rx-tx),o=double(remote)-double(tx)-d*.5;
        if(!ready){offset=o;rtt=d;ready=true;}
        else{if(d<rtt*1.5+5)offset+=(o-offset)*.15;rtt+=(d-rtt)*.125;}
    }
};
struct Track {
    std::array<State,32> history{};size_t n{};
    double jitter{},delay=68,period=33.33;u64 arrival{},received{},lost{},snaps{};
    State drawn{};float correction{};double lastDraw{};
    double transit{};
    bool push(State s,u64 rx,double serverAtReceipt=-1){
        if(!s.valid())return false;
        if(n){
            const State& old=history[n-1];
            if(s.id!=old.id||s.seq<=old.seq||s.stamp<old.stamp||rx<arrival)return false;
            double gap=double(s.stamp-old.stamp);
            lost+=s.seq-old.seq-1;
            if(gap<500){
                jitter+=(std::abs(double(rx-arrival)-gap)-jitter)/16;
                period+=(std::clamp(gap/(s.seq-old.seq),15.,150.)-period)/10;
                if(serverAtReceipt>=0){
                    double age=std::clamp(serverAtReceipt-double(s.stamp),0.,300.);
                    transit+=.08*(age-transit);
                }
                double target=std::clamp(std::max(2*period+2.5*jitter,transit+period+1.4*jitter),45.,300.);
                delay+=(target-delay)*(target>delay?.35:.04);
            }
            if(s.car!=old.car||(s.flags&Relocate)||gap>650||(s.active().p-old.active().p).norm()>std::max(12.,gap*.19)){
                n=0;drawn={};snaps++;
            }
        }
        if(n==history.size()){std::move(history.begin()+1,history.end(),history.begin());--n;}
        history[n++]=s;arrival=rx;received++;return true;
    }
    State sample(double t)const{
        if(!n)return {};
        if(t<=double(history[0].stamp))return history[0];
        for(size_t i=1;i<n;i++){
            auto& a=history[i-1];auto& b=history[i];if(t>double(b.stamp))continue;
            float f=float((t-double(a.stamp))/std::max(1.,double(b.stamp-a.stamp)));
            auto mix=[f](Pose a,Pose b){return Pose{a.p+(b.p-a.p)*f,a.v+(b.v-a.v)*f,slerp(a.q,b.q,f)};};
            State s=b;s.ped=mix(a.ped,b.ped);
            if(a.vehicleId()==b.vehicleId())s.vehicle=mix(a.vehicle,b.vehicle);
            return s;
        }
        State s=history[n-1];float dt=float(std::clamp(t-double(s.stamp),0.,100.)*.001);
        s.ped.p=s.ped.p+s.ped.v*dt;s.vehicle.p=s.vehicle.p+s.vehicle.v*dt;
        if(t>=double(s.stamp)+100){s.ped.v=s.vehicle.v={};s.gait=0;}
        return s;
    }
    State render(double serverNow){
        if(!n)return {};
        State goal=sample(serverNow-delay);double dt=std::clamp((serverNow-lastDraw)*.001,0.,.1);
        if(drawn.id&&serverNow>=lastDraw&&serverNow-lastDraw<200){
            float f=float(1-std::exp(-dt/.044));
            auto smooth=[&](Pose prev,Pose& p){
                Vec predicted=prev.p+prev.v*float(dt),error=p.p-predicted;
                correction=error.norm();if(correction<8)p.p=predicted+error*f;
            };
            if(serverNow-delay>double(history[n-1].stamp)+100)drawn.ped.v=drawn.vehicle.v={};
            smooth(drawn.ped,goal.ped);if(goal.car)smooth(drawn.vehicle,goal.vehicle);
        }
        drawn=goal;lastDraw=serverNow;return drawn;
    }
};
} // namespace vf
