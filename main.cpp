// ============================================================================
// 컴퓨터그래픽스 기말 프로젝트 : Solar System
// 교재 「3차원 공간이 보이는 컴퓨터 그래픽스」(김성호) 실습 흐름을 따라 만들었다
//   Project 3-II (계층 구조 태양계)  → [코드 3-12] 행렬 스택으로 공전과 자전
//   Project 5-I  (조명과 음영)       → [코드 5-1] 태양 위치 점광원과 Gouraud Shading
//   Project 6-VI (텍스처 매핑)       → [코드 6-3] 텍스처 읽기와 [코드 6-9] renderSphere
//   Project 9-III (태양 빛 번짐)     → [코드 9-4] Billboard 를 세 축으로 넓혀 적용
//   Ch09 Sec01 Skybox (별 배경)      → [코드 9-1] Skybox 처럼 상자 6면에 텍스처를 붙인다
// 추가 기능
//   1. 궤도선   : Ch06 Sec03-6 1D Texture Mapping [Code 06-21] 과 Anti-aliasing [코드 6-22]
//   2. 메뉴     : Ch02 Sec05 Menu Callback [Code 02-08]
//   3. 미니맵   : Ch04 Sec05 Viewport 변환 [Code 04-07] 과 Ch04 Sec02 정사 투영
//   4. 소행성대 : Ch03 Sec02 계층 구조 [코드 3-12] 와 Ch06 renderSphere [코드 6-9]
//   5. 태양 불꽃 : Ch08 Sec04 불(Fire) 와 Sec05 불꽃(Flames) [Code 08-05] [Code 08-06] 파티클
//   6. 태양 빛 번짐 맥박 : Ch03 Sec01-3 크기 조절 glScalef 와 Timer 로 크기와 밝기를 바꾼다
//   7. 파일럿 모드 : Ch03 Sec03-4 파일럿 시점 좌표계 [코드 3-20] PilotView 와 Project 3-X
//                    태양계 전체를 glScalef 로 6 배 키워 비행기에 비해 행성이 크게 보이게 한다
// 조작 방법
//   마우스 왼쪽 버튼   : 전체 애니메이션 재생
//   마우스 오른쪽 버튼 : 일시 정지 (다시 왼쪽 버튼을 누르면 이어서 재생)
//   방향키 ↑ ↓        : 카메라를 위아래로 이동 (극 좌표계 고도각)
//   방향키 ← →        : 카메라를 좌우로 이동 (극 좌표계 방위각)
//   PgUp / PgDn        : Zoom In / Zoom Out (극 좌표계 반지름)
//   마우스 가운데 버튼 : 메뉴 (궤도선 미니맵 파일럿 모드 켜고 끄기, 공전 속도, 카메라 초기화, 종료)
//   P                  : 파일럿 모드 켜고 끄기 (메뉴의 Pilot Mode 와 같다)
//   파일럿 모드에서는 키가 바뀐다 (교재 Project 3-X)
//     ↑ ↓ : 기수 위아래 (Pitch)   ← → : 기수 좌우 (Yaw)
//     PgUp / PgDn : 앞으로 / 뒤로 날기   Home / End : 기체 기울이기 (Roll)
//   ESC 또는 Q         : 프로그램 종료
// ============================================================================

#include <windows.h>                         // glaux 와 MessageBox 가 쓰는 Windows 자료형을 먼저 가져온다
#include <stdio.h>                           // fopen 으로 텍스처 파일이 있는지 확인할 때 쓴다
#include <stdlib.h>                          // free 로 이미지 메모리를 돌려주고 exit 로 종료할 때 쓴다
#include <math.h>                            // sin cos tan fmod 같은 수학 함수를 쓴다
#include <glut.h>                            // 교재처럼 GLUT 헤더를 가져온다 (freeglut 가 같은 이름으로 제공한다)
#include <glu.h>                             // gluPerspective 와 gluDisk 같은 GLU 함수를 쓴다
#include <glaux.h>                           // 교재 [코드 6-2] 의 auxDIBImageLoad 로 BMP 파일을 읽는다

#ifndef GL_MULTISAMPLE                       // 수업용 gl.h 는 OpenGL 1.1 이라 교재 예제 [Code 06-23] 이 쓰는 멀티샘플 상수가 없으면
#define GL_MULTISAMPLE 0x809D                // OpenGL 1.3 표준 값으로 직접 정의한다 (Anti-aliasing 켜기용)
#endif                                       // 정의 끝

// ---------------------------------------------------------------------------
// 1. 창과 투영에 관한 상수
// ---------------------------------------------------------------------------
const int     WIN_W  = 1024;                 // 과제 요건 04-④ : 창 넓이 1024
const int     WIN_H  = 768;                  // 과제 요건 04-④ : 창 높이 768
const GLfloat FOVY   = 45.0f;                // gluPerspective 의 세로 시야각 (도)
const GLfloat Z_NEAR = 1.0f;                 // 가까운 절단면 (0 이면 깊이 버퍼가 망가져서 1 로 둔다)
const GLfloat Z_FAR  = 3000.0f;              // 먼 절단면 (별 배경 상자 모서리까지 들어오도록 넉넉히 둔다)
const GLfloat DEG2RAD = 3.14159265f / 180.0f;   // 도를 라디안으로 바꾸는 값

// ---------------------------------------------------------------------------
// 2. 텍스처 목록 (교재 [코드 6-3] 처럼 파일 이름 배열과 텍스처 이름 배열을 둔다)
//    모든 이미지는 24bit BMP 이고 가로 세로가 256~512 사이의 2^n 이다 (과제 요건 02-③)
// ---------------------------------------------------------------------------
const int TEX_SUN     = 0;                   // 태양 텍스처 번호
const int TEX_MERCURY = 1;                   // 수성 텍스처 번호
const int TEX_VENUS   = 2;                   // 금성 텍스처 번호
const int TEX_EARTH   = 3;                   // 지구 텍스처 번호
const int TEX_MARS    = 4;                   // 화성 텍스처 번호
const int TEX_JUPITER = 5;                   // 목성 텍스처 번호
const int TEX_SATURN  = 6;                   // 토성 텍스처 번호
const int TEX_URANUS  = 7;                   // 천왕성 텍스처 번호
const int TEX_NEPTUNE = 8;                   // 해왕성 텍스처 번호
const int TEX_MOON    = 9;                   // 달 텍스처 번호
const int TEX_RING    = 10;                  // 토성 고리 텍스처 번호 (동심원 무늬)
const int TEX_GLOW    = 11;                  // 태양 빛 번짐 텍스처 번호 (교재 자료 Sunshine.bmp)
const int TEX_STARS   = 12;                  // 별 배경 텍스처 번호
const int TEX_PARTICLE = 13;                 // 태양 불꽃 파티클 텍스처 번호 (가운데가 밝고 가장자리로 갈수록 어두운 동그란 빛)
const int TEX_NUM     = 14;                  // 텍스처 전체 개수

const char* TextureName[TEX_NUM] = {         // 텍스처 파일 경로 (이름은 모두 영어 : 과제 요건 02-④)
    "Data/sun.bmp",                          // 0 태양
    "Data/mercury.bmp",                      // 1 수성
    "Data/venus.bmp",                        // 2 금성
    "Data/earth.bmp",                        // 3 지구
    "Data/mars.bmp",                         // 4 화성
    "Data/jupiter.bmp",                      // 5 목성
    "Data/saturn.bmp",                       // 6 토성
    "Data/uranus.bmp",                       // 7 천왕성
    "Data/neptune.bmp",                      // 8 해왕성
    "Data/moon.bmp",                         // 9 달
    "Data/saturn_ring.bmp",                  // 10 토성 고리
    "Data/sun_glow.bmp",                     // 11 태양 빛 번짐
    "Data/stars.bmp",                        // 12 별 배경
    "Data/particle.bmp"                      // 13 태양 불꽃 파티클 (256x256 으로 직접 만든 이미지)
};                                           // 파일 이름 배열 끝

GLuint Texture[TEX_NUM];                     // glGenTextures 로 받은 텍스처 이름을 저장한다

// ---------------------------------------------------------------------------
// 3. 태양계 크기와 움직임에 관한 값
//    이웃 궤도 사이 간격은 두 천체 반지름의 합보다 크게 잡아 서로 겹치지 않게 했다 (과제 요건 05-02)
//    공전 속도는 케플러 제3법칙(주기² ∝ 거리³)처럼 바깥 행성일수록 느리게 줄였다 (과제 요건 05-06)
// ---------------------------------------------------------------------------
struct Planet {                              // 행성 하나의 정보를 묶는 구조체
    GLfloat Radius;                          // 행성 반지름
    GLfloat Orbit;                           // 태양 중심에서 행성 중심까지 거리 (공전 반지름)
    GLfloat Speed;                           // Timer 한 번에 늘어나는 공전 각도 (도)
    GLfloat Angle;                           // 지금 공전 각도 (도) 처음 값이 첫 장면의 위치다
    int     TexIndex;                        // 이 행성이 쓰는 텍스처 번호
};                                           // 구조체 끝

const int PLANET_NUM = 8;                    // 태양을 뺀 행성 수
const int EARTH      = 2;                    // Planets 배열에서 지구의 위치
const int SATURN     = 5;                    // Planets 배열에서 토성의 위치

Planet Planets[PLANET_NUM] = {               // 반지름 궤도 공전속도 시작각도 텍스처 순서
    { 1.0f,  8.0f, 3.00f,  30.0f, TEX_MERCURY },   // 수성 : 가장 작고 가장 빠르다
    { 1.5f, 12.0f, 1.63f, 250.0f, TEX_VENUS   },   // 금성
    { 1.6f, 17.0f, 0.97f, 120.0f, TEX_EARTH   },   // 지구 : 달 궤도까지 3.1 을 차지한다
    { 1.2f, 22.0f, 0.66f, 200.0f, TEX_MARS    },   // 화성
    { 3.0f, 29.0f, 0.43f, 320.0f, TEX_JUPITER },   // 목성 : 가장 크다
    { 2.4f, 39.0f, 0.28f,  60.0f, TEX_SATURN  },   // 토성 : 고리 바깥 반지름 5.5 를 차지한다
    { 2.0f, 48.0f, 0.20f, 160.0f, TEX_URANUS  },   // 천왕성
    { 1.9f, 55.0f, 0.17f, 290.0f, TEX_NEPTUNE }    // 해왕성 : 가장 멀고 가장 느리다
};                                           // 행성 배열 끝

const GLfloat SUN_RADIUS   = 5.0f;           // 태양 반지름 (원점에 고정 : 과제 요건 05-05)
const GLfloat MOON_RADIUS  = 0.5f;           // 달 반지름 (가장 작은 천체)
const GLfloat MOON_ORBIT   = 2.6f;           // 지구 중심에서 달 중심까지 거리
const GLfloat MOON_SPEED   = 2.40f;          // Timer 한 번에 늘어나는 달 공전 각도 (도)
const GLfloat EARTH_SPIN_SPEED = 5.00f;      // Timer 한 번에 늘어나는 지구 자전 각도 (도)
const GLfloat STAR_BOX     = 800.0f;         // 별 배경 상자(Skybox)의 절반 크기 (카메라 최대 거리보다 훨씬 크다)
const GLfloat STAR_TILE_S  = 2.0f;           // 별 텍스처를 한 면에 가로로 반복하는 횟수 (별이 크게 번지지 않게 한다)
const GLfloat STAR_TILE_T  = 4.0f;           // 세로 반복 횟수 (이미지가 2:1 이라 세로를 두 배로 해서 별 모양을 맞춘다)
const GLfloat GLOW_SIZE    = SUN_RADIUS * 1.9f;   // 태양 빛 번짐 사각형의 절반 크기

// 추가 기능 5 : 태양 불꽃 (교재 Ch08 Sec04 불(Fire) 과 Sec05 불꽃(Flames), 예제 [Code 08-05] [Code 08-06])
//   태양 구는 움직이지 않고 표면에서 튀어 오른 빛 입자만 올라갔다 떨어진다 (과제 요건 05-05 유지)
typedef struct {                             // 파티클 하나의 정보 (교재 예제의 particles 구조체와 같은 항목)
    bool  active;                            // 살아 있는지
    float life;                              // 남은 수명 (1 에서 0 으로 줄고 투명도로도 쓴다)
    float fade;                              // Timer 한 번에 줄어드는 수명
    float r, g, b;                           // 색 (r 과 b 는 고정이고 g 는 수명에 따라 바뀐다)
    float x, y, z;                           // 위치 (태양 중심 기준)
    float xi, yi, zi;                        // 속도 (Timer 한 번에 움직이는 거리)
    float xg, yg, zg;                        // 당기는 힘 (교재는 아래로 당기는 중력이고 여기서는 태양 중심으로 당긴다)
} particles;                                 // 구조체 이름 (교재와 같다)
const int     MAX_PARTICLES  = 220;          // 파티클 개수 (교재 예제는 1000 개지만 태양이 하얗게 뭉개지지 않을 만큼만 둔다)
const GLfloat PARTICLE_SIZE  = 0.50f;        // 파티클 사각형의 절반 크기 (수명이 줄면 같이 작아진다)
const GLfloat FLAME_PULL     = 0.008f;       // 태양 중심으로 당기는 힘 (속도 0.13 이면 약 1.1 높이까지 올라갔다 떨어진다)
particles particle[MAX_PARTICLES];           // 파티클 배열 (교재와 같은 이름)

