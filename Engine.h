#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace gravity {
enum Param { source, colour, wave, amount, even, odd, body, sub1, sub2, flex, tune,
             cutoff, gate, release, floorHz, phase, mix, output, protect, delta,
             h2, count = h2 + 31 };
struct Spec { const char *id, *label, *unit; float lo, hi, step, init; };
inline constexpr Spec spec[h2] = {
 {"source","Source","",0,2,1,0},{"colour","Colour","",0,7,1,0},{"wave","Sub wave","",0,2,1,0},
 {"amount","Harmonics","%",0,150,1,42},{"even","Even","%",0,150,1,100},
 {"odd","Odd","%",0,150,1,85},{"body","Body","%",0,100,1,0},
 {"sub1","Oct -1","%",0,100,1,0},{"sub2","Oct -2","%",0,100,1,0},
 {"flex","Flex","%",0,100,1,0},{"tune","Interval","st",-36,24,1,-7},
 {"cutoff","Low pass","Hz",55,250,1,130},{"gate","Gate","dB",-84,-18,1,-54},
 {"release","Release","ms",25,450,1,95},{"floorHz","Floor","Hz",12,45,1,20},
 {"phase","Phase","deg",-180,180,1,0},{"mix","Mix","%",0,100,1,75},
 {"output","Output","dB",-24,12,.1f,0},{"protect","Guard","",0,1,1,0},
 {"delta","Delta","",0,1,1,0}
};
using Values = std::array<float,count>;
inline Values init() {
    Values p{};
    for(int i=0;i<h2;++i) p[i]=spec[i].init;
    p[h2]=72; p[h2+1]=47; p[h2+2]=24; p[h2+3]=12; p[h2+4]=6; p[h2+5]=3;
    return p;
}
inline Values preset(int i) {
    auto p=init();
    switch(i) {
        case 1: p[colour]=1; p[body]=32; p[odd]=50; p[sub1]=18; p[output]=-1.5f; break;
        case 2: p[colour]=3; p[body]=48; p[amount]=82; p[even]=62; p[odd]=110;
                p[wave]=1; p[sub1]=22; p[output]=-3;
                for(int n=8;n<=16;++n) p[h2+n-2]=std::round(100.f/n); break;
        case 3: p[source]=1; p[colour]=2; p[body]=65; p[cutoff]=165; p[release]=48;
                p[amount]=30; p[gate]=-40; p[output]=-1; break;
        case 4: p[source]=2; p[colour]=1; p[amount]=0; p[body]=24; p[cutoff]=92;
                p[release]=145; p[mix]=55; p[output]=-.5f; break;
        case 5: p[colour]=6; p[amount]=94; p[body]=12; p[output]=-2;
                for(int n=2;n<=12;++n) p[h2+n-2]=std::round(100.f*std::exp(-.30f*std::abs(n-5))); break;
        case 6: p[colour]=4; p[flex]=25; p[tune]=-5; p[wave]=2; p[body]=40;
                p[amount]=85; p[output]=-4;
                for(int n=2;n<=32;++n) p[h2+n-2]=std::round(110.f/std::pow(float(n),.7f)); break;
        case 7: p[colour]=7; p[amount]=0; p[sub1]=44; p[sub2]=15; p[output]=-2; break;
    }
    return p;
}
constexpr double pi=3.14159265358979323846;
inline float unit(float x) { return std::clamp(x,0.f,1.f); }
inline float db(float x) { return std::pow(10.f,x*.05f); }
struct Filter {
    double b0=0,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    void set(double sr, double f, bool hp=false) {
        double w=2*pi*f/sr,c=std::cos(w), s=std::sin(w)*.70710678118, k=1/(1+s);
        b0=b2=(1+(hp?c:-c))*.5*k; b1=(hp?-2:2)*b0; a1=-2*c*k; a2=(1-s)*k;
    }
    float tick(double x) {
        double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return float(y);
    }
};

