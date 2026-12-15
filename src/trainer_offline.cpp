// Local Kerosene build only. No startup or manual web requests.
#include "kerosene.h"
namespace lab { void tick(double){} } // development lab omitted
namespace selftest { void tick(double){} } // ignore external selftest.run triggers
namespace updates {
bool& enabled(){static bool off=false;return off;}
State state(){return State::Unknown;}
void tick(double){enabled()=false;}
std::string latestText(){return {};}
std::string status(){return "Offline build";}
void checkNow(){}
bool valid(const std::string&){return false;}
bool newer(const std::string&,const std::string&){return false;}
}

// Narrow local extension to the reviewed trainer. No extra module load, file or network input.
// Only use the trainer's managed nearby list. Avoid the legacy closest-vehicle fallback.
extern "C" __declspec(dllexport) unsigned vf_near_0501(Entity* out,unsigned capacity){
    if(!out||capacity>48||!capacity)return 0;
    const auto list=game::vehiclesNear(game::me(),int(capacity));
    unsigned n=0;
    for(const auto& e:list)if(n<capacity)out[n++]=e;
    return n;
}
extern "C" __declspec(dllexport) BOOL vf_project_0501(Vector3 p,float* x,float* y){
    return x&&y&&game::worldToScreen(p,x,y);
}