// 불꽃이 표면 전체에 고르게 흩어지면 잡음처럼 보여서 몇 군데 "활동 지점"에서 몰아서 뿜어 올린다
struct FlareSpot {                           // 불꽃이 솟는 활동 지점 하나
    float dx, dy, dz;                        // 태양 중심에서 지점을 향하는 단위 벡터
    float tx, ty, tz;                        // 지점에서 표면을 따라가는 단위 벡터 (불꽃이 이 방향으로 휘어 고리 모양이 된다)
    float life;                              // 지점의 남은 수명 (0 이 되면 다른 곳으로 옮겨 간다)
};                                           // 구조체 끝
const int FLARE_SPOT_NUM = 5;                // 활동 지점 개수
FlareSpot Spots[FLARE_SPOT_NUM];             // 활동 지점 배열

GLfloat GlowPhase = 0.0f;                    // 태양 빛 번짐이 커졌다 작아지는 주기의 현재 위치 (라디안, 0 ~ 2π 반복)
const GLfloat GLOW_PHASE_STEP = 0.05f;       // Timer 한 번에 늘어나는 위상 (30ms x 2π/0.05 ≒ 3.8 초에 한 번 숨 쉬듯 반복)
GLfloat MoonAngle = 45.0f;                   // 지금 달 공전 각도 (도)
GLfloat EarthSpin = 0.0f;                    // 지금 지구 자전 각도 (도)

// 토성 고리 3개 : 안쪽과 바깥쪽 반지름을 토성 반지름의 배수로 적는다 (과제 요건 05-07)
const GLfloat RingInner[3] = { 1.25f, 1.60f, 1.95f };            // 고리 안쪽 반지름 배수
const GLfloat RingOuter[3] = { 1.55f, 1.90f, 2.30f };            // 고리 바깥쪽 반지름 배수
const GLfloat RingColor[3][3] = {                                // 고리마다 다른 색 (텍스처 무늬에 곱해진다)
    { 0.95f, 0.85f, 0.55f },                                     // 안쪽 고리 : 연한 노랑
    { 0.90f, 0.55f, 0.30f },                                     // 가운데 고리 : 주황
    { 0.55f, 0.70f, 0.90f }                                      // 바깥 고리 : 회청색
};                                                               // 고리 색 배열 끝

const GLfloat TWO_PI = 6.28318531f;          // 2π : 원 한 바퀴 (궤도선과 텍스처 반복 계산에 쓴다)

// 추가 기능 1 : 궤도선 (교재 Ch06 Sec03-6 색상을 이용한 Texture Mapping, 예제 [Code 06-21] 1D 텍스처)
#define stripeImageWidth 32                  // 1D 텍스처 텍셀 수 (교재 [Code 06-21] 과 같은 이름과 크기)
GLubyte stripeImage[4 * stripeImageWidth];   // 1D 텍스처 배열 (텍셀 하나에 R G B A 4 바이트)
GLuint  OrbitTexture = 0;                    // 궤도선에 쓸 1D 텍스처 이름
const int     ORBIT_SEG  = 180;              // 궤도 원 하나를 나누는 선분 수 (2도 간격)
const GLfloat ORBIT_DASH = 0.5f;             // 궤도 길이 1 당 1D 텍스처 반복 횟수 (모든 궤도에서 점선 간격이 같아진다)

// 추가 기능 4 : 소행성대 (교재 [코드 3-12] 계층 구조 + [코드 6-9] renderSphere)
//   화성 바깥 끝(22 + 1.2 = 23.2)과 목성 안쪽 끝(29 - 3 = 26) 사이에만 놓아 행성과 겹치지 않게 했다 (과제 요건 05-02)
struct Asteroid {                            // 소행성 하나의 정보를 묶는 구조체
    GLfloat Orbit;                           // 태양 중심에서 소행성 중심까지 거리
    GLfloat Radius;                          // 소행성 반지름
    GLfloat Height;                          // 공전면에서 위아래로 벗어난 높이 (띠가 납작한 판처럼 보이지 않게 한다)
    GLfloat Speed;                           // Timer 한 번에 늘어나는 공전 각도 (도)
    GLfloat Angle;                           // 지금 공전 각도 (도)
};                                           // 구조체 끝
const int     ASTEROID_NUM = 70;             // 소행성 개수
const GLfloat BELT_INNER   = 24.0f;          // 소행성 궤도 최솟값 (24.0 - 최대 반지름 0.65 = 23.35 > 화성 바깥 끝 23.2)
const GLfloat BELT_OUTER   = 25.2f;          // 소행성 궤도 최댓값 (25.2 + 최대 반지름 0.65 = 25.85 < 목성 안쪽 끝 26)
const GLfloat ASTEROID_MIN_RADIUS = 0.50f;   // 소행성 반지름 최솟값 (달과 같아서 Zoom Out 한계에서도 보인다)
const GLfloat ASTEROID_MAX_RADIUS = 0.65f;   // 소행성 반지름 최댓값
Asteroid Asteroids[ASTEROID_NUM];            // 소행성 배열 (값은 MyInit 에서 난수로 채운다)

// ---------------------------------------------------------------------------
// 4. 애니메이션과 카메라 상태
// ---------------------------------------------------------------------------
bool IsPlaying = false;                      // 재생 중인지 (처음에는 멈춰 있고 왼쪽 클릭으로 시작한다)
const int TIMER_MS = 30;                     // Timer 간격 (밀리초) 약 33 프레임

// 카메라는 교재 [코드 3-18] 극 좌표계 PolarView 로 표현한다 (과제 요건 01-②)
const GLfloat START_RADIUS    = 170.0f;      // 처음 카메라 거리 (메뉴의 Reset Camera 도 이 값으로 돌아간다)
const GLfloat START_ELEVATION = 60.0f;       // 처음 고도각
const GLfloat START_AZIMUTH   = 30.0f;       // 처음 방위각
GLfloat Radius    = START_RADIUS;            // 카메라와 원점(태양) 사이 거리
GLfloat Elevation = START_ELEVATION;         // 고도각 (0 이면 바로 위 90 이면 공전면 옆 180 이면 바로 아래)
GLfloat Azimuth   = START_AZIMUTH;           // 방위각 (공전면을 따라 도는 각도)
const GLfloat ELEVATION_STEP = 2.0f;         // ↑ ↓ 한 번에 바뀌는 고도각
const GLfloat AZIMUTH_STEP   = 2.0f;         // ← → 한 번에 바뀌는 방위각
const GLfloat ZOOM_STEP      = 4.0f;         // PgUp PgDn 한 번에 바뀌는 거리

// 줌 제약 (과제 요건 01-③) 값은 MyInit 에서 계산한다
GLfloat MinRadius = 0.0f;                    // Zoom In 한계 : 이보다 가까우면 바깥 행성이 창을 벗어난다
GLfloat MaxRadius = 0.0f;                    // Zoom Out 한계 : 이보다 멀면 가장 작은 달이 제대로 보이지 않는다
const GLfloat MIN_PIXEL = 2.0f;              // 가장 작은 천체가 화면에서 가져야 할 최소 반지름 (픽셀)

// 추가 기능 2 : 가운데 버튼 팝업 메뉴 (교재 Ch02 Sec05 Menu Callback, 예제 [Code 02-07] [Code 02-08])
GLfloat SpeedScale  = 1.0f;                  // 공전 속도 배율 (Speed 하위 메뉴에서 0.5 1 2 중에 고른다)
bool    ShowOrbits  = true;                  // 궤도선을 그릴지
bool    ShowMiniMap = true;                  // 미니맵을 그릴지

// 추가 기능 3 : 미니맵 (교재 Ch04 Sec05 Viewport 변환, 예제 [Code 04-07] Viewport Partition)
int Width  = WIN_W;                          // 지금 창 넓이 ([Code 04-07] 처럼 Reshape 에서 받아 둔다)
int Height = WIN_H;                          // 지금 창 높이
const GLfloat MINIMAP_RATIO  = 0.22f;        // 미니맵 한 변 = 창 높이 x 0.22 (아래 MARGIN 과 함께 정한 크기다)
const GLfloat MINIMAP_MARGIN = 0.013f;       // 창 모서리와 미니맵 사이 여백 = 창 높이 x 0.013
// 크기를 이렇게 정한 이유 : Zoom In 한계에서 태양계 전체는 창 가운데 지름이 창 높이인 원 안에 들어온다
// 1024 x 768 창에서 미니맵 안쪽 모서리는 창 가운데서 약 391 픽셀 떨어져 그 원(반지름 384) 밖에 있다
// 그래서 미니맵이 어떤 천체도 가리지 않는다 (과제 요건 01-③ 을 해치지 않는다)

// 추가 기능 7 : 파일럿 모드 (교재 Ch03 Sec03-4 파일럿 시점 좌표계 [코드 3-20] PilotView 와 Project 3-X)
//   기본 카메라는 극 좌표계 하나다 (과제 요건 01-②). 파일럿 모드는 가운데 버튼 메뉴로만 켜는 보너스 모드다
//   줌 제약(과제 요건 01-③)은 극 좌표계 모드에서 그대로 지킨다. 파일럿 모드에서는 태양 안과 별 배경 상자 밖으로만 못 나가게 막는다
bool    PilotMode = false;                   // 파일럿 모드인지 (처음에는 꺼져 있다)
// 파일럿 모드에서는 태양계 전체(태양 행성 궤도 고리 소행성)를 같은 배율로 키워 비행기에 비해 행성이 크게 보이게 한다
// 행성만 키우면 이웃 궤도끼리 겹쳐 과제 요건 05-02 를 어기므로 거리와 크기를 함께 키운다 (교재 Ch03 Sec01-3 크기 조절 glScalef)
const GLfloat PILOT_WORLD_SCALE = 6.0f;      // 파일럿 모드의 태양계 배율 (해왕성 궤도 55 가 330 이 되고 목성 반지름 3 이 18 이 된다)
const GLfloat START_PLANE_X = 0.0f;          // 비행기 처음 위치 x
const GLfloat START_PLANE_Y = 40.0f;         // 비행기 처음 위치 y (공전면보다 조금 위)
const GLfloat START_PLANE_Z = 360.0f;        // 비행기 처음 위치 z (6 배로 키운 해왕성 궤도 330 바깥)
const GLfloat START_PITCH   = 6.0f;          // 처음 Pitch : 태양을 바라보도록 약 6도 내려다본다 (asin(40 / 362))
GLfloat PlaneX = START_PLANE_X;              // 비행기(카메라) 위치 x
GLfloat PlaneY = START_PLANE_Y;              // 비행기 위치 y
GLfloat PlaneZ = START_PLANE_Z;              // 비행기 위치 z
GLfloat Roll  = 0.0f;                        // Rolling : 기체를 옆으로 기울인 각도 (도)
GLfloat Pitch = START_PITCH;                 // Pitch : 기수를 위아래로 든 각도 (도, 양수면 아래를 본다)
GLfloat Yaw   = 0.0f;                        // Yaw : 기수를 좌우로 돌린 각도 (도, 양수면 오른쪽을 본다)
const GLfloat PILOT_TURN_STEP = 2.0f;        // 방향키와 Home End 한 번에 바뀌는 각도
const GLfloat PILOT_MOVE_STEP = 3.0f;        // PgUp PgDn 한 번에 앞뒤로 움직이는 거리 (6 배 태양계 기준)
const GLfloat PILOT_MIN_DIST  = SUN_RADIUS * PILOT_WORLD_SCALE + 5.0f;   // 태양 중심에서 이보다 가까이 가지 못한다 (6 배로 커진 태양 안으로 들어가지 않게)
const GLfloat PILOT_MAX_DIST  = STAR_BOX * 0.8f;     // 태양 중심에서 이보다 멀리 가지 못한다 (별 배경 상자 밖으로 나가지 않게)

// ---------------------------------------------------------------------------
// 5. 텍스처 읽기 : 교재 [코드 6-3] LoadBMP 와 LoadGLTextures 구조를 그대로 따른다
// ---------------------------------------------------------------------------
AUX_RGBImageRec* LoadBMP(const char* Filename) {          // BMP 파일 하나를 읽어 이미지 구조체를 돌려준다
    FILE* File = NULL;                                    // 파일이 있는지 확인할 포인터
    if (!Filename) return NULL;                           // 파일 이름이 없으면 읽지 않는다
    File = fopen(Filename, "r");                          // 파일을 열어 본다
    if (File) {                                           // 열렸다면 파일이 있다는 뜻이다
        fclose(File);                                     // 확인만 했으니 바로 닫는다
        return auxDIBImageLoadA(Filename);                // glaux 로 BMP 를 RGB 배열로 읽는다
    }                                                     // if 끝
    return NULL;                                          // 파일이 없으면 NULL 을 돌려준다
}

