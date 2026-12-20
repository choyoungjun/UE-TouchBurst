# Touch Burst

UE 5.7 게임 화면을 누른 자리에 두 겹의 원과 불꽃이 퍼집니다. 여러 손가락을 동시에 인식하고 마우스 왼쪽 클릭에도 반응합니다. 화면 위에 직접 그리므로 Niagara, 머티리얼, 텍스처를 추가할 필요가 없습니다.

[웹 체험](https://choyoungjun.github.io/skotos-lab/#touch-burst) · [플러그인 소스 ZIP](https://github.com/choyoungjun/UE-TouchBurst/releases/latest/download/TouchBurst.zip)

## 설치

1. UE 5.7 C++ 개발 환경을 준비합니다. 블루프린트 전용 프로젝트라면 C++ 클래스를 하나 추가한 후 에디터를 닫습니다.
2. ZIP 안의 TouchBurst 폴더를 프로젝트의 Plugins 아래에 복사합니다. 경로는 `MyGame/Plugins/TouchBurst/TouchBurst.uplugin`입니다.
3. 프로젝트 파일을 갱신하고 Development Editor 타깃을 빌드합니다. 플러그인 목록에서 Touch Burst가 켜져 있는지 확인하고 Play를 누릅니다.
4. 게임 뷰포트를 터치합니다. 마우스로 위치를 지정하려면 테스트 화면에 커서를 표시하고 게임의 마우스 잠금을 해제하세요. 게임 입력을 가로채지 않아 뒤의 버튼도 눌립니다.

## 기본값

프로젝트 설정 → 플러그인 → Touch Burst에서 변경하고 Play를 다시 시작합니다.

| 설정 | 기본값 | 설명 |
|---|---|---|
| Enabled | 켜짐 | 자동 입력 및 직접 호출 허용 |
| Mouse Clicks | 켜짐 | 왼쪽 클릭과 더블 클릭 허용 |
| Tint | 앰버 | 색과 불투명도 |
| Radius | 76 | Slate 단위 반경, 8~512 |
| Duration | 0.46초 | 0.1~3초 |
| Sparks | 12 | 0~32개 |
| Max Bursts | 16 | 1~64개, 초과 시 오래된 효과부터 교체 |

## 블루프린트

게임 인스턴스 서브시스템에서 **Touch Burst Subsystem**을 검색합니다. 뷰포트가 준비된 후 다음 함수를 호출할 수 있습니다.

- **Play Burst at UV**는 화면 왼쪽 위 (0, 0)부터 오른쪽 아래 (1, 1)까지 정규화한 위치를 받습니다. (0.5, 0.5)는 화면 중앙입니다. 화면 밖이거나 아직 준비되지 않았으면 false입니다.
- **Set Burst Style**에는 Make Touch Burst Style을 연결합니다. 변경값은 다음 효과부터 사용합니다.
- **Set Burst Enabled**를 끄면 남은 효과를 즉시 비웁니다.
- **Set Mouse Clicks Enabled**로 마우스 입력을 전환합니다. 터치로 에뮬레이션된 이벤트는 터치로 인식합니다.
- **Get Active Burst Count**로 현재 개수를 조회합니다.

기본 입력은 자동 처리됩니다. 같은 터치에서 수동으로 Play Burst at UV도 호출하면 효과가 두 번 나옵니다. 게임 뷰포트 전체 기준이며 월드 충돌이나 카메라 레이캐스트를 사용하지 않습니다.

## 검증

UE 5.7 Win64 Development Editor 빌드 및 TouchBurst 자동 테스트 2개 통과. 테스트용 게임 창에서 합성 터치 2개, 왼쪽 클릭 1개, 직접 좌표 1개의 재생과 종료를 확인했습니다. 모바일 실기기와 패키지 빌드는 미검증입니다.

에디터 콘솔에서 `Automation RunTests TouchBurst`를 실행하면 입력 변환과 수명 테스트를 다시 실행할 수 있습니다.

라이선스 미정. 재사용과 재배포는 저장소 소유자에게 문의해 주세요.
