#include <AudioToolbox/AudioToolbox.h>
#include <dlfcn.h>
#include <cmath>
#include <iostream>

static OSStatus supply(void*,AudioUnitRenderActionFlags*,const AudioTimeStamp* ts,UInt32,UInt32 n,AudioBufferList* dst) {
    for(unsigned ch=0;ch<dst->mNumberBuffers;++ch) {
        auto& b=dst->mBuffers[ch];
        if(!b.mData)return kAudio_ParamError;
        for(unsigned i=0;i<n;++i) static_cast<float*>(b.mData)[i]=.25f*std::sin(2*M_PI*60*(ts->mSampleTime+i)/48000);
    }
    return noErr;
}
static void check(OSStatus s){if(s!=noErr){std::cerr<<"Audio Unit error "<<s<<"\n";std::exit(1);}}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    void* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!lib){std::cerr<<dlerror();return 3;}
    auto factory=reinterpret_cast<AudioComponentFactoryFunction>(dlsym(lib,"GravityAUFactory"));
    if(!factory)return 4;
    AudioComponentDescription desc{'aufx','Gvty','Jlas',kAudioComponentFlag_SandboxSafe,0};
    auto* fx=factory(&desc);
    if(!fx)return 5;
    // Factory-only test. Use an opaque instance token, no system registration.
    check(fx->Open(fx,reinterpret_cast<AudioComponentInstance>(fx)));
    auto set=reinterpret_cast<AudioUnitSetPropertyProc>(fx->Lookup(kAudioUnitSetPropertySelect));
    auto init=reinterpret_cast<AudioUnitInitializeProc>(fx->Lookup(kAudioUnitInitializeSelect));
    auto stop=reinterpret_cast<AudioUnitUninitializeProc>(fx->Lookup(kAudioUnitUninitializeSelect));
    auto render=reinterpret_cast<AudioUnitRenderProc>(fx->Lookup(kAudioUnitRenderSelect));
    if(!set||!init||!stop||!render)return 7;
    AudioStreamBasicDescription fmt{48000,kAudioFormatLinearPCM,UInt32(kAudioFormatFlagsNativeFloatPacked)|kAudioFormatFlagIsNonInterleaved,4,1,4,2,32,0};
    for(auto scope:{kAudioUnitScope_Input,kAudioUnitScope_Output})
        check(set(fx,kAudioUnitProperty_StreamFormat,scope,0,&fmt,sizeof fmt));
    AURenderCallbackStruct cb{supply,nullptr};
    check(set(fx,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&cb,sizeof cb));
    check(init(fx));
    double a=0,b=0;
    for(int j=0;j<750;++j){
        float l[128]{},r[128]{};
        struct Stereo {UInt32 num;AudioBuffer buffers[2];} buf{2,{{1,sizeof l,l},{1,sizeof r,r}}};
        AudioTimeStamp t{}; t.mSampleTime=128*j;t.mFlags=kAudioTimeStampSampleTimeValid;
        AudioUnitRenderActionFlags flags=0;
        check(render(fx,&flags,&t,0,128,reinterpret_cast<AudioBufferList*>(&buf)));
        if(j>=375) for(int i=0;i<128;++i) {
            double phase=2*M_PI*120*(t.mSampleTime+i)/48000;
            a+=l[i]*std::sin(phase); b+=l[i]*std::cos(phase);
        }
    }
    double v=std::hypot(a,b)/24000;
    std::cout<<"Audio Unit: 60 Hz input -> 120 Hz amplitude "<<v<<"\n";
    check(stop(fx));check(fx->Close(fx));
    return v>.01&&v<.10?0:6;
}