int LoadGLTextures() {                                    // 텍스처 14장을 읽어 OpenGL 텍스처로 올린다 (교재 예제 [Code 06-19] LoadGLTextures 형태)
    int Status = TRUE;                                    // 하나라도 실패하면 FALSE 가 된다
    AUX_RGBImageRec* TextureImage;                        // 읽은 이미지를 잠시 담는 포인터
    for (int i = 0; i < TEX_NUM; i++) {                   // 텍스처마다 반복한다
        TextureImage = NULL;                              // 이전 반복에서 쓴 포인터를 비운다
        if (TextureImage = LoadBMP(TextureName[i])) {     // i 번째 BMP 파일을 읽고 성공했다면
            glGenTextures(1, &Texture[i]);                // i 번째 텍스처 이름을 하나 만든다 (교재 〈표 6-2〉)
            glBindTexture(GL_TEXTURE_2D, Texture[i]);     // i 번째 텍스처를 연결한다 (교재 〈표 6-3〉)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);   // 축소 필터 : 가까운 MipMap 두 장을 섞어 작은 행성도 지글거리지 않게 한다 (교재 Ch06 Sec03-1 MipMap Mapping)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);   // 확대 필터 (확대에는 MipMap 을 쓰지 않는다)
            gluBuild2DMipmaps(GL_TEXTURE_2D, 3, TextureImage->sizeX, TextureImage->sizeY,   // 원본에서 1x1 까지 크기를 반씩 줄인 MipMap 을 모두 만들어 올린다
                              GL_RGB, GL_UNSIGNED_BYTE, TextureImage->data);                // RGB 바이트 이미지를 쓴다 (교재 예제 [Code 06-15] Texture MipMap 과 같은 함수)
        } else {                                          // 읽기에 실패했다면
            MessageBoxA(NULL, "Image file has a error !", TextureName[i], MB_ICONERROR);   // 어느 파일인지 알려 준다
            Status = FALSE;                               // 실패를 기록한다
        }                                                 // if else 끝
        if (TextureImage) {                               // 이미지를 읽었다면 텍스처로 올렸으니 메모리를 돌려준다
            if (TextureImage->data) free(TextureImage->data);   // 이미지 픽셀 메모리를 돌려준다
            free(TextureImage);                           // 이미지 구조체 메모리를 돌려준다
        }                                                 // if 끝
    }                                                     // for 끝
    return Status;                                        // 전체 성공 여부를 돌려준다
}

void MakeOrbitStripe() {                                  // 궤도선용 1D 텍스처를 코드로 만든다 (교재 예제 [Code 06-21] MyStripeImage 형태)
    for (int j = 0; j < stripeImageWidth; j++) {          // 텍셀마다 반복한다
        stripeImage[4*j]   = (j < 20) ? 255 : 50;         // R : 앞 20 텍셀은 밝고 뒤 12 텍셀은 어두워서 선이 점선처럼 보인다
        stripeImage[4*j+1] = (j < 20) ? 255 : 50;         // G : R 과 같게 해서 회색 무늬로 만든다 (실제 색은 glColor 를 곱해 정한다)
        stripeImage[4*j+2] = (j < 20) ? 255 : 50;         // B : R 과 같다
        stripeImage[4*j+3] = 255;                         // A : 불투명 (선 가장자리만 Anti-aliasing 으로 흐려진다)
    }                                                     // for 끝
    glGenTextures(1, &OrbitTexture);                      // 1D 텍스처 이름을 하나 만든다
    glBindTexture(GL_TEXTURE_1D, OrbitTexture);           // 1D 텍스처로 연결한다
    glTexImage1D(GL_TEXTURE_1D, 0, 4, stripeImageWidth, 0, GL_RGBA,   // 레벨 0 에 RGBA 4 요소 32 텍셀을
                 GL_UNSIGNED_BYTE, stripeImage);                      // 바이트 배열에서 올린다 (교재 [Code 06-21] 과 같은 호출)
    glTexParameterf(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_REPEAT);     // 텍스처 좌표가 1 을 넘으면 무늬를 반복한다
    glTexParameterf(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // 확대 필터
    glTexParameterf(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // 축소 필터 (MipMap 을 만들지 않으므로 LINEAR)
}

// ---------------------------------------------------------------------------
// 6. 텍스처가 입혀지는 구 : 교재 [코드 6-9] [코드 6-18] renderSphere
//    glutSolidSphere 는 텍스처 좌표가 없어서 쓸 수 없다 (교재 [그림 6-21])
//    이 함수는 극이 Y축이라 Y가 위인 태양계에 회전 없이 바로 맞는다
// ---------------------------------------------------------------------------
void renderSphere(float cx, float cy, float cz, float r, int p) {   // 중심 (cx cy cz) 반지름 r 정밀도 p 인 구
    const float PI     = 3.14159265358979f;           // 원주율 (교재 원문 그대로 둔다)
    const float TWOPI  = 6.28318530717958f;           // 2π : 경도 한 바퀴
    const float PIDIV2 = 1.57079632679489f;           // π/2 : 남극 위도 -90도에서 시작하려고 뺀다
    float theta1 = 0.0f, theta2 = 0.0f, theta3 = 0.0f;   // 띠 아래 위도 띠 위 위도 경도
    float ex = 0.0f, ey = 0.0f, ez = 0.0f;            // 중심에서 표면 점으로 가는 단위 벡터 (곧 법선)
    float px = 0.0f, py = 0.0f, pz = 0.0f;            // 실제 정점 좌표
    (void)PI;                                         // 교재 원문의 PI 는 이 함수에서 쓰지 않아 경고만 막는다

    if (r < 0) r = -r;                                // 반지름이 음수면 양수로 바꾼다
    if (p < 0) p = -p;                                // 정밀도가 음수면 양수로 바꾼다
    if (p < 4 || r <= 0) {                            // 정밀도가 너무 낮거나 반지름이 0 이하면
        glBegin(GL_POINTS);                           // 점 하나만 찍고
        glVertex3f(cx, cy, cz);                       // 중심에 점을 둔 뒤
        glEnd();                                      // 그리기를 끝내고
        return;                                       // 함수를 빠져나간다
    }                                                 // if 끝

    for (int i = 0; i < p / 2; ++i) {                 // 위도 띠 p/2 개를 남극에서 북극 순서로 그린다
        theta1 = i * TWOPI / p - PIDIV2;              // 이번 띠의 아래쪽 위도
        theta2 = (i + 1) * TWOPI / p - PIDIV2;        // 이번 띠의 위쪽 위도
        glBegin(GL_TRIANGLE_STRIP);                   // 띠 하나를 삼각형 띠로 그린다
        for (int j = 0; j <= p; ++j) {                // 경도 방향으로 p+1 개 (처음과 끝이 겹쳐 이음매가 닫힌다)
            theta3 = j * TWOPI / p;                   // 이번 경도

            ex = cosf(theta2) * cosf(theta3);         // 위쪽 위도 점의 x 방향 (교재 〈표 6-22〉 x = cos v cos u)
            ey = sinf(theta2);                        // 위쪽 위도 점의 y 방향 (y = sin v : 그래서 Y 가 극이다)
            ez = cosf(theta2) * sinf(theta3);         // 위쪽 위도 점의 z 방향 (z = cos v sin u)
            px = cx + r * ex;                         // 반지름을 곱해 실제 x 좌표
            py = cy + r * ey;                         // 실제 y 좌표
            pz = cz + r * ez;                         // 실제 z 좌표
            glNormal3f(ex, ey, ez);                   // 구의 법선은 중심에서 나가는 단위 벡터다 (조명 음영용)
            glTexCoord2f(-(j / (float)p), 2 * (i + 1) / (float)p);   // s 는 경도 t 는 위도 (s 의 마이너스는 지도 좌우가 뒤집히지 않게 한다)
            glVertex3f(px, py, pz);                   // 정점을 찍는다

            ex = cosf(theta1) * cosf(theta3);         // 아래쪽 위도 점의 x 방향
            ey = sinf(theta1);                        // 아래쪽 위도 점의 y 방향
            ez = cosf(theta1) * sinf(theta3);         // 아래쪽 위도 점의 z 방향
            px = cx + r * ex;                         // 실제 x 좌표
            py = cy + r * ey;                         // 실제 y 좌표
            pz = cz + r * ez;                         // 실제 z 좌표
            glNormal3f(ex, ey, ez);                   // 법선
            glTexCoord2f(-(j / (float)p), 2 * i / (float)p);   // 아래쪽 위도의 텍스처 좌표
            glVertex3f(px, py, pz);                   // 정점을 찍는다
        }                                             // for 끝
        glEnd();                                      // 띠 하나 끝
    }                                                 // for 끝
}

// ---------------------------------------------------------------------------
// 7. 카메라 : 교재 [코드 3-18] PolarView
// ---------------------------------------------------------------------------
void PolarView(GLfloat radius, GLfloat elevation, GLfloat azimuth, GLfloat twist) {   // 극 좌표계 카메라
    glTranslatef(0.0, 0.0, -radius);                  // ① 반지름만큼 뒤로 물러난다
    glRotatef(-twist, 0.0, 0.0, 1.0);                 // ② 시선 축으로 기울인다 (이 과제에서는 항상 0)
    glRotatef(-elevation, 1.0, 0.0, 0.0);             // ③ 고도각만큼 X 축으로 돈다
    glRotatef(azimuth, 0.0, 0.0, 1.0);                // ④ 방위각만큼 Z 축으로 돈다
}

// 파일럿 시점 카메라 : 교재 [코드 3-20] PilotView (추가 기능 7)
// 교재 코드는 ② 와 ③ 의 회전축이 본문 정의(Pitch 는 X 축 Yaw 는 Y 축)와 바뀌어 인쇄되어 있어서 본문 정의대로 고쳐 쓴다
void PilotView(GLdouble planex, GLdouble planey, GLdouble planez, GLfloat roll, GLfloat pitch, GLfloat yaw) {   // 파일럿 시점 좌표계 카메라
    glRotatef(roll, 0.0, 0.0, 1.0);                   // ① Rolling : 카메라 Z 축으로 기체를 기울인다
    glRotatef(pitch, 1.0, 0.0, 0.0);                  // ② Pitch(Tilting) : 카메라 X 축으로 기수를 위아래로 든다
    glRotatef(yaw, 0.0, 1.0, 0.0);                    // ③ Yaw(Panning) : 카메라 Y 축으로 기수를 좌우로 돌린다
    glTranslated(-planex, -planey, -planez);          // ④ Dollying : 비행기 위치만큼 장면을 반대로 옮긴다 (매개변수가 GLdouble 이라 double 판 glTranslated 를 쓴다)
}

void PilotForward(GLfloat* fx, GLfloat* fy, GLfloat* fz) {   // 지금 기수가 향하는 방향(월드 좌표 단위 벡터)을 구한다
    GLfloat p = Pitch * DEG2RAD;                      // Pitch 를 라디안으로
    GLfloat y = Yaw * DEG2RAD;                        // Yaw 를 라디안으로
    *fx =  cosf(p) * sinf(y);                         // 카메라가 보는 -Z 방향에 PilotView 회전의 역변환을 적용한 x
    *fy = -sinf(p);                                   // y (Pitch 가 양수면 아래를 본다)
    *fz = -cosf(p) * cosf(y);                         // z (Pitch 와 Yaw 가 0 이면 -Z 쪽 즉 태양 쪽을 본다)
}

void MovePilot(GLfloat amount) {                      // 기수 방향으로 amount 만큼 날아간다 (교재 Project 3-X 의 PgUp PgDn 을 바라보는 방향으로 넓혔다)
    GLfloat fx, fy, fz;                               // 앞 방향
    GLfloat nx, ny, nz, d;                            // 움직인 뒤의 새 위치와 태양 중심까지 거리
    PilotForward(&fx, &fy, &fz);                      // 앞 방향을 구한다
    nx = PlaneX + fx * amount;                        // 앞 방향으로 움직인 새 위치 x
    ny = PlaneY + fy * amount;                        // 새 위치 y
    nz = PlaneZ + fz * amount;                        // 새 위치 z
    d = sqrtf(nx * nx + ny * ny + nz * nz);           // 새 위치에서 태양 중심까지 거리
    if (d < PILOT_MIN_DIST) return;                   // 태양 안으로 들어가게 되면 움직이지 않는다 (밀어내면 태양 반대편으로 통과해 버린다)
    if (d > PILOT_MAX_DIST) return;                   // 별 배경 상자 가까이 너무 멀어지게 되면 움직이지 않는다
    PlaneX = nx;                                      // 괜찮은 위치일 때만 옮긴다 x
    PlaneY = ny;                                      // y
    PlaneZ = nz;                                      // z
}

void ResetPilot() {                                   // 비행기를 처음 위치와 자세로 되돌린다
    PlaneX = START_PLANE_X;                           // 처음 위치 x
    PlaneY = START_PLANE_Y;                           // 처음 위치 y
    PlaneZ = START_PLANE_Z;                           // 처음 위치 z
    Roll = 0.0f;                                      // 기울기 없음
    Pitch = START_PITCH;                              // 태양을 내려다보는 각도
    Yaw = 0.0f;                                       // 정면 (태양 쪽)
}

// ---------------------------------------------------------------------------
// 8. 천체 그리기
// ---------------------------------------------------------------------------
void DrawStars() {                                    // 장면 전체를 감싸는 별 배경 상자 (보너스 : 교재 [코드 9-1] Skybox)
    glDisable(GL_LIGHTING);                           // 배경은 조명을 받지 않는다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 텍스처 색을 그대로 쓴다 (GL_MODULATE 에서 1 을 곱한다)

    float r = STAR_BOX;                               // 상자 절반 크기 ([코드 9-1] 의 r. 카메라 최대 거리보다 훨씬 멀어서 깊이 테스트만으로 모든 천체 뒤에 남는다)
    float s = STAR_TILE_S, t = STAR_TILE_T;           // 텍스처 좌표 최댓값 (1 보다 커서 GL_REPEAT 로 별 무늬가 반복된다 : 교재 예제 [Code 06-04])

    // Skybox 의 앞면을 Rendering 한다 (z = +r)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다 ([코드 9-1] 은 면마다 다른 사진이지만 여기서는 같은 별 사진을 쓴다)
    glBegin(GL_QUADS);                                // 사각형 하나를 그린다
        glTexCoord2f(0, 0); glVertex3f(-r, -r,  r);   // 왼쪽 아래
        glTexCoord2f(s, 0); glVertex3f( r, -r,  r);   // 오른쪽 아래
        glTexCoord2f(s, t); glVertex3f( r,  r,  r);   // 오른쪽 위
        glTexCoord2f(0, t); glVertex3f(-r,  r,  r);   // 왼쪽 위
    glEnd();                                          // 앞면 끝

    // Skybox 의 뒷면을 Rendering 한다 (z = -r)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 사각형 하나를 그린다
        glTexCoord2f(0, 0); glVertex3f( r, -r, -r);   // 왼쪽 아래
        glTexCoord2f(s, 0); glVertex3f(-r, -r, -r);   // 오른쪽 아래
        glTexCoord2f(s, t); glVertex3f(-r,  r, -r);   // 오른쪽 위
        glTexCoord2f(0, t); glVertex3f( r,  r, -r);   // 왼쪽 위
    glEnd();                                          // 뒷면 끝

    // Skybox 의 오른쪽 면을 Rendering 한다 (x = +r)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 사각형 하나를 그린다
        glTexCoord2f(0, 0); glVertex3f( r, -r,  r);   // 왼쪽 아래
        glTexCoord2f(s, 0); glVertex3f( r, -r, -r);   // 오른쪽 아래
        glTexCoord2f(s, t); glVertex3f( r,  r, -r);   // 오른쪽 위
        glTexCoord2f(0, t); glVertex3f( r,  r,  r);   // 왼쪽 위
    glEnd();                                          // 오른쪽 면 끝

    // Skybox 의 왼쪽 면을 Rendering 한다 (x = -r)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 사각형 하나를 그린다
        glTexCoord2f(0, 0); glVertex3f(-r, -r, -r);   // 왼쪽 아래
        glTexCoord2f(s, 0); glVertex3f(-r, -r,  r);   // 오른쪽 아래
        glTexCoord2f(s, t); glVertex3f(-r,  r,  r);   // 오른쪽 위
        glTexCoord2f(0, t); glVertex3f(-r,  r, -r);   // 왼쪽 위
    glEnd();                                          // 왼쪽 면 끝

    // Skybox 의 윗면을 Rendering 한다 (y = +r)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 사각형 하나를 그린다
        glTexCoord2f(0, 0); glVertex3f(-r,  r,  r);   // 왼쪽 아래
        glTexCoord2f(s, 0); glVertex3f( r,  r,  r);   // 오른쪽 아래
        glTexCoord2f(s, t); glVertex3f( r,  r, -r);   // 오른쪽 위
        glTexCoord2f(0, t); glVertex3f(-r,  r, -r);   // 왼쪽 위
    glEnd();                                          // 윗면 끝

    // Skybox 의 아랫면을 Rendering 한다 (y = -r)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 사각형 하나를 그린다
        glTexCoord2f(0, 0); glVertex3f(-r, -r, -r);   // 왼쪽 아래
        glTexCoord2f(s, 0); glVertex3f( r, -r, -r);   // 오른쪽 아래
        glTexCoord2f(s, t); glVertex3f( r, -r,  r);   // 오른쪽 위
        glTexCoord2f(0, t); glVertex3f(-r, -r,  r);   // 왼쪽 위
    glEnd();                                          // 아랫면 끝

    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
}

void DrawSun() {                                      // 원점에 고정된 태양 (스스로 빛나므로 음영이 없다)
    glDisable(GL_LIGHTING);                           // 교재 p.286 : 광원 자체를 그릴 때는 조명을 끈다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 조명이 꺼지면 glColor 가 쓰이므로 흰색으로 텍스처 원래 색을 살린다
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_SUN]);   // 태양 텍스처를 연결한다
    renderSphere(0.0f, 0.0f, 0.0f, SUN_RADIUS, 40);   // 원점에 태양을 그린다 (자전도 공전도 하지 않는다)
    glEnable(GL_LIGHTING);                            // 행성부터는 다시 조명을 받는다
}

