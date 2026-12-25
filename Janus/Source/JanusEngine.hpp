#pragma once
#include <algorithm>
#include <cmath>

namespace janus {
constexpr int capacity = 16;
constexpr double tau = 6.283185307179586476925286766559;
struct Pair { double a, b; };
struct Params {
    double freq, spread, coupling, shape, link, detune;
    double skew = 0, additive = 0, tilt = 1, motion = 0;
};

inline double wrap(double phase) {
    return phase - tau * std::floor(phase / tau);
}

inline Pair warp(Pair p) {
    return {2.7 * std::sin(2*p.b) + 1.2 * std::sin(3*p.a - p.b),
            2.0 * std::sin(2*p.a) + 1.6 * std::sin(p.a + 3*p.b)};
}

inline double wave(Pair p, double shape) {
    const double base = 0.5 * (std::sin(p.a) + std::sin(p.b));
    if (shape == 0) return base;
    const Pair w = warp(p);
    return 0.32 * base + 0.34 * (std::sin(p.a + shape * w.a)
                               + std::sin(p.b - shape * w.b));
}

// Harmonic index belongs ONLY to the readout. Leave the two phases and
// their coupling in the common fundamental reference frame.
inline double partial(Pair p, Pair hz, int harmonic, double dt) {
    const auto band = [=](double rate) {
        const double t = std::clamp((0.49 - std::abs(rate)*harmonic*dt)/0.09,0.,1.);
        return t*t*(3.-2.*t);
    };
    // Asymmetric weights retain a partial even when its two sides oppose.
    return 0.6*band(hz.a)*std::sin(harmonic*p.a)
         + 0.4*band(hz.b)*std::sin(harmonic*p.b);
}

// A fixed curve on the same XY plane as the scope. A return samples the
// curve's signed coordinate. The pickup below reads its time derivative.
inline double contour(double x, double y) {
    return x + 0.72 * std::sin(tau * y);
}

struct Return {
    double x, y, travel; // newest value, previous value, fraction of a return

    // One return per three turns of RMS phase travel. Sample the actual
    // crossing, including when a phase passes through zero in this step.
    static double distance(Pair hz, double dt) {
        return (dt / 3.) * std::sqrt(0.5 * (hz.a*hz.a + hz.b*hz.b));
    }

    void advance(Pair p, Pair delta, double length) {
        const double end = travel + length;
        if (end < 1.) {
            travel = end;
            return;
        }
        const double t = (1. - travel) / length;
        const double a = p.a + t*delta.a, b = p.b + t*delta.b;
        const double X = 0.5 * (std::cos(a) + std::cos(b));
        const double Y = 0.5 * (std::sin(a) + std::sin(b));
        // Two-step negative feedback with a rounded fold and a bounded
        // return. Both right-hand sides use the old state.
        const double fold = std::sqrt(x*x + 0.01) - 0.1;
        const double next = std::sin(1. - y + 3.8*fold + 0.75*contour(X,Y));
        y = x;
        x = next;
        travel = end - std::floor(end);
    }
};

// Accumulate position and tangent before reading the curve. Speeds are
// expressed in turns/s throughout, so the common 2pi factor cancels.
struct Pickup {
    double x, y, dx, dy, power;

    void add(Pair s, Pair c, Pair hz) {
        x += c.a + c.b;
        y += s.a + s.b;
        dx -= s.a*hz.a + s.b*hz.b;
        dy += c.a*hz.a + c.b*hz.b;
        power += hz.a*hz.a + hz.b*hz.b;
    }

    double read(int n) const {
        if (power == 0.) return 0.;
        const double scale = 0.5 / n;
        const double Y = y*scale, z = contour(x*scale,Y);
        const double v = (dx + 0.72*tau*std::cos(tau*Y)*dy) * scale;
        // A dispersed group traces a smaller path. Narrow the pickup by
        // n^(1/4) without tracking amplitude or dividing by coherence.
        const double window = 1. + 16.*std::sqrt(double(n))*z*z;
        return -v / (std::sqrt(v*v + 0.25*power*scale) * window);
    }
};

struct Engine {
    int count;
    Pair phase[capacity];
    double offset[capacity];
    Return memory[capacity];

