#include "Engine.h"
#include <iostream>
#include <vector>
#include <stdexcept>
using namespace gravity;
static void check(bool b, const char* what) {if(!b) throw std::runtime_error(what);}
static std::vector<float> run(Values p,int rate, float f,int solo=0) {
    Engine e; e.prepare(rate); e.configure(p,solo);
    std::vector<float> result(rate);
    for(int i=0;i<2*rate;++i) {
        float l=.4f*std::sin(2*pi*f*i/rate), r=l;
        e.process(l,r);
        check(std::isfinite(l)&&l==r,"bad sample");
        if(i>=rate) result[i-rate]=l;
    }
    check(std::abs(e.tr.hz-f)<.05,"Pitch detection");
    return result;
}
static float magnitude(const std::vector<float>& buffer,double f) {
    double c=0,s=0;
    for(size_t n=0;n<buffer.size();++n) {
        double a=2*pi*f*n/buffer.size();
        s+=buffer[n]*std::sin(a); c+=buffer[n]*std::cos(a);
    }
    return float(2*std::hypot(c,s)/buffer.size());
}
int main() {
    for(int sr:{44100,48000,96000}) {
        Values p=init(); p[delta]=1; p[mix]=100; p[amount]=100; p[colour]=7;
        p[odd]=100; p[floorHz]=16;
        for(int n=2;n<=32;++n) {
            p=init(); p[delta]=1; p[mix]=100; p[amount]=100; p[colour]=7;
            p[odd]=100; p[floorHz]=16; p[h2+n-2]=100;
            auto v=run(p,sr,80,n);
            float peak=magnitude(v,80*n);
            std::cout<<sr<<" Hz, H"<<n<<": "<<peak<<" at "<<80*n<<" Hz\n";
            check(peak>.035f&&magnitude(v,80)<.0002,"isolated partial");
        }
        p[amount]=0;
        for(auto id:{sub1,sub2,flex}) {
            p[id]=75; p[tune]=-5;
            double f=id==sub1?40:id==sub2?20:80*std::exp2(-5./12);
            auto v=run(p,sr,80);
            std::cout<<"Sub "<<f<<" Hz = "<<magnitude(v,f)<<"\n";
            check(magnitude(v,f)>.12&&magnitude(v,80)<.006,"sub voice");
            p[id]=0;
        }
        p[sub2]=80; p[floorHz]=23;
        check(magnitude(run(p,sr,80),20)<1e-5,"floor");
        Engine e; e.prepare(sr); p=init(); p[mix]=0; e.configure(p);
        for(int i=0;i<sr;++i) {
            float l=std::sin(.008*i),r=.8f*l, a=l,b=r;
            e.process(l,r); check(l==a && r==b,"dry null");
        }
        for(int j=0;j<8;++j) {
            p=preset(j); p[protect]=1; p[output]=12; e.prepare(sr); e.configure(p);
            for(int i=0;i<sr;++i) {
                float l=1.6f*std::sin(.01*i),r=.3f*l,a=l-r;
                e.process(l,r);
                check(std::abs(l)<=.89126f&&std::abs(r)<=.89126f,"guard");
                (void)a;
            }
        }
        p=preset(4); p[delta]=1;
        check(magnitude(run(p,sr,60),120)>.001,"bus body");
        e.prepare(sr); e.configure(init());
        for(int i=0;i<sr;++i) {
            float l=0,r=0; e.process(l,r); check(l==0 && r==0,"silence");
        }
    }
    std::cout<<"Passed\n";
}