void oglDisk(double innerradius, double outerradius) {    // 텍스처가 입혀지는 원판 (교재 [코드 6-13] oglDisk 그대로)
    int slices = 50, loops = 50;                          // 원둘레 방향 조각 수와 반지름 방향 고리 수
    GLUquadricObj *obj = gluNewQuadric();                 // 이차곡면 객체를 만든다
    gluQuadricTexture(obj, GL_TRUE);                      // 텍스처 좌표를 자동으로 만든다
    gluQuadricNormals(obj, GLU_SMOOTH);                   // 부드러운 법선을 만든다
    gluDisk(obj, innerradius, outerradius, slices, loops);   // 가운데가 뚫린 원판을 XY 평면에 그린다
    gluDeleteQuadric(obj);                                // 다 쓴 이차곡면 객체를 지운다
}

void DrawSaturnRings(GLfloat saturnRadius) {          // 토성 고리 3개 (교재 [코드 6-13] oglDisk 를 세 번 부른다)
    glDisable(GL_LIGHTING);                           // 고리는 빛이 옆에서 스쳐 검게 보이므로 조명을 끄고 그린다
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_RING]);  // 동심원 무늬 텍스처를 연결한다
    glPushMatrix();                                   // 고리를 눕히는 회전을 이 안에 가둔다
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);              // gluDisk 는 XY 평면에 생기므로 XZ 평면(공전면)으로 눕힌다
    for (int i = 0; i < 3; i++) {                     // 고리 3개를 그린다
        glColor3fv(RingColor[i]);                     // 고리마다 다른 색을 준다 (GL_MODULATE 로 무늬와 곱해진다)
        oglDisk(saturnRadius * RingInner[i], saturnRadius * RingOuter[i]);   // i 번째 고리의 안쪽과 바깥쪽 반지름으로 원판을 그린다
    }                                                 // for 끝
    glPopMatrix();                                    // 회전을 되돌린다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 다음 객체를 위해 색을 흰색으로 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
}

void DrawOrbit(GLfloat radius) {                      // 반지름 radius 인 궤도 원을 공전면(XZ 평면)에 1D 텍스처 점선으로 그린다
    GLfloat repeat = floorf(TWO_PI * radius * ORBIT_DASH + 0.5f);   // 원둘레에 비례한 무늬 반복 횟수 (정수라서 시작점에서 무늬가 이어진다)
    glDisable(GL_LIGHTING);                           // 궤도선은 조명을 받지 않는다
    glDisable(GL_TEXTURE_2D);                         // 2D 텍스처가 켜져 있으면 1D 보다 먼저 쓰이므로 잠시 끈다
    glEnable(GL_TEXTURE_1D);                          // 1D 텍스처를 켠다 (교재 [Code 06-21])
    glBindTexture(GL_TEXTURE_1D, OrbitTexture);       // 점선 무늬 1D 텍스처를 연결한다
    glEnable(GL_BLEND);                               // 선 가장자리를 배경과 섞기 위해 Blending 을 켠다 (교재 [코드 6-22] ①)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);   // 가장자리 Alpha 만큼 섞는다 (교재 [코드 6-22] ②)
    glEnable(GL_LINE_SMOOTH);                         // 선 Anti-aliasing (교재 [코드 6-22] ⑤)
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);           // 가장 좋은 품질로 (교재 [코드 6-22] ⑥)
    glColor3f(0.55f, 0.50f, 0.42f);                   // 무늬에 곱할 은은한 회갈색 (GL_MODULATE)
    glBegin(GL_LINE_STRIP);                           // 마지막 점을 첫 점과 같은 곳에 찍어 원을 닫는다
    for (int i = 0; i <= ORBIT_SEG; i++) {            // ORBIT_SEG + 1 개의 점을 찍는다
        GLfloat a = TWO_PI * i / ORBIT_SEG;           // 이번 점의 각도 (라디안)
        glTexCoord1f(repeat * i / ORBIT_SEG);         // 1D 텍스처 좌표 s 를 먼저 준다 (원을 한 바퀴 돌면 0 에서 repeat 까지)
        glVertex3f(radius * cosf(a), 0.0f, radius * sinf(a));   // 공전면 위의 점을 찍는다
    }                                                 // for 끝
    glEnd();                                          // 선 끝
    glDisable(GL_LINE_SMOOTH);                        // 선 Anti-aliasing 을 끈다
    glDisable(GL_BLEND);                              // Blending 을 끈다
    glDisable(GL_TEXTURE_1D);                         // 1D 텍스처를 끈다
    glEnable(GL_TEXTURE_2D);                          // 2D 텍스처를 되돌린다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 색을 흰색으로 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
}

void DrawOrbits() {                                   // 행성 8개의 공전 궤도 (추가 기능 1)
    if (!ShowOrbits) return;                          // 메뉴에서 궤도선을 껐으면 그리지 않는다
    for (int i = 0; i < PLANET_NUM; i++) {            // 행성마다 반복한다
        DrawOrbit(Planets[i].Orbit);                  // 그 행성의 공전 반지름으로 원을 그린다
    }                                                 // for 끝
}

void DrawAsteroids() {                                // 화성과 목성 사이 소행성대 (추가 기능 4 : 태양을 부모로 하는 계층 구조)
    glColor3f(1.0f, 1.0f, 1.0f);                      // 재질이 흰색이라 텍스처 색에 조명 밝기만 곱해진다
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_MOON]);  // 울퉁불퉁한 회색 바위처럼 보이도록 달 텍스처를 같이 쓴다
    for (int i = 0; i < ASTEROID_NUM; i++) {          // 소행성마다 반복한다
        glPushMatrix();                               // 소행성 하나의 변환을 가둔다 (부모 : 태양)
        glRotatef(Asteroids[i].Angle, 0.0f, 1.0f, 0.0f);   // 태양의 Y 축을 기준으로 공전한다 (자전은 하지 않는다)
        glTranslatef(Asteroids[i].Orbit, Asteroids[i].Height, 0.0f);   // 궤도 거리와 높이만큼 떨어진 곳에 놓는다
        renderSphere(0.0f, 0.0f, 0.0f, Asteroids[i].Radius, PilotMode ? 24 : 10);   // 정밀도 : 멀리서 작게 보이는 극 좌표계 모드는 10, 가까이 지나가는 파일럿 모드는 24 로 둥글게
        glPopMatrix();                                // 태양 기준으로 돌아간다
    }                                                 // for 끝
}

