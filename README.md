# Janus

**A coupled oscillator UGen for SuperCollider** · Work in progress · v0.3.1

One Janus oscillator contains two phases that pull on each other. Connect up to 16 of these pairs in a ring and you can hear them drift, form groups and settle into a shared frequency. A single call to `Janus.ar` gives you one signal, even as the number of pairs changes. Use `Janus.kr` for modulation.

[Installation](#installation) · [First sound](#first-sound) · [How it works](#how-it-works) · [Parameters](#parameters) · [한국어 가이드](Janus/README.md)

<p align="center">
  <img src="Janus/figures/ring.jpg" width="238" alt="Six Janus agents connected in a ring. Each has two phases with opposite frequency offsets.">
  <img src="Janus/figures/coupling.jpg" width="445" alt="Three consecutive agents. Beta connects the phases within one agent and sigma connects the adjacent phases of neighbouring agents.">
</p>

*Each orange–blue pair is one agent. β controls the pull inside a pair (`coupling`). σ connects each pair to its neighbours (`link`).*

## Installation

The repository includes native [scsynth](Janus/plugins/Janus.scx) and [supernova](Janus/plugins/Janus_supernova.scx) builds for **Apple Silicon, macOS 15 or later**. Tested with **SuperCollider 3.13.0 and scsynth**. The supernova build has not been runtime-tested. There are no Quark dependencies. The interface and sound may change while this is a work in progress.

### Install with Quarks

1. Install [SuperCollider](https://supercollider.github.io/downloads) and [Git](https://git-scm.com/downloads/mac). If you already have Janus in `Extensions`, move that copy or its symlink outside the folder before switching to Quarks.
2. Evaluate this line in SuperCollider and wait for `Janus installed` in the Post window.

   ```supercollider
   Quarks.install("https://github.com/gyuchulm/Janus.git");
   ```

3. Choose **Language → Recompile Class Library**. Save any running work first.
4. Evaluate `s.boot;` and wait for the server to be ready. If the server is already running, use `s.reboot;` to reload native plugins.

The Git URL installs this repository directly through [Quarks](https://doc.sccode.org/Guides/UsingQuarks.html). Janus adds its bundled plugin directory to the language process's `SC_PLUGIN_PATH` for local servers. You do not need to copy the binaries separately.

<details>
<summary>ZIP, local checkout or manual installation</summary>

Choose one installation method to avoid duplicate classes.

- **Local Quark** — [Download the ZIP](https://github.com/gyuchulm/Janus/archive/refs/heads/master.zip) or clone the repository. Rename the unpacked outer folder to `Janus` and keep it outside `Extensions`. Point Quarks at the folder containing `Janus.quark`. For example, if it is in your home directory, run `Quarks.install("~/Janus");`. Keep that folder in place.
- **Manual installation** — Evaluate `Platform.userExtensionDir.openOS;`. Copy the inner `Janus/` directory containing `Classes`, `HelpSource` and `plugins` into that folder. Skip the Quarks command.

Complete steps 3 and 4 above. If macOS prevents a downloaded plugin from loading, you can build it locally from the included source.

</details>

## First sound

Start at low volume. Run each line separately after the server boots.

```supercollider
x = { Janus.ar(\freq.kr(140), mul: 0.04) ! 2 }.play;
x.set(\freq, 220);
x.release(1);
```

The `! 2` sends the same signal to both speakers. For two independent networks, pass an array of frequencies, as in `Janus.ar([140, 141])`.

### Hear eight agents synchronize

Run the block once. Then change only `link`, leaving a few seconds between lines. Listen for beating between partials as they approach a harmonic series. Bring `link` back to zero to hear them drift apart again.

```supercollider
(
x = {
    var sound = Janus.ar(140, spread: 16, coupling: 36,
        agents: 8, link: \link.kr(0).lag(0.06), detune: 6,
        additive: 1, tilt: 0.65, motion: 0);
    LeakDC.ar(sound) * 0.04 ! 2
}.play;
)

x.set(\link, 8);
x.set(\link, 16);
x.set(\link, 24);
x.set(\link, 0);
x.release(1);
```

Here, agent number *h* supplies harmonic *h*. An eighth agent turning at 145 Hz contributes near 1160 Hz. When it settles at 140 Hz, that partial moves to 1120 Hz. This makes small differences in rotation speed easier to hear in the higher partials. The coupling values above belong to this particular setup.

## How it works

The starting point is the Kuramoto model. A single phase advances at its own natural rate, and the difference between its phase and another phase determines the pull between them. The Janus model puts two such phases, **A** and **B**, in each agent. This lets you adjust the coupling inside an agent separately from the coupling across the ring.

### One pair

Set `motion: 0` and `skew: 0` to isolate the symmetric equations. At `freq: 140` and `spread: 16`, the two free-running frequencies are 132 and 148 Hz. As `coupling` increases, the faster side slows down and the slower side speeds up.

Let $D$ be `spread`, $K$ be `coupling` and $\delta = B - A$ be the phase gap. For one isolated pair,

$$
\frac{1}{2\pi}\frac{d\delta}{dt} = D - 2K\sin(\delta).
$$

For positive coupling, a stationary gap becomes possible when $2K \geq |D|$. With a 16 Hz spread, the boundary is **8 Hz**. Compare `coupling: 7.6` and `coupling: 8.5` below. The phases keep slipping past one another at 7.6 Hz. At 8.5 Hz they can turn at the same speed with a fixed offset. Changing that offset can change the waveform even while the pitch stays steady.

```supercollider
x = { Janus.ar(140, 16, \k.kr(7.6), motion: 0, mul: 0.04) ! 2 }.play;
x.set(\k, 8.5);
x.set(\k, 14);
x.release(1);
```

### A ring of pairs

Each A also listens to the previous agent's B, and each B listens to the next agent's A. The last agent connects back to the first. With `motion: 0` and `skew: 0`, the equations for agent $i$ are

$$
\begin{aligned}
\frac{\dot A_i}{2\pi} &= f_i - \frac{D}{2} + K\sin(B_i-A_i) + L\sin(B_{i-1}-A_i), \\
\frac{\dot B_i}{2\pi} &= f_i + \frac{D}{2} + K\sin(A_i-B_i) + L\sin(A_{i+1}-B_i).
\end{aligned}
$$

The phases are in radians. Dividing their angular velocities by $2\pi$ gives turns per second. Read each line from left to right as the natural frequency, the pull from the other half of the pair, and the pull from the neighbouring pair.

| Symbol | SuperCollider control | Meaning |
| --- | --- | --- |
| $f_i$ | `freq`, `detune` | Center frequency of agent $i$. Detune distributes fixed offsets around the ring. |
| $D$ | `spread` | Natural frequency difference within each pair, in Hz |
| $K$ or $\beta$ | `coupling` | Internal coupling, in Hz |
| $L$ or $\sigma$ | `link` | Neighbour coupling, in Hz. Omitted for one agent. |

The individual locking threshold above applies to an isolated symmetric pair. Once the ring is connected, both neighbours can affect the gap. Several groups can share a speed before the whole ring locks.

### From phase to sound

For $N$ agents, the mean of the rotating unit vectors gives a point in the plane.

$$
X + \mathrm{i}Y = \frac{1}{2N}\sum_{j=1}^{N}\left(e^{\mathrm{i} A_j}+e^{\mathrm{i} B_j}\right).
$$

- **Position.** With `shape: 0, additive: 0`, the waveform is the Y coordinate. Use `output: \xy` to read both coordinates.
- **Motion.** The default `motion: 0.75` feeds the recent trajectory back into the phase velocities. Every three turns of root-mean-square phase travel, each pair samples its path. Two remembered values influence how fast the phases move next.
- **Shape.** Raising `shape` introduces cross-phase modulation. With `motion: 1, shape: 1, additive: 0`, the signal tracks the signed speed of the path across a curve. This can produce sharp changes even when the controls stay still.
- **Harmonics.** With multiple agents, `additive` blends the collective waveform into a weighted sum of partials. Harmonic multiplication happens when reading the phases, so the agents still interact at the fundamental rate.

The [engine](Janus/Source/JanusEngine.hpp) integrates the phases together using midpoint steps. The [listening notes](Janus/Perception.md) include measurements of phase locking, waveform recurrence and harmonic energy.

## Parameters

| Argument | `.ar` | `.kr` | What it controls |
| --- | ---: | ---: | --- |
| `freq` | 120 | 0.3 | Natural center frequency in Hz |
| `spread` | 18 | 0.2 | Frequency separation inside one pair in Hz |
| `coupling` | 6 | 0.07 | Pull between A and B in Hz |
| `shape` | 0.8 | 0.8 | Waveform readout, 0–1 |
| `agents` | 1 | 1 | Number of pairs in one network, 1–16 |
| `link` | 8 | 0.08 | Pull between adjacent agents in Hz |
| `detune` | 8 | 0.08 | Scale of the center frequency offsets in Hz |
| `mul`, `add` | 1, 0 | 1, 0 | Output scale and offset |
| `output` | `\wave` | `\wave` | Output format fixed when building the graph |
| `solo` | 0 | 0 | 0 for the ensemble or 1–N for one agent on `\wave` |
| `skew` | 0 | 0 | Asymmetry of the internal coupling, −1 to 1 |
| `additive` | 0.75 | 0 | Collective waveform to harmonic sum, 0–1 |
| `tilt` | 1 | 1 | Harmonic rolloff exponent, 0–2. Lower values brighten the sound. |
| `motion` | 0.75 | 0.75 | Trajectory feedback and velocity contribution, 0–1 |

### Outputs and modulation

| `output` | Channels | Contents |
| --- | ---: | --- |
| `\wave` | 1 | Combined waveform or selected agent |
| `\xy` | 2 | Mean X and Y coordinates |
| `\agents` | N | One raw waveform per pair |
| `\state` | 3N | Waveform, phase A and phase B per agent. Group with `.clump(3)`. |

You can modulate `agents` at control rate for `\wave` and `\xy`. The other outputs need a fixed integer count. Phases in `\state` wrap once per cycle and are intended for analysis. Keep them out of speaker outputs.

```supercollider
// Plot the two coordinates for six seconds.
{ Janus.kr(0.5, 0.4, 0.17, output: \xy) }.plot(6);
```

Open [Listen.scd](Janus/Examples/Listen.scd) for live controls and [Plot.scd](Janus/Examples/Plot.scd) for phase comparisons. In SuperCollider, place the cursor on `Janus` and press **Cmd+D** for the [class help](Janus/HelpSource/Classes/Janus.schelp).

## Updating and uninstalling

For a Git URL installation, evaluate one of the following lines, then recompile the class library and restart the server.

```supercollider
Quarks.update("Janus");     // Update
Quarks.uninstall("Janus");  // Uninstall
```

For a local Quark, update the original folder in place. To uninstall, use `Quarks.uninstall("Janus");` before moving the folder. For a manual installation, replace or move the copy in `Extensions`.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Class not defined | Recompile the class library. Evaluate `\Janus.asClass.postln;` to confirm that the language sees the class. |
| Duplicate class definition | Keep one installation. Check both `Extensions` and the Quarks include paths. |
| UGen 'Janus' not installed | Restart the server after recompiling. Verify the server architecture and plugin location with `Janus.filenameSymbol.postln;` and `"SC_PLUGIN_PATH".getenv.postln;`. |
| Custom server paths | An explicit [ugenPluginsPath](https://doc.sccode.org/Classes/ServerOptions.html#-ugenPluginsPath) replaces the normal search paths. Include the Janus plugin directory alongside the other required directories. A remote server needs its own compatible plugin. |

### Build locally on macOS

Use Xcode Command Line Tools and the [SuperCollider source tree](https://github.com/supercollider/supercollider/tree/Version-3.13.0) matching your installed version. Run this in the repository root, replacing the path with the absolute path to the SuperCollider source.

```sh
./Janus/build.sh /absolute/path/to/supercollider
```

The script compiles and ad hoc signs both plugins in `Janus/plugins/`. Install that checkout as a local Quark and restart the server. Linux and Windows builds are not included.

To verify a local installation without opening an audio device, run the following command from the repository root. A successful render prints `JANUS_INSTALL_OK`.

```sh
/Applications/SuperCollider.app/Contents/MacOS/sclang -D Janus/Tests/install.scd
```

## Background

Janus grew out of Gyuchul Moon's [Coupled Oscillator Networks: Perspectives on Synchronization and Nonlinear Musical Frameworks](https://nime.org/proc/nime2024_60/) (NIME 2024). The diagrams above are from the model comparison in the accompanying poster.

The ring model follows Z. G. Nicolaou, D. Eroglu and A. E. Motter, [Multifaceted Dynamics of Janus Oscillator Networks](https://doi.org/10.1103/PhysRevX.9.011017), *Physical Review X* **9**, 011017 (2019). The asymmetric coupling, trajectory feedback and audio readouts extend that model for SuperCollider.
