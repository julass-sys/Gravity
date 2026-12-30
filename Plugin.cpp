#include "Plugin.h"
using namespace juce;

Gravity::APVTS::ParameterLayout Gravity::layout() {
    APVTS::ParameterLayout list;
    const auto initial=gravity::init();
    for(int i=0;i<gravity::count;++i) {
        ParameterID id{key(i),1};
        if(i>=gravity::h2) {
            list.add(std::make_unique<AudioParameterFloat>(id,"Harmonic "+String(i-gravity::h2+2),
                NormalisableRange<float>(0,100,1),initial[i],AudioParameterFloatAttributes{}.withLabel("%")));
        } else {
            auto s=gravity::spec[i];
            if(i<=gravity::wave) list.add(std::make_unique<AudioParameterChoice>(id,s.label,choices(i),int(s.init)));
            else if(i>=gravity::protect) list.add(std::make_unique<AudioParameterBool>(id,s.label,s.init!=0));
            else list.add(std::make_unique<AudioParameterFloat>(id,s.label,NormalisableRange<float>(s.lo,s.hi,s.step),s.init,
                      AudioParameterFloatAttributes{}.withLabel(s.unit)));
        }
    }
    return list;
}
Gravity::Gravity():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                                   .withOutput("Output",AudioChannelSet::stereo(),true)) {
    for(int i=0;i<gravity::count;++i) raw[i]=state.getRawParameterValue(key(i));
}
gravity::Values Gravity::read() const {
    gravity::Values p{};
    for(int i=0;i<gravity::count;++i) p[i]=raw[i]->load(std::memory_order_relaxed);
    return p;
}
void Gravity::apply(const gravity::Values& values) {
    for(int i=0;i<gravity::count;++i) {
        auto* p=state.getParameter(key(i));
        const auto v=p->convertTo0to1(values[i]);
        if(p->getValue()!=v) {
            p->beginChangeGesture(); p->setValueNotifyingHost(v); p->endChangeGesture();
        }
    }
}
bool Gravity::isBusesLayoutSupported(const BusesLayout& b) const {
    auto o=b.getMainOutputChannelSet();
    return b.getMainInputChannelSet()==o && (o==AudioChannelSet::mono()||o==AudioChannelSet::stereo());
}
void Gravity::prepareToPlay(double sr,int) {
    decimation=std::max(1,int(sr/44100.));
    rate=float(sr/decimation);
    engine.prepare(sr);
    index=0; inputSum=outputSum=0;
}
void Gravity::reset() {
    engine.prepare(engine.sr);
    index=0; inputSum=outputSum=0;
}
void Gravity::processBlock(AudioBuffer<float>& b,MidiBuffer&) {
    ScopedNoDenormals noDenormals;
    if(b.getNumChannels()<1||b.getNumSamples()==0) return;
    auto* l=b.getWritePointer(0);
    auto* r=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
    engine.configure(read(),solo.load());
    float high=0;
    for(int i=0;i<b.getNumSamples();++i) {
        float a=l[i],z=r?r[i]:a;
        inputSum+=.5f*(a+z);
        engine.process(a,z);
        l[i]=a; if(r) r[i]=z;
        high=std::max(high,std::max(std::abs(a),std::abs(z)));
        outputSum+=.5f*(a+z);
        if(++index==decimation) {
            auto write=fifo.write(1);
            write.forEach([&](int j){ scope[j]={inputSum/decimation,outputSum/decimation}; });
            inputSum=outputSum=0; index=0;
        }
    }
    tracked=engine.tr.confidence>0 ? engine.tr.hz : 0;
    peak=std::max(high,peak.load()*float(std::exp(-b.getNumSamples()/(.32*engine.sr))));
}
void Gravity::getStateInformation(MemoryBlock& dest) {
    if(auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,dest);
}
void Gravity::setStateInformation(const void* data,int bytes) {
    if(auto xml=getXmlFromBinary(data,bytes); xml&&xml->hasTagName(state.state.getType().toString()))
        state.replaceState(ValueTree::fromXml(*xml));
}
AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new Gravity();}