void DrawPlanets() {                                  // 태양을 부모로 하는 행성 8개 (교재 [코드 3-12] 계층 구조)
    glColor3f(1.0f, 1.0f, 1.0f);                      // 재질은 흰색이라 텍스처 색에 조명 밝기만 곱해진다
    for (int i = 0; i < PLANET_NUM; i++) {            // 행성마다 반복한다
        glPushMatrix();                               // 행성 하나의 변환을 이 안에 가둔다 (부모 : 태양)
        glRotatef(Planets[i].Angle, 0.0f, 1.0f, 0.0f);   // 태양의 Y 축을 기준으로 공전한다 (과제 요건 05-03)
        glTranslatef(Planets[i].Orbit, 0.0f, 0.0f);   // 공전 반지름만큼 떨어진 곳이 행성의 Pivot 이다 (교재 ③-2)

        if (i == EARTH) {                             // 지구는 자전과 공전을 모두 하고 달을 데리고 다닌다
            glPushMatrix();                           // 지구 자전을 이 안에 가둬 달이 자전을 물려받지 않게 한다
            glRotatef(EarthSpin, 0.0f, 1.0f, 0.0f);   // 지구 자전 (자기 Y 축 기준)
            glBindTexture(GL_TEXTURE_2D, Texture[TEX_EARTH]);   // 지구 텍스처를 연결한다
            renderSphere(0.0f, 0.0f, 0.0f, Planets[i].Radius, 32);   // 지구를 그린다
            glPopMatrix();                            // 자전 회전을 지운다

            if (ShowOrbits) DrawOrbit(MOON_ORBIT);    // 지구를 중심으로 하는 달 궤도선 (추가 기능 1)

            glPushMatrix();                           // 달의 변환을 가둔다 (부모 : 지구)
            glRotatef(MoonAngle, 0.0f, 1.0f, 0.0f);   // 지구의 Y 축을 기준으로 달이 공전한다
            glTranslatef(MOON_ORBIT, 0.0f, 0.0f);     // 지구에서 달 궤도만큼 떨어진다 (교재 ④-2)
            glBindTexture(GL_TEXTURE_2D, Texture[TEX_MOON]);   // 달 텍스처를 연결한다
            renderSphere(0.0f, 0.0f, 0.0f, MOON_RADIUS, 24);   // 달을 그린다
            glPopMatrix();                            // 달의 변환을 지운다
        }                                             // if 끝

        if (i != EARTH) {                             // 지구가 아닌 행성은 공전만 한다 (과제 요건 05-05)
            glBindTexture(GL_TEXTURE_2D, Texture[Planets[i].TexIndex]);   // 행성 텍스처를 연결한다
            renderSphere(0.0f, 0.0f, 0.0f, Planets[i].Radius, 32);       // 행성을 그린다
        }                                             // if 끝

        if (i == SATURN) DrawSaturnRings(Planets[i].Radius);   // 토성이면 고리 3개를 더 그린다

        glPopMatrix();                                // 이 행성의 변환을 지우고 태양 기준으로 돌아간다
    }                                                 // for 끝
}

void DrawSunGlow() {                                  // 태양 빛 번짐 (보너스 : 교재 Project 9-III)
    GLfloat m[16];                                    // 지금 Modelview 행렬 16개 값을 담을 배열
    glGetFloatv(GL_MODELVIEW_MATRIX, m);              // 교재 [코드 9-4] ② 처럼 Modelview 행렬을 읽는다
    GLfloat sc = sqrtf(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);   // 행렬에 들어 있는 크기 배율 (보통 1 이고 파일럿 모드에서는 6)
    m[0] = sc;   m[1] = 0.0f; m[2]  = 0.0f;           // 수식 9-1 의 r 열을 배율만 남긴 벡터로 덮는다
    m[4] = 0.0f; m[5] = sc;   m[6]  = 0.0f;           // u 열을 배율만 남긴 벡터로 덮는다
    m[8] = 0.0f; m[9] = 0.0f; m[10] = sc;             // l 열을 배율만 남긴 벡터로 덮는다 (회전만 지우고 크기는 남긴다. 위치 m[12] m[13] m[14] 는 그대로 둔다)

    GLfloat pulse  = sinf(GlowPhase);                 // -1 ~ 1 사이를 부드럽게 오가는 값 (태양은 그대로 두고 빛만 숨 쉬게 한다 : 과제 요건 05-05 유지)
    GLfloat scale  = 1.0f + 0.08f * pulse;            // 빛 번짐 크기 배율 0.92 ~ 1.08
    GLfloat bright = 0.85f + 0.15f * pulse;           // 빛 번짐 밝기 배율 0.70 ~ 1.00

    glPushMatrix();                                   // 회전을 지운 행렬을 이 안에서만 쓴다
    glLoadMatrixf(m);                                 // 회전 없이 태양 위치만 남은 행렬로 바꾼다 (항상 카메라를 정면으로 본다)
    glScalef(scale, scale, 1.0f);                     // 빛 번짐 사각형만 크기를 바꾼다 (교재 Ch03 Sec01-3 크기 조절 glScalef)
    glDisable(GL_LIGHTING);                           // 빛 번짐은 조명을 받지 않는다
    glEnable(GL_BLEND);                               // 블렌딩을 켠다 (교재 [코드 6-16] ③)
    glBlendFunc(GL_ONE, GL_ONE);                      // 덧셈 블렌딩 : 이미지의 검정은 더해도 0 이라 투명하게 보인다 (교재 〈표 6-18〉)
    glDepthMask(GL_FALSE);                            // 깊이 쓰기만 막아 뒤에 있는 천체를 지우지 않는다
    glColor3f(1.0f * bright, 0.65f * bright, 0.25f * bright);   // 회색 코로나에 주황빛을 곱하고 밝기 배율도 곱한다 (GL_MODULATE)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_GLOW]);  // 빛 번짐 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 카메라를 정면으로 보는 사각형 하나
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-GLOW_SIZE, -GLOW_SIZE, 0.0f);   // 왼쪽 아래
    glTexCoord2f(1.0f, 0.0f); glVertex3f( GLOW_SIZE, -GLOW_SIZE, 0.0f);   // 오른쪽 아래
    glTexCoord2f(1.0f, 1.0f); glVertex3f( GLOW_SIZE,  GLOW_SIZE, 0.0f);   // 오른쪽 위
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-GLOW_SIZE,  GLOW_SIZE, 0.0f);   // 왼쪽 위
    glEnd();                                          // 사각형 끝
    glDepthMask(GL_TRUE);                             // 깊이 쓰기를 되돌린다
    glDisable(GL_BLEND);                              // 블렌딩을 끈다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 색을 흰색으로 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
    glPopMatrix();                                    // 원래 Modelview 행렬로 돌아간다
}

float Rand01() {                                     // 0 ~ 1 사이 난수 (교재 예제의 rand() % n 계산을 실수로 바꾼 것)
    return rand() / (float)RAND_MAX;                  // rand 결과를 최댓값으로 나눈다
}

void RandomDirection(float* dx, float* dy, float* dz) {   // 구 표면에 고르게 흩어진 단위 벡터 하나를 고른다
    float zz = 2.0f * Rand01() - 1.0f;                // 높이 성분을 -1 ~ 1 에서 고른다
    float th = TWO_PI * Rand01();                     // 방위각을 0 ~ 2π 에서 고른다
    float rr = sqrtf(1.0f - zz * zz);                 // 높이 성분을 뺀 나머지 반지름
    *dx = rr * cosf(th);                              // 단위 벡터 x
    *dy = zz;                                         // 단위 벡터 y
    *dz = rr * sinf(th);                              // 단위 벡터 z
}

void ResetSpot(int k) {                               // 활동 지점 하나를 태양 표면의 새 자리에 놓는다
    float ax = 0.0f, ay = 1.0f, az = 0.0f;            // 표면 방향 벡터를 만들 때 쓸 보조 축 (Y 축)
    float len;                                        // 표면 방향 벡터의 길이
    RandomDirection(&Spots[k].dx, &Spots[k].dy, &Spots[k].dz);   // 지점 위치를 고른다
    if (fabsf(Spots[k].dy) > 0.9f) { ax = 1.0f; ay = 0.0f; }     // 지점이 극에 가까우면 보조 축을 X 축으로 바꿔 외적이 0 이 되지 않게 한다
    Spots[k].tx = Spots[k].dy * az - Spots[k].dz * ay;            // 지점 방향과 보조 축의 외적 x (표면을 따라가는 방향)
    Spots[k].ty = Spots[k].dz * ax - Spots[k].dx * az;            // 외적 y
    Spots[k].tz = Spots[k].dx * ay - Spots[k].dy * ax;            // 외적 z
    len = sqrtf(Spots[k].tx * Spots[k].tx + Spots[k].ty * Spots[k].ty + Spots[k].tz * Spots[k].tz);   // 외적 벡터 길이
    Spots[k].tx /= len;                               // 단위 벡터로 만든다 x
    Spots[k].ty /= len;                               // y
    Spots[k].tz /= len;                               // z
    Spots[k].life = 0.5f + 0.5f * Rand01();           // 지점 수명 0.5 ~ 1 (지점마다 옮겨 가는 때가 다르다)
}

void ResetParticle(int loop) {                       // 파티클 하나를 태양 표면에서 새로 출발시킨다 (교재 예제의 life < 0 처리 부분)
    float dx, dy, dz;                                 // 출발 방향 (태양 중심에서 바깥으로)
    float speed;                                      // 바깥으로 튀어 오르는 처음 속도
    float sideSpeed = 0.0f;                           // 표면을 따라 옆으로 가는 속도 (불꽃이 고리처럼 휘게 한다)
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;            // 옆으로 가는 방향

    if (loop % 10 < 6) {                              // 파티클 10 개 중 6 개는 활동 지점에서 크게 솟는 홍염이 된다
        int k = rand() % FLARE_SPOT_NUM;              // 어느 지점에서 솟을지 고른다
        float jx, jy, jz, len;                        // 지점 주변으로 조금 흩뜨릴 무작위 방향과 길이
        RandomDirection(&jx, &jy, &jz);               // 무작위 방향
        dx = Spots[k].dx + 0.15f * jx;                // 지점 방향에 조금 섞어 다발처럼 퍼지게 한다 x
        dy = Spots[k].dy + 0.15f * jy;                // y
        dz = Spots[k].dz + 0.15f * jz;                // z
        len = sqrtf(dx * dx + dy * dy + dz * dz);     // 섞은 벡터의 길이
        dx /= len; dy /= len; dz /= len;              // 다시 단위 벡터로 만든다
        speed = 0.07f + 0.06f * Rand01();             // 처음 속도 0.07 ~ 0.13 (높이 약 0.3 ~ 1.1)
        sideSpeed = 0.01f + 0.03f * Rand01();         // 옆으로 가는 속도 0.01 ~ 0.04
        tx = Spots[k].tx; ty = Spots[k].ty; tz = Spots[k].tz;   // 지점의 표면 방향으로 휜다
        particle[loop].fade = float(rand() % 100) / 10000.0f + 0.010f;   // 수명이 길어 높이 올라갔다 내려온다 (교재처럼 rand 로 정한다)
    } else {                                          // 나머지 4 개는 표면 전체에서 낮게 일렁이는 불꽃이 된다
        RandomDirection(&dx, &dy, &dz);               // 표면 아무 곳
        speed = 0.02f + 0.04f * Rand01();             // 처음 속도 0.02 ~ 0.06 (아주 낮게 솟는다)
        particle[loop].fade = float(rand() % 100) / 3000.0f + 0.030f;    // 수명이 짧아 금방 꺼진다
    }                                                 // if else 끝

    particle[loop].active = true;                     // 살아 있는 파티클로 만든다
    particle[loop].life   = 1.0f;                     // 수명을 가득 채운다 (교재와 같다)
    particle[loop].r      = 1.0f;                     // 빨강은 항상 가득
    particle[loop].g      = 0.90f;                    // 처음에는 노란빛 흰색 (그릴 때 수명에 맞춰 줄여 주황과 빨강으로 바뀐다)
    particle[loop].b      = 0.30f;                    // 처음에는 파랑도 조금 있어 노란빛 흰색에 가깝다
    particle[loop].x      = dx * SUN_RADIUS;          // 태양 표면 위의 점에서 출발한다
    particle[loop].y      = dy * SUN_RADIUS;          // 태양 표면 y
    particle[loop].z      = dz * SUN_RADIUS;          // 태양 표면 z
    particle[loop].xi     = dx * speed + tx * sideSpeed;   // 바깥 방향 속도와 옆 방향 속도를 더한다 x
    particle[loop].yi     = dy * speed + ty * sideSpeed;   // y
    particle[loop].zi     = dz * speed + tz * sideSpeed;   // z
    particle[loop].xg     = -dx * FLAME_PULL;         // 태양 중심 쪽으로 당기는 힘 x (그래서 올라갔다가 다시 떨어진다)
    particle[loop].yg     = -dy * FLAME_PULL;         // 당기는 힘 y
    particle[loop].zg     = -dz * FLAME_PULL;         // 당기는 힘 z
}

void UpdateParticles() {                              // 파티클을 한 단계 움직인다 (교재 예제 DrawGLScene 안의 이동 부분을 Timer 로 옮겼다 : 정지 버튼에 같이 멈추게 하려고)
    for (int loop = 0; loop < MAX_PARTICLES; loop++) {   // 파티클마다 반복한다
        if (particle[loop].active) {                  // 살아 있는 파티클만
            particle[loop].x  += particle[loop].xi;   // 속도만큼 x 로 움직인다
            particle[loop].y  += particle[loop].yi;   // 속도만큼 y 로 움직인다
            particle[loop].z  += particle[loop].zi;   // 속도만큼 z 로 움직인다
            particle[loop].xi += particle[loop].xg;   // 당기는 힘을 속도에 더한다 x
            particle[loop].yi += particle[loop].yg;   // 당기는 힘 y
            particle[loop].zi += particle[loop].zg;   // 당기는 힘 z
            particle[loop].life -= particle[loop].fade;   // 수명을 줄인다
            if (particle[loop].life < 0.0f) ResetParticle(loop);   // 수명이 다하면 태양 표면에서 다시 출발한다 (무한 반복)
        }                                             // if 끝
    }                                                 // for 끝
    for (int k = 0; k < FLARE_SPOT_NUM; k++) {        // 활동 지점마다 반복한다
        Spots[k].life -= 0.004f;                      // 지점 수명을 줄인다 (약 4 ~ 8 초 머문다)
        if (Spots[k].life < 0.0f) ResetSpot(k);       // 수명이 다하면 다른 자리로 옮겨 간다
    }                                                 // for 끝
}

