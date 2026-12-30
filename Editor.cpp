#include "Plugin.h"
#include <juce_dsp/juce_dsp.h>
using namespace juce;
namespace gr = gravity;
namespace {
const Colour ink(0xff101518), panel(0xff1a2125), field(0xff0a1013), line(0xff303b40),
    ivory(0xfff0f3ea), grey(0xff9babb0), mint(0xff64ebc8), amber(0xffffb36a),
    coral(0xffff726c), violet(0xffbbadff);
void txt(Graphics& g, String t, Rectangle<int> r, float size, Colour c, int align=Justification::centred, bool bold=false) {
    g.setColour(c);
    g.setFont(Font(FontOptions(size,bold?Font::bold:Font::plain)));
    g.drawText(t,r,Justification(align),false);
}
void card(Graphics& g,Rectangle<int> r,Colour c,float radius=8) {
    g.setColour(c); g.fillRoundedRectangle(r.toFloat(),radius);
}
struct Style final:LookAndFeel_V4 {
    Style() {
        setColour(ComboBox::textColourId,ivory); setColour(PopupMenu::backgroundColourId,panel);
        setColour(PopupMenu::textColourId,ivory); setColour(PopupMenu::highlightedBackgroundColourId,mint);
        setColour(PopupMenu::highlightedTextColourId,ink);
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down) override {
        auto c=b.getToggleState()?b.findColour(TextButton::buttonOnColourId):b.findColour(TextButton::buttonColourId);
        card(g,b.getLocalBounds(),c.brighter(down?.18f:(over?.09f:0.f)),5);
    }
    Font getTextButtonFont(TextButton&,int h) override {return Font(FontOptions(h<26?12.f:14.f,Font::bold));}
    Font getComboBoxFont(ComboBox&) override {return Font(FontOptions(15.f,Font::bold));}
    void positionComboBoxText(ComboBox& b,Label& l) override {
        l.setBounds(9,0,b.getWidth()-31,b.getHeight()); l.setFont(getComboBoxFont(b));
    }
    void drawComboBox(Graphics& g,int w,int h,bool,int,int,int,int,ComboBox& b) override {
        card(g,{0,0,w,h},b.isMouseOver(true)?line.brighter(.06f):line,5);
        Path arrow; arrow.startNewSubPath(w-21,h*.5f-2); arrow.lineTo(w-16,h*.5f+3); arrow.lineTo(w-11,h*.5f-2);
        g.setColour(grey); g.strokePath(arrow,PathStrokeType(1.7f));
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float lo,float hi,Slider& s) override {
        auto c=s.findColour(Slider::rotarySliderFillColourId);
        float cx=x+w*.5f,cy=y+h*.5f+2,r=std::min(w,h)*.5f-5, a=lo+pos*(hi-lo);
        auto arc=[&](float start,float end,Colour col,float width) {
            Path p; p.addCentredArc(cx,cy,r,r,0,start,end,true); g.setColour(col);
            g.strokePath(p,PathStrokeType(width,PathStrokeType::curved,PathStrokeType::rounded));
        };
        arc(lo,hi,line.brighter(.1f),3.7f);
        float zero=s.getMinimum()<0?lo+float(s.valueToProportionOfLength(0))*(hi-lo):lo;
        arc(std::min(a,zero),std::max(a,zero),c,3.7f);
        r-=5;
        g.setColour(Colours::black.withAlpha(.44f)); g.fillEllipse(cx-r-1,cy-r+1,r*2+2,r*2+2);
        g.setGradientFill(ColourGradient(s.isMouseOverOrDragging()?Colour(0xff526469):Colour(0xff3d494e),cx,cy-r,
                                         Colour(0xff1b2226),cx,cy+r,false));
        g.fillEllipse(cx-r,cy-r,r*2,r*2);
        g.setColour(c); g.drawLine(cx+std::sin(a)*(r*.53f),cy-std::cos(a)*(r*.53f),
                                   cx+std::sin(a)*(r-2),cy-std::cos(a)*(r-2),3);
    }
    int getSliderThumbRadius(Slider&) override {return 4;}
    void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,Slider::SliderStyle,Slider& s) override {
        auto c=s.findColour(Slider::trackColourId);
        int px=x+(w-16)/2, py=int(pos);
        card(g,{px,y,16,h},panel,3);
        if(h+y>py) card(g,{px,py,16,h+y-py},c.withAlpha(s.isMouseOverOrDragging()?.96f:.75f),2);
        card(g,{px-2,py-2,20,4},c,1.5f);
    }
};

