#pragma once
#include "tls.hpp"
namespace vf {
inline void transfer(Slot& from,Slot& to){
    auto& buf=from.outgoing;
    while(!buf.empty()&&!to.bad){
        size_t n=std::min<size_t>(37,buf.size()); // exercise arbitrary TCP segmentation
        to.feed({buf.data(),n});buf.erase(buf.begin(),buf.begin()+ptrdiff_t(n));to.process();
    }
}
inline void encryptedRoom(){
    Transport t;auto room=std::make_unique<Server>(t);auto& s=*room;
    auto leftClient=std::make_unique<Client>(t,s.owner,"Dawn");
    auto rightClient=std::make_unique<Client>(t,s.join,"Dusk");
    auto& a=*leftClient;auto& b=*rightClient;
    auto& x=a.net.slots[0];auto& y=b.net.slots[0];
    auto& left=s.net.slots[0];auto& right=s.net.slots[1];
    auto car=good(),ped=good();car.car=1;car.model=3;car.vehicle.v.x=12;car.minutes=550;car.weather=4;
    ped.ped.p.y=15;ped.gait=2;ped.flags=car.flags=Crown|ShareTraffic;
    car.parts={63,1,2,3,4,88,70,1};
    StreetView road{};
    for(int i=0;i<roadCapacity;i++){
        auto& f=road.cars[i];f.serial=10+i;f.model=7;f.p.y=float(41+i);f.parts=car.parts;
    }
    for(int i=0;i<95;i++){
        x.process();y.process();transfer(x,left);transfer(y,right);s.poll();
        transfer(left,x);transfer(right,y);
        ++road.seq;REQUIRE(a.poll(&car,&road));REQUIRE(b.poll(&ped));Sleep(6);
    }
    REQUIRE(a.local.host&&!b.local.host&&s.room.count()==2);
    REQUIRE(b.local.street.seq&&b.local.street.cars[0].serial==10&&a.local.board.mode==Crown&&b.local.board.stage==Prepare);
    REQUIRE(b.local.street.cars[23].serial==33&&b.local.street.cars[23].parts.damaged==2);
    REQUIRE(b.local.draw(now()).parts.open==1&&b.local.draw(now()).parts.flat==3);
    REQUIRE(a.local.track.received>6&&b.local.track.received>6);
    REQUIRE(a.local.draw(now()).gait==2&&b.local.draw(now()).car==1);
    REQUIRE(b.local.draw(now()).weather==4&&b.local.draw(now()).minutes==550);
    REQUIRE(a.local.clock.ready&&b.local.clock.ready);
    right.stop();s.poll();transfer(left,x);REQUIRE(a.poll(&car));
    REQUIRE(!a.local.remote&&!a.local.track.n&&s.room.count()==1);
    puts("PASS two Schannel clients through actual server poll loop over memory, roles, world, motion, street, activity and drop");
}
inline void secureExchange(){
    Identity cert;cert.create();Credentials sc,cc;sc.init(&cert);cc.init(nullptr);
    for(bool wrong:{false,true}){
        Slot host,peer;Hash pin=cert.pin;if(wrong)pin[0]^=1;
        host.init(sc,true,{});peer.init(cc,false,pin);
        for(int i=0;i<24&&!host.bad&&!peer.bad&&(!host.connected||!peer.connected);++i){
            peer.process();transfer(peer,host);host.process();transfer(host,peer);
        }
        if(wrong){REQUIRE(peer.bad&&!peer.connected&&!peer.pinned);continue;}
        if(!host.connected||!peer.connected)std::printf("SSPI status server=%08lx client=%08lx\n",host.failure.load(),peer.failure.load());
        REQUIRE(host.connected&&peer.connected&&peer.pinned);
        Message hello;hello.token=randomKey();hello.name="Driver";
        REQUIRE(peer.send(hello));REQUIRE(std::search(peer.outgoing.begin(),peer.outgoing.end(),hello.token.begin(),hello.token.end())==peer.outgoing.end());
        transfer(peer,host);Packet packet;REQUIRE(host.pop(packet)&&Message::parse(packet.data)->token==hello.token);
        Message movement(Movement);movement.s=good();REQUIRE(host.send(movement,false));REQUIRE(host.send(movement,false));
        transfer(host,peer);REQUIRE(peer.pop(packet)&&!packet.reliable&&Message::parse(packet.data)->s.id==1);
        REQUIRE(peer.pop(packet)&&!peer.pop(packet));REQUIRE(peer.send(hello));peer.outgoing.back()^=1;
        transfer(peer,host);REQUIRE(host.bad&&!host.pop(packet));
    }
    puts("PASS real Schannel TLS 1.3 over in-memory buffers: fragmented handshake, pin mismatch, encrypted invite, two snapshots, tamper rejection");
}
}