void DrawSunFlames() {                                // 태양 표면에서 튀어 오르는 불꽃 파티클 (추가 기능 5)
    GLfloat m[16];                                    // 지금 Modelview 행렬
    glGetFloatv(GL_MODELVIEW_MATRIX, m);              // 카메라의 오른쪽과 위쪽 방향을 꺼내려고 읽는다 (교재 [코드 9-4] ②)
    GLfloat sc = sqrtf(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]);   // 행렬에 들어 있는 크기 배율 (파일럿 모드에서는 6) : 아래 벡터를 단위 길이로 되돌릴 때 쓴다
    GLfloat Rx = m[0] / sc, Ry = m[4] / sc, Rz = m[8] / sc;   // 카메라 오른쪽 단위 벡터 (수식 9-1 의 r)
    GLfloat Ux = m[1] / sc, Uy = m[5] / sc, Uz = m[9] / sc;   // 카메라 위쪽 단위 벡터 (수식 9-1 의 u)
    GLfloat Lx = m[2] / sc, Ly = m[6] / sc, Lz = m[10] / sc;  // 태양에서 카메라 쪽을 향하는 단위 벡터 (수식 9-1 의 l 을 뒤집은 방향)

    glDisable(GL_LIGHTING);                           // 불꽃은 스스로 빛나므로 조명을 받지 않는다
    glEnable(GL_BLEND);                               // 블렌딩을 켠다
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);                // 교재 [Code 08-05] [Code 08-06] 과 같은 블렌딩 : 수명(Alpha)만큼 더해져 겹칠수록 밝아진다
    glDepthMask(GL_FALSE);                            // 파티클끼리 서로 가리지 않게 깊이 쓰기를 막는다 (깊이 테스트는 켜 두어 태양 뒤쪽 불꽃은 가려진다)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_PARTICLE]);   // 동그란 빛 텍스처를 연결한다
    for (int loop = 0; loop < MAX_PARTICLES; loop++) {   // 파티클마다 반복한다
        if (particle[loop].active) {                  // 살아 있는 파티클만 그린다
            float x = particle[loop].x;               // 파티클 위치 x
            float y = particle[loop].y;               // 파티클 위치 y
            float z = particle[loop].z;               // 파티클 위치 z
            float life = particle[loop].life;         // 남은 수명
            float dist = sqrtf(x * x + y * y + z * z);   // 태양 중심에서 파티클까지 거리
            float facing = (x * Lx + y * Ly + z * Lz) / dist;   // 1 이면 태양 정면(카메라 쪽) 0 이면 태양 가장자리 -1 이면 뒤쪽
            float limb = 1.0f - (facing > 0.0f ? facing : 0.0f);   // 정면에 있을수록 0 에 가깝다
            limb = limb * limb;                       // 제곱해서 정면 쪽을 더 빨리 흐리게 한다 (불꽃이 태양 원판을 덮어 하얗게 뭉개지지 않고 가장자리에서만 솟아 보인다)
            float s = PARTICLE_SIZE * (0.45f + 0.75f * life);   // 수명이 줄수록 작아지는 크기 (막 솟을 때 크고 꺼질 때 작다)
            float rx = Rx * s, ry = Ry * s, rz = Rz * s;        // 크기를 곱한 오른쪽 벡터
            float ux = Ux * s, uy = Uy * s, uz = Uz * s;        // 크기를 곱한 위쪽 벡터
            glColor4f(particle[loop].r * (0.75f + 0.25f * life),          // 빨강 : 꺼질 무렵 조금 어두워진다
                      0.15f + (particle[loop].g - 0.15f) * life * life,   // 초록 : 수명의 제곱으로 빠르게 줄어 흰빛 → 주황 → 빨강으로 바뀐다
                      particle[loop].b * life * life * life,              // 파랑 : 가장 빨리 줄어 처음 잠깐만 흰빛을 낸다
                      (0.10f + 0.30f * life) * limb);                     // 투명도 : 수명만큼 진하고 태양 정면에 있으면 흐려진다 (은은하게 보이도록 최대 0.40)

            glBegin(GL_TRIANGLE_STRIP);               // 교재 [Code 08-06] 처럼 삼각형 띠로 사각형 하나를 만든다
                glTexCoord2d(1, 1); glVertex3f(x + rx + ux, y + ry + uy, z + rz + uz);   // 오른쪽 위 (카메라 기준)
                glTexCoord2d(0, 1); glVertex3f(x - rx + ux, y - ry + uy, z - rz + uz);   // 왼쪽 위
                glTexCoord2d(1, 0); glVertex3f(x + rx - ux, y + ry - uy, z + rz - uz);   // 오른쪽 아래
                glTexCoord2d(0, 0); glVertex3f(x - rx - ux, y - ry - uy, z - rz - uz);   // 왼쪽 아래
            glEnd();                                  // 사각형 끝
        }                                             // if 끝
    }                                                 // for 끝
    glDepthMask(GL_TRUE);                             // 깊이 쓰기를 되돌린다
    glDisable(GL_BLEND);                              // 블렌딩을 끈다
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);                // 색을 흰색 불투명으로 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
}

void DrawMiniMapBack(GLfloat S) {                     // 미니맵 바탕 판과 테두리 (둘 다 텍스처를 입힌다 : 과제 요건 02-①)
    glDisable(GL_LIGHTING);                           // 바탕과 테두리는 조명을 받지 않는다
    glColor3f(0.55f, 0.55f, 0.70f);                   // 별 사진을 조금 어둡고 푸르게 해서 큰 화면 배경과 구분한다
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 공전면 아래(y = -20)에 깔리는 정사각형 판
        glTexCoord2f(0, 0); glVertex3f(-S, -20.0f,  S);   // 왼쪽 아래 (위에서 보면 화면 왼쪽 아래)
        glTexCoord2f(1, 0); glVertex3f( S, -20.0f,  S);   // 오른쪽 아래
        glTexCoord2f(1, 2); glVertex3f( S, -20.0f, -S);   // 오른쪽 위 (사진이 2:1 이라 세로를 두 번 반복해 정사각형에 맞춘다)
        glTexCoord2f(0, 2); glVertex3f(-S, -20.0f, -S);   // 왼쪽 위
    glEnd();                                          // 판 끝

    glDisable(GL_TEXTURE_2D);                         // 테두리는 궤도선과 같은 1D 텍스처를 쓰므로 2D 를 끈다
    glEnable(GL_TEXTURE_1D);                          // 1D 텍스처를 켠다
    glBindTexture(GL_TEXTURE_1D, OrbitTexture);       // 점선 무늬 1D 텍스처를 연결한다
    glColor3f(0.85f, 0.80f, 0.65f);                   // 궤도선보다 밝게 해서 테두리가 잘 보이게 한다
    glBegin(GL_LINE_LOOP);                            // 판 가장자리를 한 바퀴 두른다
        glTexCoord1f(0.0f);  glVertex3f(-S * 0.99f, -19.0f,  S * 0.99f);   // 왼쪽 아래 (판보다 조금 위에 그려 가려지지 않게 한다)
        glTexCoord1f(8.0f);  glVertex3f( S * 0.99f, -19.0f,  S * 0.99f);   // 오른쪽 아래 (한 변에 무늬 8 번)
        glTexCoord1f(16.0f); glVertex3f( S * 0.99f, -19.0f, -S * 0.99f);   // 오른쪽 위
        glTexCoord1f(24.0f); glVertex3f(-S * 0.99f, -19.0f, -S * 0.99f);   // 왼쪽 위
    glEnd();                                          // 테두리 끝
    glDisable(GL_TEXTURE_1D);                         // 1D 텍스처를 끈다
    glEnable(GL_TEXTURE_2D);                          // 2D 텍스처를 되돌린다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 색을 흰색으로 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
}

void DrawPilotMarker(GLfloat S) {                     // 미니맵 위에 비행기 위치와 기수 방향을 표시한다 (추가 기능 7)
    GLfloat fx, fy, fz;                               // 기수가 향하는 방향
    GLfloat px = PlaneX / PILOT_WORLD_SCALE;          // 위에서 본 비행기 위치 x (비행기는 6 배 태양계 안에 있으므로 미니맵 크기로 되돌린다)
    GLfloat pz = PlaneZ / PILOT_WORLD_SCALE;          // 위에서 본 비행기 위치 z
    GLfloat edge = S * 0.95f;                         // 지도 가장자리 (비행기가 지도 밖에 있으면 이 선 위에 표시한다)
    GLfloat r = 3.5f;                                 // 위치 표시 사각형의 절반 크기
    PilotForward(&fx, &fy, &fz);                      // 기수 방향을 구한다
    if (px >  edge) px =  edge;                       // 지도 오른쪽 밖이면 오른쪽 가장자리에
    if (px < -edge) px = -edge;                       // 왼쪽 밖이면 왼쪽 가장자리에
    if (pz >  edge) pz =  edge;                       // 아래쪽 밖이면 아래 가장자리에
    if (pz < -edge) pz = -edge;                       // 위쪽 밖이면 위 가장자리에

    glDisable(GL_LIGHTING);                           // 표시는 조명을 받지 않는다
    glEnable(GL_BLEND);                               // 동그란 빛 텍스처를 배경에 더한다
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);                // 덧셈 블렌딩 (텍스처 검은 부분은 보이지 않는다)
    glColor4f(0.3f, 1.0f, 0.6f, 1.0f);                // 천체와 구분되는 밝은 초록
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_PARTICLE]);   // 불꽃과 같은 동그란 빛 텍스처를 쓴다 (과제 요건 02-①)
    glBegin(GL_QUADS);                                // 공전면 위(y = 30)에 눕힌 사각형 (위에서 보는 지도라 그대로 보인다)
        glTexCoord2f(0, 0); glVertex3f(px - r, 30.0f, pz + r);   // 왼쪽 아래
        glTexCoord2f(1, 0); glVertex3f(px + r, 30.0f, pz + r);   // 오른쪽 아래
        glTexCoord2f(1, 1); glVertex3f(px + r, 30.0f, pz - r);   // 오른쪽 위
        glTexCoord2f(0, 1); glVertex3f(px - r, 30.0f, pz - r);   // 왼쪽 위
    glEnd();                                          // 사각형 끝
    glDisable(GL_BLEND);                              // 블렌딩을 끈다

    glDisable(GL_TEXTURE_2D);                         // 방향선은 궤도선과 같은 1D 텍스처를 쓰므로 2D 를 끈다
    glEnable(GL_TEXTURE_1D);                          // 1D 텍스처를 켠다
    glBindTexture(GL_TEXTURE_1D, OrbitTexture);       // 점선 무늬 1D 텍스처를 연결한다
    glBegin(GL_LINES);                                // 위치에서 기수 방향으로 짧은 선 하나
        glTexCoord1f(0.0f); glVertex3f(px, 31.0f, pz);                           // 비행기 위치
        glTexCoord1f(3.0f); glVertex3f(px + fx * 10.0f, 31.0f, pz + fz * 10.0f); // 기수가 향하는 쪽 (위아래 성분은 지도에 안 보여 뺀다)
    glEnd();                                          // 선 끝
    glDisable(GL_TEXTURE_1D);                         // 1D 텍스처를 끈다
    glEnable(GL_TEXTURE_2D);                          // 2D 텍스처를 되돌린다
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);                // 색을 흰색 불투명으로 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
}

