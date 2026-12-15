#include "session.hpp"
#include "detail.hpp"
#include "compat.hpp"
#define VF_TEST_IPC
#include "tls.hpp"
#define VF_MEMORY_TEST
#ifdef VF_QUIC
#undef VF_QUIC
#endif
#include "network.hpp"
#include "bridge.hpp"
#include <psapi.h>
#include <random>
#include <vector>
#include <sstream>
#include <stdexcept>
#include <cstdio>
using namespace vf;
int assertions=0;
#define REQUIRE(x) do{++assertions;if(!(x)){throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+" failed: "+#x);}}while(0)
static State good(u64 t=1000,u32 id=1,u32 seq=1){
    State s;s.id=id;s.seq=seq;s.stamp=t;s.ped.q=Quat::fromDegrees({0,0,40});return s;
}
#include "tls_exchange.hpp"
#include "hamachi.hpp"
static void protocol(){
    Message m(Movement);m.s=good();auto b=m.encode();
    REQUIRE(Message::parse(b)->encode()==b);
    for(size_t i=0;i<wireSize;i++)REQUIRE(!Message::parse(Bytes(b).first(i)));
    REQUIRE(!Message::parse(Bytes(b).first(wireSize+1)));
    std::array<u8,1201> over{};std::copy(b.begin(),b.end(),over.begin());REQUIRE(!Message::parse(over));
    for(size_t i:{0,2,3,4,26,27}){auto x=b;x[i]=255;REQUIRE(!Message::parse(x));}
    for(auto x:{std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),-30000.f,999999.f}){
        for(size_t i:{32,36,40,44,52,56,60,68,72,88,104}){auto y=b;put(y,i,x);REQUIRE(!Message::parse(y));}
    }
    auto x=b;put(x,8,u32(0));REQUIRE(!Message::parse(x));x=b;x[7]=1;REQUIRE(!Message::parse(x));
    auto v=good();v.ped.v.x=19;REQUIRE(!v.valid());v.car=1;v.model=1;v.vehicle.v.z=151;REQUIRE(!v.valid());
    Message h;h.name="Rider_5";h.token[0]=44;REQUIRE(Message::parse(h.encode())->token==h.token);
    auto hb=h.encode();hb[12]='%';REQUIRE(!Message::parse(hb));hb=h.encode();hb[6]=240;REQUIRE(!Message::parse(hb));
    Invite a{},c{};a.token[13]=0xab;a.pin[19]=0xff;REQUIRE(c.parse(a.str())&&c.str()==a.str());
    REQUIRE(!c.parse("deadbeef"));REQUIRE(!c.parse(std::string(96,'$')));
    for(auto s:{"localhost","::1","8.8.8.8","127.0.0.01","10.256.0.1","10.0.0.1:1","172.32.5.1","0.0.0.0","192.168.2.1\n","1.2.3","10.0..0","10.0.1.0.1"})REQUIRE(!addressOK(s));
    for(auto s:{"127.0.0.1","10.0.1.2","172.16.0.1","192.168.0.4"})REQUIRE(addressOK(s));
    Config cfg;REQUIRE(cfg.valid());cfg.port=99;REQUIRE(!cfg.valid());
    for(auto s:{"","12345678901234567","a\n","../me","A:B","x%y","<img>"})REQUIRE(!nameOK(s));
    Rate r;for(int i=0;i<90;i++)REQUIRE(r.take(100));REQUIRE(!r.take(101));REQUIRE(r.take(114));
    std::puts("PASS native framing, numeric bounds, replay inputs, rate and configuration");
}
static void interpolation(){
    auto a=good(),b=good(1100,1,2);a.ped.q={};b.ped.p.x=1;b.ped.v.x=10;b.ped.q=Quat::fromDegrees({0,0,90});
    Track t;REQUIRE(t.push(a,1000));REQUIRE(t.push(b,1100));REQUIRE(!t.push(a,1150));REQUIRE(!t.push(b,1200));
    auto mid=t.sample(1050);REQUIRE(std::abs(mid.ped.p.x-.5f)<.0001);REQUIRE(std::abs(mid.ped.q.degrees().z-45)<.005);
    REQUIRE(std::abs(t.sample(1600).ped.p.x-2)<.0001);
    REQUIRE(slerp(b.ped.q,b.ped.q*(-1),.5f).dot(b.ped.q)>.9999f);
    b.ped.p.x=300;b.stamp=1150;++b.seq;REQUIRE(t.push(b,1150));REQUIRE(t.n==1&&t.snaps==1);
    Clock clk;clk.observe(100,350,200);REQUIRE(clk.offset==200&&clk.rtt==100);clk.observe(0,222,3000);REQUIRE(clk.offset==200);
    Authority h{1,true};REQUIRE(h.accept(a,1000,true));REQUIRE(!h.accept(a,1001,false));
    b.id=2;REQUIRE(!h.accept(b,1100,false));b.id=1;REQUIRE(h.accept(b,1150,false));
    b.stamp++;b.seq++;b.ped.p.x=600;REQUIRE(!h.accept(b,1200,false));
    b.car=2;b.model=1;b.vehicle.p=b.ped.p;b.ped.p.x=300;b.vehicle.p.x=300;
    REQUIRE(!h.accept(b,1201,true));REQUIRE(h.accept(b,1500,true));
    b.seq++;b.stamp++;b.car=1;REQUIRE(!h.accept(b,2000,true));
    puts("PASS interpolation, quaternion shortest arc, bounded extrapolation, clock, teleport and car authority");
}
struct Pair {
    Key owner{1},guest{2};Room room{owner,guest};std::unique_ptr<Replica[]> clients=std::make_unique<Replica[]>(2);u64 time=1000;
    Emit emit=[&](size_t i,const Message& m,bool stream){
        auto p=Message::parse(m.encode());REQUIRE(i<2&&p.has_value());REQUIRE(clients[i].receive(*p,stream,time));
    };
    bool send(size_t i,const Message& m,bool stream=true){
        auto p=Message::parse(m.encode());REQUIRE(p.has_value());return room.receive(i,*p,stream,time,emit);
    }
    Pair(){clients[0].name="West";clients[1].name="East";}
};
static void sessions(){
    Pair p;auto& a=p.clients[0];auto& b=p.clients[1];
    REQUIRE(!p.send(2,a.hello(Key{7})));REQUIRE(p.send(0,a.hello(p.owner)));REQUIRE(!p.send(2,b.hello(p.owner)));
    REQUIRE(a.id==1&&a.host);auto s=good();s.weather=2;s.minutes=663;REQUIRE(p.send(0,*a.publish(s,p.time)));
    ++p.time;REQUIRE(p.send(1,b.hello(p.guest)));REQUIRE(!b.host&&b.remote==a.id&&a.remote==b.id);
    REQUIRE(b.draw(p.time).weather==2&&b.draw(p.time).minutes==663);
    REQUIRE(!p.send(4,a.hello(p.guest)));REQUIRE(!p.send(1,a.hello(p.owner)));
    Message stolen(Topology);stolen.s=good();REQUIRE(!p.send(1,stolen));stolen.s.id=b.id;stolen.s.weather=1;REQUIRE(!p.send(1,stolen));
    auto own=b.publish(s,p.time);REQUIRE(own&&own->s.weather==0&&own->s.minutes==0);REQUIRE(p.send(1,*own));
    Message ping(Ping,b.id);ping.echo=b.ping=p.time;REQUIRE(p.send(1,ping)&&b.clock.ready);
    p.time+=500;s.car=1;s.model=1;s.vehicle.v.y=16;s.vehicle.q=Quat::fromDegrees({5,0,45});
    auto car=a.publish(s,p.time);REQUIRE(car&&car->kind==Topology);REQUIRE(p.send(0,*car));
    REQUIRE(b.draw(p.time).car==1&&b.draw(p.time).vehicle.v.y==16);REQUIRE(b.stats(p.time,10,10).cars==1);
    REQUIRE(!p.send(0,*car));p.time+=50;auto d=a.publish(s,p.time);REQUIRE(d&&d->kind==Movement);
    REQUIRE(p.send(0,*d,false));auto n=b.track.received;REQUIRE(p.send(0,*d,false));REQUIRE(b.track.received==n);
    REQUIRE(!p.send(0,*d,true));p.time+=500;s.car=s.model=0;s.vehicle={};REQUIRE(p.send(0,*a.publish(s,p.time)));
    REQUIRE(b.draw(p.time).car==0);REQUIRE(!b.draw(p.time+1600).id);
    p.room.drop(0,p.emit);REQUIRE(!b.remote&&!b.track.n&&p.room.count()==1);a=Replica{};a.name="West";
    REQUIRE(p.send(0,a.hello(p.owner)));REQUIRE(a.id==3&&b.remote==3);REQUIRE(!p.send(0,*car));
    p.room.drop(0,p.emit);p.room.drop(1,p.emit);REQUIRE(!p.room.count());
    puts("PASS two in-memory clients, separate role secrets, late join, vehicle, stale snapshots, drop, rejoin");
}
#include "sandbox.hpp"
static void adapter(){
    using namespace compat;
    auto probePacket=probe(0x12345678,2,true);
    REQUIRE(probePacket==Binary({'M','Y','R','L',1,17,16,0,0x78,0x56,0x34,0x12,2,0,0,0,0,0,0,0,1,0,0,0}));
    auto s=good();s.ped.p.x=7.25f;auto body=state(2,s,"Ty");REQUIRE(body.size()==160&&read<float>(body,32)==7.25f&&body[128]==1);
    auto look=appearance(1,2,3,4);REQUIRE(inspect(look)->count==1);look[32]=25;REQUIRE(!inspect(look));
    auto w=world(1,2,3,{},true);REQUIRE(inspect(w)->count==1);w[6]=37;REQUIRE(!inspect(w));
    for(auto& pkt:{probePacket,body,world(2,4,5,{},false),appearance(2,4,5,9),emote(1,5),vote(1,6,true,1,2)}){
        REQUIRE(inspect(pkt));for(size_t n=0;n<pkt.size();n++)REQUIRE(!inspect(Bytes(pkt).first(n)));
        auto altered=pkt;altered[4]=8;REQUIRE(!inspect(altered));altered=pkt;altered.push_back(0);REQUIRE(!inspect(altered));
    }
    std::mt19937 random(12014);std::array<u8,1300> fuzz{};int accepted=0;
    Message m(Movement);m.s=good();auto start=m.encode();
    for(int i=0;i<50000;i++){
        size_t n=random()%fuzz.size();for(size_t j=0;j<n;j++)fuzz[j]=u8(random());
        if(i%3==0){n=wireSize;std::copy(start.begin(),start.end(),fuzz.begin());fuzz[random()%n]^=u8(random());}
        if(i%3==1){n=body.size();std::copy(body.begin(),body.end(),fuzz.begin());fuzz[random()%n]^=u8(random());}
        Bytes data(fuzz.data(),n);if(auto frame=Message::parse(data)){REQUIRE(Message::parse(frame->encode()));accepted++;}
        if(inspect(data))accepted++;
    }
    REQUIRE(accepted>0&&accepted<50000);
    printf("PASS MYCP/MYRL subset and 50000 bounded mutation/random cases (%d valid decodes)\n",accepted);
}
static void localMail(){
    // This test uses unique test-only names, never a live companion.
    Bridge a,b;REQUIRE(a.open(true));REQUIRE(b.open(false));
    REQUIRE(a.access([](Mail& m){m.phase=Online;m.remote=good();}));
    bool ok=false;REQUIRE(b.access([&](Mail& m){ok=m.phase==Online&&m.remote.id==1;}));REQUIRE(ok);
    puts("PASS current-user bridge, zero-wait map exchange");
}
static void simulation(int latency,int jitter,int drop,int fps,bool driving){
    // 60 s of motion. Each delay is one-way relay-to-renderer. Measure against the intended render clock.
    struct Event{int at;State s;};
    std::mt19937 rand(98765);std::vector<Event> events;std::vector<float> err;
    auto truth=[&](double ms){
        float t=float(ms*.001),v=driving?22.f:4.f;
        Pose pose;pose.p={v*t,v*sinf(.65f*t),0};pose.v={v,.65f*v*cosf(.65f*t),0};
        pose.q=Quat::fromDegrees({0,0,atan2f(pose.v.y,v)*57.29578f});return pose;
    };
    int sent=0;
    for(int t=1000;t<61000;t+=33){
        auto s=good(t,1,++sent);s.ped=truth(t);
        if(driving){s.car=3;s.model=1;s.vehicle=s.ped;}
        if(int(rand()%100)<drop)continue;
        int noise=jitter?int(rand()%(2*jitter+1))-jitter:0;
        int late=(jitter&&rand()%100<5)?70:0;
        events.push_back({t+std::max(0,latency+noise+late),s});
        if(jitter&&rand()%100<3)events.push_back({events.back().at+8,s});
    }
    std::sort(events.begin(),events.end(),[](auto& x,auto& y){return x.at<y.at;});
    Track track;size_t index=0,rejected=0;double sum=0,current=0;int corrections=0;bool above=false;
    for(int i=0;i<60*fps;i++){
        double t=1000.+1000.*i/fps;
        while(index<events.size()&&events[index].at<=t){
            auto e=events[index++];if(!track.push(e.s,e.at,e.at))rejected++;
        }
        if(!track.n)continue;
        auto state=track.render(t);if(t<2500)continue;
        float error=(state.active().p-truth(t-track.delay).p).norm();REQUIRE(std::isfinite(error));
        current+=(state.active().p-truth(t).p).norm();
        err.push_back(error);sum+=error;if(!above&&track.correction>.5f)corrections++;above=track.correction>.5f;
    }
    REQUIRE(!err.empty()&&track.n<=32&&track.delay<=300&&track.delay>=45);
    std::sort(err.begin(),err.end());auto pc=err[err.size()*95/100];
    REQUIRE(pc<(driving?4.5f:1.f));if(!latency&&!jitter)REQUIRE(pc<.025f);
    printf("%s,%d,%d,%d,%d,%.4f,%.4f,%.4f,%d,%zu,%.1f,%.1f,%.4f\n",driving?"car":"ped",latency,jitter,drop,fps,
        sum/double(err.size()),pc,err.back(),corrections,rejected,track.delay,double(sent*wireSize)/60.,current/double(err.size()));
}
static u64 fileTime(FILETIME t){return u64(t.dwLowDateTime)+(u64(t.dwHighDateTime)<<32);}
static u64 cpu(){
    FILETIME a{},b{},c{},d{};REQUIRE(GetProcessTimes(GetCurrentProcess(),&a,&b,&c,&d));return fileTime(c)+fileTime(d);
}
static void bench(){
    Pair pair;auto& a=pair.clients[0];auto& b=pair.clients[1];REQUIRE(pair.send(0,a.hello(pair.owner)));REQUIRE(pair.send(1,b.hello(pair.guest)));
    auto state=good();REQUIRE(pair.send(0,*a.publish(state,1000)));REQUIRE(pair.send(1,*b.publish(state,1000)));
    u64 start=cpu();u64 sum=0;
    Emit emit=[&](size_t,const Message& m,bool){auto b=m.encode();sum+=read<u32>(b,12);};
    for(u32 i=1;i<=300000;i++){
        pair.time+=33;state.seq=i+1;state.stamp=pair.time;Message m(Movement);m.s=state;
        auto decoded=Message::parse(m.encode());REQUIRE(decoded&&pair.room.receive(0,*decoded,false,pair.time,emit));
    }
    u64 elapsed=cpu()-start;PROCESS_MEMORY_COUNTERS mem{};REQUIRE(GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof mem));
    REQUIRE(sum>0);printf("Room benchmark 300000 parse/accept/relay operations: %.3f CPU ms, process working set %zu KiB, Room %zu bytes (no sockets)\n",double(elapsed)/10000,mem.WorkingSetSize/1024,sizeof(Room));
}
int main(){
    try{
        protocol();hamachiTests();interpolation();sessions();adapter();localMail();secureExchange();encryptedRoom();bench();
        transitions();activityTests();streetTests();detailTests();leaveTests();
        puts("type,one_way_ms,jitter_plus_minus_ms,drop_pct,fps,mean_m,p95_m,max_m,correction_episodes_over_0.5m,rejected,final_buffer_ms,sent_bytes_per_sec,mean_distance_to_live_m");
        for(bool driving:{false,true})for(int fps:{30,60,144}){
            simulation(0,0,0,fps,driving);simulation(50,12,2,fps,driving);simulation(100,25,5,fps,driving);simulation(200,50,10,fps,driving);
        }
        printf("PASS 24 simulated paths. %d assertions including benchmark and per-frame checks.\n",assertions);return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
