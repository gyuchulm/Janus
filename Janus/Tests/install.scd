// Run in a fresh sclang -D after installing the Quark. No sound device needed.
(
var base = PathName.tmp +/+ ("janus-" ++ thisProcess.pid.asString);
var osc = base ++ ".osc", wav = base ++ ".wav";
var options = ServerOptions.new.numOutputBusChannels_(1).numInputBusChannels_(0).loadDefs_(false);
var def = SynthDef(\janusInstall, {
    var freq = \freq.kr(120) + (Janus.kr(0.5) * 4);
    Out.ar(0, Janus.ar(freq, agents: 4, mul: 0.1));
});
var score = Score([
    [0, [\d_recv, def.asBytes]],
    [0.01, [\s_new, def.name, 1000, 0, 1]],
    [0.25, [\c_set, 0, 0]]
]);
score.recordNRT(osc, wav, sampleRate: 48000, headerFormat: "WAV", sampleFormat: "float",
    options: options, action: { |status|
        var ok = false;
        try {
            var file = SoundFile.openRead(wav);
            var samples = FloatArray.newClear(file.numFrames);
            file.readData(samples);
            file.close;
            ok = (status == 0) and: {samples.abs.maxItem.inclusivelyBetween(0.001, 0.101)};
        } { |err| err.reportError };
        [osc, wav].do { |path| if(File.exists(path)) { File.delete(path) } };
        if(ok) { "JANUS_INSTALL_OK".postln; 0.exit } { "Janus render failed".error; 1.exit }
    });
)
