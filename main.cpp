// ============================================================================
// 컴퓨터그래픽스 기말 프로젝트 : Solar System
// 교재 「3차원 공간이 보이는 컴퓨터 그래픽스」(김성호) 실습 흐름을 따라 만들었다
//   Project 3-II (계층 구조 태양계)  → [코드 3-12] 행렬 스택으로 공전과 자전
//   Project 5-I  (조명과 음영)       → [코드 5-1] 태양 위치 점광원과 Gouraud Shading
//   Project 6-VI (텍스처 매핑)       → [코드 6-3] 텍스처 읽기와 [코드 6-9] renderSphere
//   Project 9-III (태양 빛 번짐)     → [코드 9-4] Billboard 를 세 축으로 넓혀 적용
// 조작 방법
//   마우스 왼쪽 버튼   : 전체 애니메이션 재생
//   마우스 오른쪽 버튼 : 일시 정지 (다시 왼쪽 버튼을 누르면 이어서 재생)
//   방향키 ↑ ↓        : 카메라를 위아래로 이동 (극 좌표계 고도각)
//   방향키 ← →        : 카메라를 좌우로 이동 (극 좌표계 방위각)
//   PgUp / PgDn        : Zoom In / Zoom Out (극 좌표계 반지름)
//   ESC                : 프로그램 종료
// ============================================================================

#include <windows.h>                         // glaux 와 MessageBox 가 쓰는 Windows 자료형을 먼저 가져온다
#include <stdio.h>                           // fopen 으로 텍스처 파일이 있는지 확인할 때 쓴다
#include <stdlib.h>                          // free 로 이미지 메모리를 돌려주고 exit 로 종료할 때 쓴다
#include <math.h>                            // sin cos tan fmod 같은 수학 함수를 쓴다
#include <glut.h>                            // 교재처럼 GLUT 헤더를 가져온다 (freeglut 가 같은 이름으로 제공한다)
#include <glu.h>                             // gluPerspective 와 gluDisk 같은 GLU 함수를 쓴다
#include <glaux.h>                           // 교재 [코드 6-2] 의 auxDIBImageLoad 로 BMP 파일을 읽는다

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
const int TEX_NUM     = 13;                  // 텍스처 전체 개수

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
    "Data/stars.bmp"                         // 12 별 배경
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
const GLfloat SkyFace[6][4][3] = {           // 상자 6면의 꼭짓점 (교재 [코드 6-11] renderCube 와 같은 배치)
    { {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1} },   // 앞면 (z = +1)
    { { 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1} },   // 뒷면 (z = -1)
    { {-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1} },   // 윗면 (y = +1)
    { {-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1} },   // 아랫면 (y = -1)
    { { 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1} },   // 오른쪽 면 (x = +1)
    { {-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1} }    // 왼쪽 면 (x = -1)
};                                           // 꼭짓점 배열 끝
const GLfloat SkyTex[4][2] = {               // 각 면 네 꼭짓점의 텍스처 좌표 (1 보다 크면 GL_REPEAT 로 반복된다)
    { 0.0f, 0.0f }, { STAR_TILE_S, 0.0f }, { STAR_TILE_S, STAR_TILE_T }, { 0.0f, STAR_TILE_T }   // 왼아래 오른아래 오른위 왼위
};                                           // 텍스처 좌표 배열 끝
const GLfloat GLOW_SIZE    = SUN_RADIUS * 1.9f;   // 태양 빛 번짐 사각형의 절반 크기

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

GLUquadricObj* Quadric = NULL;               // gluDisk 에 쓸 이차곡면 객체 (MyInit 에서 한 번만 만든다)

// ---------------------------------------------------------------------------
// 4. 애니메이션과 카메라 상태
// ---------------------------------------------------------------------------
bool IsPlaying = false;                      // 재생 중인지 (처음에는 멈춰 있고 왼쪽 클릭으로 시작한다)
const int TIMER_MS = 30;                     // Timer 간격 (밀리초) 약 33 프레임

