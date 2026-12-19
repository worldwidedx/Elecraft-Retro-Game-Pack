// Test-only RtMidi subset for the offscreen loopback KUI. No real device access.
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <pthread.h>
#include <cstdio>
using Packet=std::vector<unsigned char>;
using Callback=void (*)(double,Packet*,void*);
static Callback cb;
static void *target;
class MidiInApi {
public:
    virtual ~MidiInApi()=default;
    virtual void ignore(){}
    virtual void open(unsigned,const std::string&){}
    virtual void unused(){}
    virtual void close(){}
    virtual unsigned ports(){return 1;}
    virtual std::string port(unsigned){return "K4FP:K4FP MIDI 1 20:0";}
    virtual void finish(){}
    virtual void types(bool,bool,bool){}
    void setCallback(Callback,void *);
};
void MidiInApi::setCallback(Callback fn,void *ctx){cb=fn;target=ctx;}
struct RtMidi {enum Api{NONE};};
class RtMidiIn {
    MidiInApi *api;
public:
    RtMidiIn(RtMidi::Api,const std::string&,unsigned);
    virtual void open(unsigned,const std::string&){}
    virtual void unused(){}
    virtual unsigned ports(){return 1;}
    virtual std::string port(unsigned){return "K4FP:K4FP MIDI 1 20:0";}
    virtual void close(){}
    virtual ~RtMidiIn(){delete api;}
};
RtMidiIn::RtMidiIn(RtMidi::Api,const std::string&,unsigned):api(new MidiInApi){
    if(!getenv("QT_QPA_PLATFORM")||strcmp(getenv("QT_QPA_PLATFORM"),"offscreen"))abort();
}
static void *sendPacket(void *v){cb(.05,static_cast<Packet*>(v),target);return nullptr;}
extern "C" bool simulate(int a,int b,int c){
    if(!cb)return false;
    Packet msg={(unsigned char)a,(unsigned char)b,(unsigned char)c};
    pthread_t th;
    if(pthread_create(&th,nullptr,sendPacket,&msg))return false;
    pthread_join(th,nullptr);
    return true;
}
