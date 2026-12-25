// Run from a separate sclang -D process. No audio output or file recording.
(
var server, failure = false, finish, watch, check, graph, motionGraph;
if(Platform.ideName != "none") { Error("Run this test in a separate sclang process").throw };
server = Server(\janusCheck, NetAddr("127.0.0.1", NetAddr.langPort + 1));
server.options.numInputBusChannels = 0;
server.options.numOutputBusChannels = 2;
server.options.loadDefs = false;
server.options.zeroConf = false;
server.latency = 0.035;
check = { |ok, why| if(ok != true) { Error("Janus test: " ++ why).throw } };
finish = { |code|
    watch.tryPerform(\free);
    if(server.serverRunning) { server.quit };
    { code.exit }.defer(0.5)
};
graph = SynthDef(\janusCheck, { |bus, coupling=5, link=0, internal=20|
    var data = Janus.ar(140,16,coupling,0.8,output: \state, motion:0);
    var a = data[1] * 2pi, b = data[2] * 2pi;
    var single = Janus.ar(140,16,coupling,0.8,motion:0);
    var xy = Janus.ar(140,16,coupling,output: \xy,motion:0);
    var raw = Janus.ar(140,16,coupling,0,motion:0);
    var network = Janus.ar(140,16,internal.lag(0.06),0.8,4,link.lag(0.06),8,output: \state,motion:0).clump(3);
    var gap = network.collect { |pair,i| (network.wrapAt(i+1)[1] - pair[2]) * 2pi };
    var last = (network[3][2]-network[3][1]) * 2pi;
    var cv = Janus.kr(2, 0.8, 1, output: \xy,motion:0);
    var modulated = Janus.ar(140 + (single * 16),16,K2A.ar(coupling),shape:cv[0],motion:0);
    var err = [(single-data[0]).abs, (xy[1]-raw).abs,
        (xy[0] - ((a.cos + b.cos)*0.5)).abs].reduce { |x,y| x.max(y) };
    Out.kr(bus, A2K.kr([(b-a).cos,(b-a).sin] ++ gap.cos ++ gap.sin) ++ cv ++
        [Peak.kr(err),Amplitude.kr(single),Amplitude.kr(modulated), DC.kr(1)]
        ++ A2K.kr([last.cos,last.sin]));
});
// Constant inputs isolate state-driven motion from waveform shaping.
motionGraph = SynthDef(\janusMotionCheck, { |bus|
    var classic = Janus.ar(140,16,7.6,0.8,output:\state,motion:0);
    var moving = Janus.ar(140,16,7.6,0.8,output:\state);
    var shaped = Janus.ar(140,16,7.6,0.1,output:\state,motion:0.75);
    var additive = Janus.ar(140,16,7.6,0.8,output:\state,additive:1,motion:0.75);
    var explicit = Janus.ar(140,16,7.6,0.8,output:\state,motion:0.75);
    var wave = Janus.ar(140,16,7.6,0.8);
    var xy = Janus.ar(140,16,7.6,0,output:\xy);
    var raw = Janus.ar(140,16,7.6,0);
    var oldGap = (classic[2]-classic[1])*2pi;
    var newGap = (moving[2]-moving[1])*2pi;
    var relationship = (oldGap.cos-newGap.cos).abs.max((oldGap.sin-newGap.sin).abs);
    var phaseError = (moving[1]-shaped[1]).abs.max((moving[2]-shaped[2]).abs)
        .max((moving[1]-additive[1]).abs).max((moving[2]-additive[2]).abs);
    var diagnosticError = (moving[0]-wave).abs.max((xy[1]-raw).abs)
        .max((xy[0]-(((moving[1]*2pi).cos+(moving[2]*2pi).cos)*0.5)).abs);
    var defaultError = (moving-explicit).abs.reduce { |a,b| a.max(b) };
    var signals = classic ++ moving ++ shaped ++ additive ++ explicit ++ [wave,raw] ++ xy;
    var invalid = CheckBadValues.ar(signals,0,0).reduce { |a,b| a.max(b) };
    var bound = signals.abs.reduce { |a,b| a.max(b) };
    // Reset peaks after the graph has initialized its shared audio buffers.
    var window = Impulse.kr(20);
    Out.kr(bus,[Peak.kr(relationship,window),Peak.kr(phaseError,window),Peak.kr(diagnosticError,window),
        Peak.kr(invalid,window),Peak.kr(bound,window),Amplitude.kr(wave),DC.kr(1),Peak.kr(defaultError,window)])
});
server.waitForBoot({
    Routine {
        var bus, node, sample, loose, locked, partial, shared, split, motionBus, motionNode, motion;
        try {
            watch = OSCFunc({ |m| failure=true; m.postln }, '/fail',server.addr);
            graph.send(server);
            motionGraph.send(server);
            server.sync;
            bus = Bus.control(server,18);
            node = Synth(\janusCheck,[\bus,bus.index],server);
            server.sync;
            sample = { |tag|
                var block, avg, result;
                0.35.wait;
                block = Array.fill(125, { 0.009.wait; bus.getnSynchronous(18) }).flop;
                check.(block[15].minItem == 1, "graph did not run");
                check.(block[12].maxItem < 0.000002, "wave / state / xy mismatch");
                check.(block[13].mean > 0.01 and: {block[14].mean > 0.01}, "audio-rate path");
                check.(block[10].maxItem - block[10].minItem > 1, "kr motion");
                avg = block.collect(_.mean);
                result = [avg[0].hypot(avg[1]), avg[1].atan2(avg[0]),
                    4.collect { |i| avg[2+i].hypot(avg[6+i]) },avg[16].hypot(avg[17])];
                [tag, result, block[12].maxItem].postln;
                result
            };
            loose = sample.(\free);
            check.(loose[0]<0.65 and: {loose[2].maxItem<0.25}, "free motion");
            node.set(\coupling, 8.5, \link, 8);
            partial = sample.(\partial);
            check.(partial[2].count { |x| x > 0.87 } == 2, "two neighbour pairs");
            check.((partial[1] - (8/8.5).asin).abs < 0.01, "first locked angle");
            node.set(\coupling,14,\link,18);
            locked = sample.(\locked);
            check.(locked[0] > 0.999 and: {locked[2].minItem > 0.999}, "full locking");
            check.((locked[1] - (8/14).asin).abs < 0.01, "second locked angle");
            check.(locked[3]>0.999, "fourth pair locked");
            node.set(\internal,7.6);
            split = sample.(\split);
            check.(split[3] < 0.65 and: {split[2][3] > 0.9}, "fourth pair split");
            node.set(\coupling,0,\link,0,\internal,20);
            shared = sample.(\release);
            check.(shared[0] < 0.2 and: {shared[2].maxItem < 0.25}, "release");
            node.free; server.sync; bus.free;
            motionBus = Bus.control(server,8);
            motionNode = Synth(\janusMotionCheck,[\bus,motionBus.index],server);
            server.sync;
            0.3.wait;
            motion = Array.fill(125, {0.01.wait; motionBus.getnSynchronous(8)}).flop.collect(_.maxItem);
            [\motion,motion].postln;
            check.(motion[6]==1,"motion graph did not run");
            check.(motion[0]>0.1,"motion did not change phase relationship at constant input");
            check.(motion[1]<0.000002,"shape or additive changed phases");
            check.(motion[2]<0.000002,"motion wave / state / xy mismatch");
            check.(motion[3]==0 and:{motion[4]<=1.00001},"invalid or unbounded motion signal");
            check.(motion[5]>0.01,"motion waveform silent");
            check.(motion[7]<0.000002,"motion default differs from 0.75");
            motionNode.free; server.sync; motionBus.free;
            check.(failure.not,"server error");
            "JANUS_SERVER_OK".postln; finish.(0)
        } { |err| err.reportError; finish.(1) }
    }.play(AppClock)
},80,{finish.(2)});
)
