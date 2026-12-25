// Compare the single-agent motion and classic modes. Pure numeric tests.
// c++ -std=c++17 -O3 Tests/motion.cpp -o /tmp/janus-motion && /tmp/janus-motion
#include "../Source/JanusEngine.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace janus;

constexpr int sr = 48000, lag = 2*sr/5, duration = 6*sr;
constexpr double dt = 1./sr;

double recurrence(double motion) {
    Engine e; e.init(1);
    const Params q{140,16,7.6,.8,5,1,0,.2,.65,motion};
    std::vector<double> history(lag);
    double cross=0, left=0, right=0, radius=0, r2=0, c=0, c2=0, energy=0;
    for (int s=-2*sr;s<duration;++s) {
        const double x=e.signal(q,dt);
        assert(std::isfinite(x) && std::abs(x)<=1.);
        if (s>=0) {
            const Pair xy=e.xy();
            const double r=std::hypot(xy.a,xy.b);
            Pair v[1]; e.rates(e.phase,v,q);
            const double hz=(v[0].a+v[0].b)/2.;
            radius+=r; r2+=r*r; c+=hz; c2+=hz*hz; energy+=x*x;
            if (s>=lag) {
                const double prev=history[s%lag];
                cross+=prev*x; left+=prev*prev; right+=x*x;
            }
            history[s%lag]=x;
        }
        e.advance(q,dt);
    }
    const double corr=cross/std::sqrt(left*right);
    const auto sd=[](double sum,double ss) {
        return std::sqrt(std::max(0.,ss/duration-(sum/duration)*(sum/duration)));
    };
    std::printf("motion=%.2f r400=%.6f centerSD=%.4f Hz radiusSD=%.4f RMS=%.4f\n",
        motion,corr,sd(c,c2),sd(radius,r2),std::sqrt(energy/duration));
    assert(energy>duration*0.01);
    if (motion==0) assert(sd(c,c2)<1e-4);
    if (motion==0.75) assert(sd(c,c2)>2.);
    return corr;
}

int main() {
    assert(recurrence(0)>.99);
    assert(std::abs(recurrence(.75))<.2);
    // Compare each diagnostic with its solo path and ensure timbre choices
    // do not enter the oscillator equations. Counts change without resetting.
    for (const double rate : {750.,44100.,48000.,96000.}) {
        Engine e{}, other{}; e.init(1); other.init(1);
        for (int count : {1,8,16,4,1}) {
            const Pair first=e.phase[0];
            const Return mem=e.memory[0];
            e.resize(count); other.resize(count);
            assert(first.a==e.phase[0].a && first.b==e.phase[0].b);
            assert(mem.travel==e.memory[0].travel && mem.x==e.memory[0].x && mem.y==e.memory[0].y);
            for (int t=0;t<4096;++t) {
                const double f=rate==750. ? .3 : (count==4 ? 1000. : 140.);
                Params p{f,16,7.6,.8,5,1,.1,0,.65,.75}, y=p;
                y.shape=0; y.additive=1;
                const double a=e.signal(p,1./rate), b=other.signal(y,1./rate);
                assert(std::isfinite(a) && std::abs(a)<=1. && std::isfinite(b) && std::abs(b)<=1.);
                if(count==1) assert(std::abs(b-other.xy().b)<1e-12);
                const int i=t%count;
                assert(e.agentWave(i,p)==e.signal(p,1./rate,i+1));
                e.advance(p,1./rate); other.advance(y,1./rate);
                assert(e.phase[i].a==other.phase[i].a && e.phase[i].b==other.phase[i].b);
            }
        }
    }
    Engine rest; rest.init(1);
    Params still{0,0,0,1,0,0,0,0,1,1};
    for(int s=0;s<100;++s) {
        assert(rest.signal(still,dt)==0.);
        rest.advance(still,dt);
    }
    std::puts("JANUS_MOTION_OK");
}