struct Spectrum {
    static constexpr int N=16384;
    dsp::FFT fft{14};
    float ring[2][N]{}, data[2][2*N]{}, window[N]{};
    int cursor=0;
    Spectrum() {
        for(int i=0;i<N;++i) window[i]=float(.5-.5*std::cos(2*gr::pi*i/N));
    }
    void poll(Gravity& fx) {
        int n=fx.fifo.getNumReady();
        auto read=fx.fifo.read(n);
        read.forEach([&](int i) {
            ring[0][cursor]=fx.scope[i].in; ring[1][cursor]=fx.scope[i].out;
            cursor=(cursor+1)%N;
        });
        if(!n) return;
        for(int ch=0;ch<2;ch++) {
            for(int i=0;i<N;++i) data[ch][i]=ring[ch][(i+cursor)%N]*window[i];
            fft.performFrequencyOnlyForwardTransform(data[ch],true);
        }
    }
    void draw(Graphics& g,float sr) {
        constexpr int left=65,right=933,top=118,bottom=260;
        auto mapX=[](float f){return 65+868.f*std::log(f/15.f)/std::log(4000.f/15.f);};
        for(int db=0;db<=72;db+=18) {
            int y=top+db*(bottom-top)/72;
            g.setColour(line.withAlpha(.65f));g.drawHorizontalLine(y,left,right);
            txt(g,String(-db),{24,y-9,32,18},12,grey,Justification::centredRight);
        }
        for(int f:{20,30,50,80,120,200,350,500,800,1000,1500,2000,3000,4000}) {
            int x=int(mapX(float(f)));
            g.setColour(line.withAlpha(.6f)); g.drawVerticalLine(x,top,bottom);
            txt(g,f>=1000?String(f*.001,f==1500?1:0)+"k":String(f),{x-19,bottom+5,38,18},12,grey);
        }
        for(int ch:{1,0}) {
            Path trace;
            for(int i=left;i<=right;++i) {
                float bin=15.f*std::pow(4000.f/15.f,(i-left)/868.f)*N/sr;
                int j=jlimit(1,N/2-2,int(bin));
                float a=jmap(bin-j,data[ch][j],data[ch][j+1]);
                float d=Decibels::gainToDecibels(a*(4.f/N),-72.f);
                float y=bottom-gr::unit((d+72)/72)*(bottom-top);
                if(i==left) trace.startNewSubPath(float(i),y); else trace.lineTo(float(i),y);
            }
            Colour c=ch==1?mint:amber;
            g.setColour(c); g.strokePath(trace,PathStrokeType(ch==1?2.4f:1.35f));
            trace.lineTo(right,bottom); trace.lineTo(left,bottom); trace.closeSubPath();
            g.setGradientFill(ColourGradient(c.withAlpha(ch==1?.34f:.12f),0,top,c.withAlpha(.01f),0,bottom,false));
            g.fillPath(trace);
        }
    }
};
class Editor final:public AudioProcessorEditor, private Timer {
    Gravity& fx;
    Style style;
    Component canvas;
    Spectrum scope;
    std::array<Slider,gr::count> knob;
    std::array<ComboBox,3> menu;
    std::array<TextButton,31> audition;
    TextButton basic,advanced,a,b,copy,clear,restore,guard,delta;
    ComboBox presets;
    std::array<std::unique_ptr<Gravity::APVTS::SliderAttachment>,gr::count> sa;
    std::array<std::unique_ptr<Gravity::APVTS::ComboBoxAttachment>,3> ca;
    std::unique_ptr<Gravity::APVTS::ButtonAttachment> ga,da;
    gr::Values other;
    bool adv=false,isB=false;
    Colour accent(int i) const {
        if(i>=gr::h2) return (i-gr::h2)%2==0?mint:violet;
        if(i==gr::odd) return violet;
        if((i>=gr::sub1&&i<=gr::tune)||i==gr::phase||i==gr::floorHz) return amber;
        return mint;
    }
    void button(TextButton& t,String label, Rectangle<int> bounds,Colour c) {
        canvas.addAndMakeVisible(t); t.setBounds(bounds); t.setButtonText(label);
        t.setColour(TextButton::buttonColourId,line); t.setColour(TextButton::buttonOnColourId,c);
        t.setColour(TextButton::textColourOffId,ivory); t.setColour(TextButton::textColourOnId,ink);
    }
    void switchView(bool toAdv) {
        adv=toAdv;
        basic.setToggleState(!adv,dontSendNotification); advanced.setToggleState(adv,dontSendNotification);
        clear.setVisible(adv); restore.setVisible(adv);
        for(int k=0;k<31;++k) {knob[gr::h2+k].setVisible(adv);audition[k].setVisible(adv);}
        solo(0); repaint();
    }
    void solo(int h) {
        fx.solo=h;
        for(int k=0;k<31;k++) audition[k].setToggleState(k+2==h,dontSendNotification);
    }
    void toggleMemory(bool chooseB) {
        if(chooseB!=isB) {
            auto current=fx.read(); fx.apply(other); other=current;
            presets.setSelectedId(0,dontSendNotification);
            solo(0);
        }
        isB=chooseB;
        a.setToggleState(!chooseB,dontSendNotification); b.setToggleState(chooseB,dontSendNotification);
        copy.setButtonText(isB?"B > A":"A > B");
    }
    void bank(bool resetBank) {
        auto p=fx.read(); auto defaults=gr::init();
        for(int i=gr::h2;i<gr::count;++i) p[i]=resetBank?defaults[i]:0;
        fx.apply(p); solo(0);
    }
public:
    explicit Editor(Gravity& owner):AudioProcessorEditor(owner),fx(owner),other(fx.read()) {
        setLookAndFeel(&style);
        addAndMakeVisible(canvas); canvas.setSize(1000,616);
        presets.addItemList({"01    Clean lift","02    Warm 808","03    Garage bite","04    Kick focus",
                             "05    Mix bus","06    Phone speaker","07    Folded fifth","08    Deep octaves"},1);
        presets.setTextWhenNothingSelected("Load preset");
        for(int i=0;i<8;i++) if(fx.read()==gr::preset(i)) presets.setSelectedId(i+1,dontSendNotification); presets.setBounds(290,16,220,34);
        canvas.addAndMakeVisible(presets);
        presets.onChange=[this]{
            int i=presets.getSelectedId()-1;
            if(i>=0) {fx.apply(gr::preset(i)); solo(0);}
        };
        button(a,"A",{530,16,34,34},ivory); button(b,"B",{567,16,34,34},ivory); button(copy,"A > B",{605,16,62,34},ivory);
        a.onClick=[this]{toggleMemory(false);}; b.onClick=[this]{toggleMemory(true);};
        copy.onClick=[this]{other=fx.read();}; toggleMemory(false);
        button(basic,"Basic",{782,16,76,34},mint); button(advanced,"Advanced",{862,16,116,34},mint);
        basic.onClick=[this]{switchView(false);}; advanced.onClick=[this]{switchView(true);};
        button(clear,"Zero",{804,78,70,25},amber); button(restore,"Reset",{880,78,78,25},mint);
        clear.onClick=[this]{bank(false);}; restore.onClick=[this]{bank(true);};
        for(int i=0;i<3;i++) {
            auto& m=menu[i]; canvas.addAndMakeVisible(m); m.addItemList(Gravity::choices(i),1);
            m.setBounds(100+241*i,313,151,32);
            ca[i]=std::make_unique<Gravity::APVTS::ComboBoxAttachment>(fx.state,Gravity::key(i),m);
        }
        button(delta,"Delta",{776,313,95,32},amber); button(guard,"Guard",{879,313,96,32},mint);
        delta.setClickingTogglesState(true); guard.setClickingTogglesState(true);
        ga=std::make_unique<Gravity::APVTS::ButtonAttachment>(fx.state,"protect",guard);
        da=std::make_unique<Gravity::APVTS::ButtonAttachment>(fx.state,"delta",delta);
        auto initial=gr::init();
        for(int i=gr::amount;i<gr::count;++i) {
            if(i==gr::protect||i==gr::delta)continue;
            auto& s=knob[i];
            canvas.addAndMakeVisible(s);
            s.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            s.setName(i>=gr::h2?"H"+String(i-gr::h2+2):String(gr::spec[i].label));
            if(i>=gr::h2) {
                int k=i-gr::h2; s.setSliderStyle(Slider::LinearVertical);
                s.setBounds(36+30*k,112,28,139);
                s.setColour(Slider::trackColourId,accent(i));
                button(audition[k],String(k+2),{37+30*k,257,26,23},accent(i));
                audition[k].onClick=[this,k]{solo(fx.solo==k+2?0:k+2);};
            } else {
                int k=i-gr::amount;
                s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
                s.setBounds(37+121*(k%8),381+113*(k/8),78,72);
                s.setColour(Slider::rotarySliderFillColourId,accent(i));
                s.setMouseDragSensitivity(200);
            }
            sa[i]=std::make_unique<Gravity::APVTS::SliderAttachment>(fx.state,Gravity::key(i),s);
            s.setDoubleClickReturnValue(true,initial[i]);
        }
        switchView(false);
        setResizable(true,true); setResizeLimits(750,462,1600,986);
        if(auto* c=getConstrainer()) c->setFixedAspectRatio(1000./616.);
        setSize(1000,616); startTimerHz(25);
    }
    ~Editor() override {stopTimer(); fx.solo=0; setLookAndFeel(nullptr);}
    void resized() override {canvas.setTransform(AffineTransform::scale(getWidth()/1000.f,getHeight()/616.f));}
    void timerCallback() override {
        scope.poll(fx);
        const auto values=fx.read();
        int id=0;
        for(int i=0;i<8;++i) {
            auto pr=gr::preset(i);
            if(std::equal(pr.begin(),pr.end(),values.begin(),[](float x,float y){return std::abs(x-y)<.001f;})) id=i+1;
        }
        if(presets.getSelectedId()!=id) presets.setSelectedId(id,dontSendNotification);
        repaint();
    }
    void paint(Graphics& g) override {
        g.fillAll(ink);g.addTransform(AffineTransform::scale(getWidth()/1000.f,getHeight()/616.f));
        for(int i=0;i<5;i++) {
            Path p; p.addEllipse(20.f+i*2,16.f+i*4,45.f-4*i,15.f);
            p.applyTransform(AffineTransform::rotation(-.46f,42,32));g.setColour(mint);g.strokePath(p,PathStrokeType(1.6f));
        }
        txt(g,"G R A V I T Y",{78,9,180,28},23,ivory,Justification::centredLeft,true);
        txt(g,"JULAS AUDIO    /    BASS ENHANCER",{79,34,206,19},10.8f,grey,Justification::centredLeft,true);
        card(g,{16,65,968,231},field,10);
        if(!adv) {
            txt(g,"SPECTRUM    /    MID",{38,78,150,22},13,ivory,Justification::centredLeft,true);
            txt(g,"INPUT",{195,78,54,22},12,amber,Justification::centred,true);
            txt(g,"OUTPUT",{253,78,62,22},12,mint,Justification::centred,true);
            float hz=fx.tracked;
            txt(g,hz>0?"PITCH     "+String(hz,1)+" Hz":"PITCH     -- Hz",{741,78,204,22},15,hz>0?mint:grey,Justification::centredRight,true);
            scope.draw(g,fx.rate);
        } else {
            txt(g,"PARTIALS",{38,78,93,24},14,ivory,Justification::centredLeft,true);
            txt(g,"EVEN",{133,78,50,24},12,mint,Justification::centred,true);
            txt(g,"ODD",{184,78,40,24},12,violet,Justification::centred,true);
            int h=fx.solo;
            String detail=h>0?"Solo   H"+String(h)+"    /    click the number again to exit":"Drag to shape   /   click a number to solo";
            for(int k=0;k<31;++k) if(knob[gr::h2+k].isMouseOverOrDragging()) {
                detail="H"+String(k+2)+"     "+String(knob[gr::h2+k].getValue(),0)+" %";
                if(fx.tracked>0) detail+="     /     "+String((k+2)*fx.tracked.load(),1)+" Hz";
            }
            txt(g,detail,{250,78,510,24},15,h>0?amber:grey);
        }
        for(int i=0;i<3;++i) txt(g,String(gr::spec[i].label).toUpperCase(),{11+i*241,313,90,32},12,grey,Justification::centred,true);
        card(g,{16,360,479,111},panel); card(g,{500,360,484,111},panel);
        card(g,{16,475,968,111},panel);
        for(int i=gr::amount;i<=gr::output;i++) {
            auto r=knob[i].getBounds(); auto& d=gr::spec[i];
            txt(g,d.label,{r.getCentreX()-57,r.getY()-19,114,22},15,ivory,Justification::centred,true);
            txt(g,String(knob[i].getValue(),i==gr::output?1:0)+" "+d.unit,{r.getCentreX()-57,r.getBottom()-5,114,22},14,accent(i),Justification::centred,true);
        }
        float db=Decibels::gainToDecibels(fx.peak.load(),-72.f);
        txt(g,"Peak",{872,475,100,24},15,ivory,Justification::centred,true);
        for(int i=0;i<15;i++) {
            float t=-42+3*i;
            card(g,{878+6*i,518,4,27},db>t?(t>=0?coral:t>=-6?amber:mint):line,1);
        }
        txt(g,db<=-72?"-- dBFS":String(db,1)+" dBFS",{863,562,118,22},14,db>0?coral:grey,Justification::centred,true);
        String help="Double-click to reset   /   Shift-drag for precision";
        if(fx.solo>0)help="SOLO   H"+String(fx.solo.load())+"   /   click the number again to exit";
        else if(delta.getToggleState())help="DELTA   /   added signal only";
        else if(menu[0].getSelectedId()==3)help="BUS   /   Use Body for mixes. Pitched voices wait for a stable note.";
        else if(knob[gr::tune].isMouseOverOrDragging()) help="Interval transposes the Flex voice. Turn up Flex to hear it.";
        else if(knob[gr::floorHz].isMouseOverOrDragging())help="Floor fades out sub voices below the selected frequency.";
        else if(knob[gr::body].isMouseOverOrDragging())help="Body adds parallel low-band saturation without pitch tracking.";
        txt(g,help,{24,588,810,25},13,fx.solo>0||delta.getToggleState()?amber:grey,Justification::centredLeft);
        txt(g,"0.1.0",{889,588,78,25},12,grey,Justification::centredRight);
    }
};
}
AudioProcessorEditor* Gravity::createEditor(){return new Editor(*this);}
