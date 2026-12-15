#pragma once
#include <thread>
static void transitions(){
    Config c{"192.168.4.6","Driver",37941};Invite inv{},parsed{};inv.pin[1]=9;inv.token[9]=42;
    auto line=ticket(c,inv);Config endpoint;
    REQUIRE(parseTicket(line,endpoint,parsed)&&endpoint.ip==c.ip&&endpoint.port==37941&&parsed.str()==inv.str());
    for(auto s:{"VF1|10.0.0.1|37000|","VF2|8.8.8.8|37941|","VF2|10.1.1.1|65536|","VF2|10.0.0.1|80|","VF2|10.0.0.1|01025|"})
        REQUIRE(!parseTicket(std::string(s)+inv.str(),endpoint,parsed));
    REQUIRE(!parseTicket(line+"x",endpoint,parsed));REQUIRE(!parseTicket(line.substr(1),endpoint,parsed));
    Pair names;auto& host=names.clients[0];auto& guest=names.clients[1];host.name=guest.name=Config{}.name;
    REQUIRE(names.send(0,host.hello(names.owner)));REQUIRE(names.send(1,guest.hello(names.guest)));
    REQUIRE(host.name=="Driver"&&guest.name=="Driver_2"&&host.peer==guest.name);
    for(int d=0;d<=60;d++){
        Pair p;auto& a=p.clients[0];auto& b=p.clients[1];
        REQUIRE(p.send(0,a.hello(p.owner)));REQUIRE(p.send(1,b.hello(p.guest)));
        State s=good();REQUIRE(p.send(0,*a.publish(s,p.time)));
        p.time+=40;s.ped.p.x=float(d);auto frame=a.publish(s,p.time);
        REQUIRE(frame&&p.send(0,*frame,false));
        REQUIRE(b.track.history[b.track.n-1].ped.p.x==float(d));
        if(d>=13)REQUIRE(b.track.n==1&&b.track.snaps==1);
    }
    Pair p;auto& a=p.clients[0];auto& b=p.clients[1];REQUIRE(p.send(0,a.hello(p.owner)));
    auto s=good();REQUIRE(p.send(0,*a.publish(s,p.time)));
    p.time+=6000;REQUIRE(p.send(1,b.hello(p.guest)));REQUIRE(!b.draw(p.time).id);
    p.time+=40;REQUIRE(p.send(0,*a.publish(s,p.time),false));REQUIRE(b.draw(p.time).id==a.id);
    p.time+=40;s.car=1;s.model=32;s.ped.p.x=36;s.vehicle.p=s.ped.p;
    REQUIRE(p.send(0,*a.publish(s,p.time)));REQUIRE(b.draw(p.time).car==1);
    p.time+=500;s.car=2;s.vehicle.p.x=s.ped.p.x=200;REQUIRE(p.send(0,*a.publish(s,p.time)));
    p.time+=1600;REQUIRE(p.send(0,*a.publish(s,p.time),false));REQUIRE(b.draw(p.time).car==2);
    REQUIRE(!currentCapture(s,p.time));s.stamp=p.time;REQUIRE(currentCapture(s,p.time));
    REQUIRE(!currentCapture(s,p.time+126));REQUIRE(!currentCapture(s,p.time-1));
    s.vehicle.v.x=s.ped.v.x=30;auto tr=std::make_unique<Track>();REQUIRE(tr->push(s,p.time));auto still=tr->render(double(p.time+500));
    REQUIRE(still.vehicle.v.norm()==0&&still.ped.v.norm()==0&&still.vehicle.p.x==203);
    for(u64 period:{4,5,8,16}){
        auto r=std::make_unique<Replica>();r->id=1;int sends=0;
        for(u64 t=1000;t<61000;t+=period)if(r->publish(good(t),t))sends++;
        printf("Virtual poll %llu ms: %.3f Hz\n",static_cast<unsigned long long>(period),sends/60.);
        REQUIRE(sends>=1799&&sends<=1801);
    }
    puts("PASS tickets, same-name join, 61 relocation distances, delayed baselines, capture expiry, car retry, cadence");
}
static void activityTests(){
    Activities g;State a=good(),b=good();u64 nowMs=5000;
    auto ticks=[&](int steps,bool fresh=true){
        for(int i=0;i<steps;i++){
            nowMs+=100;g.step(a,b,nowMs,fresh);REQUIRE(g.score.valid());
            Message m(Board,1);m.board=g.score;auto p=Message::parse(m.encode());
            REQUIRE(p&&p->board.round==g.score.round&&p->board.mode==g.score.mode);
        }
    };
    b.ped.p.x=25;a.flags=Crown;ticks(50);REQUIRE(g.score.stage==Idle);
    b.flags=Crown;ticks(60);REQUIRE(g.score.stage==Live&&g.score.holder==1);
    b.ped.p.x=2;ticks(1);REQUIRE(g.score.holder==2);ticks(40);REQUIRE(g.score.holder==2);
    b.ped.p.x=18;ticks(2);b.ped.p.x=1;ticks(1);REQUIRE(g.score.holder==1);
    ticks(1,false);REQUIRE(g.score.stage==Paused);b.ped.p.x=20;ticks(32);
    while(g.score.stage==Live&&g.play<95000)ticks(1);
    REQUIRE(g.score.stage==Finished&&g.score.winner==1);
    ticks(82);REQUIRE(g.score.stage==Prepare);ticks(35);REQUIRE(g.score.holder==2);
    b.flags=Roam;ticks(1);REQUIRE(g.score.mode==Roam&&!g.score.winner);
    a.flags=b.flags=Duel; ticks(60);
    a.flags=b.flags=Duel|OnTarget;ticks(7);REQUIRE(!g.score.points[0]&&!g.score.points[1]);
    a.flags=Duel;b.ped.p.x=56;ticks(25);REQUIRE(!g.score.points[1]);
    b.ped.p.x=10;for(int i=0;i<130&&g.score.stage!=Finished;i++)ticks(1);
    REQUIRE(g.score.winner==2&&g.score.points[1]==5);
    g=Activities{};a.flags=b.flags=Pursuit;ticks(1);REQUIRE(g.score.stage==Paused);
    a.car=b.car=1;a.model=b.model=2;b.vehicle.p=b.ped.p;
    ticks(72);REQUIRE(g.score.stage==Finished&&g.score.winner==2);
    g=Activities{};b.vehicle.p.x=b.ped.p.x=32;ticks(933);REQUIRE(g.score.winner==1);
    a.flags=b.flags=ShareTraffic;ticks(2);REQUIRE(g.score.source==1);b.wanted=4;ticks(2);REQUIRE(g.score.source==1);
    ticks(27);REQUIRE(g.score.source==2);b.flags=0;ticks(1);REQUIRE(!g.score.source);
    puts("PASS voluntary play, draw cancellation, grace, tag, both pursuit outcomes, rematch, wanted handoff");
}
static void streetTests(){
    Pair p;auto& a=p.clients[0];auto& b=p.clients[1];
    REQUIRE(p.send(0,a.hello(p.owner)));REQUIRE(p.send(1,b.hello(p.guest)));
    State s=good();s.flags=ShareTraffic;
    REQUIRE(p.send(0,*a.publish(s,p.time)));REQUIRE(p.send(1,*b.publish(s,p.time)));
    p.room.update(p.time,p.emit);REQUIRE(a.board.source==1&&b.board.source==1);
    Message m(Street,a.id);m.street.seq=1;m.street.cars[0].serial=121;m.street.cars[0].model=2;
    m.street.cars[0].siren=1;m.street.cars[0].p.x=14;
    REQUIRE(p.send(0,m));REQUIRE(b.street.seq==1&&b.street.cars[0].siren==1);
    p.time+=100;m.street.seq=2;m.street.cars[0].p.x=300;
    REQUIRE(p.send(0,m));REQUIRE(b.street.seq==1);
    m.street.cars[0].p.x=14;m.s.id=b.id;REQUIRE(p.send(1,m));REQUIRE(!a.street.seq);
    m.s.id=a.id;auto f=m.encode();f[2]=1;REQUIRE(!Message::parse(f));
    m.street.cars[1]=m.street.cars[0];REQUIRE(!Message::parse(m.encode()));
    m.street.cars[1]={};m.street.cars[0].model=modelCount+1;REQUIRE(!Message::parse(m.encode()));
    m.street.cars[0].model=1;m.street.cars[0].p.z=std::numeric_limits<float>::infinity();
    REQUIRE(!Message::parse(m.encode()));
    Message board(Board,a.id);board.board.source=3;REQUIRE(!Message::parse(board.encode()));
    board.board={};REQUIRE(!p.send(0,board));p.room.drop(0,p.emit);REQUIRE(!b.street.seq&&!b.boardAt);
    puts("PASS street consent, source, distance, serial, finite values, model bounds, role and disconnect");
}
static void detailTests(){
    Message road(Street,1);road.street.seq=1;
    std::array<u32,roadCapacity> live{};
    for(int i=0;i<roadCapacity;i++){
        auto& f=road.street.cars[i];f.serial=1+i;f.p.x=12.f+float(i)*3;f.model=modelCount;
        f.parts={63,33,8,4,9,95,71,1};
    }
    road.street.cars[23].siren=1;
    const auto packet=road.encode();
    REQUIRE(payload(packet).size()==976&&Message::parse(packet)->street.cars[23].parts.open==33);
    for(size_t n=0;n<roadSize;n++)REQUIRE(!Message::parse(Bytes(packet).first(n)));
    for(int cap:{8,16,24}){
        auto picks=selectRoad(road.street,{},{},live,cap);
        REQUIRE(picks.first==23&&std::count(picks.show.begin(),picks.show.end(),true)==cap);
    }
    live[23]=24;live[10]=11;
    auto picks=selectRoad(road.street,{},{},live,8);
    REQUIRE(picks.show[10]&&picks.first==0);
    std::array<bool,roadCapacity> deferred{};deferred[0]=true;
    REQUIRE(selectRoad(road.street,{},{},live,8,deferred).first==1);
    REQUIRE(selectRoad(road.street,{500,0,0},{},live,24).first==-1);
    auto bad=packet;put(bad,16+23*sizeof(CarView)+24,u32(1));REQUIRE(!Message::parse(bad));
    bad=packet;bad[roadSize-1]=4;REQUIRE(!Message::parse(bad));
    State s=good();s.model=modelCount;s.car=1;
    for(unsigned mask=0;mask<64;mask++){
        Parts p{63,u8(mask),0,15,3,101,1,3};
        s.parts=p;Message m(Movement);m.s=s;
        REQUIRE(payload(m.encode()).size()==128&&Message::parse(m.encode())->s.parts.open==mask);
        auto open=compareParts({},p);REQUIRE(open.open==mask&&!open.close&&open.flat==15&&open.down==3);
        auto same=compareParts(p,p);REQUIRE(!same.open&&!same.close&&!same.down&&!same.flat);
        p.open=0;p.flat=0;p.glass=0;
        auto close=compareParts(s.parts,p);REQUIRE(close.close==mask&&close.fix==15&&close.up==3);
    }
    s.parts.open=64;REQUIRE(!s.valid());s.parts.open=4;s.parts.damaged=4;REQUIRE(!s.valid());
    s.parts.damaged=0;Authority h{1,true};REQUIRE(h.accept(s,1000,true));
    s.stamp+=500;s.seq++;s.parked=s.car;s.parkedModel=s.model;s.model=0;s.car=0;s.ped.p.x=2;
    REQUIRE(h.accept(s,1500,true)&&!s.car&&s.vehicleId()==1&&s.active().p.x==2);
    s.seq++;s.stamp+=40;s.parts.open=0;REQUIRE(h.accept(s,1540,false));
    s.seq++;s.stamp+=40;s.parked=9;REQUIRE(!h.accept(s,1580,false));
    s.parked=1;s.vehicle.p.x=140;REQUIRE(!s.valid());
    for(int i=0;i<8;i++){s=good();s.motion=u8(i);REQUIRE(s.valid()==(i<=Entering));}
    puts("PASS 24-car prioritization, 976 truncations, all 64 door masks, tire and window edges, motion and parked identity");
}
static void leaveTests(){
    Bridge net,game;REQUIRE(net.open(true));REQUIRE(game.open(false));
    for(int i=0;i<100;i++){
        Departure leave;u64 epoch=0;
        REQUIRE(net.access([&](Mail& m){m.command=None;m.gameTick=1000;m.local=good();epoch=m.epoch;}));
        leave.begin(epoch,1000+i);
        std::atomic<bool> held{},done{},ready{};
        std::thread worker([&](){net.access([&](Mail&){held=ready=true;for(int j=0;j<1000&&!done;j++)Sleep(1);});ready=true;});
        while(!ready)Sleep(1);
        bool busy=game.access([&](Mail& m){leave.deliver(m);});done=true;worker.join();
        REQUIRE(held&&!busy&&leave.pending());
        REQUIRE(game.access([&](Mail& m){leave.deliver(m);}));
        bool received=false;REQUIRE(net.access([&](Mail& m){received=m.command==Leave&&!m.gameTick&&!m.local.id;m.ack=m.request;m.command=None;}));
        REQUIRE(received&&game.access([&](Mail& m){leave.deliver(m);}));REQUIRE(!leave.pending());
    }
    Departure old;old.begin(1,55);Mail m;m.epoch=2;old.deliver(m);REQUIRE(!old.pending()&&m.command==None);
    puts("PASS 100 contested leave retries, acknowledgement and replacement companion");
}
