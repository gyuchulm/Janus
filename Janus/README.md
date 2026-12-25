# Janus 0.3.1 · WIP　에이전트가 몇 개든 신호는 하나

[바로 듣기](Examples/Listen.scd) · [진행 중인 위상 보기](Examples/Plot.scd) · [측정과 청취 가이드](Perception.md) · [English README](../README.md)

**에이전트 하나**에는 서로 속도를 바꾸는 위상 A와 B가 있다. **여럿**이면 각 B와 옆 개체의 A도 연결된다. 이 연결에서 생긴 움직임을 파형 하나로 꺼낸다. 한 개체에서는 `motion`과 `shape`, 여러 개체에서는 `link`와 `additive`부터 바꿔 본다.

## 바로 쓰기

**개발 중** · 현재 포함된 바이너리는 Apple Silicon용 macOS 15 이상에서 사용한다. SC 3.13.0의 scsynth에서 검증했다. 기존에 Extensions에 직접 넣은 Janus가 있다면 중복 설치하지 않는다.

Git을 설치한 뒤 SuperCollider에서 아래 한 줄을 실행한다.

~~~supercollider
Quarks.install("https://github.com/gyuchulm/Janus.git");
~~~

설치가 끝나면 **Language → Recompile Class Library**를 실행한다. 서버가 꺼져 있으면 `s.boot;`, 이미 켜져 있으면 작업을 저장한 뒤 `s.reboot;`를 실행한다. 서버가 준비되면 다음 줄로 확인한다.

~~~supercollider
x = { Janus.ar(\freq.kr(140), mul: 0.04) ! 2 }.play;
x.set(\freq, 220);
x.release(1);
~~~