// One rising crossing per period, with hysteresis and fractional sample interpolation.
// The bus detector requires several consistent cycles before opening.
struct Tracker {
    double age=0, lastPeriod=0, sr=48000;
    float prev=0, hz=0, confidence=0, peak=0, amplitude=0;
    bool armed=false, seen=false;
    void tick(float x,float threshold,int mode,float top) {
        age+=1;
        peak=std::max(peak,std::abs(x));
        if(x < -.35f*threshold) armed=true;
        if(armed && prev<=0 && x>0) {
            double frac=x/(x-prev), period=age-frac;
            if(seen && period>=sr/top && period<=sr/24 && peak>=threshold) {
                const float f=float(sr/period);
                float diff=lastPeriod>0 ? float(std::abs(period/lastPeriod-1)):1;
                if(mode==2) confidence=diff<.055f ? std::min(1.f,confidence+.34f):0.f;
                else if(mode==1) confidence=1;
                else confidence=diff<.17f ? 1.f:.48f;
                hz=(diff<.1f && mode!=1) ? hz+.52f*(f-hz) : f;
                amplitude=peak; lastPeriod=period;
            } else { confidence=0; lastPeriod=0; }
            seen=true; age=frac; armed=false; peak=0;
        }
        if(age>sr/23 || (lastPeriod>0 && age>1.55*lastPeriod)) {
            confidence=0; lastPeriod=0;
            if(age>sr/23) seen=false;
        }
        prev=x;
    }
};

