#pragma once
#include "session.hpp"
#ifdef VF_QUIC
#include "quic.hpp"
#else
#include "tls.hpp"
#endif
namespace vf {
struct Server {
    Endpoint net;Room room;Invite owner,join;
#if defined(VF_MEMORY_TEST) && !defined(VF_QUIC)
    explicit Server(Transport& t):net(t),room(randomKey(),randomKey()){
        net.identity.create();net.cred.init(&net.identity);
        owner={net.identity.pin,room.master};join={net.identity.pin,room.guest};
        for(int i=0;i<2;i++)net.slots[i].init(net.cred,true,{});
    }
#endif
    Server(Transport& t,const Config& c):net(t),room(randomKey(),randomKey()){
        net.open(c,true);owner={net.identity.pin,room.master};join={net.identity.pin,room.guest};
    }
    void poll(){
        net.pump();
        Emit emit=[this](size_t i,const Message& m,bool stream){net.slots[i].send(m,stream);};
        for(size_t i=0;i<net.slots.size();i++){
            auto& a=net.slots[i];if(a.phase!=2)continue;
            auto& peer=room.members[i];
            if(!a.done&&!a.closing){
                Packet p;while(!a.bad&&a.pop(p)){
                    auto m=Message::parse(p.data);
                    if(!m||!room.receive(i,*m,p.reliable,p.arrival,emit))a.bad=true;
                }
                u64 t=now();
                if(a.bad||(peer.id()?t>peer.lastRx+5200:t>a.started+4200))a.stop();
            }
            if(a.done||a.closing){room.drop(i,emit);if(a.done)a.release();}
        }
        room.update(now(),emit);
    }
};
struct Client {
    Endpoint net;Replica local;Key secret;bool sent{};
#if defined(VF_MEMORY_TEST) && !defined(VF_QUIC)
    Client(Transport& t,const Invite& code,const char* name):net(t),secret(code.token){
        local.name=name;net.cred.init(nullptr);net.slots[0].init(net.cred,false,code.pin);
    }
#endif
    Client(Transport& t,const Config& c,const Invite& code):net(t),secret(code.token){
        local.name=c.name;net.open(c,false,code.pin);
    }
    u64 lastStreet{};u32 sentStreet{};
    bool poll(const State* state=nullptr,const StreetView* roads=nullptr){
        net.pump();
        auto& a=net.slots[0];if(a.done||a.bad)return false;
        if(a.connected&&!sent){if(!a.pinned||!a.send(local.hello(secret)))return false;sent=true;SecureZeroMemory(secret.data(),secret.size());}
        Packet p;while(a.pop(p)){
            auto m=Message::parse(p.data);if(!m||!local.receive(*m,p.reliable,p.arrival))return false;
        }
        auto t=now();if(!local.id)return t<a.started+5000;
        if(t>local.lastRx+5000)return false;
        if(t>=local.ping+750){
            Message ping(Ping,local.id);ping.echo=local.ping=t;if(!a.send(ping))return false;
        }
        if(state)if(auto m=local.publish(*state,t))a.send(*m,m->kind==Topology);
        if(roads&&state&&roads->valid()&&local.board.source==(local.host?1:2)&&
           t>=lastStreet+100&&roads->seq!=sentStreet&&t<=local.boardAt+450){
            Message m(Street,local.id);m.street=*roads;if(!a.send(m))return false;
            lastStreet=t;sentStreet=roads->seq;
        }
        return true;
    }
    Stats stats(){auto& a=net.slots[0];return local.stats(now(),a.rx,a.tx);}
};
} // vf
