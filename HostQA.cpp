#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
using namespace juce;
int main(int argc,char** argv) {
    ScopedJuceInitialiser_GUI gui;
    if(argc!=2) return 1;
    VST3PluginFormat format;
    OwnedArray<PluginDescription> desc;
    format.findAllTypesForFile(desc,argv[1]);
    if(desc.isEmpty()) {std::cerr<<"No VST3 effect found\n";return 2;}
    String error;
    auto fx=format.createInstanceFromDescription(*desc[0],48000,128,error);
    if(!fx) {std::cerr<<error<<"\n";return 3;}
    std::cout<<fx->getName()<<" : "<<fx->getParameters().size()<<" parameters\n";
    fx->setRateAndBufferSizeDetails(48000,128);
    fx->prepareToPlay(48000,128);
    AudioBuffer<float> data(2,128); MidiBuffer midi;
    double h2=0,h2s=0;
    for(int j=0;j<750;j++) {
        for(int i=0;i<128;i++) {
            float s=.25f*std::sin(2*juce::MathConstants<double>::pi*(128*j+i)*60/48000);
            data.setSample(0,i,s);data.setSample(1,i,s);
        }
        fx->processBlock(data,midi);
        if(j>=375) for(int i=0;i<128;i++) {
            double a=2*juce::MathConstants<double>::pi*(128*j+i)*120/48000;
            h2+=data.getSample(0,i)*std::cos(a);h2s+=data.getSample(0,i)*std::sin(a);
        }
    }
    double v=std::hypot(h2,h2s)/24000;
    std::cout<<"60 Hz input -> 120 Hz amplitude "<<v<<"\n";
    MemoryBlock state; fx->getStateInformation(state);
    fx->setStateInformation(state.getData(),int(state.getSize()));
    fx->releaseResources();
    return v>.01&&v<.10&&state.getSize()>0&&fx->hasEditor()?0:4;
}