// 카메라는 교재 [코드 3-18] 극 좌표계 PolarView 로 표현한다 (과제 요건 01-②)
GLfloat Radius    = 170.0f;                  // 카메라와 원점(태양) 사이 거리
GLfloat Elevation = 60.0f;                   // 고도각 (0 이면 바로 위 90 이면 공전면 옆 180 이면 바로 아래)
GLfloat Azimuth   = 30.0f;                   // 방위각 (공전면을 따라 도는 각도)
const GLfloat ELEVATION_STEP = 2.0f;         // ↑ ↓ 한 번에 바뀌는 고도각
const GLfloat AZIMUTH_STEP   = 2.0f;         // ← → 한 번에 바뀌는 방위각
const GLfloat ZOOM_STEP      = 4.0f;         // PgUp PgDn 한 번에 바뀌는 거리

// 줌 제약 (과제 요건 01-③) 값은 MyInit 에서 계산한다
GLfloat MinRadius = 0.0f;                    // Zoom In 한계 : 이보다 가까우면 바깥 행성이 창을 벗어난다
GLfloat MaxRadius = 0.0f;                    // Zoom Out 한계 : 이보다 멀면 가장 작은 달이 제대로 보이지 않는다
const GLfloat MIN_PIXEL = 2.0f;              // 가장 작은 천체가 화면에서 가져야 할 최소 반지름 (픽셀)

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

int LoadGLTextures() {                                    // 텍스처 13장을 읽어 OpenGL 텍스처로 올린다
    int Status = TRUE;                                    // 하나라도 실패하면 FALSE 가 된다
    AUX_RGBImageRec* TextureImage;                        // 읽은 이미지를 잠시 담는 포인터
    glGenTextures(TEX_NUM, Texture);                      // 텍스처 이름 13개를 한 번에 만든다 (교재 〈표 6-2〉)
    for (int i = 0; i < TEX_NUM; i++) {                   // 텍스처마다 반복한다
        TextureImage = LoadBMP(TextureName[i]);           // i 번째 BMP 파일을 읽는다
        if (TextureImage) {                               // 읽기에 성공했다면
            glBindTexture(GL_TEXTURE_2D, Texture[i]);     // i 번째 텍스처를 연결한다 (교재 〈표 6-3〉)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);   // 축소 필터 (기본값이 MipMap 이라 꼭 바꿔야 붙는다)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);   // 확대 필터
            glTexImage2D(GL_TEXTURE_2D, 0, 3, TextureImage->sizeX, TextureImage->sizeY,   // 레벨 0 에 색 요소 3개짜리 이미지를
                         0, GL_RGB, GL_UNSIGNED_BYTE, TextureImage->data);                // 경계 없이 RGB 바이트로 올린다 (교재 〈표 6-8〉)
            if (TextureImage->data) free(TextureImage->data);   // 이미지 픽셀 메모리를 돌려준다
            free(TextureImage);                           // 이미지 구조체 메모리를 돌려준다
        }                                                 // if 끝
        if (!TextureImage) {                              // 읽기에 실패했다면
            MessageBoxA(NULL, "Image file has a error !", TextureName[i], MB_ICONERROR);   // 어느 파일인지 알려 준다
            Status = FALSE;                               // 실패를 기록한다
        }                                                 // if 끝
    }                                                     // for 끝
    return Status;                                        // 전체 성공 여부를 돌려준다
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

// ---------------------------------------------------------------------------
// 8. 천체 그리기
// ---------------------------------------------------------------------------
void DrawStars() {                                    // 장면 전체를 감싸는 별 배경 상자 (보너스 : 교재 Project 6-VI 결과 그림)
    glDisable(GL_LIGHTING);                           // 배경은 조명을 받지 않는다
    glDepthMask(GL_FALSE);                            // 배경이 깊이 버퍼를 채우지 않게 해서 모든 천체가 그 앞에 그려지게 한다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 텍스처 색을 그대로 쓴다 (GL_MODULATE 에서 1 을 곱한다)
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_STARS]); // 별 텍스처를 연결한다
    glBegin(GL_QUADS);                                // 상자 6면을 사각형으로 그린다 (구에 붙이면 극에서 별이 모여 보여서 상자를 쓴다)
    for (int f = 0; f < 6; f++) {                     // 면마다 반복한다
        for (int v = 0; v < 4; v++) {                 // 꼭짓점 4개마다 반복한다
            glTexCoord2fv(SkyTex[v]);                 // 텍스처 좌표를 먼저 주고 (교재 [코드 6-1] 순서)
            glVertex3f(SkyFace[f][v][0] * STAR_BOX, SkyFace[f][v][1] * STAR_BOX, SkyFace[f][v][2] * STAR_BOX);   // 상자 크기를 곱해 꼭짓점을 찍는다
        }                                             // for 끝
    }                                                 // for 끝
    glEnd();                                          // 상자 끝
    glDepthMask(GL_TRUE);                             // 깊이 쓰기를 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
}

