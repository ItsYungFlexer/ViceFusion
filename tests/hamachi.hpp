#pragma once
static void hamachiTests(){
    Transport transport;
    REQUIRE(hamachiDriver(L"LogMeIn Hamachi Virtual Ethernet Adapter"));
    REQUIRE(hamachiDriver(L"LogMeIn Hamachi Virtual Ethernet Adapter #2"));
    REQUIRE(!hamachiDriver(L"Hamachi"));
    REQUIRE(!hamachiDriver(L"Fake LogMeIn Hamachi Virtual Ethernet Adapter"));
    REQUIRE(!hamachiDriver(L"LogMeIn Hamachi Virtual Ethernet Adapter #1 fake"));
    HamachiLink test{4,{},"25.13.88.19"};HamachiLink missing{};
    REQUIRE(!missing.matches(test.ip,true)&&!missing.matches(test.ip,false));
    REQUIRE(test.matches(test.ip,true)&&test.matches("25.22.44.55",false));
    REQUIRE(!test.matches("25.22.44.55",true)&&!test.matches("192.168.0.2",false));
    for(auto v:{"25.0.0.1","25.123.234.221","25.255.255.254","25.1.0.0"}){
        REQUIRE(!addressOK(v)&&hamachiAddress(v)&&peerAllowed(true,v)&&!peerAllowed(false,v));
        Config in{v,"Wesley",37941},out;Invite secret{},got;secret.pin[9]=5;secret.token[3]=7;
        REQUIRE(parseTicket(ticket(in,secret),out,got)&&out.ip==v&&out.port==37941&&secret.str()==got.str());
    }
    for(auto v:{"25.0.0.0","25.255.255.255","25.17.10.256","25.015.7.1","025.1.2.3","25.2.3.5:37941","25.1.3.4 ","26.1.1.1","8.8.8.8","0.0.0.0","255.255.255.255","25.3.1","25.a.1.1","25.2.3.4/8"}){
        REQUIRE(!addressOK(v,true)&&!peerAllowed(true,v)&&!peerAllowed(false,v));
        Config c;Invite a;REQUIRE(!parseTicket(std::string("VF2|")+v+"|37941|"+a.str(),c,a));
    }
    for(auto v:{"127.0.0.1","192.168.0.20","10.20.30.40","172.16.0.5"})REQUIRE(peerAllowed(false,v)&&!peerAllowed(true,v));
    auto actual=findHamachi();
    if(actual.index){
        REQUIRE(actual.matches(actual.ip,true)&&actual.route(actual.local));
        IN_ADDR other{};other.s_addr=actual.local.s_addr^htonl(1);
        if(actual.route(other)){
            // Bind an ephemeral local source only. No listen, connect, send or external peer.
            struct Bound {
                SOCKET s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
                ~Bound(){if(s!=INVALID_SOCKET)closesocket(s);}
            } probe;
            REQUIRE(probe.s!=INVALID_SOCKET);
            REQUIRE(actual.bindClient(probe.s,other));
            sockaddr_in bound{};int length=sizeof bound;
            REQUIRE(getsockname(probe.s,reinterpret_cast<sockaddr*>(&bound),&length)==0);
            REQUIRE(bound.sin_addr.s_addr==actual.local.s_addr&&bound.sin_port!=0);
            puts("PASS active Hamachi adapter, Windows route, interface and local source bind (no peer traffic)");
        }else puts("Observed active Hamachi adapter, no matching route for sample address");
    }else puts("No unique active Hamachi adapter found. Live route lookup skipped.");
    puts("PASS Hamachi address policy, adapter identity, host ownership, guest tickets and separate LAN admission");
}
