#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

class Gravity final : public juce::AudioProcessor {
public:
    using APVTS=juce::AudioProcessorValueTreeState;
    static juce::String key(int i) { return i<gravity::h2 ? juce::String(gravity::spec[i].id) : "h"+juce::String(i-gravity::h2+2); }
    static juce::StringArray choices(int i) {
        switch(i) {
        case gravity::source: return {"Bass","Kick","Bus"};
        case gravity::colour: return {"Clean","Valve","Tape","Bite","Fold","Edge","Phone","Custom"};
        default: return {"Sine","Triangle","Square"};
        }
    }
    static APVTS::ParameterLayout layout();
    Gravity();
    const juce::String getName() const override { return "Gravity"; }
    double getTailLengthSeconds() const override { return .55; }
    bool acceptsMidi() const override {return false;}
    bool producesMidi() const override {return false;}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override {return {};}
    void changeProgramName(int,const juce::String&) override {}
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    gravity::Values read() const;
    void apply(const gravity::Values&);
    APVTS state{*this,nullptr,"Gravity",layout()};
    std::atomic<int> solo{0};
    std::atomic<float> tracked{0}, rate{48000}, peak{0};
    struct Point {float in,out;};
    std::array<Point,32768> scope{};
    juce::AbstractFifo fifo{32768};
private:
    std::array<std::atomic<float>*,gravity::count> raw{};
    gravity::Engine engine;
    int decimation=1, index=0;
    float inputSum=0,outputSum=0;
};