void DrawSun() {                                      // 원점에 고정된 태양 (스스로 빛나므로 음영이 없다)
    glDisable(GL_LIGHTING);                           // 교재 p.286 : 광원 자체를 그릴 때는 조명을 끈다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 조명이 꺼지면 glColor 가 쓰이므로 흰색으로 텍스처 원래 색을 살린다
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_SUN]);   // 태양 텍스처를 연결한다
    renderSphere(0.0f, 0.0f, 0.0f, SUN_RADIUS, 40);   // 원점에 태양을 그린다 (자전도 공전도 하지 않는다)
    glEnable(GL_LIGHTING);                            // 행성부터는 다시 조명을 받는다
}

void DrawSaturnRings(GLfloat saturnRadius) {          // 토성 고리 3개 (교재 [코드 6-13] oglDisk 방식)
    glDisable(GL_LIGHTING);                           // 고리는 빛이 옆에서 스쳐 검게 보이므로 조명을 끄고 그린다
    glBindTexture(GL_TEXTURE_2D, Texture[TEX_RING]);  // 동심원 무늬 텍스처를 연결한다
    glPushMatrix();                                   // 고리를 눕히는 회전을 이 안에 가둔다
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);              // gluDisk 는 XY 평면에 생기므로 XZ 평면(공전면)으로 눕힌다
    for (int i = 0; i < 3; i++) {                     // 고리 3개를 그린다
        glColor3fv(RingColor[i]);                     // 고리마다 다른 색을 준다 (GL_MODULATE 로 무늬와 곱해진다)
        gluDisk(Quadric, saturnRadius * RingInner[i], saturnRadius * RingOuter[i], 64, 4);   // 가운데가 뚫린 원판을 그린다
    }                                                 // for 끝
    glPopMatrix();                                    // 회전을 되돌린다
    glColor3f(1.0f, 1.0f, 1.0f);                      // 다음 객체를 위해 색을 흰색으로 되돌린다
    glEnable(GL_LIGHTING);                            // 조명을 되돌린다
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
    m[0] = 1.0f; m[1] = 0.0f; m[2]  = 0.0f;           // 수식 9-1 의 r 열을 단위 벡터로 덮는다
    m[4] = 0.0f; m[5] = 1.0f; m[6]  = 0.0f;           // u 열을 단위 벡터로 덮는다
    m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f;           // l 열을 단위 벡터로 덮는다 (위치 m[12] m[13] m[14] 는 그대로 둔다)

    glPushMatrix();                                   // 회전을 지운 행렬을 이 안에서만 쓴다
    glLoadMatrixf(m);                                 // 회전 없이 태양 위치만 남은 행렬로 바꾼다 (항상 카메라를 정면으로 본다)
    glDisable(GL_LIGHTING);                           // 빛 번짐은 조명을 받지 않는다
    glEnable(GL_BLEND);                               // 블렌딩을 켠다 (교재 [코드 6-16] ③)
    glBlendFunc(GL_ONE, GL_ONE);                      // 덧셈 블렌딩 : 이미지의 검정은 더해도 0 이라 투명하게 보인다 (교재 〈표 6-18〉)
    glDepthMask(GL_FALSE);                            // 깊이 쓰기만 막아 뒤에 있는 천체를 지우지 않는다
    glColor3f(1.0f, 0.65f, 0.25f);                    // 회색 코로나에 주황빛을 곱한다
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

