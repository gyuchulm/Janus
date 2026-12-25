// 각 괄호를 따로 실행한다. 서버는 켜져 있어야 한다. 모니터 출력은 없다.
// 01. 위상차의 코사인. 위에서부터 coupling 0, 7.6, 8.5, 14 Hz.
// 선이 평평해지면 두 위상 사이의 간격이 일정하다는 뜻이다.
(
{
    [0, 7.6, 8.5, 14].collect { |k|
        var p = Janus.ar(140,16,k,output: \state, motion:0);
        ((p[2] - p[1]) * 2pi).cos
    }
}.plot(1.0, minval: -1, maxval: 1);
)

// 02. 같은 140 Hz에 잠겨도 파형이 다르다. 왼쪽의 짧은 정착 구간을 지나 비교한다.
(
{ Janus.ar(140,16,[8.5,14],0.8, motion:0) }.plot(0.18, minval: -1, maxval: 1);
)

// 03. link 값을 0, 8, 18로 바꿔 다시 실행한다.
// 각 줄은 이웃 사이의 위상차 코사인. 마지막 줄은 4번과 1번의 연결이다.
(
var link = 8;
{
    var ring = Janus.ar(140,16,20,0.8,agents:4,link:link,detune:8,output: \state, motion:0).clump(3);
    ring.collect { |v,i| ((ring.wrapAt(i+1)[1] - v[2]) * 2pi).cos }
}.plot(1.2, minval: -1, maxval: 1);
)

// 04. 같은 쌍에서 얻은 평면 좌표 X와 Y를 시간에 따라 본다.
(
{ Janus.kr(0.5,0.4,0.17,output: \xy, motion:0) }.plot(6, minval: -1, maxval: 1);
)

// 05. 같은 네 개체와 위상으로 비교. 위는 전체 파형, 아래는 개별 파형의 산술 평균.
// 이 비교에서만 개별 출력을 요청한다. 기본 Janus.ar는 하나의 신호를 낸다.
(
{
    var net = Janus.ar(140,16,20,agents:4,link:8,additive:0, motion:0);
    var parts = Janus.ar(140,16,20,agents:4,link:8,output:\agents, motion:0);
    [net, parts.mean]
}.plot(0.08, minval: -1, maxval: 1);
)

// 06. 한 개체. 두 파형에서 같은 위상차가 진행하는 동안 중심 속도를 비교한다.
(
{
    [0, 0.5, -0.5].collect { |skew|
        var p = Janus.ar(140,16,7.6,skew:skew,output:\state, motion:0);
        DC.ar(140) + (skew * 7.6 * ((p[2] - p[1]) * 2pi).sin)
    }
}.plot(0.8, minval: 136, maxval: 144);
)

// 07. 140 Hz 한 주기 전과 현재의 파형 차이. 0에 가까우면 한 주기마다 반복된다.
// 0.6초에 link를 올리고 2.6초에 푼다. 위는 8개, 아래는 16개다.
(
{
    var time = Line.kr(0, 3.6, 3.6);
    var connected = ((time > 0.6) * (time < 2.6)).lag(0.06);
    [[8, 36, 24], [16, 54, 48]].collect { |spec|
        var x = Janus.ar(140, 16, spec[1], agents:spec[0], link:connected * spec[2],
            detune:6, additive:1, tilt:0.65, motion:0);
        Amplitude.kr(x - DelayC.ar(x, 0.01, 1/140), 0.01, 0.03)
    }
}.plot(3.6, minval:0, maxval:0.4);
)

// 08. 같은 입력에서 내부 위상차가 달라지는지 본다. 위는 0.2, 아래는 0.3.
// 각 줄은 같은 개체의 두 위상으로 만든 평면 궤적의 반지름이다.
(
{
    [0, 0.75].collect { |m|
        var xy = Janus.ar(140,16,7.6,output:\xy,motion:m);
        (xy[0].squared + xy[1].squared).sqrt
    }
}.plot(1.6, minval:0, maxval:1);
)

// 09. 상태 하나를 세 방식으로 비교한다. X, Y, 곡선을 지나는 소리.
// 두 인스턴스는 같은 초기조건을 쓰며 출력 방식이 운동에 영향을 주지 않는다.
(
{
    var xy = Janus.ar(140,16,7.6,1,output:\xy,motion:1);
    var sound = Janus.ar(140,16,7.6,1,motion:1);
    xy ++ [sound]
}.plot(0.1, minval:-1, maxval:1);
)
