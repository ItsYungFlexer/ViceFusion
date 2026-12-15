#include "network.hpp"
#include "bridge.hpp"
#include <conio.h>
#include <charconv>
using namespace vf;
namespace {
std::atomic<bool> quit{};
BOOL WINAPI halt(DWORD t){if(t==CTRL_C_EVENT||t==CTRL_BREAK_EVENT){quit=true;return TRUE;}return FALSE;}
#ifndef VF_SERVER
Invite readSecret(Config& endpoint){
    std::puts("Paste the complete VF2 invite and press Enter. Input is hidden.");
    char raw[128]{};size_t size=0;
    for(;;){
        int k=_getch();if(k==13)break;
        if(k==8){if(size)raw[--size]=0;continue;}
        check(k>=32&&k<127&&size<127,"Invalid invite");raw[size++]=char(k);
    }
    Invite code;bool ok=parseTicket({raw,size},endpoint,code);SecureZeroMemory(raw,sizeof raw);check(ok,"Invalid private VF2 invite");return code;
}
int companion(Transport& transport,bool joining){
    std::string hamachi;
#ifndef VF_QUIC
    if(!joining){
        hamachi=findHamachi().ip;
        if(!hamachi.empty())std::puts("Hamachi detected. Select Network Settings > Use my Hamachi IP in-game.");
    }
#endif
    Invite code{};Config endpoint;if(joining){
        code=readSecret(endpoint);printf("Check destination: %s:%hu. Confirm in the game.\n",endpoint.ip.c_str(),endpoint.port);
    }
    Bridge bridge;check(bridge.open(true),"Close any existing bridge and disconnect the addon first");
    std::unique_ptr<Server> server;std::unique_ptr<Client> client;
    u32 phase=Ready;u64 ack=0,observed=now();
    auto stop=[&](){client.reset();server.reset();phase=Ready;};
    std::puts("Ready. Use Kerosene > Addons > ViceFusion. Stop with Ctrl+C after disconnecting.");
    while(!quit){
        Mail input{};bool read=bridge.access([&](Mail& box){
            input=box;box.command=None;box.lan=VF_LAN;box.guest=joining;box.netTick=now();
        });
        if(!read){if(now()>observed+3500){stop();return 1;}Sleep(3);continue;}
        observed=now();
        auto t=now();
        if(input.command==Leave||!input.gameTick||t>input.gameTick+3500){
            if(client||server||input.command==Leave)stop();
            if(input.command==Leave)ack=input.request;
        }else if(input.command==Host||input.command==Join){
            if(!client){
                input.ip[15]=0;input.name[16]=0;Config c{input.ip,input.name,input.port};
                if(joining){c.ip=endpoint.ip;c.port=endpoint.port;}
                if(!c.valid()||joining!=(input.command==Join))phase=Denied;
#if !VF_LAN
                else if(c.ip!="127.0.0.1")phase=Denied;
#endif
                else try{
                    if(!joining){
                        server=std::make_unique<Server>(transport,c);code=server->owner;
                        printf("Send this private ticket to one friend. It expires when the room closes.\n%s\n",ticket(c,server->join).c_str());
                    }
                    client=std::make_unique<Client>(transport,c,code);phase=Connecting;
                }catch(const std::exception& e){stop();phase=Failed;std::fprintf(stderr,"%s\n",e.what());}
            }
        }
        if(server)server->poll();
        State remote{};Stats stats{};bool host=false;
        if(client){
            if(!client->poll(currentCapture(input.local,t)?&input.local:nullptr,&input.localRoad)){
                std::fprintf(stderr,"Disconnected. Transport status 0x%08lx\n",static_cast<unsigned long>(client->net.slots[0].failure.load()));
                stop();phase=Failed;
            }else if(client->local.id){
                phase=Online;remote=client->local.draw(now());stats=client->stats();host=client->local.host;
            }
        }
        bridge.access([&](Mail& box){
            box.remote=remote;box.metrics=stats;box.phase=phase;box.isHost=host;box.netTick=now();box.ack=ack;
            if(joining){strcpy_s(box.endpoint,endpoint.ip.c_str());box.invitePort=endpoint.port;}
            else strcpy_s(box.hamachi,hamachi.c_str());
            if(client&&phase==Online){
                auto& r=client->local;box.board=r.board;box.boardTick=r.boardAt;
                box.remoteRoad=r.street;box.roadTick=r.streetAt;
            }else{box.board={};box.remoteRoad={};box.boardTick=box.roadTick=0;}
        });
        Sleep(4);
    }
    bridge.access([](Mail& box){box=Mail{};});stop();return 0;
}
#endif
}
int main(int argc,char** argv){
    try{
        SetConsoleCtrlHandler(halt,TRUE);
        std::puts("VICEFUSION   /   0.5.0 PREVIEW 2   /   PRIVATE SANDBOX   /   TLS 1.3");
        if(!VF_LAN)std::puts("Loopback only. This build requires a patched Microsoft runtime and rebuild for LAN.");
        Transport transport;
#ifdef VF_SERVER
        Config c;check(argc<=3,"Usage: ViceFusionServer.exe [private-ip [port]]");
        if(argc>=2)c.ip=argv[1];
        if(argc==3){auto end=argv[2]+strlen(argv[2]);auto r=std::from_chars(argv[2],end,c.port);
            check(r.ptr==end&&r.ec==std::errc{}&&c.valid(),"Invalid port or address");}
        auto server=std::make_unique<Server>(transport,c);
        printf("Listening on %s:%hu. Stop with Ctrl+C.\nKeep both invites private.\nOwner\n%s\nGuest\n%s\n",
            c.ip.c_str(),c.port,ticket(c,server->owner).c_str(),ticket(c,server->join).c_str());
        size_t count=0;
        while(!quit){
            server->poll();if(server->room.count()!=count){count=server->room.count();printf("%zu/2 connected\n",count);}Sleep(2);
        }
        return 0;
#else
        check(argc==1||(argc==2&&(std::string_view(argv[1])=="--join"||std::string_view(argv[1])=="--host")),"Usage: ViceFusion.exe [--host | --join]");
        bool guest=argc==2&&std::string_view(argv[1])=="--join";
        if(argc==1){
            std::puts("  H    Host a room     /     J    Join with ticket     /     Esc    Exit");
            for(;;){int k=_getch();if(k==27)return 0;if(k=='H'||k=='h')break;if(k=='J'||k=='j'){guest=true;break;}}
        }
        if(!guest)std::puts("Choose your LAN or Hamachi IPv4 in Network Settings. 127.0.0.1 stays on this PC.");
        return companion(transport,guest);
#endif
    }catch(const std::exception& e){std::fprintf(stderr,"ViceFusion: %s\n",e.what());return 1;}
}