한 줄씩 실행하면 소리가 시작되고, 중심 주파수가 바뀌고, 1초에 걸쳐 멈춘다. [ZIP·수동 설치와 소스 빌드](../README.md#installation), [업데이트와 삭제](../README.md#updating-and-uninstalling)도 참조한다.

~~~supercollider
Janus.ar();                          // 한 개체, 중심 120 Hz
Janus.ar(agents: 8);                 // 여덟 개체, 신호 하나
Janus.kr(agents: 4).range(80, 600);  // 같은 구조를 CV로
~~~

위 세 줄은 UGen을 만드는 식이다. [Listen.scd](Examples/Listen.scd) 01을 실행하면 개체 한 쌍이 준비된다. 예전의 강한 규칙성과 비교하려면 다음 줄을 하나씩 실행한다.

~~~supercollider
j.play;
j.set(\motion, 0);
j.set(\motion, 0.75);
j.set(\motion, 1, \shape, 1);
j.set(\shape, 0);
j.set(\shape, 1);
j.stop;
~~~

`motion`은 지난 궤적을 다음 두 위상 속도에 되먹인다. `shape`는 진행 중인 궤적의 읽는 법을 정한다. `shape=0`에서는 Y 좌표를 그대로 듣고, `motion=1, shape=1`에서는 궤적이 곡선을 어느 방향으로 얼마나 빨리 통과하는지 듣는다. [Plot.scd](Examples/Plot.scd) 08과 09에서 좌표와 파형을 비교한다.

여러 개체는 01b에서 시작한다. 가산합성과 동기화만 비교할 때는 02의 `motion=0`, `agents=8`, `coupling=36`에서 `link`를 0 → 8 → 16 → 24로 움직인다. `j.set(\agents, 16)`으로 수를 늘려도 같은 노드와 버스를 쓴다. 16개용 결합값은 04에 있다.

### 다른 신스 안에 바로 넣기

~~~supercollider
(
{
    var motion = Janus.kr(0.35, 0.26, 0.11, skew: 0.5);
    var voice = Janus.ar(140, spread: 16, coupling: 36, agents: 8,
        link: motion.range(8, 24), detune: 6, additive: 0.8, tilt: 0.65);
    LeakDC.ar(voice) * 0.04
}.play;
)
~~~

`Janus.ar`의 반환값을 필터, 변조 입력, 다른 UGen 안에 바로 넣을 수 있다. 일반 SC 배열 확장은 유지된다. `Janus.ar([120, 150])`는 독립된 네트워크 두 개를 만든다. 하나의 네트워크 안에서 개체 수를 정할 때는 `agents:`를 쓴다.

## 입력과 출력

| 입력 | 쓰임 | ar 기본값 | kr 기본값 |
|---|---|---:|---:|
| `freq` | 고유 중심 주파수, Hz | 120 | 0.3 |
| `spread` | 한 개체 안 두 위상의 고유 주파수 차, Hz | 18 | 0.2 |
| `coupling` | 내부 결합 세기, Hz | 6 | 0.07 |
| `shape` | Y 좌표에서 교차 위상 변조·곡선 통과 속도로 이동, 0…1 | 0.8 | 0.8 |
| `motion` | 궤적의 귀환과 속도 성분, 0…1. 0은 0.2의 운동식 | 0.75 | 0.75 |
| `agents` | 네트워크 안의 개체 수, 1…16 | 1 | 1 |
| `link` | 이웃끼리 당기는 세기, Hz. 0이면 이웃 분리 | 8 | 0.08 |
| `detune` | 개체별 고유 중심 주파수 편차의 크기, Hz | 8 | 0.08 |
| `skew` | 내부 결합의 방향성, −1…1. 0이면 대칭 | 0 | 0 |
| `additive` | 전체 위상으로 만든 파형 0 ↔ 부분음 가산합성 1 | 0.75 | 0 |
| `tilt` | 부분음 감쇠 지수, 0…2. 낮출수록 고차 부분음이 강해짐 | 1 | 1 |
| `solo` | 0은 전체, 1…개체 수는 해당 개체만 모니터 | 0 | 0 |
| `mul`, `add` | 최종 배율, 오프셋 | 1, 0 | 1, 0 |
| `output` | 그래프를 만들 때 정하는 출력 형식 | `\wave` | `\wave` |

- **한 개체**에서는 `shape`로 파형을 바꾼다. `link`, `detune`, `additive`, `tilt`는 여럿일 때 작동한다. `motion=0, skew=0`이면 고유 중심 속도가 일정하다. 대칭을 깨면 위상차가 중심 속도에도 영향을 준다.
- **여럿**이면 `additive=1`에서 개체 h가 h차 부분음을 맡는다. 이때 `shape`는 가산합성에 개입하지 않는다. `solo`는 감쇠를 적용하기 전 신호를 들려준다. 고차 부분음만 꺼낼 때 레벨이 커질 수 있다.
- **바꾸는 중**에도 남아 있는 위상은 계속 진행한다. 새 개체는 첫 개체의 현재 위상에서 출발해 정해진 간격으로 배치된다. `agents`와 `solo`는 제어 속도로 반올림해 읽고 약 8 ms에 걸쳐 이전 출력에서 전환한다. 유효 범위를 넘어선 `solo`는 전체를 들려준다.
- **주파수**의 의미는 모델에 따라 다르다. SC의 [GbmanL](https://doc.sccode.org/Classes/GbmanL.html)은 기본 초당 22,050회 반복한다. Janus는 각 오디오 샘플 또는 제어 블록마다 위상을 적분한다. `freq`는 회전의 기준 속도이며 생략할 수 있다.

| `output` | 반환값 |
|---|---|
| `\wave` | 네트워크 전체를 읽은 신호 하나. 배율과 오프셋을 적용하기 전 범위는 −1…1이다. |
| `\xy` | 모든 회전 벡터의 평균 X, Y 두 좌표. 한 궤적에서 CV 두 개를 꺼낼 때 쓴다. |
| `\agents` | 분석용 개별 파형을 개체당 하나씩 꺼낸다. 각 쌍의 궤적을 따로 읽는다. |
| `\state` | 개체별로 원래 파형, A 위상, B 위상 순서다. `.clump(3)`으로 묶는다. 위상 단위는 한 바퀴가 1이다. |

`\agents`와 `\state`는 분석 채널 수를 결정해야 하므로 `agents`에 고정된 정수를 넣는다. 위상에는 회전마다 점프가 생긴다. 상태 채널 전체를 스피커로 보내지 않는다. `\xy`와 `\wave`에서는 `agents`에 제어 신호를 넣어도 된다.

## 예전 패치에서 바꿀 부분

개체 수의 이름은 `agents` 하나다. 이전 `n:`을 `agents:`로 바꾼다. `agent:`는 유효한 인자가 아니다. 열두 개 중 여덟 번째만 듣는 식은 `Janus.ar(agents: 12, solo: 8)`이다. 다섯 번째 위치 인자도 개체 수다. 예전 0.2의 운동과 출력을 사용하려면 `motion: 0`을 덧붙인다.

## 빌드와 검증

[언어 클래스](Classes/Janus.sc) · [C++ 플러그인](Source/Janus.cpp) · [위상 방정식과 합성](Source/JanusEngine.hpp) · [SC 도움말](HelpSource/Classes/Janus.schelp)

저장소 최상위에서 `./Janus/build.sh /path/to/supercollider`를 실행하면 scsynth와 supernova 플러그인을 빌드한다. 설치 확인은 [오프라인 렌더링 테스트](Tests/install.scd)를 사용한다.

[그래프](Tests/compile.scd), [위상과 동기화](Tests/server.scd), [실시간 개체 변경](Tests/agents.scd), [궤적 귀환](Tests/motion.cpp), [단일 파형](Tests/measure.cpp), [가산합성](Tests/additive.cpp)을 검사한다. 실제 서버 검증은 scsynth에서 진행했다. 가산합성은 각 부분음의 순간 주파수가 동작 레이트의 40…49%이면 점차 감쇠한다. 교차 위상 변조와 급격한 변조의 측파대에는 별도 대역 제한이 없다.