struct Engine {
    Filter hp,lp1,lp2,dc,subHP;
    Tracker tr;
    double sr=48000, cycle=0, shifted=0;
    float synthEnv=0, env=0, lock=0, smooth=0, pitch=0, envA=0, envR=0, threshold=0, ratio=0;
    float tilt=0, level=0, guardGain=1, guardRel=0, muteSpeed=0;
    int mode=0, tone=0, shape=0, solo=0;
    struct Gains {
        std::array<float,33> harmonic{};
        float s1=0,s2=0,flexible=0,angle=0,dry=1,wet=1,trim=1,bodyEven=0,bodyOdd=0;
        float guard=0;
    } goal,g;
    bool fresh=true;
    void prepare(double rate) {
        *this=Engine{};
        sr=tr.sr=rate;
        hp.set(sr,18,true); dc.set(sr,23,true);
        smooth=float(1-std::exp(-1/(sr*.005)));
        guardRel=float(1-std::exp(-1/(sr*.085)));
        muteSpeed=float(1-std::exp(-1/(sr*.003)));
    }
    static float profile(int type,int n) {
        bool e=(n%2)==0;
        switch(type) {
            case 1:return e?1.32f:.48f; // valve
            case 2:return (e?.60f:1.38f)*std::min(1.f,5.f/n);
            case 3:return e?.42f:1.65f;
            case 4:return ((n/2)%2?-1.f:1.f)*std::min(2.f,.55f+.15f*n);
            case 5:return (n%3==0?-1.f:1.f)*std::min(2.4f,.55f+.17f*n);
            case 6:return n==2?.18f:(n<8?1.45f:.65f);
            case 7:return 1.f;
            default:return std::min(1.f,4.f/n);
        }
    }
    void configure(const Values& p,int listen=0) {
        mode=int(p[source]); tone=int(p[colour]); shape=int(p[wave]); solo=listen;
        lp1.set(sr,p[cutoff]); lp2.set(sr,p[cutoff]); subHP.set(sr,p[floorHz],true);
        threshold=db(p[gate]); tilt=p[cutoff]*1.18f;
        envA=float(1-std::exp(-1/(sr*(mode==1?.001:.004))));
        envR=float(1-std::exp(-1/(sr*p[release]*.001)));
        ratio=std::exp2(p[tune]/12.f); level=p[floorHz];
        const float e=p[even]*.01f, o=p[odd]*.01f;
        float total=0;
        for(int n=2;n<=32;++n) {
            float v=profile(tone,n)*p[h2+n-2]*.01f*((n&1)?o:e);
            goal.harmonic[n]=(!solo||solo==n)?v:0;
            total+=std::abs(v);
        }
        const float norm=.006f*p[amount]/std::max(1.f,total/2.7f);
        for(int n=2;n<=32;++n) goal.harmonic[n]*=norm;
        goal.s1=solo?0:p[sub1]*.01f;
        goal.s2=solo?0:p[sub2]*.01f;
        goal.flexible=solo?0:p[flex]*.01f;
        goal.angle=p[phase]*float(pi/180.);
        goal.dry=(solo||p[delta]>.5f)?0.f:1.f;
        goal.wet=p[mix]*.01f;
        goal.trim=db(p[output]); goal.guard=p[protect];
        goal.bodyEven=solo?0:p[body]*.01f*e*profile(tone,2);
        goal.bodyOdd=solo?0:p[body]*.01f*o*profile(tone,3);
        if(fresh) {g=goal; fresh=false;}
    }
    float osc(double a) const {
        float s=float(std::sin(a));
        if(!shape) return s;
        // Finite odd series, even at the highest supported positive shift.
        float s3=3*s-4*s*s*s, s5=(2-4*s*s)*s3-s;
        return shape==1?.87f*(s-s3/9+s5/25):1.04f*(s+s3/3+s5/5);
    }
    float subVoice(float gain,float hz,double angle) const {
        return gain*unit((hz-level+2)*.5f)*osc(angle+g.angle);
    }
    void process(float &l,float &r) {
        auto glide=[this](float& a,float b){ a+=smooth*(b-a); if(std::abs(a-b)<.00001f) a=b; };
        glide(g.s1,goal.s1); glide(g.s2,goal.s2); glide(g.flexible,goal.flexible);
        glide(g.angle,goal.angle); glide(g.wet,goal.wet); glide(g.trim,goal.trim);
        glide(g.dry,goal.dry); glide(g.guard,goal.guard);
        glide(g.bodyEven,goal.bodyEven); glide(g.bodyOdd,goal.bodyOdd);
        float x=lp2.tick(lp1.tick(hp.tick(.5f*(l+r))));
        float a=std::abs(x);
        env+=(a>env?envA:envR)*(a-env);
        tr.tick(x,threshold,mode,tilt);
        // Restart the divider at the first reliable crossing after silence.
        if(lock<.0001f && tr.confidence>0) {
            pitch=tr.hz;
            cycle=shifted=0;
        }
        pitch+=muteSpeed*(tr.hz-pitch);
        lock+=muteSpeed*(tr.confidence-lock);
        double inc=pitch/sr;
        cycle+=inc; if(cycle>=4) cycle-=4;
        shifted+=inc*ratio; if(shifted>=1) shifted-=1;
        double angle=2*pi*cycle;
        float c=2*float(std::cos(angle)), prev=0, cur=float(std::sin(angle)), sum=0;
        for(int n=2;n<=32;n++) {
            float s=c*cur-prev;
            glide(g.harmonic[n],goal.harmonic[n]);
            if(n*pitch<.45*sr) sum+=g.harmonic[n]*s;
            prev=cur; cur=s;
        }
        float target=tr.confidence>0 ? tr.amplitude : 0.f;
        synthEnv+=(target>synthEnv?envA:envR)*(target-synthEnv);
        float amp=std::min(synthEnv,2.f)*lock*unit((env-.4f*threshold)/threshold);
        float low=subVoice(g.s1,pitch*.5f,angle*.5)+subVoice(g.s2,pitch*.25f,angle*.25)
                 +subVoice(g.flexible,pitch*ratio,2*pi*shifted);
        // Parallel low-band waveshaper responds even without a stable pitch.
        float t=std::min(2.f,env), y=std::clamp(x/(.025f+t),-2.f,2.f);
        float b=t*(.38f*g.bodyEven*y*y+.34f*g.bodyOdd*(std::tanh(2.2f*y)-1.12f*y));
        float wet=g.wet*(amp*sum+subHP.tick(amp*low)+dc.tick(b));
        l=g.trim*(g.dry*l+wet); r=g.trim*(g.dry*r+wet);
        float peak=std::max(std::abs(l),std::abs(r));
        guardGain=std::min(guardGain+(1-guardGain)*guardRel,.89125f/std::max(.89125f,peak));
        float safety=1+g.guard*(guardGain-1);
        l*=safety; r*=safety;
    }
};
}
