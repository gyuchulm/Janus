// Run separately with sclang -D. No monitor, audio recording or file rendering.
(
var server, watch, failed=false, finish, check, source, root, block;
if(Platform.ideName != "none") {Error("Use a separate sclang process").throw};
root = thisProcess.nowExecutingPath.dirname.dirname;
server = Server(\janusAgents, NetAddr("127.0.0.1",NetAddr.langPort+1));
Server.default=server; Ndef.defaultServer=server;
server.options.numInputBusChannels=0; server.options.numOutputBusChannels=2;
server.options.loadDefs=false; server.options.zeroConf=false; server.latency=0.04;
check = { |ok, why| if(ok!=true) {Error("Janus: " ++ why).throw} };
finish = { |status|
    watch.tryPerform(\free);
    if(server.serverRunning) {server.quit};
    {status.exit}.defer(0.45)
};
source = File.readAllString(root +/+ "Examples/Listen.scd");
server.waitForBoot({
    Routine {
        var meter, bus, id, read;
        try {
            watch=OSCFunc({ |msg| failed=true;msg.postln }, '/fail',server.addr);
            // Load only the definition, never evaluate a play line.
            source.split($\n).do { |line|
                if(line=="("){block=""};
                if(block.notNil){block=block++line++"\n"};
                if(line==")"){thisProcess.interpreter.compile(block).value; block=nil}
            };
            check.(j.numChannels==1,"example should be mono");
            // Restore the original demonstration before its legacy meter assertions.
            j.set(\freq,140,\spread,16,\coupling,36,\agents,8,\link,8,
                \detune,6,\shape,0.8,\skew,0,\additive,0.8,\tilt,0.65,
                \solo,0,\amp,0.085,\motion,0);
            meter=NodeProxy.control(server,5);
            meter.source={ |agents=1|
                var signal=j.ar(1);
                var cv=Janus.kr(2, 0.8, 1, agents:agents, link:0.2, detune:0.05,motion:0);
                var invalid=CheckBadValues.ar(signal,0,0);
                var residual=signal - DelayC.ar(signal,0.01,1/140);
                [Amplitude.kr(signal),Peak.kr(signal.abs),cv,Peak.kr(invalid,Impulse.kr(20)),
                    Amplitude.kr(residual,0.01,0.03)]
            };
            meter.wakeUp;
            0.6.wait;
            id=j.objects[0].nodeID; bus=j.bus.index;
            check.(id.notNil,"source inactive");
            read={ |tag|
                var samples;
                0.25.wait;
                samples=Array.fill(32,{0.008.wait;meter.bus.getnSynchronous(5)}).flop;
                [tag,id,bus,samples[0].mean,samples[1].maxItem,samples[2].abs.maxItem,
                    samples[3].maxItem,samples[4].mean/samples[0].mean].postln;
                check.(j.objects[0].nodeID==id and:{j.bus.index==bus},"recreated node or changed bus");
                check.(j.numChannels==1 and:{j.isMonitoring.not},"monitor or channel count");
                check.(samples[0].mean>0.00005 and:{samples[1].maxItem<0.18},"silent or excessive output");
                check.(samples[3].maxItem==0 and:{samples[2].abs.maxItem<=1.00001},"invalid signal");
                samples[4].mean/samples[0].mean
            };
            read.(\initial);
            [1,4,8,16,1].do { |n|
                j.set(\agents,n,\link,8,\coupling,36,\additive,1,\tilt,0.65);
                meter.set(\agents,n);
                read.(n)
            };
            j.set(\skew,0.5,\coupling,7.6); read.(\moving);
            j.set(\agents,8,\link,24,\skew,0,\coupling,36,\solo,7); read.(\seventh);
            j.set(\solo,0,\additive,0); read.(\collective);
            j.set(\additive,0.8); read.(\blend);
            j.set(\agents,8,\coupling,7.6,\link,8,\motion,0.75); read.(\motion);
            j.set(\motion,0); read.(\classic);
            // The actual example must repeat after 1/140 s when locked,
            // and stop repeating after neighbour coupling is released.
            [[8,36,24],[16,54,48]].do { |spec|
                j.set(\agents,spec[0],\coupling,spec[1],\link,0,\detune,6,\skew,0,\additive,1,\solo,0,\motion,0);
                0.6.wait;
                check.(read.(\loose)>0.05,"uncoupled bank repeats");
                j.set(\link,spec[2]);
                1.25.wait;
                check.(read.(\locked)<0.002,"harmonics have not locked");
                j.set(\link,0);
                0.6.wait;
                check.(read.(\released)>0.05,"bank did not release")
            };
            [meter,j].do{|p|p.clear(0)};server.sync;
            check.(failed.not,"server error"); "JANUS_AGENTS_OK".postln;finish.(0)
        }{|err|err.reportError;finish.(1)}
    }.play(AppClock)
},80,{finish.(2)})
)
