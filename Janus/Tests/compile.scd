// Run in a fresh interpreter, without a server.
(
var root = thisProcess.nowExecutingPath.dirname.dirname;
var expect = { |ok| if(ok != true) { Error("Janus graph test failed").throw } };
var rejects = { |fn| try {fn.value; false} {true} };
var def = SynthDef(\psJanusCompilation, { |agents=4|
    var solo = Janus.ar, ring = Janus.ar(agents:16), xy = Janus.kr(agents:agents,output:\xy);
    var multi = Janus.ar([140,170],16,8.5,0.7, mul: 0.1);
    var state = Janus.ar(agents:2,output:\state);
    var individual = Janus.ar(agents:4,output:\agents);
    var moving = Janus.ar(agents:agents), control = Janus.kr(agents:4);
    var positional = Janus.ar(140,16,20,0.8,4,8,8);
    var bounds = Janus.ar(agents:4, tilt:0.65, motion:[0,1]);
    var modulated = Janus.kr(motion:\motion.kr(0.5));
    [solo,ring,moving,positional].do { |v|
        expect.(v.isKindOf(OutputProxy) and: {v.rate==\audio} and: {v.source.numOutputs==1})
    };
    expect.(control.isKindOf(OutputProxy) and: {control.rate == \control});
    [solo, control].do { |v|
        expect.(v.source.inputs.size == 13);
        expect.(v.source.argNameForInputAt(12) == \motion);
        expect.(v.source.inputs[12] == 0.75)
    };
    expect.(solo.source.inputs[7] == 1 and: {ring.source.inputs[7] == 16});
    expect.(positional.source.inputs[7] == 4 and: {moving.source.inputs[7] === agents});
    expect.(bounds.size == 2);
    bounds.do { |v, i|
        expect.(v.source.inputs[11] == 0.65 and: {v.source.inputs[12] == i})
    };
    expect.(modulated.source.inputs[12].rate == \control);
    expect.(xy.size==2 and: {xy.first.rate==\control});
    expect.(multi.size==2 and: {state.size==6} and: {individual.size==4});
    Out.kr(4, [control, modulated] ++ xy ++ A2K.kr([solo, ring, moving, positional] ++ bounds ++ multi ++ individual ++ state))
});
#[ar,kr].do { |selector|
    var names = Janus.class.findMethod(selector).argNames;
    expect.(names[5] == \agents and: {names.last == \motion} and: {names.includes(\n).not})
};
expect.(def.asBytes.size>0);
expect.(rejects.({Janus.kr(agents:0)}));
expect.(rejects.({Janus.ar(agents:17)}));
expect.(rejects.({Janus.ar(agents:1.5)}));
expect.(rejects.({Janus.kr(agents:17,output:\agents)}));
expect.(rejects.({Janus.ar(output:\other)}));
expect.(rejects.({SynthDef(\bad,{Janus.ar(agents: \count.kr(4),output:\state)})}));
expect.(rejects.({SynthDef(\bad,{Janus.ar(agents:DC.ar(4))})}));
expect.(rejects.({SynthDef(\bad,{Janus.kr(DC.ar(0))})}));
expect.(rejects.({SynthDef(\bad,{Janus.kr(motion:DC.ar(0))})}));
["Listen.scd", "Plot.scd"].do { |file|
    var example = File.readAllString(root +/+ "Examples" +/+ file);
    var plotCount = 0;
    example.split($\n).reject { |line| line.beginsWith("//") }.join("\n")
        .split($\n).inject(nil,{ |block, line|
            if(line == "(") {block=""};
            // Build each plot's signal graph without a GUI, monitor or server.
            if(file == "Plot.scd" and: {line.contains(".plot(")}) {
                line = line.keep(line.find(".plot(")) ++ ".asSynthDef.asBytes.size;";
                plotCount = plotCount + 1
            };
            if(block.notNil) {block=block ++ line ++ "\n"};
            if(line==")") {
                var function=thisProcess.interpreter.compile(block);
                expect.(function.notNil);
                if(file=="Listen.scd") {function.value} {expect.(function.value>0)};
                block=nil
            };
            block
        });
    if(file=="Plot.scd") {expect.(plotCount>=9)}
};
expect.(j.numChannels==1 and: {j.isMonitoring.not});
expect.(#[coupling,link,agents,solo,motion].every { |key| j.controlKeys.includes(key) });
j.clear(0);
"JANUS_COMPILE_OK".postln
)