    // Keep the phases of surviving agents. New agents start relative to A0.
    void resize(int n) {
        const double ref = count ? phase[0].a : 0.;
        for (int i = 0; i < n; ++i) {
            if (i >= count) {
                phase[i] = {wrap(ref + 2.39996323 * i), wrap(ref + 1.079 + 3.813 * i)};
                memory[i] = {std::sin(phase[i].b), std::sin(phase[i].a), 0.};
            }
            offset[i] = n == 1 ? 0.0 : std::cos(tau * (i + 0.23) / n);
        }
        count = n;
    }

    void init(int n) {
        count = 0;
        resize(n);
    }

    // A and B each form a circular mean vector. The whole ensemble drives
    // one shared phase warp before the vectors are projected onto the output.
    // Do not divide by coherence: a balanced ring can pass through zero.
    double collective(double shape) const { return projection(shape,0.,nullptr); }

    double projection(double shape, double motion, const Pair* hz) const {
        if (count == 1) return wave(phase[0], shape);
        Pair s{}, c{}, w{};
        Pickup pickup{};
        for (int i=0; i<count; ++i) {
            const Pair p = phase[i];
            const Pair sn{std::sin(p.a),std::sin(p.b)};
            s.a += sn.a; s.b += sn.b;
            if (shape != 0) {
                const Pair cs{std::cos(p.a),std::cos(p.b)};
                c.a += cs.a; c.b += cs.b;
                if (motion != 0.) pickup.add(sn,cs,hz[i]);
                const Pair v = warp(p);
                w.a += v.a; w.b += v.b;
            }
        }
        if (shape == 0) return 0.5 * (s.a+s.b) / count;
        const double u = shape*w.a/count, v = shape*w.b/count;
        const double a = s.a*std::cos(u) + c.a*std::sin(u);
        const double b = s.b*std::cos(v) - c.b*std::sin(v);
        const double body = (0.16 * (s.a + s.b) + 0.34 * (a + b)) / count;
        if (motion == 0.) return body;
        const double mix = motion * shape;
        return (1.-mix)*body + mix*pickup.read(count);
    }

    Pair xy() const {
        Pair v{};
        for (int i=0; i<count; ++i) {
            const Pair p = phase[i];
            v.a += std::cos(p.a) + std::cos(p.b);
            v.b += std::sin(p.a) + std::sin(p.b);
        }
        return {v.a/(2*count), v.b/(2*count)};
    }

    // At skew=0 all links are reciprocal. Directional internal weights
    // K(1+skew), K(1-skew) move the center while preserving the isolated
    // phase-difference equation. The separate neighbour links stay reciprocal.
    Pair internal(int i, Pair p, const Params& q, double travel) const {
        const double pull = q.coupling * std::sin(p.b - p.a);
        const double f = q.freq + q.detune * offset[i];
        double center = f + q.skew * pull;
        double half = q.spread * 0.5 - pull;
        if (q.motion != 0.) {
            const Return& r = memory[i];
            const double t = std::min(1.,travel);
            const double blend = t*t*(3. - 2.*t);
            const double bell = 4.*t*(1.-t);
            const double depth = q.motion * std::sqrt(f*f + 0.25*q.spread*q.spread);
            // Both the speed and its slope are continuous at a return.
            // A change in the return moves the center. Its interpolated
            // value drives the two phases in opposite directions.
            center += 0.11 * depth * bell*bell * (r.x - r.y);
            half += 0.42 * depth * (r.y + blend*(r.x - r.y));
        }
        return {center - half, center + half};
    }

