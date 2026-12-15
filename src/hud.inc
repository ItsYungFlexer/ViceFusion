// ViceHook coordinates use the top-left corner. Everything here is a local overlay.
constexpr u32 mint=0x56F0C8FF,coral=0xFF8778FF,ice=0xF3F8FFFF,grey=0xA9B9CAFF,gold=0xFFD172FF;
const char* rules(u8 mode){
    switch(mode){
    case Crown:return "Hold for 45s. Get close to steal.";
    case Duel:return "Center your rival for 0.7s. First to 5.";
    case Pursuit:return "Runner survives 90s. Chase within 10m for 2s.";
    default:return "Choose a game together in Activities.";
    }
}
const char* pauseReason(const Score& s){
    if(!view.remote.valid()||!captured.id)return "Waiting for fresh positions";
    if(s.mode==Pursuit&&(!view.remote.car||!captured.car))return "Both players need to drive";
    if(s.mode==Duel&&(view.remote.car||captured.car))return "Both players need to be on foot";
    if((view.remote.active().p-captured.active().p).norm()>120)return "Meet within 120 m";
    return "Waiting for a fresh start";
}
void textLine(const char* s,float x,float y,float size,u32 color,int align=0){
    drawText(s,x,y,size,color,align);
}
void drawHud(u64 t){
    if(!hud||(api.get_state(api.context)&(KEROSENE_STATE_CLEAN_MODE|KEROSENE_STATE_MENU_OPEN)))return;
    Score s=view.board;
    if(!s.valid()||!view.boardTick||t>view.boardTick+600)s={};
    int me=view.isHost?0:1,other=1-me;
    bool present=view.remote.valid()&&captured.valid();
    char head[96]{},line[128]{},tip[128]{},right[64]{};
    float distance=present?(view.remote.active().p-captured.active().p).norm():0;
    u32 accent=s.mode?gold:mint;
    snprintf(head,sizeof head,"VF    /    %s",modes[s.mode]);
    if(!view.metrics.remotes)strcpy_s(right,"1 / 2");
    else if(present)snprintf(right,sizeof right,"%.0f m   /   %u stars",distance,unsigned(view.remote.wanted));
    else strcpy_s(right,"2 / 2");
    if(!s.mode){
        if(!view.metrics.remotes){
            strcpy_s(line,"Room open");
            strcpy_s(tip,"Waiting for your friend");
        }else{
            snprintf(line,sizeof line,"%.16s   /   %s",view.metrics.peer,present?(view.remote.car?(view.remote.parts.signals?"Driving   /   Siren":"Driving"):motionName(view.remote.motion)):"Streaming");
            if(activity)snprintf(tip,sizeof tip,"Your pick   /   %s     Waiting for match",modes[activity]);
            else if(s.votes[other])snprintf(tip,sizeof tip,"Friend wants %s   /   Open Activities",modes[s.votes[other]]);
            else if(s.source)snprintf(tip,sizeof tip,"Street mirror   /   %s is sharing",s.source==me+1?"You":"Friend");
            else strcpy_s(tip,"Free roam   /   Open Activities to compete");
        }
    }else if(s.stage==Paused){
        strcpy_s(line,"Round paused");strcpy_s(tip,pauseReason(s));
    }else if(s.stage==Prepare){
        snprintf(line,sizeof line,"Starting in %u",unsigned(s.seconds));strcpy_s(tip,rules(s.mode));
    }else if(s.stage==Finished){
        strcpy_s(line,s.winner==me+1?"You win":"Rival wins");
        snprintf(tip,sizeof tip,"Rematch in %u s   /   Free Roam to leave",unsigned(s.seconds));
        accent=s.winner==me+1?mint:coral;
    }else{
        if(s.mode==Pursuit)snprintf(line,sizeof line,"%s    /    %u s",s.holder==me+1?"Escape":"Chase",unsigned(s.seconds));
        else snprintf(line,sizeof line,"You   %u    /    %u   %.16s",unsigned(s.points[me]),unsigned(s.points[other]),view.metrics.peer);
        if(s.shield)snprintf(tip,sizeof tip,"Grace period   /   %.1f s",s.shield*.001);
        else if(s.mode==Crown)strcpy_s(tip,s.holder==me+1?"Keep the crown   /   45 s to win":"Close in to steal the crown");
        else if(s.mode==Duel)strcpy_s(tip,distance>55?"Move within 55 m":"Keep your rival centered   /   First to 5");
        else strcpy_s(tip,s.holder==me+1?"Break away from your rival":"Stay within 10 m for 2 seconds");
    }
    constexpr float x=.703f,y=.053f,w=.272f;
    drawRect(x,y,w,.111f,0x09151FE6);drawRect(x,y,.0025f,.111f,accent);
    textLine(head,x+.012f,y+.009f,.016f,accent);
    textLine(right,x+w-.011f,y+.009f,.0155f,grey,2);
    textLine(line,x+.012f,y+.034f,.026f,ice);
    textLine(tip,x+.012f,y+.072f,.016f,grey);
    if(s.mode&&s.stage==Live){
        auto progress=[&](int i){return s.mode==Crown?float(s.points[i])/45.f:float(s.meter[i])*.001f;};
        for(int i=0;i<2;i++){
            float left=x+.012f+i*.127f;
            drawRect(left,y+.098f,.121f,.0035f,0x374351FF);
            float amount=progress(i?other:me);
            if(amount>0)drawRect(left,y+.098f,.121f*std::min(1.f,amount),.0035f,i?coral:mint);
        }
        if(s.mode==Duel){
            u32 c=captured.flags&OnTarget?mint:ice;
            drawRect(.494f,.499f,.012f,.002f,c);drawRect(.4994f,.490f,.0012f,.020f,c);
        }
    }
    if(present&&distance<340&&distance>2){
        Vec p=view.remote.active().p;p.z+=view.remote.car?2.25f:1.4f;
        float px{},py{};
        if(screen(p,px,py)&&px>.06f&&px<.94f&&py>.18f&&py<.92f){
            char tag[54]{};snprintf(tag,sizeof tag,"%.16s   %.0fm",view.metrics.peer,distance);
            textLine(tag,px+.001f,py+.002f,.017f,0x070D18FF,1);
            textLine(tag,px,py,.017f,s.mode?coral:mint,1);
        }
    }
    if(streetEnabled)for(auto& g:ghosts)if(g.handle.valid()&&g.frame.serial&&g.frame.siren){
        float px{},py{};auto p=g.at(t);p.z+=2.2f;
        if(screen(p,px,py)&&py>.18f&&py<.9f)textLine("SIREN",px,py,.014f,((t/500)%2)?coral:0x76C8FFFF,1);
    }
}
