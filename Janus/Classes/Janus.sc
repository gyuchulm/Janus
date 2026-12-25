// One Janus network per call. Only ordinary SC array expansion or a
// diagnostic output explicitly requests more than one channel.
Janus : MultiOutUGen {
    // Quarks adds the class search path. Local servers need the sibling
    // plugin directory as well, unless Extensions already covers it.
    *initClass {
        StartUp.add {
            var dir = this.filenameSymbol.asString.dirname.dirname +/+ "plugins";
            var key = "SC_PLUGIN_PATH", sep = Platform.pathDelimiter;
            var paths = (key.getenv ? "").split(sep).reject(_.isEmpty);
            var covered = [Platform.userExtensionDir, Platform.systemExtensionDir].any { |ext|
                dir.beginsWith(ext ++ Platform.pathSeparator) or: {
                    File.realpath(ext +/+ "Janus/plugins") == dir
                }
            };
            if(covered.not and: {File.exists(dir)} and: {paths.includesEqual(dir).not}) {
                key.setenv((paths ++ [dir]).join(sep));
                ShutDown.add {
                    var remaining = (key.getenv ? "").split(sep).reject { |p| p == dir };
                    if(remaining.isEmpty) { key.unsetenv } { key.setenv(remaining.join(sep)) }
                }
            }
        }
    }

    *ar { |freq=120, spread=18, coupling=6, shape=0.8, agents=1, link=8, detune=8,
        mul=1, add=0, output=\wave, solo=0, skew=0, additive=0.75, tilt=1, motion=0.75|
        ^this.build(\audio, freq, spread, coupling, shape, agents, link, detune,
            output, solo, skew, additive, tilt, motion).madd(mul, add)
    }
    *kr { |freq=0.3, spread=0.2, coupling=0.07, shape=0.8, agents=1, link=0.08, detune=0.08,
        mul=1, add=0, output=\wave, solo=0, skew=0, additive=0, tilt=1, motion=0.75|
        ^this.build(\control, freq, spread, coupling, shape, agents, link, detune,
            output, solo, skew, additive, tilt, motion).madd(mul, add)
    }
    *build { |rate, freq, spread, coupling, shape, agents, link, detune, output, solo, skew, additive, tilt, motion|
        var mode = switch(output, \wave, 0, \agents, 1, \state, 3, \xy, 4,
            {Error("Janus: choose wave, xy, agents or state").throw});
        var fixed = (mode == 1) or: {mode == 3};
        if(agents.isNumber or: {fixed}) {
            if(agents.isInteger.not or: {agents.inclusivelyBetween(1,16).not}) {
                Error("Janus: use 1 to 16 agents. Diagnostic arrays require a fixed count").throw
            }
        } {
            if(agents.isKindOf(UGen).not or: {agents.rate != \control}) {
                Error("Janus: agents accepts an integer or a control-rate signal").throw
            }
        };
        if(solo.isNumber.not and: {solo.isKindOf(UGen).not or: {solo.rate != \control}}) {
            Error("Janus: solo accepts a number or a control-rate signal").throw
        };
        if(mode != 0 and: {solo != 0}) {Error("Janus: solo is for the wave output").throw};
        ^this.multiNew(rate, freq, spread, coupling, shape, link, detune, mode, agents, solo, skew, additive, tilt, motion)
    }
    argNameForInputAt { |index|
        ^#[freq,spread,coupling,shape,link,detune,output,agents,solo,skew,additive,tilt,motion][index]
    }
    init { |... args|
        var mode = args[6];
        var size = switch(mode, 0, 1, 4, 2, {mode * args[7]});
        inputs = args;
        ^this.initOutputs(size, rate)
    }
    checkInputs {
        if(rate == \control and: {inputs.any { |v| v.rate == \audio }}) {
            ^"Use Janus.ar for audio-rate inputs"
        };
        ^this.checkValidInputs
    }
}
