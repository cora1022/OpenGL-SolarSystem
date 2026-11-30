# OpenGL Solar System

컴퓨터그래픽스 수업의 기말 프로젝트 과제로 만든 OpenGL GLUT 태양계입니다.
교재 「3차원 공간이 보이는 컴퓨터 그래픽스」(김성호)의 실습 흐름을 따라 수업에서 배운 방식 위주로 구현했습니다.

![기본 화면](docs/screenshots/main-view.png)

## 과제 요건

| 요건 | 구현 |
|---|---|
| 카메라 조작 | 극 좌표계 카메라 (교재 [코드 3-18] PolarView). 방향키로 상하좌우 이동하고 PgUp PgDn 으로 Zoom In Out |
| 줌 제약 | Zoom In 은 모든 천체가 창 안에 남는 거리까지 Zoom Out 은 가장 작은 천체가 2 픽셀 이상 보이는 거리까지 |
| 텍스처 | 모든 객체에 텍스처 매핑. 이미지는 영어 파일 이름의 BMP 이고 가로 세로가 256 ~ 512 사이 2^n |
| 재생과 정지 | 마우스 왼쪽 버튼 재생 오른쪽 버튼 일시 정지 |
| 창 크기 | 1024 x 768 |
| 태양 | 원점에 고정. 스스로 빛을 내고 행성들은 그 빛으로 음영이 생긴다 |
| 행성 8 개와 달 | 크기와 출발 위치가 모두 다르고 태양에서 멀수록 느리게 Y 축 기준 공전. 지구만 자전하고 달은 지구를 중심으로 공전 |
| 토성 고리 | 색이 다른 고리 3 개 |
| 주석 | `{` `}` 를 뺀 모든 줄에 주석 |

## 추가 기능

| 기능 | 교재 근거 |
|---|---|
| 궤도선 (1D 텍스처 점선) | Ch06 1D Texture Mapping [Code 06-21] 와 선 Anti-aliasing [코드 6-22] |
| 가운데 버튼 메뉴 (궤도선과 미니맵과 파일럿 모드 켜고 끄기 / 공전 속도 / 카메라 초기화) | Ch02 Menu Callback [Code 02-08] |
| 미니맵 | Ch04 Viewport 변환 [Code 04-07] 과 정사 투영 |
| 소행성대 | Ch03 계층 구조 [코드 3-12] 와 Ch06 renderSphere [코드 6-9] |
| 별 배경 | Ch09 Skybox [코드 9-1] |
| 태양 빛 번짐과 맥박 | Ch09 Billboard [코드 9-4] 와 glScalef |
| 태양 불꽃 | Ch08 Particle Systems [Code 08-05] [Code 08-06] |
| 파일럿 모드 | Ch03 파일럿 시점 좌표계 [코드 3-20] PilotView 와 Project 3-X |

위에서 내려다본 화면입니다. 오른쪽 위가 미니맵입니다.

![위에서 본 화면](docs/screenshots/top-view.png)

### 파일럿 모드

가운데 버튼 메뉴나 `P` 키로 켜면 비행기를 조종하듯 태양계 안을 날아다닐 수 있습니다.
비행기에 비해 행성이 크게 보이도록 이 모드에서는 태양계 전체를 6 배로 키워서 그립니다. 거리와 크기를 함께 키우기 때문에 천체끼리 겹치지 않습니다.
미니맵에는 지금 위치와 기수 방향이 초록색으로 표시됩니다.

![파일럿 모드](docs/screenshots/pilot-mode.png)

![소행성대를 지나는 파일럿 모드](docs/screenshots/pilot-asteroids.png)

## 조작

| 입력 | 기본 모드 (극 좌표계) | 파일럿 모드 |
|---|---|---|
| 마우스 왼쪽 버튼 | 애니메이션 재생 | 같음 |
| 마우스 오른쪽 버튼 | 일시 정지 | 같음 |
| 마우스 가운데 버튼 | 메뉴 | 같음 |
| ↑ ↓ | 카메라 위아래 이동 (고도각) | 기수 위아래 (Pitch) |
| ← → | 카메라 좌우 이동 (방위각) | 기수 좌우 (Yaw) |
| PgUp / PgDn | Zoom In / Zoom Out | 앞으로 / 뒤로 날기 |
| Home / End | 없음 | 기체 기울이기 (Roll) |
| P | 파일럿 모드 켜기 | 파일럿 모드 끄기 |
| ESC 또는 Q | 종료 | 같음 |

## 빌드와 실행

- Visual Studio 에서 `SolarSystem.sln` 을 열고 플랫폼을 x86 (Win32) 으로 빌드합니다. 프로젝트는 Visual Studio 2026 (도구 집합 v145) 으로 만들었습니다. 이전 버전에서 열면 도구 집합을 바꾸라는 안내가 나올 수 있습니다.
- 수업 실습 환경과 같은 freeglut 와 glaux 헤더와 라이브러리가 `external` 폴더에 들어 있어서 따로 설치할 것이 없습니다.
- 빌드가 끝나면 GLUT DLL 과 `Data` 폴더가 실행 파일 옆으로 복사됩니다.

## 폴더 구조

```
main.cpp              전체 소스 (줄마다 주석)
SolarSystem.sln       Visual Studio 솔루션
SolarSystem.vcxproj   Visual Studio 프로젝트
Data/                 텍스처 이미지 (BMP)
external/             freeglut 와 glaux 헤더 라이브러리 DLL
docs/                 구현 계획과 스크린샷
```

## 텍스처

- 토성 고리 무늬 (`saturn_ring.bmp`) 와 태양 불꽃 입자 (`particle.bmp`) 는 코드로 직접 만든 이미지입니다.
- 태양과 행성과 달 그리고 태양 빛 번짐 이미지는 교재 실습 자료(원출처 planetpixelemporium.com)를 과제 요건에 맞는 크기와 형식으로 변환해서 썼습니다.
