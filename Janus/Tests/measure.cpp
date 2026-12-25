// Offline numerical checks. Reports statistics only, no playback or audio files.
// c++ -std=c++17 -O3 Tests/measure.cpp -o /tmp/janus-measure && /tmp/janus-measure
#include "../Source/JanusEngine.hpp"
#include <cassert>
#include <complex>
#include <cstdio>
using namespace janus;

constexpr int sr = 48000;
using C = std::complex<double>;
void single(double k) {
    Engine e;
    e.init(1);
    const Params q{140,16,k,0.8,0,0};
    C coherence = 0, harmonics[16]{};
    double power = 0, delta = 0;
    for (int s=0; s<sr*3; ++s) {
        e.advance(q,1./sr);
        if (s < sr) continue;
        const Pair v=e.phase[0];
        const double waveValue = wave(v,q.shape);
        assert(std::abs(waveValue) <= 1.000001);
        coherence += std::polar(1., v.b-v.a);
        delta += q.spread - 2*k*std::sin(v.b-v.a);
        power += waveValue*waveValue;
        const C z=std::polar(1., -tau*140*s/sr);
        C w=z;
        for (auto& h:harmonics) {h+=waveValue*w; w*=z;}
    }
    const double n = 2*sr;
    double upper=0;
    for(int h=2;h<16;++h) upper+=2*std::norm(harmonics[h]/n);
    const bool locked=k>q.spread/2;
    if(locked) {
        assert(std::abs(std::arg(coherence) - std::asin(8/k)) < 1e-5);
        assert(upper > .003);
    } else {
        assert(std::abs(delta/n-std::sqrt(256-4*k*k)) < 0.5);
    }
    std::printf("K=%5.2f  slip=%5.2f/s PLV=%.3f rms=%.4f", k,delta/n,
        std::abs(coherence)/n,std::sqrt(power/n));
    if(locked) std::printf(" angle=%.2f deg  H3-H16=%.2f%%",
        360*std::arg(coherence)/tau,100*upper*n/power);
    std::puts("");
}

// A strong external link can connect the two sides of one pair to
// different groups. Measuring pair centers alone would hide this split.
void split() {
    Engine e; e.init(4);
    for (double k : {20.,7.6,20.}) {
        Params q{140,16,k,0.8,18,8};
        double mean[8]{};
        for(int s=0; s<10*sr; ++s) {
            e.advance(q,1./sr);
            if (s < 2*sr) continue;
            Pair v[4]; e.rates(e.phase,v,q);
            for(int i=0;i<4;++i) {
                mean[2*i]+=v[i].a/(8*sr);
                mean[2*i+1]+=v[i].b/(8*sr);
            }
        }
        std::printf("L=18 K=%.1f  phase velocities", k);
        for(double f:mean) std::printf(" %.2f", f);
        std::puts("");
        const double gap=std::abs(mean[7]-mean[6]);
        if (k==20) assert(gap<1e-5);
        else assert(gap>4.5 && gap<5.2);
    }
}

int main() {
    for(double k : {0.,5.,7.6,8.5,14.}) single(k);
    Engine e; e.init(4);
    for(double link : {0.,8.,12.,12.5,18.,12.5,12.,8.,0.}) {
        const Params q{140,16,20,0.8,link,8};
        C r[4]{};
        double means[4]{};
        for(int s=0;s<3*sr;++s) {
            e.advance(q,1./sr);
            if(s<sr) continue;
            Pair v[4]; e.rates(e.phase,v,q);
            double center=0;
            for(int i=0;i<4;++i) {
                center+=(v[i].a+v[i].b)/8;
                means[i]+=(v[i].a+v[i].b)/(4*sr);
                r[i]+=std::polar(1.,e.phase[(i+1)%4].a-e.phase[i].b);
            }
            assert(std::abs(center-q.freq)<1e-9);
        }
        int close=0;
        std::printf("L=%4.1f  centers",link);
        for(double mean:means) std::printf(" %6.2f",mean);
        std::printf("   PLV");
        for(C c:r) {
            const double plv=std::abs(c)/(2*sr);
            if(plv>0.9) ++close;
            std::printf(" %.3f",plv);
        }
        if(link==0) assert(close==0);
        if(link==8) assert(close==2);
        if(link>=12.5) assert(close==4);
        std::puts("");
    }
    split();
}
