#include "Plugin.h"
#include <iostream>
using namespace juce;
int main() {
    ScopedJuceInitialiser_GUI gui;
    Gravity fx;
    fx.setRateAndBufferSizeDetails(48000,128);
    fx.prepareToPlay(48000,128);
    std::unique_ptr<AudioProcessorEditor> editor(fx.createEditor());
    if(!editor)return 1;
    auto save=[&](String path) {
        auto img=editor->createComponentSnapshot(editor->getLocalBounds());
        auto file=File::getCurrentWorkingDirectory().getChildFile(path);
        FileOutputStream stream(file);
        stream.setPosition(0);stream.truncate();
        return PNGImageFormat().writeImageToStream(img,stream);
    };
    AudioBuffer<float> block(2,128); MidiBuffer midi;
    fx.apply(gravity::preset(2));
    MemoryBlock state; fx.getStateInformation(state);
    fx.apply(gravity::init()); fx.setStateInformation(state.getData(),int(state.getSize()));
    auto v=fx.read();
    for(int i=0;i<gravity::count;++i) if(std::abs(v[i]-gravity::preset(2)[i])>.501) return 2;
    for(int j=0;j<320;j++) {
        for(int i=0;i<128;i++) {
            double a=2*gravity::pi*(i+j*128)*62/48000;
            float x=.37f*std::sin(a)+.045f*std::sin(a*3)+.008f*std::sin(a*7);
            block.setSample(0,i,x);block.setSample(1,i,x);
        }
        fx.processBlock(block,midi);
        if(j%24==23) {
            Thread::sleep(45); Timer::callPendingTimersSynchronously();
        }
    }
    if(!save("Gravity-Basic.png"))return 3;
    auto click=[&](String label) {
        for(auto* c:editor->getChildComponent(0)->getChildren())
            if(auto* t=dynamic_cast<TextButton*>(c);t&&t->getButtonText()==label) {t->onClick();return true;}
        return false;
    };
    if(!click("Advanced")||!save("Gravity-Advanced.png"))return 4;
    if(!click("32")||fx.solo.load()!=32||!click("Basic")||fx.solo.load()!=0) return 5;
    if(!click("B")||fx.read()[gravity::amount]!=42||!click("A")||fx.read()[gravity::amount]!=82) return 6;
    fx.releaseResources();
    std::cout<<"Editor, state, solo and A/B OK\n";
}
