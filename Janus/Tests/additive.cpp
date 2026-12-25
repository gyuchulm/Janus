// Test the same solver and readouts as the plugin, at 48 kHz. Statistics only.
// c++ -std=c++17 -O3 Tests/additive.cpp -o /tmp/janus-add && /tmp/janus-add
#include "../Source/JanusEngine.hpp"
#include <cassert>
#include <complex>
#include <cstdio>
using namespace janus;

constexpr int sr = 48000;
constexpr double dt = 1./sr;
using C = std::complex<double>;

void bank(int n, double k, std::initializer_list<double> links) {
    Engine e; e.init(n);
    for(double l : links) {
        const Params p{140,16,k,0.8,l,6,0,1,0.65};
        double means[capacity]{}, energy=0, peak=0, lost=0;
        C bins[capacity]{};
        for(int s=0; s<sr*3; ++s) {
            e.advance(p,dt);
            if(s<sr) continue;
            Pair velocity[capacity]; e.rates(e.phase,velocity,p);
            const double x=e.signal(p,dt);
            assert(std::isfinite(x) && std::abs(x)<=1);
            energy+=x*x;
            peak=std::max(peak,std::abs(x));
            // Fourier projection on exact integer multiples of the center.
            C f=std::polar(1.,-tau*140*s/sr), z=f;
            double totalWeight=0, mix=0;
            for(int i=0;i<n;++i) {
                means[i]+=(velocity[i].a+velocity[i].b)/(4*sr);
                bins[i]+=z*x; z*=f;
                const double weight=std::pow(i+1.,-p.tilt);
                totalWeight+=weight;
                mix+=weight*partial(e.phase[i],velocity[i],i+1,dt);
            }
            lost=std::max(lost,std::abs(x-mix/totalWeight));
        }
        assert(lost<1e-10);
        double exact=0;
        for(int i=0;i<n;++i) exact+=2*std::norm(bins[i])/(2*sr);
        const double range=*std::max_element(means,means+n)-*std::min_element(means,means+n);
        printf("%2d L=%4.1f  centerRange=%7.4f  H1..H%d=%8.4f%%  RMS=%.4f peak=%.4f last=%.3f Hz\n",
            n,l,range,n,100*exact/energy,std::sqrt(energy/(2*sr)),peak,n*means[n-1]);
        if (l==0) assert(range>10 && exact/energy<0.05);
        if (l>=n*3) {
            assert(range<0.01 && exact/energy>0.999);
            for (int i=0;i<n;++i) assert(std::abs(bins[i])/(2*sr)>0.001);
        }
    }
}

void single() {
    for(double k : {5.,7.6,7.98,8.5,14.}) {
        Engine e; e.init(1);
        const Params p{140,16,k,0.8,0,0,0.5,1,1};
        double mean=0, slip=0;
        for (int s=0;s<9*sr;++s) {
            e.advance(p,dt);
            if (s<sr) continue;
            Pair v[1];e.rates(e.phase,v,p);
            mean+=(v[0].a+v[0].b)/(16*sr);
            slip+=(v[0].b-v[0].a)/(8*sr);
            assert(e.signal(p,dt)==wave(e.phase[0],p.shape));
        }
        const double expected=std::sqrt(std::max(0.,256-4*k*k));
        assert(std::abs(slip-expected)<0.13);
        assert(std::abs(mean-(140+.25*(16-expected)))<0.04);
        printf("single K=%5.2f  skew=0.5  center=%.4f  slip=%.4f\n",k,mean,slip);
    }
}

int main() {
    single();
    bank(8,36,{0.,8.,16.,24.,0.});
    bank(16,54,{0.,18.,26.,48.,0.});
    Engine motion;
    motion.init(1);
    const auto initial=motion.phase[0];
    motion.resize(16);
    assert(initial.a==motion.phase[0].a && initial.b==motion.phase[0].b);
    const auto a=motion;
    for(int count : {1,4,8,16,2,1}) {
        motion.resize(count);
        for(int s=0;s<200;++s) {
            const Params p{140,16,20,0.8,8,6,-0.6,s/200.,0.4};
            assert(std::abs(motion.signal(p,dt))<=1);
            motion.advance(p,dt);
        }
    }
    assert(partial(a.phase[3],Pair{6000,6000},4,dt)==0.);
    // The global nonlinear projection operates before summation of its outputs.
    double mean=0;
    for(int i=0;i<16;++i) mean+=wave(a.phase[i],0.8)/16;
    assert(std::abs(mean-a.collective(0.8))>0.001);
    puts("JANUS_ADDITIVE_OK");
}