    void rates(const Pair* p, Pair* v, const Params& q, const double* travel=nullptr) const {
        for (int i = 0; i < count; ++i)
            v[i] = internal(i,p[i],q,travel ? travel[i] : memory[i].travel);
        if (count > 1 && q.link != 0) {
            for (int i = 0; i < count; ++i) {
                const int next = (i + 1) % count;
                const double pull = q.link * std::sin(p[next].a - p[i].b);
                v[i].b += pull;
                v[next].a -= pull;
            }
        }
    }

    double voice(int i, const Params& q, Pair hz) const {
        const Pair p = phase[i];
        const double body = wave(p,q.shape);
        const double mix = q.motion*q.shape;
        if (mix == 0.) return body;
        Pickup pickup{};
        pickup.add({std::sin(p.a),std::sin(p.b)}, {std::cos(p.a),std::cos(p.b)}, hz);
        return (1.-mix)*body + mix*pickup.read(1);
    }

    // Zero-based diagnostics use only the two adjacent edges of the ring.
    double agentWave(int i, const Params& q) const {
        if (q.motion == 0. || q.shape == 0.) return wave(phase[i],q.shape);
        Pair hz = internal(i,phase[i],q,memory[i].travel);
        if (count > 1 && q.link != 0.) {
            const Pair prev = phase[(i + count - 1) % count], next = phase[(i+1) % count];
            hz.a -= q.link * std::sin(phase[i].a - prev.b);
            hz.b += q.link * std::sin(next.a - phase[i].b);
        }
        return voice(i,q,hz);
    }

    // No energy follower or synchrony-driven gain. Fixed weight sum keeps
    // a fully aligned bank in [-1,1] and allows phase cancellations to stand.
    double signal(const Params& q, double dt, int solo=0) const {
        if (count == 1) return agentWave(0,q);
        if (solo && q.additive == 0.) return agentWave(solo-1,q);
        Pair v[capacity];
        if (q.additive != 0. || (q.motion != 0. && q.shape != 0.)) rates(phase,v,q);
        const double body = q.additive == 1.0 ? 0.0 :
            (solo ? voice(solo-1,q,v[solo-1]) : projection(q.shape,q.motion,v));
        if (q.additive == 0) return body;
        double sum=0., norm=0.;
        if (solo) {
            sum = partial(phase[solo-1],v[solo-1],solo,dt);
            norm = 1.;
        } else {
            for (int i=0; i<count; ++i) {
                const double w = q.tilt == 1. ? 1./(i+1) : std::pow(i+1., -q.tilt);
                sum += w * partial(phase[i],v[i],i+1,dt);
                norm += w;
            }
        }
        return (1.-q.additive)*body + q.additive*(sum/norm);
    }

    // Explicit midpoint. Substep large couplings within a sample, including
    // at control rate. No random drive, amplitude control or locking switch.
    void advance(const Params& q, double dt) {
        Pair mid[capacity], velocity[capacity];
        double travel[capacity];
        const double stiffness = std::abs(q.coupling) + (count > 1 ? std::abs(q.link) : 0);
        const int steps = std::clamp(int(std::ceil(4 * tau * dt * stiffness)), 1, 16);
        const double h = tau * dt / steps;
        for (int step = 0; step < steps; ++step) {
            rates(phase, velocity, q);
            for (int i = 0; i < count; ++i) {
                mid[i] = {phase[i].a + h * 0.5 * velocity[i].a,
                          phase[i].b + h * 0.5 * velocity[i].b};
                if (q.motion != 0.)
                    travel[i] = memory[i].travel + Return::distance(velocity[i],0.5*dt/steps);
            }
            rates(mid, velocity, q, q.motion != 0. ? travel : nullptr);
            for (int i = 0; i < count; ++i) {
                if (q.motion != 0.) {
                    memory[i].advance(phase[i],{h*velocity[i].a,h*velocity[i].b},
                                      Return::distance(velocity[i],dt/steps));
                }
                phase[i].a = wrap(phase[i].a + h * velocity[i].a);
                phase[i].b = wrap(phase[i].b + h * velocity[i].b);
            }
        }
    }
};
} // namespace janus