void DrawMiniMap() {                                  // 오른쪽 위 작은 Viewport 에 태양계를 바로 위에서 본 지도 (추가 기능 3 : 교재 [Code 04-07])
    GLfloat SunPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };    // 미니맵 카메라 기준으로 태양 위치를 다시 준다
    GLfloat S = Planets[PLANET_NUM - 1].Orbit + Planets[PLANET_NUM - 1].Radius + 2.0f;   // 해왕성까지 다 보이는 지도 반 폭
    GLsizei size   = (GLsizei)(Height * MINIMAP_RATIO);    // 미니맵 한 변 (픽셀)
    GLsizei margin = (GLsizei)(Height * MINIMAP_MARGIN);   // 창 모서리와의 여백 (픽셀)

    if (!ShowMiniMap) return;                         // 메뉴에서 미니맵을 껐으면 그리지 않는다

    glClear(GL_DEPTH_BUFFER_BIT);                     // 큰 화면은 다 그렸으니 깊이만 지워 미니맵이 큰 화면 천체에 가려지지 않게 한다
    glViewport(Width - size - margin, Height - size - margin, size, size);   // 창 오른쪽 위 정사각형만 그리기 영역으로 쓴다 ([Code 04-07] 처럼 glViewport 로 화면을 나눈다)

    glMatrixMode(GL_PROJECTION);                      // 투영 행렬을 고친다
    glPushMatrix();                                   // 큰 화면의 원근 투영을 보관한다 ([Code 04-07] 네 번째 화면과 같은 방식)
        glLoadIdentity();                             // 단위 행렬로 시작한다
        glOrtho(-S, S, -S, S, 1.0, 400.0);            // 정사 투영 (교재 Ch04 Sec02) : 지도라서 멀고 가까움에 따라 크기가 바뀌지 않게 한다
        glMatrixMode(GL_MODELVIEW);                   // 모델뷰 행렬로 바꾼다
        glPushMatrix();                               // 큰 화면의 카메라 행렬을 보관한다
            glLoadIdentity();                         // 단위 행렬로 시작한다
            gluLookAt(0.0, 200.0, 0.0,   0.0, 0.0, 0.0,   0.0, 0.0, -1.0);   // 바로 위에서 내려다보는 카메라 ([Code 04-07] 위에서 본 화면과 같은 방향)
            glLightfv(GL_LIGHT0, GL_POSITION, SunPos);   // 미니맵 카메라 기준으로 태양 광원을 다시 놓는다
            DrawMiniMapBack(S);                       // 바탕 판과 테두리
            DrawSun();                                // 태양
            DrawOrbits();                             // 궤도선
            DrawAsteroids();                          // 소행성대
            DrawPlanets();                            // 행성과 달과 토성 고리
            if (PilotMode) DrawPilotMarker(S);        // 파일럿 모드면 비행기 위치를 표시한다
        glPopMatrix();                                // 큰 화면의 카메라 행렬로 돌아간다
    glMatrixMode(GL_PROJECTION);                      // 투영 행렬로 바꾼다
    glPopMatrix();                                    // 큰 화면의 원근 투영으로 돌아간다
    glMatrixMode(GL_MODELVIEW);                       // 다시 모델뷰 행렬로 돌아간다
    glViewport(0, 0, Width, Height);                  // 그리기 영역을 창 전체로 되돌린다
}

// ---------------------------------------------------------------------------
// 9. GLUT 콜백 함수
// ---------------------------------------------------------------------------
void MyDisplay() {                                    // 화면을 그리는 Display Callback
    GLfloat SunPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };    // 태양 위치 (w = 1 이라 점광원 : 교재 [코드 5-1] ①)

    glViewport(0, 0, Width, Height);                  // 큰 화면은 창 전체에 그린다
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);   // 색 버퍼와 깊이 버퍼를 지운다
    glMatrixMode(GL_MODELVIEW);                       // 모델뷰 행렬을 고친다
    glLoadIdentity();                                 // 단위 행렬로 시작한다

    if (PilotMode) {                                  // 파일럿 모드라면 (추가 기능 7)
        PilotView(PlaneX, PlaneY, PlaneZ, Roll, Pitch, Yaw);   // 파일럿 시점 카메라 (교재 [코드 3-20]) : 장면이 이미 Y 가 위라 축 회전이 필요 없다
    } else {                                          // 기본 모드라면
        PolarView(Radius, Elevation, Azimuth, 0.0f);  // 극 좌표계 카메라 (교재 [코드 3-18])
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);           // PolarView 는 Z 가 위라서 장면의 Y 축을 위로 세운다
    }                                                 // if else 끝

    glLightfv(GL_LIGHT0, GL_POSITION, SunPos);        // 카메라 변환 다음에 지정해야 빛이 태양 자리에 고정된다

    DrawStars();                                      // 1. 별 배경 (배경 상자는 키우지 않는다)
    if (PilotMode) glScalef(PILOT_WORLD_SCALE, PILOT_WORLD_SCALE, PILOT_WORLD_SCALE);   // 파일럿 모드면 여기부터 그리는 태양계 전체를 6 배로 키운다 (광원 위치는 원점이라 그대로다)
    DrawSun();                                        // 2. 태양
    DrawOrbits();                                     // 3. 궤도선 (추가 기능 1)
    DrawAsteroids();                                  // 4. 소행성대 (추가 기능 4)
    DrawPlanets();                                    // 5. 행성과 달과 토성 고리
    DrawSunFlames();                                  // 6. 태양 불꽃 파티클 (추가 기능 5 : 블렌딩이라 불투명한 천체 다음에 그린다)
    DrawSunGlow();                                    // 7. 태양 빛 번짐 (블렌딩이라 큰 화면에서 마지막에 그린다)
    DrawMiniMap();                                    // 8. 미니맵 (추가 기능 3 : 큰 화면을 다 그린 뒤 오른쪽 위에 겹쳐 그린다)

    glutSwapBuffers();                                // 뒤 버퍼를 앞으로 보낸다 (더블 버퍼링)
}

void MyReshape(int w, int h) {                        // 창 크기가 바뀔 때 부르는 Reshape Callback
    if (h == 0) h = 1;                                // 높이가 0 이면 나눗셈이 깨지므로 1 로 둔다
    Width = w;                                        // 창 넓이를 기억한다 (미니맵 위치 계산용 : 교재 [Code 04-07])
    Height = h;                                       // 창 높이를 기억한다
    glViewport(0, 0, w, h);                           // 창 전체를 그리기 영역으로 쓴다
    glMatrixMode(GL_PROJECTION);                      // 투영 행렬을 고친다
    glLoadIdentity();                                 // 단위 행렬로 시작한다
    gluPerspective(FOVY, (GLfloat)w / (GLfloat)h, Z_NEAR, Z_FAR);   // 원근 투영 (종횡비는 실수 나눗셈으로 구한다)
    glMatrixMode(GL_MODELVIEW);                       // 다시 모델뷰 행렬로 돌아간다
}

void MyTimer(int Value) {                             // 일정 간격으로 부르는 Timer Callback (교재 예제 02-10)
    if (IsPlaying) {                                  // 재생 중일 때만 각도를 늘린다
        for (int i = 0; i < PLANET_NUM; i++) {        // 행성마다 반복한다
            Planets[i].Angle = fmodf(Planets[i].Angle + Planets[i].Speed * SpeedScale, 360.0f);   // 공전 각도를 늘리고 360 을 넘으면 되돌려 끊김 없이 반복한다 (메뉴 속도 배율을 곱한다)
        }                                             // for 끝
        for (int i = 0; i < ASTEROID_NUM; i++) {      // 소행성마다 반복한다
            Asteroids[i].Angle = fmodf(Asteroids[i].Angle + Asteroids[i].Speed * SpeedScale, 360.0f);   // 소행성 공전 각도를 늘린다
        }                                             // for 끝
        EarthSpin = fmodf(EarthSpin + EARTH_SPIN_SPEED * SpeedScale, 360.0f);   // 지구 자전 각도를 늘린다
        MoonAngle = fmodf(MoonAngle + MOON_SPEED * SpeedScale, 360.0f);         // 달 공전 각도를 늘린다
        GlowPhase = fmodf(GlowPhase + GLOW_PHASE_STEP, TWO_PI);                 // 태양 빛 번짐 위상을 늘린다 (2π 마다 되돌려 끊김 없이 반복한다 : 과제 요건 04-⑤)
        UpdateParticles();                                                      // 태양 불꽃 파티클을 한 단계 움직인다
    }                                                 // if 끝
    glutPostRedisplay();                              // 화면을 다시 그리게 한다
    glutTimerFunc(TIMER_MS, MyTimer, Value);          // 다음 Timer 를 다시 예약해서 무한 반복한다 (과제 요건 04-⑤)
}

void MyMouseClick(GLint Button, GLint State, GLint X, GLint Y) {   // 마우스 버튼 Callback (교재 예제 [Code 02-05] MyMouseClick 형태)
    if (Button == GLUT_LEFT_BUTTON && State == GLUT_DOWN) {         // 왼쪽 버튼을 눌렀을 때 (뗄 때는 무시한다)
        IsPlaying = true;                                           // 전체 애니메이션 재생 (과제 요건 04-②)
    }                                                               // if 끝
    if (Button == GLUT_RIGHT_BUTTON && State == GLUT_DOWN) {        // 오른쪽 버튼을 눌렀을 때
        IsPlaying = false;                                          // 일시 정지 (과제 요건 04-③)
    }                                                               // if 끝
    glutPostRedisplay();                                            // 화면을 다시 그리게 한다
}

void MySpecial(int key, int x, int y) {               // 화살표와 PgUp PgDn 같은 특수 키 Callback (교재 Project 3-IX 와 Project 3-X)
    if (PilotMode) {                                  // 파일럿 모드에서는 교재 Project 3-X 처럼 비행기를 조종한다 (추가 기능 7)
        switch (key) {                                // 어떤 키인지에 따라 나눈다
        case GLUT_KEY_UP:                             // ↑ : 기수를 위로 든다 (Project 3-X 는 Pitch 증가지만 이 Pitch 는 양수가 아래라서 줄인다)
            Pitch -= PILOT_TURN_STEP;                 // Pitch 를 줄인다
            break;                                    // case 끝
        case GLUT_KEY_DOWN:                           // ↓ : 기수를 아래로 내린다
            Pitch += PILOT_TURN_STEP;                 // Pitch 를 늘린다
            break;                                    // case 끝
        case GLUT_KEY_LEFT:                           // ← : 기수를 왼쪽으로 돌린다
            Yaw -= PILOT_TURN_STEP;                   // Yaw 를 줄인다 (양수가 오른쪽이라서)
            break;                                    // case 끝
        case GLUT_KEY_RIGHT:                          // → : 기수를 오른쪽으로 돌린다
            Yaw += PILOT_TURN_STEP;                   // Yaw 를 늘린다
            break;                                    // case 끝
        case GLUT_KEY_PAGE_UP:                        // PgUp : 바라보는 방향으로 앞으로 날아간다
            MovePilot(PILOT_MOVE_STEP);               // 앞으로 움직인다
            break;                                    // case 끝
        case GLUT_KEY_PAGE_DOWN:                      // PgDn : 뒤로 물러난다
            MovePilot(-PILOT_MOVE_STEP);              // 뒤로 움직인다
            break;                                    // case 끝
        case GLUT_KEY_HOME:                           // Home : 기체를 왼쪽으로 기울인다 (Project 3-X 와 같다)
            Roll += PILOT_TURN_STEP;                  // Roll 을 늘린다
            break;                                    // case 끝
        case GLUT_KEY_END:                            // End : 기체를 오른쪽으로 기울인다
            Roll -= PILOT_TURN_STEP;                  // Roll 을 줄인다
            break;                                    // case 끝
        }                                             // switch 끝
        if (Pitch > 89.0f) Pitch = 89.0f;             // 바로 아래보다 더 숙여 화면이 뒤집히지 않게 막는다
        if (Pitch < -89.0f) Pitch = -89.0f;           // 바로 위보다 더 들어 화면이 뒤집히지 않게 막는다
        if (Roll > 90.0f) Roll = 90.0f;               // 옆으로 90 도보다 더 기울지 않게 막는다
        if (Roll < -90.0f) Roll = -90.0f;             // 반대쪽도 90 도까지
        Yaw = fmodf(Yaw + 360.0f, 360.0f);            // Yaw 는 0~360 안에서 돌게 한다
        glutPostRedisplay();                          // 화면을 다시 그리게 한다
        return;                                       // 아래 극 좌표계 처리는 하지 않는다
    }                                                 // if 끝

    switch (key) {                                    // 극 좌표계 모드 : 어떤 키인지에 따라 나눈다
    case GLUT_KEY_UP:                                 // ↑ : 카메라를 위로 (위에서 내려다보는 쪽)
        Elevation -= ELEVATION_STEP;                  // 고도각을 줄인다
        break;                                        // case 끝
    case GLUT_KEY_DOWN:                               // ↓ : 카메라를 아래로 (공전면 아래쪽)
        Elevation += ELEVATION_STEP;                  // 고도각을 늘린다
        break;                                        // case 끝
    case GLUT_KEY_LEFT:                               // ← : 카메라를 왼쪽으로
        Azimuth -= AZIMUTH_STEP;                      // 방위각을 줄인다
        break;                                        // case 끝
    case GLUT_KEY_RIGHT:                              // → : 카메라를 오른쪽으로
        Azimuth += AZIMUTH_STEP;                      // 방위각을 늘린다
        break;                                        // case 끝
    case GLUT_KEY_PAGE_UP:                            // PgUp : Zoom In
        Radius -= ZOOM_STEP;                          // 카메라를 원점 쪽으로 당긴다
        break;                                        // case 끝
    case GLUT_KEY_PAGE_DOWN:                          // PgDn : Zoom Out
        Radius += ZOOM_STEP;                          // 카메라를 원점에서 멀리 보낸다
        break;                                        // case 끝
    }                                                 // switch 끝
    if (Elevation < 0.0f) Elevation = 0.0f;           // 바로 위(0도)보다 더 넘어가 화면이 뒤집히지 않게 막는다
    if (Elevation > 180.0f) Elevation = 180.0f;       // 바로 아래(180도)보다 더 넘어가지 않게 막는다
    Azimuth = fmodf(Azimuth + 360.0f, 360.0f);        // 방위각은 0~360 안에서 돌게 한다
    if (Radius < MinRadius) Radius = MinRadius;       // Zoom In 제약 : 모든 천체가 창 안에 남는다
    if (Radius > MaxRadius) Radius = MaxRadius;       // Zoom Out 제약 : 가장 작은 천체도 보이는 거리까지만
    glutPostRedisplay();                              // 화면을 다시 그리게 한다
}

