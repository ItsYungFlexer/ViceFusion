#include "network.hpp"
#include <psapi.h>
using namespace vf;
int main(){
    try{
        Transport transport;Config cfg;cfg.port=49181;
        auto server=std::make_unique<Server>(transport,cfg);
        auto a=std::make_unique<Client>(transport,cfg,server->owner);
        cfg.name="Second";auto b=std::make_unique<Client>(transport,cfg,server->join);
        auto start=now();State x{},y{};x.ped.p.x=14;y.ped.p.y=10;
        x.flags=y.flags=Crown|ShareTraffic;
        StreetView road{};for(int i=0;i<roadCapacity;i++){
            auto& f=road.cars[i];f.model=modelCount;f.serial=i+1;f.p.x=float(20+i);
            f.parts={63,17,4,1,1,80,61,0};
        }
        bool car=false,opened=false,closed=false,parked=false,full=false,reverse=false,playing=false;
        unsigned packets=0;u64 last=0;
        while(now()-start<8500){
            server->poll();
            u64 t=now()-start;
            if(t>=last+100){++road.seq;last=t;}
            if(t>1000&&t<=2500){
                x.car=1;x.model=modelCount;x.vehicle.p=x.ped.p;
                x.parts.known=63;x.parts.open=t<1850?5:0;
            }
            if(t>2500){x.car=0;x.model=0;x.parked=1;x.parkedModel=modelCount;x.ped.p.x=16;x.vehicle.p.x=14;}
            if(t>3350)y.wanted=3;
            if(!a->poll(&x,&road)||!b->poll(&y,&road)){
                printf("Transport failure owner=%08lx guest=%08lx\n",static_cast<unsigned long>(a->net.slots[0].failure.load()),
                    static_cast<unsigned long>(b->net.slots[0].failure.load()));return 1;
            }
            State seen=b->local.draw(now());
            if(seen.car){car=true;if(seen.parts.open==5)opened=true;if(opened&&!seen.parts.open)closed=true;}
            parked|=seen.parked==1&&seen.parkedModel==modelCount;
            full|=b->local.street.cars[23].parts.open==17&&b->local.street.cars[23].serial==24;
            reverse|=a->local.street.cars[23].serial==24&&a->local.board.source==2;
            playing|=a->local.board.stage==Live&&b->local.board.stage==Live;
            packets=unsigned(b->local.track.received);
            if(car&&parked&&full&&reverse&&playing&&a->local.track.received>85&&packets>85)break;
            Sleep(2);
        }
        check(car&&packets>75&&a->local.track.received>75&&a->local.clock.ready&&b->local.clock.ready,"Missing snapshot or clock exchange");
        check(opened&&closed&&parked,"Missing door transitions or parked identity");
        check(full&&reverse&&playing,"Missing full street, authority handoff or activity");
        b.reset();start=now();
        while(a->local.remote&&now()-start<6500){server->poll();check(a->poll(&x),"Host lost");Sleep(2);}
        check(!a->local.remote&&!a->local.track.n&&server->room.count()==1,"Disconnect cleanup");
        puts("PASS live pinned loopback: two clients, 24 cars both directions, door open/close, parked car, wanted handoff, activity, clock and teardown");
        return 0;
    }catch(const std::exception& e){puts(e.what());return 1;}
}
