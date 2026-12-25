// Janus 0.3 · 처음엔 클래스 재컴파일 후 서버도 새로 시작한다.
// 이 파일은 블록 하나와 한 줄씩 실행하는 실험으로 구성된다.
// 01. 서버가 켜져 있을 때 괄호 전체를 실행하면 j 하나가 준비된다.
(
j = Ndef(\janus, { |freq=140, agents=1, spread=16, coupling=7.6, link=5,
    detune=1, shape=0.8, skew=0, additive=0.2, tilt=0.65, motion=0.75, solo=0, amp=0.085|
    var signal = Janus.ar(freq, spread, coupling.lag(0.06), shape.lag(0.03),
        agents:agents, link:link.lag(0.06), detune:detune, solo:solo,
        skew:skew.lag(0.05), additive:additive.lag(0.04), tilt:tilt.lag(0.05),
        motion:motion.lag(0.04));
    LeakDC.ar(signal) * amp.clip(0, 0.18)
});
)
j.play;

// 01a. 한 개체. 입력값이 고정돼 있어도 움직임의 이력이 다음 속도에 돌아온다.
j.set(\agents, 1, \freq, 140, \spread, 16, \coupling, 7.6, \motion, 0, \shape, 0.8, \skew, 0, \solo, 0);
j.set(\motion, 0.75);      // 0.2의 규칙적인 위상 미끄러짐과 비교
j.set(\motion, 1, \shape, 1);  // 궤적이 곡선을 통과하는 방향과 속도만 읽는다
j.set(\shape, 0);          // 같은 움직임에서 Y 좌표만
j.set(\shape, 1);

// 01b. 같은 궤적에서 8개를 결합한다. additive만 움직여 두 출력을 비교한다.
j.set(\agents, 8, \spread, 16, \coupling, 4, \link, 5, \detune, 1, \motion, 0.75, \shape, 1, \additive, 0, \solo, 0);
j.set(\additive, 0.2);
j.set(\additive, 1);
j.set(\motion, 0.2);       // 각 부분음에 남는 움직임의 양을 줄인다
j.set(\motion, 0.75);

// 02. 여기서부터는 motion을 0으로 두고 이웃 결합만 비교한다.
j.set(\agents, 8, \coupling, 36, \link, 0, \additive, 1, \detune, 6, \skew, 0, \solo, 0, \motion, 0, \shape, 0.8);
j.set(\link, 8);           // 두 무리의 속도
j.set(\link, 16);          // 천천히 밀리는 경계
j.set(\link, 24);          // 140 Hz의 정수배로 모이는 구간
j.set(\solo, 7);           // 일곱 번째 부분음만 꺼낸다. 그동안 나머지도 계속 결합한다.
j.set(\link, 8);
j.set(\solo, 0);

// 03. 같은 상태를 다르게 읽기. 계산 중인 위상은 계속 진행한다.
j.set(\additive, 0);       // 전체 위상을 모아 한 번에 변형하는 파형
j.set(\additive, 0.55);    // 두 방식 사이
j.set(\additive, 1);       // 부분음의 합
j.set(\tilt, 0.2);         // 고차 부분음 강조
j.set(\tilt, 1.4);         // 낮은 차수 위주
j.set(\tilt, 0.65);

// 04. 개체 16개. 위상이 잠기는 경계는 개체 수에 따라 옮겨간다.
j.set(\agents, 16, \coupling, 54, \link, 0, \detune, 6, \skew, 0, \additive, 1, \solo, 0, \motion, 0);
j.set(\link, 18);
j.set(\link, 26);
j.set(\link, 48);
j.set(\additive, 0.65, \shape, 0.9);

// 05. 한 개체로 줄인다. 내부 두 위상이 서로를 다른 힘으로 당기게 한다.
j.set(\agents, 1, \freq, 140, \spread, 16, \coupling, 7.6, \skew, 0, \shape, 0.8, \solo, 0, \motion, 0);
j.set(\skew, 0.5);         // 중심이 위상차를 따라 움직임
j.set(\skew, -0.5);        // 반대쪽이 끌어당김
j.set(\coupling, 7.98);    // 임계점 직전
j.set(\coupling, 8.5);     // 잠금
j.set(\skew, 0);
j.set(\coupling, 14);      // 같은 중심 속도에서 다른 배음
j.set(\shape, 0);          // 두 사인파의 평균
j.set(\shape, 0.8);

// 06. 네 개체에서 한 쌍이 서로 다른 집단을 따라가는 실험.
j.set(\agents, 4, \coupling, 20, \link, 18, \detune, 8, \skew, 0, \additive, 0, \solo, 0, \motion, 0);
j.set(\solo, 4);
j.set(\coupling, 7.6);
j.set(\solo, 0);
j.set(\coupling, 20);
j.stop;                    // 모니터만 닫기. 다시 들을 때 j.play;
j.clear(0.2);              // 정리. 01부터 다시 시작