void MyKeyboard(unsigned char key, int x, int y) {    // 일반 키 Callback (교재 예제 [Code 02-03] MyKeyboard 형태)
    switch (key) {                                    // 어떤 키인지에 따라 나눈다
        case 'Q':                                     // 대문자 Q 를 누르면
            exit(0); break;                           // 프로그램을 끝낸다
        case 'q':                                     // 소문자 q 를 누르면
            exit(0); break;                           // 프로그램을 끝낸다
        case 27:                                      // ESC 키(아스키 코드 27)를 누르면
            exit(0); break;                           // 프로그램을 끝낸다
        case 'P':                                     // 대문자 P 를 누르면
            PilotMode = !PilotMode; break;            // 메뉴의 Pilot Mode 와 같이 파일럿 모드를 켜고 끈다 (추가 기능 7)
        case 'p':                                     // 소문자 p 를 누르면
            PilotMode = !PilotMode; break;            // 파일럿 모드를 켜고 끈다
    }                                                 // switch 끝
    glutPostRedisplay();                              // 교재처럼 키 처리 뒤 화면을 다시 그리게 한다
}

void MySpeedMenu(int entryID) {                       // Speed 하위 메뉴 Callback (교재 예제 [Code 02-08] MySizeMenu 형태)
    if (entryID == 1)       SpeedScale = 0.5f;        // Slow : 절반 속도
    else if (entryID == 2)  SpeedScale = 1.0f;        // Normal : 원래 속도
    else if (entryID == 3)  SpeedScale = 2.0f;        // Fast : 두 배 속도

    glutPostRedisplay();                              // 화면을 다시 그리게 한다
}

void MyMainMenu(int entryID) {                        // 주 메뉴 Callback (교재 예제 [Code 02-08] MyMainMenu 형태)
    if (entryID == 1)       ShowOrbits = !ShowOrbits;     // Orbit Lines : 궤도선을 켜고 끈다
    else if (entryID == 2)  ShowMiniMap = !ShowMiniMap;   // Mini Map : 미니맵을 켜고 끈다
    else if (entryID == 3) {                          // Reset Camera : 카메라를 처음 위치로 되돌린다
        Radius    = START_RADIUS;                     // 처음 거리
        Elevation = START_ELEVATION;                  // 처음 고도각
        Azimuth   = START_AZIMUTH;                    // 처음 방위각
        if (Radius < MinRadius) Radius = MinRadius;   // 처음 거리도 줌 제약 안에 둔다
        if (Radius > MaxRadius) Radius = MaxRadius;   // 처음 거리도 줌 제약 안에 둔다
        ResetPilot();                                 // 파일럿 모드의 비행기도 처음 위치와 자세로 되돌린다
    }                                                 // else if 끝
    else if (entryID == 4)  exit(0);                  // Exit : 프로그램을 끝낸다
    else if (entryID == 5)  PilotMode = !PilotMode;   // Pilot Mode : 파일럿 시점과 극 좌표계 시점을 바꾼다 (추가 기능 7)

    glutPostRedisplay();                              // 화면을 다시 그리게 한다
}

// ---------------------------------------------------------------------------
// 10. 초기화
// ---------------------------------------------------------------------------
void MyInit() {                                       // 조명 재질 텍스처 줌 제약을 한 번 설정한다
    GLfloat light_ambient[]  = { 0.0f, 0.0f, 0.0f, 1.0f };   // 태양 빛의 주변광 (주변광은 조명 모델에서 한 번만 준다)
    GLfloat light_diffuse[]  = { 1.0f, 1.0f, 1.0f, 1.0f };   // 태양 빛의 난반사광 (흰빛)
    GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };   // 태양 빛의 정반사광
    GLfloat model_ambient[]  = { 0.12f, 0.12f, 0.12f, 1.0f };   // 장면 전체 주변광 (밤쪽이 완전히 사라지지 않을 만큼만)
    GLfloat mat_diffuse[]    = { 1.0f, 1.0f, 1.0f, 1.0f };   // 행성 재질 : 흰색이라 텍스처 색을 그대로 살린다
    GLfloat mat_specular[]   = { 0.2f, 0.2f, 0.2f, 1.0f };   // 행성 재질 : 거친 표면이라 하이라이트는 약하게
    GLfloat mat_shininess[]  = { 10.0f };                    // 광택 계수 (작을수록 하이라이트가 넓고 부드럽다)
    GLfloat systemRadius;                             // 태양계 전체를 감싸는 구의 반지름
    GLfloat smallest;                                 // 가장 작은 천체의 반지름

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);             // 배경은 검정이다
    glEnable(GL_DEPTH_TEST);                          // 깊이 테스트로 가려진 면을 지운다
    glShadeModel(GL_SMOOTH);                          // Gouraud Shading (교재 〈표 5-9〉)
    glEnable(GL_NORMALIZE);                           // 파일럿 모드에서 glScalef 로 키우면 법선 길이도 바뀌어 조명이 어두워지므로 법선을 다시 단위 길이로 맞춘다 (교재 예제 [Code 03-12] 에도 있다)

    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);  // 태양 빛의 주변광을 설정한다
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);  // 태양 빛의 난반사광을 설정한다
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);   // 태양 빛의 정반사광을 설정한다
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, model_ambient);   // 장면 전체 주변광을 설정한다 (교재 〈표 5-6〉)
    glEnable(GL_LIGHTING);                            // 조명 계산을 켠다
    glEnable(GL_LIGHT0);                              // 0 번 광원(태양)을 켠다

    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_diffuse);   // 주변 반사와 난반사 재질 (교재 〈표 5-8〉)
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);   // 정반사 재질
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);   // 광택 계수

    glEnable(GL_TEXTURE_2D);                          // 2D 텍스처 매핑을 켠다 (교재 [코드 6-2] ⑪)
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);   // 텍스처 색과 조명 음영을 곱한다 (교재 〈표 6-14〉)
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);   // 원근 때문에 텍스처가 휘지 않게 한다 (교재 〈표 6-28〉)
    glEnable(GL_MULTISAMPLE);                         // 멀티샘플 Anti-aliasing 으로 행성과 고리 가장자리 계단 현상을 줄인다 (교재 Ch06 Sec03-7 과 예제 [Code 06-23])
    LoadGLTextures();                                 // 텍스처 14장을 읽는다
    MakeOrbitStripe();                                // 궤도선용 1D 텍스처를 만든다 (추가 기능 1)

    // 소행성대 만들기 (추가 기능 4)
    srand(2026);                                      // 난수 시작값을 고정해 실행할 때마다 같은 소행성대가 나오게 한다
    for (int i = 0; i < ASTEROID_NUM; i++) {          // 소행성마다 반복한다
        Asteroids[i].Orbit  = BELT_INNER + (BELT_OUTER - BELT_INNER) * (rand() / (GLfloat)RAND_MAX);   // 24.0 ~ 25.2 사이 궤도
        Asteroids[i].Radius = ASTEROID_MIN_RADIUS + (ASTEROID_MAX_RADIUS - ASTEROID_MIN_RADIUS) * (rand() / (GLfloat)RAND_MAX);   // 0.50 ~ 0.65 사이 크기
        Asteroids[i].Height = -0.3f + 0.6f * (rand() / (GLfloat)RAND_MAX);   // 공전면 위아래 -0.3 ~ 0.3 사이 높이
        Asteroids[i].Angle  = 360.0f * (rand() / (GLfloat)RAND_MAX);         // 0 ~ 360 사이 시작 각도 (띠 전체에 흩어진다)
        Asteroids[i].Speed  = Planets[3].Speed * powf(Planets[3].Orbit / Asteroids[i].Orbit, 1.5f);   // 화성(배열 3번)을 기준으로 거리의 1.5 제곱에 반비례 (케플러 제3법칙)
    }                                                 // for 끝

    // 태양 불꽃 파티클 만들기 (추가 기능 5)
    for (int k = 0; k < FLARE_SPOT_NUM; k++) {        // 활동 지점마다 반복한다
        ResetSpot(k);                                 // 태양 표면에 활동 지점을 놓는다 (파티클보다 먼저 놓아야 파티클이 지점을 쓴다)
    }                                                 // for 끝
    for (int loop = 0; loop < MAX_PARTICLES; loop++) {   // 파티클마다 반복한다 (교재 InitGL 의 초기화 반복문과 같은 자리)
        ResetParticle(loop);                          // 태양 표면에서 출발하게 한다
        particle[loop].life = rand() / (float)RAND_MAX;   // 수명을 0 ~ 1 로 흩어 놓아 처음에 모두 한꺼번에 터지지 않게 한다
    }                                                 // for 끝

    // 가운데 버튼 팝업 메뉴 만들기 (추가 기능 2 : 교재 예제 [Code 02-08] 와 같은 순서)
    GLint MySpeedID = glutCreateMenu(MySpeedMenu);    // Speed 하위 메뉴를 먼저 만든다
    glutAddMenuEntry("Slow (x0.5)", 1);               // 1 : 느리게
    glutAddMenuEntry("Normal (x1)", 2);               // 2 : 보통
    glutAddMenuEntry("Fast (x2)", 3);                 // 3 : 빠르게

    GLint MyMainMenuID = glutCreateMenu(MyMainMenu);  // 주 메뉴를 만든다
    glutAddMenuEntry("Orbit Lines On/Off", 1);        // 1 : 궤도선 켜고 끄기
    glutAddMenuEntry("Mini Map On/Off", 2);           // 2 : 미니맵 켜고 끄기
    glutAddMenuEntry("Pilot Mode On/Off", 5);         // 5 : 파일럿 시점으로 우주 비행 (번호는 기존 항목 뒤로 붙였다)
    glutAddSubMenu("Speed", MySpeedID);               // Speed 하위 메뉴를 붙인다
    glutAddMenuEntry("Reset Camera", 3);              // 3 : 카메라 처음 위치로
    glutAddMenuEntry("Exit", 4);                      // 4 : 종료
    glutAttachMenu(GLUT_MIDDLE_BUTTON);               // 가운데 버튼에 붙인다 (왼쪽과 오른쪽은 재생과 정지에 쓰므로 : 과제 요건 04-② ③)
    (void)MyMainMenuID;                               // 교재처럼 번호를 받아 두지만 다시 쓰지 않아서 경고만 막는다

    // 줌 제약 계산 (과제 요건 01-③)
    systemRadius = Planets[PLANET_NUM - 1].Orbit + Planets[PLANET_NUM - 1].Radius;   // 해왕성 궤도와 반지름을 더하면 태양계 전체를 감싼다
    MinRadius = systemRadius / sinf(FOVY * 0.5f * DEG2RAD);   // 이 구가 세로 시야각 안에 꼭 들어가는 가장 가까운 거리
    smallest  = MOON_RADIUS;                          // 가장 작은 천체는 달이다
    if (ASTEROID_MIN_RADIUS < smallest) smallest = ASTEROID_MIN_RADIUS;   // 소행성이 더 작다면 소행성을 기준으로 한다 (지금은 같은 0.5)
    MaxRadius = smallest * (WIN_H * 0.5f) / (MIN_PIXEL * tanf(FOVY * 0.5f * DEG2RAD));   // 가장 작은 천체가 MIN_PIXEL 픽셀로 보이는 가장 먼 거리
    if (Radius < MinRadius) Radius = MinRadius;       // 처음 거리도 제약 안에 둔다
    if (Radius > MaxRadius) Radius = MaxRadius;       // 처음 거리도 제약 안에 둔다
}

int main(int argc, char** argv) {                     // 프로그램 시작점
    glutInit(&argc, argv);                            // GLUT 를 초기화한다
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);   // 더블 버퍼와 RGB 색과 깊이 버퍼에 멀티샘플 버퍼까지 쓴다
    glutInitWindowSize(WIN_W, WIN_H);                 // 창 크기 1024 x 768 (과제 요건 04-④)
    glutInitWindowPosition(0, 0);                     // 창을 화면 왼쪽 위에 띄운다
    glutCreateWindow("Solar System");                 // 창을 만든다
    MyInit();                                         // 조명 재질 텍스처를 준비한다
    glutDisplayFunc(MyDisplay);                       // 그리기 함수를 등록한다
    glutReshapeFunc(MyReshape);                       // 창 크기 변경 함수를 등록한다
    glutMouseFunc(MyMouseClick);                      // 마우스 버튼 함수를 등록한다
    glutSpecialFunc(MySpecial);                       // 특수 키 함수를 등록한다
    glutKeyboardFunc(MyKeyboard);                     // 일반 키 함수를 등록한다
    glutTimerFunc(TIMER_MS, MyTimer, 1);              // 첫 Timer 를 예약한다
    glutMainLoop();                                   // 이벤트 반복을 시작한다
    return 0;                                         // 여기까지 오지 않지만 main 의 약속대로 0 을 돌려준다
}