// ---------------------------------------------------------------------------
// 9. GLUT 콜백 함수
// ---------------------------------------------------------------------------
void MyDisplay() {                                    // 화면을 그리는 Display Callback
    GLfloat SunPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };    // 태양 위치 (w = 1 이라 점광원 : 교재 [코드 5-1] ①)

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);   // 색 버퍼와 깊이 버퍼를 지운다
    glMatrixMode(GL_MODELVIEW);                       // 모델뷰 행렬을 고친다
    glLoadIdentity();                                 // 단위 행렬로 시작한다

    PolarView(Radius, Elevation, Azimuth, 0.0f);      // 극 좌표계 카메라 (교재 [코드 3-18])
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);               // PolarView 는 Z 가 위라서 장면의 Y 축을 위로 세운다

    glLightfv(GL_LIGHT0, GL_POSITION, SunPos);        // 카메라 변환 다음에 지정해야 빛이 태양 자리에 고정된다

    DrawStars();                                      // 1. 별 배경
    DrawSun();                                        // 2. 태양
    DrawPlanets();                                    // 3. 행성과 달과 토성 고리
    DrawSunGlow();                                    // 4. 태양 빛 번짐 (블렌딩이라 마지막에 그린다)

    glutSwapBuffers();                                // 뒤 버퍼를 앞으로 보낸다 (더블 버퍼링)
}

void MyReshape(int w, int h) {                        // 창 크기가 바뀔 때 부르는 Reshape Callback
    if (h == 0) h = 1;                                // 높이가 0 이면 나눗셈이 깨지므로 1 로 둔다
    glViewport(0, 0, w, h);                           // 창 전체를 그리기 영역으로 쓴다
    glMatrixMode(GL_PROJECTION);                      // 투영 행렬을 고친다
    glLoadIdentity();                                 // 단위 행렬로 시작한다
    gluPerspective(FOVY, (GLfloat)w / (GLfloat)h, Z_NEAR, Z_FAR);   // 원근 투영 (종횡비는 실수 나눗셈으로 구한다)
    glMatrixMode(GL_MODELVIEW);                       // 다시 모델뷰 행렬로 돌아간다
}

void MyTimer(int Value) {                             // 일정 간격으로 부르는 Timer Callback (교재 예제 02-10)
    if (IsPlaying) {                                  // 재생 중일 때만 각도를 늘린다
        for (int i = 0; i < PLANET_NUM; i++) {        // 행성마다 반복한다
            Planets[i].Angle = fmodf(Planets[i].Angle + Planets[i].Speed, 360.0f);   // 공전 각도를 늘리고 360 을 넘으면 되돌려 끊김 없이 반복한다
        }                                             // for 끝
        EarthSpin = fmodf(EarthSpin + EARTH_SPIN_SPEED, 360.0f);   // 지구 자전 각도를 늘린다
        MoonAngle = fmodf(MoonAngle + MOON_SPEED, 360.0f);         // 달 공전 각도를 늘린다
    }                                                 // if 끝
    glutPostRedisplay();                              // 화면을 다시 그리게 한다
    glutTimerFunc(TIMER_MS, MyTimer, Value);          // 다음 Timer 를 다시 예약해서 무한 반복한다 (과제 요건 04-⑤)
}

