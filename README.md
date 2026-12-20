# Touch Burst

UE 5.7 게임 화면을 누른 자리에 두 겹의 원과 불꽃이 퍼집니다. 여러 손가락을 동시에 인식하고 마우스 왼쪽 클릭에도 반응합니다. 기본 Slate 모드는 에셋 없이 작동합니다. Niagara 모드에서는 원하는 Niagara System을 재생할 수 있습니다. 웹 체험은 Slate 효과만 보여 줍니다.

[웹 체험](https://choyoungjun.github.io/skotos-lab/#touch-burst) · [플러그인 소스 ZIP](https://github.com/choyoungjun/UE-TouchBurst/releases/latest/download/TouchBurst.zip)

## 설치

1. UE 5.7 C++ 개발 환경을 준비합니다. 블루프린트 전용 프로젝트라면 C++ 클래스를 하나 추가한 후 에디터를 닫습니다.
2. ZIP 안의 TouchBurst 폴더를 프로젝트의 Plugins 아래에 복사합니다. 경로는 `MyGame/Plugins/TouchBurst/TouchBurst.uplugin`입니다.
3. 프로젝트 파일을 갱신하고 Development Editor 타깃을 빌드합니다. 플러그인 목록에서 Touch Burst와 Niagara가 켜져 있는지 확인하고 Play를 누릅니다.
4. 게임 뷰포트를 터치합니다. 마우스로 위치를 지정하려면 테스트 화면에 커서를 표시하고 게임의 마우스 잠금을 해제하세요. 게임 입력을 가로채지 않아 뒤의 버튼도 눌립니다.

## 내 Niagara 파티클 사용하기

1. 프로젝트 설정 → 플러그인 → Touch Burst에서 **Effect Type**을 **Niagara**로 선택합니다.
2. **Niagara System**에 프로젝트의 단발성 시스템(예시 이름 `NS_TouchEffect`)을 지정하고 Play를 다시 시작합니다. 시스템 에셋은 ZIP에 포함되지 않습니다. 지정하지 않으면 Slate로 동작합니다.
3. 카메라 이동 시 입자도 함께 움직이도록 이미터의 **Local Space**를 켜세요. 발광 효과에는 Unlit, Additive 머티리얼을 권장합니다. Scale은 컴포넌트 배율이며 실제 크기 변화는 이미터 설정에 따라 다릅니다.
4. 패키징 시 설정에만 지정한 에셋은 쿠킹 대상에서 빠질 수 있습니다. 게임에서 사용하는 블루프린트에 직접 연결하거나 Packaging의 Additional Asset Directories to Cook에 해당 폴더를 추가하세요.

Niagara 모드는 첫 번째 로컬 플레이어의 카메라 앞 평면에 터치 좌표를 투영하고 매 프레임 위치를 갱신합니다. 단일 화면 기준입니다. 가까운 지형과 불투명한 HUD·UMG가 가릴 수 있습니다. Sort Priority는 월드 내 반투명 정렬에 적용됩니다. UI 위에 항상 표시하려면 Slate를 선택하세요. 게임 일시 정지 중에는 월드 파티클도 멈출 수 있습니다.

## 클릭 없이 화면에 Niagara 재생하기 (1.2.0)

블루프린트에서 **Get Touch Burst Subsystem**의 반환 핀을 끌어 다음 노드 중 하나에 연결하세요. 입력 이벤트 없이 보상 획득이나 레벨 업 시점에 호출할 수 있습니다. 기본 클릭 효과가 Slate여도 동작합니다.

| 노드 | 위치 입력 | 화면 중앙 예시 |
|---|---|---|
| Play Screen Niagara at UV | 왼쪽 위 (0, 0) ~ 오른쪽 아래 (1, 1) | (0.5, 0.5) |
| Play Screen Niagara at Pixel | 게임 뷰포트 픽셀, 왼쪽 위 기준 | 1920×1080에서 (960, 540) |

예를 들어 보상 획득 이벤트에서 **Play Screen Niagara at UV**를 호출하고 System에 보상용 Niagara System, UV에 (0.5, 0.5), Scale에 1, Sort Priority에 100을 지정합니다. UMG 위젯 위치는 Local to Viewport 노드의 **Pixel Position**을 Pixel 핀에 연결하세요. 픽셀 위치는 호출 시 UV로 변환하므로 해상도가 바뀌어도 화면에서 같은 비율의 위치를 유지합니다.

두 노드는 생성된 Niagara Component를 반환합니다. **Is Valid** 확인 후 사용자 파라미터를 설정하거나 Deactivate를 호출할 수 있습니다. 뷰포트와 카메라가 준비되지 않았거나, 비활성 상태이거나, 에셋이 없거나, 좌표가 화면 밖이거나, 배율이 0 이하이면 None을 반환합니다.

클릭용 시스템을 변경해도 직접 생성한 효과는 유지됩니다. Max Bursts는 기본 효과와 별도 호출 효과에 각각 적용됩니다. Niagara Max Lifetime과 Camera Distance는 공통입니다. Set Burst Enabled를 끄면 모두 종료됩니다.

## 기본값

프로젝트 설정 → 플러그인 → Touch Burst에서 변경하고 Play를 다시 시작합니다.

| 설정 | 기본값 | 설명 |
|---|---|---|
| Enabled | 켜짐 | 자동 입력 및 직접 호출 허용 |
| Mouse Clicks | 켜짐 | 왼쪽 클릭과 더블 클릭 허용 |
| Multi Touch | 켜짐 | 끄면 터치 인덱스 0만 허용 |
| Effect Type | Slate | Slate 또는 Niagara |
| Scale | 1 | Niagara 컴포넌트 배율 |
| Sort Priority | 100 | 반투명 정렬 우선순위 |
| Camera Distance | 100 cm | 카메라 앞 평면까지의 거리 |
| Niagara Max Lifetime | 3초 | 반복 효과도 지정 시간 후 제거, 0.1~30초 |
| Tint | 앰버 | 색과 불투명도 |
| Radius | 76 | Slate 단위 반경, 8~512 |
| Duration | 0.46초 | 0.1~3초 |
| Sparks | 12 | 0~32개 |
| Max Bursts | 16 | 1~64개, 초과 시 오래된 효과부터 교체 |

## 블루프린트

게임 인스턴스 서브시스템에서 **Touch Burst Subsystem**을 검색합니다. 뷰포트가 준비된 후 다음 함수를 호출할 수 있습니다.

- **Play Burst at UV**는 화면 왼쪽 위 (0, 0)부터 오른쪽 아래 (1, 1)까지 정규화한 위치를 받습니다. (0.5, 0.5)는 화면 중앙입니다. 화면 밖이거나 아직 준비되지 않았으면 false입니다.
- **Set Niagara System**에 시스템, 배율, 정렬 우선순위를 연결하면 기존 클릭 효과를 지우고 이후 입력에 적용합니다. None을 전달하면 Slate로 돌아옵니다.
- **Set Burst Style**에는 Make Touch Burst Style을 연결합니다. 변경값은 다음 효과부터 사용합니다.
- **Set Burst Enabled**를 끄면 남은 효과를 즉시 비웁니다.
- **Set Mouse Clicks Enabled**로 마우스 입력을 전환합니다. 터치로 에뮬레이션된 이벤트는 터치로 인식합니다.
- **Get Active Burst Count**로 현재 개수를 조회합니다.

기본 입력은 자동 처리됩니다. 같은 터치에서 수동으로 Play Burst at UV도 호출하면 효과가 두 번 나옵니다. 게임 뷰포트 전체 기준이며 월드 충돌이나 카메라 레이캐스트를 사용하지 않습니다.

## 검증

UE 5.7 Win64 Development Editor 빌드 및 TouchBurst 자동 테스트 2개 통과. 엔진의 Radial Burst를 지정하고 테스트용 게임 창에서 합성 터치 2개, 왼쪽 클릭 1개, 기본 효과 직접 호출 1개와 별도 UV·픽셀 호출 2개를 동시에 재생하고 종료를 확인했습니다. 두 좌표를 화면으로 다시 투영해 1픽셀 이내 오차를 검증했습니다. [실행 화면](https://choyoungjun.github.io/skotos-lab/touch-niagara.webp) · 모바일 실기기와 패키지 빌드는 미검증입니다.

에디터 콘솔에서 `Automation RunTests TouchBurst`를 실행하면 입력 변환과 수명 테스트를 다시 실행할 수 있습니다.

라이선스 미정. 재사용과 재배포는 저장소 소유자에게 문의해 주세요.
