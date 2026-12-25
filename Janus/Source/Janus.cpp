#include "SC_PlugIn.h"
#include "JanusEngine.hpp"

static InterfaceTable* ft;

enum Format { Wave = 0, Agents = 1, PairXY = 2, State = 3, XY = 4 };

struct Janus : Unit {
    janus::Engine engine, previous;
    int format, solo, oldSolo, fadeLeft, fadeLength;
    double prior[10];
};

namespace {
// Physical controls are continuous. Format, active count and solo are discrete.
constexpr int inputs[] = {0,1,2,3,4,5,9,10,11,12};
// 0.1 and 0.2 SynthDefs predate the optional return dynamics.
inline int continuousControls(int count) {
    return count == 13 ? 10 : (count == 12 ? 9 : 6);
}
inline double clean(double x, double limit) {
    return std::isfinite(x) ? std::clamp(x, -limit, limit) : 0.0;
}

inline int control(double input, int lo, int hi) {
    return int(std::round(std::clamp(clean(input,hi),double(lo),double(hi))));
}

inline double clipped(double x, int m, double hzLimit) {
    if (m == 3 || m == 7 || m == 8 || m == 9) return std::max(0.,clean(x,m == 8 ? 2. : 1.));
    return clean(x,m == 6 ? 1. : hzLimit);
}

inline janus::Params parameters(const double* x) {
    return {x[0],x[1],x[2],x[3],x[4],x[5],x[6],x[7],x[8],x[9]};
}

inline janus::Pair read(const janus::Engine& e, int format, const janus::Params& q,
                        double dt, int solo) {
    if (format == XY) return e.xy();
    return {e.signal(q,dt,solo),0};
}

void render(Janus* unit, int sample, const janus::Params& q) {
    const int format = unit->format;
    if (format == Wave || format == XY) {
        auto v = read(unit->engine,format,q,SAMPLEDUR,unit->solo);
        if (unit->fadeLeft) {
            const auto& before = unit->previous.count == unit->engine.count
                ? unit->engine : unit->previous;
            const auto prior = read(before,format,q,SAMPLEDUR,unit->oldSolo);
            const double a = double(unit->fadeLeft)/unit->fadeLength;
            v.a += a*(prior.a-v.a);
            v.b += a*(prior.b-v.b);
        }
        OUT(0)[sample] = float(v.a);
        if (format == XY) OUT(1)[sample] = float(v.b);
        return;
    }
    // Per-agent channels are explicit diagnostics, or a 0.1 SynthDef.
    for (int i = 0; i < unit->engine.count; ++i) {
        const auto p = unit->engine.phase[i];
        const int base = format * i;
        if (format == PairXY) {
            OUT(base)[sample] = float((std::cos(p.a) + std::cos(p.b)) * 0.5);
            OUT(base+1)[sample] = float((std::sin(p.a) + std::sin(p.b)) * 0.5);
        } else {
            OUT(base)[sample] = float(unit->engine.agentWave(i, q));
            if (format == State) {
                OUT(base+1)[sample] = float(p.a / janus::tau);
                OUT(base+2)[sample] = float(p.b / janus::tau);
            }
        }
    }
}

void Janus_next(Janus* unit, int length) {
    double step[10], x[10]{};
    const float* audio[10];
    const int controls = continuousControls(unit->mNumInputs);
    const double limit = SAMPLERATE * 0.49;
    // Only the two fixed-width formats can resize without a new SynthDef.
    // Finish a running transition before accepting the next block value.
    if (!unit->fadeLeft && (unit->format == Wave || unit->format == XY)) {
        const int n = control(IN0(7),1,janus::capacity);
        const int pick = control(IN0(8),0,janus::capacity);
        const int solo = unit->format == Wave && pick <= n ? pick : 0;
        if (n != unit->engine.count || solo != unit->solo) {
            unit->previous = unit->engine;
            unit->oldSolo = unit->solo;
            unit->fadeLeft = unit->fadeLength;
            unit->solo = solo;
            if (n != unit->engine.count) unit->engine.resize(n);
        }
    }
    for (int m = 0; m < controls; ++m) {
        const int index = inputs[m];
        audio[m] = INRATE(index) == calc_FullRate ? IN(index) : nullptr;
        x[m] = unit->prior[m];
        const double target = clipped(IN0(index), m, limit);
        step[m] = (target - x[m]) / length;
        unit->prior[m] = target;
    }
    for (int s = 0; s < length; ++s) {
        for (int m = 0; m < controls; ++m) {
            if (audio[m]) x[m] = clipped(audio[m][s], m, limit);
            else x[m] += step[m];
        }
        const janus::Params q = parameters(x);
        render(unit, s, q);
        unit->engine.advance(q, SAMPLEDUR);
        if (unit->fadeLeft) {
            if (unit->previous.count != unit->engine.count)
                unit->previous.advance(q, SAMPLEDUR);
            --unit->fadeLeft;
        }
    }
}

void Janus_Ctor(Janus* unit) {
    const int channels = int(unit->mNumOutputs);
    const bool legacy = unit->mNumInputs == 7;
    const bool current = unit->mNumInputs == 12 || unit->mNumInputs == 13;
    const float code = legacy || current ? IN0(6) : -1;
    const bool group = current && (code == Wave || code == XY);
    const bool perAgent = code == Agents || code == State || (legacy && code == PairXY);
    const bool valid = group ? channels == (code == Wave ? 1 : 2)
        : perAgent && channels >= 1 && channels % int(code) == 0
            && channels / int(code) <= janus::capacity;
    if (!valid) {
        SETCALC(*ClearUnitOutputs);
        ClearUnitOutputs(unit, 1);
        return;
    }
    unit->format = int(code);
    const int n = group ? control(IN0(7),1,janus::capacity) : channels/unit->format;
    unit->engine = {};
    unit->engine.init(n);
    const int pick = group ? control(IN0(8),0,janus::capacity) : 0;
    unit->solo = code == Wave && pick <= n ? pick : 0;
    unit->fadeLeft = 0;
    unit->fadeLength = std::max(1,int(0.008*SAMPLERATE));
    const int controls = continuousControls(unit->mNumInputs);
    for (int m = 0; m < 10; ++m)
        unit->prior[m] = m < controls ? clipped(IN0(inputs[m]),m,SAMPLERATE*0.49) : 0.;
    SETCALC(Janus_next);
    render(unit, 0, parameters(unit->prior));
}
} // namespace

PluginLoad(Janus) {
    ft = inTable;
    DefineSimpleCantAliasUnit(Janus);
}