void MyMouse(int button, int state, int x, int y) {   // 마우스 버튼 Callback (교재 예제 02-05)
    if (state != GLUT_DOWN) return;                   // 버튼을 누를 때만 처리하고 뗄 때는 무시한다
    if (button == GLUT_LEFT_BUTTON) IsPlaying = true;     // 왼쪽 버튼 : 전체 애니메이션 재생 (과제 요건 04-②)
    if (button == GLUT_RIGHT_BUTTON) IsPlaying = false;   // 오른쪽 버튼 : 일시 정지 (과제 요건 04-③)
    glutPostRedisplay();                              // 화면을 다시 그리게 한다
}

void MySpecial(int key, int x, int y) {               // 화살표와 PgUp PgDn 같은 특수 키 Callback (교재 Project 3-IX)
    switch (key) {                                    // 어떤 키인지에 따라 나눈다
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

void MyKeyboard(unsigned char key, int x, int y) {    // 일반 키 Callback (교재 예제 02-03)
    if (key == 27) exit(0);                           // ESC 를 누르면 프로그램을 끝낸다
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
    LoadGLTextures();                                 // 텍스처 13장을 읽는다

    Quadric = gluNewQuadric();                        // 토성 고리에 쓸 이차곡면을 한 번만 만든다
    gluQuadricDrawStyle(Quadric, GLU_FILL);           // 면을 채워 그린다
    gluQuadricNormals(Quadric, GLU_SMOOTH);           // 부드러운 법선을 만든다
    gluQuadricTexture(Quadric, GL_TRUE);              // 텍스처 좌표를 자동으로 만든다 (교재 [코드 6-13])

    // 줌 제약 계산 (과제 요건 01-③)
    systemRadius = Planets[PLANET_NUM - 1].Orbit + Planets[PLANET_NUM - 1].Radius;   // 해왕성 궤도와 반지름을 더하면 태양계 전체를 감싼다
    MinRadius = systemRadius / sinf(FOVY * 0.5f * DEG2RAD);   // 이 구가 세로 시야각 안에 꼭 들어가는 가장 가까운 거리
    smallest  = MOON_RADIUS;                          // 가장 작은 천체는 달이다
    MaxRadius = smallest * (WIN_H * 0.5f) / (MIN_PIXEL * tanf(FOVY * 0.5f * DEG2RAD));   // 달이 MIN_PIXEL 픽셀로 보이는 가장 먼 거리
    if (Radius < MinRadius) Radius = MinRadius;       // 처음 거리도 제약 안에 둔다
    if (Radius > MaxRadius) Radius = MaxRadius;       // 처음 거리도 제약 안에 둔다
}

int main(int argc, char** argv) {                     // 프로그램 시작점
    glutInit(&argc, argv);                            // GLUT 를 초기화한다
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);   // 더블 버퍼와 RGB 색과 깊이 버퍼를 쓴다
    glutInitWindowSize(WIN_W, WIN_H);                 // 창 크기 1024 x 768 (과제 요건 04-④)
    glutInitWindowPosition(0, 0);                     // 창을 화면 왼쪽 위에 띄운다
    glutCreateWindow("Solar System");                 // 창을 만든다
    MyInit();                                         // 조명 재질 텍스처를 준비한다
    glutDisplayFunc(MyDisplay);                       // 그리기 함수를 등록한다
    glutReshapeFunc(MyReshape);                       // 창 크기 변경 함수를 등록한다
    glutMouseFunc(MyMouse);                           // 마우스 함수를 등록한다
    glutSpecialFunc(MySpecial);                       // 특수 키 함수를 등록한다
    glutKeyboardFunc(MyKeyboard);                     // 일반 키 함수를 등록한다
    glutTimerFunc(TIMER_MS, MyTimer, 1);              // 첫 Timer 를 예약한다
    glutMainLoop();                                   // 이벤트 반복을 시작한다
    return 0;                                         // 여기까지 오지 않지만 main 의 약속대로 0 을 돌려준다
}
