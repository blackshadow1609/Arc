#include <windows.h>
#include <windowsx.h>
#include <string>
#include <vector>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")   //Winmm.lib — это импортная библиотека для Windows-библиотеки Winmm.dll ( Windows Multimedia).
                                    //Эта библиотека содержит функции для работы с :
                                    //Звуком(Audio) : Воспроизведение и запись WAV - файлов, MIDI, работа с аудиоустройствами.
                                    //Ключевые функции : PlaySound, waveOutWrite, midiOutOpen.
                                    //Таймерами(Timers) : Создание высокоточных таймеров.
                                    //Ключевые функции : timeGetTime, timeSetEvent.
                                    //Геймпадами и джойстиками(Joysticks) : Устаревший API для работы с игровыми устройствами.
                                    //Ключевая функция : joyGetPos.

using namespace std;


const int WIDTH = 800;
const int HEIGHT = 600;
const int PADDLE_WIDTH = 100;
const int PADDLE_HEIGHT = 20;
const int BALL_SIZE = 15;
const int BRICK_WIDTH = 70;
const int BRICK_HEIGHT = 30;
const int BRICK_ROWS = 5;
const int BRICK_COLS = 10;
const int BRICK_GAP = 5;
const float BALL_SPEED = 5.0f;
const float BALL_SPEED_INCREASE = 0.2f;
const int MAX_LEVEL = 5;

// Клавиши
#define KEY_R 0x52  
#define KEY_SPACE VK_SPACE
#define KEY_ENTER VK_RETURN
#define KEY_ESCAPE VK_ESCAPE
#define KEY_LEFT VK_LEFT
#define KEY_RIGHT VK_RIGHT

struct Point {
    float x, y;
    Point(float _x = 0, float _y = 0) : x(_x), y(_y) {}
};

struct Brick {
    Point pos;
    int type;      
    int health;    
    bool visible;
    COLORREF color;

    Brick(float x = 0, float y = 0, int t = 1)
        : pos(x, y), type(t), visible(true), color(RGB(255, 0, 0)) {
        health = (t == 2) ? 2 : 1;
    }
};

struct Ball {
    Point pos;
    Point velocity;
    bool active;

    Ball() : pos(WIDTH / 2.0f, HEIGHT / 2.0f), active(true) {
        Reset();
    }

    void Reset() {
        pos = Point(WIDTH / 2.0f, HEIGHT - 100.0f);
        velocity = Point(4.0f, -4.0f);
        active = true;
    }
};

struct Paddle {
    Point pos;
    int width;

    Paddle() : pos(WIDTH / 2.0f - PADDLE_WIDTH / 2.0f, HEIGHT - 50.0f), width(PADDLE_WIDTH) {}

    void Move(int x) {
        pos.x = (float)(x - width / 2);
        if (pos.x < 0) pos.x = 0;
        if (pos.x + width > WIDTH) pos.x = (float)(WIDTH - width);
    }
};

struct Bonus {
    Point pos;
    Point velocity;
    int type;       
    bool active;

    Bonus(float x, float y, int t)
        : pos(x, y), type(t), active(true) {
        velocity = Point(0, 3.0f);
    }
};

// Глобальные переменные
HWND g_hwnd;
HDC g_hdcBuffer;
HBITMAP g_hbmBuffer;
Paddle g_paddle;
Ball g_ball;
vector<Brick> g_bricks;
vector<Bonus> g_bonuses;
int g_score = 0;
int g_lives = 3;
int g_level = 1;
float g_ballSpeed = BALL_SPEED;
bool g_gameRunning = false;
bool g_gameOver = false;
bool g_levelComplete = false;
clock_t g_lastTime;
int g_paddleDirection = 0;  
const int PADDLE_SPEED = 10;

// Прототипы функций
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void InitializeGame();
void CreateLevel();
void UpdateGame();
void DrawGame(HDC hdc);
void DrawBrick(HDC hdc, Brick& brick);
void DrawBall(HDC hdc);
void DrawPaddle(HDC hdc);
void DrawUI(HDC hdc);
void CheckCollisions();
void ProcessBonus(int type);
void PlaySoundEffect(int type);

// Точка входа
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {
    srand((unsigned int)time(NULL));

    // Регистрация класса окна
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ArkanoidClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClass(&wc)) {
        MessageBox(NULL, L"Ошибка регистрации класса", L"Ошибка", MB_ICONERROR);
        return 0;
    }

    // Создание окна
    g_hwnd = CreateWindowEx(
        0,
        L"ArkanoidClass",
        L"Арканоид",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WIDTH, HEIGHT,
        NULL, NULL, hInstance, NULL
    );

    if (!g_hwnd) {
        MessageBox(NULL, L"Ошибка создания окна", L"Ошибка", MB_ICONERROR);
        return 0;
    }

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    // Инициализация игры
    InitializeGame();
    
    SetTimer(g_hwnd, 1, 16, NULL); 
    
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

// Инициализация игры
void InitializeGame() {
    g_score = 0;
    g_lives = 3;
    g_level = 1;
    g_ballSpeed = BALL_SPEED;
    g_gameRunning = false;
    g_gameOver = false;
    g_levelComplete = false;
    g_paddleDirection = 0;

    g_paddle = Paddle();
    g_ball.Reset();
    g_bricks.clear();
    g_bonuses.clear();

    CreateLevel();
    g_lastTime = clock();
}

// Создание уровня
void CreateLevel() {
    g_bricks.clear();
    g_bonuses.clear();

    int totalBrickWidth = BRICK_COLS * (BRICK_WIDTH + BRICK_GAP) - BRICK_GAP;
    int startX = (WIDTH - totalBrickWidth) / 2;
    int startY = 50;

    // Создание блоков
    for (int row = 0; row < BRICK_ROWS; row++) {
        for (int col = 0; col < BRICK_COLS; col++) {
            int x = startX + col * (BRICK_WIDTH + BRICK_GAP);
            int y = startY + row * (BRICK_HEIGHT + BRICK_GAP);

            // Тип блока 
            int brickType = 1; // Обычный
            if (g_level >= 3 && row == 0) {
                brickType = 2; // Прочный
            }
            if (g_level >= 4 && (row == 1 || row == 2)) {
                brickType = (rand() % 3 == 0) ? 3 : 1; 
            }

            Brick brick((float)x, (float)y, brickType);

            
            if (brickType == 1) {
                // Градиент цветов по рядам
                int red = 255 - row * 40;
                int green = 100 + row * 30;
                int blue = 50 + row * 20;
                brick.color = RGB(red, green, blue);
            }
            else if (brickType == 2) {
                brick.color = RGB(128, 128, 128); 
            }
            else if (brickType == 3) {
                brick.color = RGB(255, 255, 0); 
            }

            g_bricks.push_back(brick);
        }
    }
}

// Обработчик окна
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        
        HDC hdc = GetDC(hwnd);
        g_hdcBuffer = CreateCompatibleDC(hdc);
        g_hbmBuffer = CreateCompatibleBitmap(hdc, WIDTH, HEIGHT);
        SelectObject(g_hdcBuffer, g_hbmBuffer);
        ReleaseDC(hwnd, hdc);
    }
                  break;

    case WM_KEYDOWN:
        switch (wParam) {
        case KEY_SPACE:
            if (!g_gameRunning && !g_gameOver && !g_levelComplete) {
                g_gameRunning = true;
                PlaySoundEffect(0); 
            }
            break;

        case KEY_ENTER:
            if (g_levelComplete && g_level < MAX_LEVEL) {
                g_level++;
                g_levelComplete = false;
                CreateLevel();
                g_ball.Reset();
                g_gameRunning = true;
            }
            break;

        case KEY_R: 
            if (g_gameOver) {
                InitializeGame();
            }
            break;

        case KEY_ESCAPE:
            PostMessage(hwnd, WM_CLOSE, 0, 0);
            break;

        case KEY_LEFT:
            g_paddleDirection = -1;
            break;

        case KEY_RIGHT:
            g_paddleDirection = 1;
            break;
        }
        break;

    case WM_KEYUP:
        if (wParam == KEY_LEFT || wParam == KEY_RIGHT) {
            g_paddleDirection = 0;
        }
        break;

    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lParam);
        g_paddle.Move(x);
    }
                     break;

    case WM_TIMER:
        if (g_gameRunning && !g_gameOver && !g_levelComplete) {
           
            if (g_paddleDirection != 0) {
                int newX = (int)g_paddle.pos.x + g_paddleDirection * PADDLE_SPEED;
                g_paddle.Move(newX + g_paddle.width / 2);
            }

            UpdateGame();
        }
        InvalidateRect(hwnd, NULL, FALSE);
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        
        HBRUSH hBlack = CreateSolidBrush(RGB(0, 0, 0));
        RECT rc = { 0, 0, WIDTH, HEIGHT };
        FillRect(g_hdcBuffer, &rc, hBlack);
        DeleteObject(hBlack);

        
        DrawGame(g_hdcBuffer);

        
        BitBlt(hdc, 0, 0, WIDTH, HEIGHT, g_hdcBuffer, 0, 0, SRCCOPY);

        EndPaint(hwnd, &ps);
    }
                 break;

    case WM_DESTROY:
        if (g_hbmBuffer) DeleteObject(g_hbmBuffer);
        if (g_hdcBuffer) DeleteDC(g_hdcBuffer);
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    return 0;
}


void UpdateGame() {
    
    clock_t currentTime = clock();
    float deltaTime = (float)(currentTime - g_lastTime) / 1000.0f;
    g_lastTime = currentTime;

    
    g_ball.pos.x += g_ball.velocity.x * g_ballSpeed;
    g_ball.pos.y += g_ball.velocity.y * g_ballSpeed;

    
    if (g_ball.pos.x <= 0 || g_ball.pos.x + BALL_SIZE >= WIDTH) {
        g_ball.velocity.x = -g_ball.velocity.x;
        PlaySoundEffect(1); 
    }
    if (g_ball.pos.y <= 0) {
        g_ball.velocity.y = -g_ball.velocity.y;
        PlaySoundEffect(1);
    }

    
    if (g_ball.pos.y > HEIGHT) {
        g_lives--;
        if (g_lives <= 0) {
            g_gameOver = true;
            PlaySoundEffect(4); 
        }
        else {
            g_ball.Reset();
            g_gameRunning = false;
            PlaySoundEffect(3); 
        }
        return;
    }

    
    for (size_t i = 0; i < g_bonuses.size(); i++) {
        if (g_bonuses[i].active) {
            g_bonuses[i].pos.y += g_bonuses[i].velocity.y;

            
            if (g_bonuses[i].pos.y >= g_paddle.pos.y &&
                g_bonuses[i].pos.y <= g_paddle.pos.y + PADDLE_HEIGHT &&
                g_bonuses[i].pos.x >= g_paddle.pos.x &&
                g_bonuses[i].pos.x <= g_paddle.pos.x + g_paddle.width) {

                ProcessBonus(g_bonuses[i].type);
                g_bonuses[i].active = false;
                PlaySoundEffect(5); 
            }

            if (g_bonuses[i].pos.y > HEIGHT) {
                g_bonuses[i].active = false;
            }
        }
    }

    
    CheckCollisions();

    // Проверка завершения уровня
    bool allBricksDestroyed = true;
    for (const auto& brick : g_bricks) {
        if (brick.visible) {
            allBricksDestroyed = false;
            break;
        }
    }

    if (allBricksDestroyed) {
        if (g_level < MAX_LEVEL) {
            g_levelComplete = true;
            g_gameRunning = false;
            PlaySoundEffect(6); 
        }
        else {
            g_gameOver = true;
            
            PlaySoundEffect(7); 
        }
    }
}

// Проверка столкновений
void CheckCollisions() {
    
    if (g_ball.pos.y + BALL_SIZE >= g_paddle.pos.y &&
        g_ball.pos.y <= g_paddle.pos.y + PADDLE_HEIGHT &&
        g_ball.pos.x + BALL_SIZE >= g_paddle.pos.x &&
        g_ball.pos.x <= g_paddle.pos.x + g_paddle.width) {

       
        float paddleCenter = g_paddle.pos.x + g_paddle.width / 2.0f;
        float hitPoint = g_ball.pos.x + BALL_SIZE / 2.0f - paddleCenter;
        float normalizedHit = hitPoint / (g_paddle.width / 2.0f);

        
        g_ball.velocity.x = normalizedHit * 2.0f;
        g_ball.velocity.y = -fabsf(g_ball.velocity.y); 

        
        float length = sqrtf(g_ball.velocity.x * g_ball.velocity.x +
            g_ball.velocity.y * g_ball.velocity.y);
        g_ball.velocity.x /= length;
        g_ball.velocity.y /= length;

        
        g_ballSpeed += BALL_SPEED_INCREASE;

        PlaySoundEffect(2); // Звук отскока от платформы
    }

    // Столкновение с блоками
    for (size_t i = 0; i < g_bricks.size(); i++) {
        if (!g_bricks[i].visible) continue;

        Brick& brick = g_bricks[i];

        
        if (g_ball.pos.x + BALL_SIZE >= brick.pos.x &&
            g_ball.pos.x <= brick.pos.x + BRICK_WIDTH &&
            g_ball.pos.y + BALL_SIZE >= brick.pos.y &&
            g_ball.pos.y <= brick.pos.y + BRICK_HEIGHT) {

            // Уменьшение здоровья блока
            brick.health--;

            if (brick.health <= 0) {
                brick.visible = false;

                // Добавление очков
                int points = 0;
                switch (brick.type) {
                case 1: points = 10; break;    
                case 2: points = 50; break;    
                case 3: points = 25; break;   
                }
                g_score += points * g_level;

                
                if (brick.type == 3 || rand() % 5 == 0) {
                    int bonusType = rand() % 4 + 1;
                    Bonus bonus(brick.pos.x + BRICK_WIDTH / 2.0f,
                        brick.pos.y + BRICK_HEIGHT / 2.0f,
                        bonusType);
                    g_bonuses.push_back(bonus);
                }

                PlaySoundEffect(8); 
            }
            else {
                PlaySoundEffect(9); 
            }

          
            float ballCenterX = g_ball.pos.x + BALL_SIZE / 2.0f;
            float ballCenterY = g_ball.pos.y + BALL_SIZE / 2.0f;
            float brickCenterX = brick.pos.x + BRICK_WIDTH / 2.0f;
            float brickCenterY = brick.pos.y + BRICK_HEIGHT / 2.0f;

            
            float dx = ballCenterX - brickCenterX;
            float dy = ballCenterY - brickCenterY;

            
            float wy = BALL_SIZE * 0.5f + BRICK_HEIGHT * 0.5f;
            float wx = BALL_SIZE * 0.5f + BRICK_WIDTH * 0.5f;

            if (fabsf(dx) * wy > fabsf(dy) * wx) {
                
                g_ball.velocity.x = -g_ball.velocity.x;
                
                if (dx > 0) {
                    g_ball.pos.x = brick.pos.x + BRICK_WIDTH;
                }
                else {
                    g_ball.pos.x = brick.pos.x - BALL_SIZE;
                }
            }
            else {
                
                g_ball.velocity.y = -g_ball.velocity.y;
                
                if (dy > 0) {
                    g_ball.pos.y = brick.pos.y + BRICK_HEIGHT;
                }
                else {
                    g_ball.pos.y = brick.pos.y - BALL_SIZE;
                }
            }

            break; 
        }
    }
}

// Обработка бонусов
void ProcessBonus(int type) {
    switch (type) {
    case 1: // Увеличить платформу
        g_paddle.width = min(g_paddle.width + 30, 200);
        break;

    case 2: // Уменьшить платформу
        g_paddle.width = max(g_paddle.width - 30, 50);
        break;

    case 3: // Дополнительная жизнь
        g_lives++;
        break;

    case 4: // Ускорить мяч
        g_ballSpeed += 1.0f;
        break;
    }
}

// Воспроизведение звука
void PlaySoundEffect(int type) {
    // Простые звуки через Beep
    switch (type) {
    case 0: // Старт
        Beep(523, 100); 
        Beep(659, 100); 
        Beep(784, 100); 
        break;

    case 1: // Отскок от стены
        Beep(300, 50);
        break;

    case 2: // Отскок от платформы
        Beep(400, 50);
        break;

    case 3: // Потеря жизни
        Beep(200, 200);
        break;

    case 4: // Проигрыш
        Beep(150, 300);
        Sleep(100);
        Beep(150, 300);
        break;

    case 5: // Получение бонуса
        Beep(800, 100);
        break;

    case 6: // Завершение уровня
        Beep(784, 100);
        Beep(880, 100);
        Beep(988, 100);
        break;

    case 7: // Победа
        Beep(523, 200);
        Beep(659, 200);
        Beep(784, 200);
        Beep(1047, 400);
        break;

    case 8: 
        Beep(600, 50);
        break;

    case 9: 
        Beep(300, 100);
        break;
    }
}

void DrawGame(HDC hdc) {
    HBRUSH hBg = CreateSolidBrush(RGB(0, 20, 40));
    RECT rc = { 0, 0, WIDTH, HEIGHT };
    FillRect(hdc, &rc, hBg);
    DeleteObject(hBg);

    HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(0, 40, 80));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hGridPen);

    for (int i = 0; i < WIDTH; i += 40) {
        MoveToEx(hdc, i, 0, NULL);
        LineTo(hdc, i, HEIGHT);
    }
    for (int i = 0; i < HEIGHT; i += 40) {
        MoveToEx(hdc, 0, i, NULL);
        LineTo(hdc, WIDTH, i);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hGridPen);

    for (auto& brick : g_bricks) {
        DrawBrick(hdc, brick);
    }

    for (auto& bonus : g_bonuses) {
        if (bonus.active) {
            HBRUSH hBrush;
            switch (bonus.type) {
            case 1: hBrush = CreateSolidBrush(RGB(0, 255, 0)); break;   // Зеленый
            case 2: hBrush = CreateSolidBrush(RGB(255, 0, 0)); break;   // Красный
            case 3: hBrush = CreateSolidBrush(RGB(255, 255, 0)); break; // Желтый
            case 4: hBrush = CreateSolidBrush(RGB(0, 255, 255)); break; // Голубой
            default: hBrush = CreateSolidBrush(RGB(255, 255, 255)); break;
            }

            HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
            Ellipse(hdc,
                (int)bonus.pos.x - 10, (int)bonus.pos.y - 10,
                (int)bonus.pos.x + 10, (int)bonus.pos.y + 10);
            SelectObject(hdc, hOldBrush);
            DeleteObject(hBrush);
        }
    }

    DrawPaddle(hdc);

    DrawBall(hdc);

    DrawUI(hdc);
}

void DrawBrick(HDC hdc, Brick& brick) {
    if (!brick.visible) return;

    HBRUSH hBrush = CreateSolidBrush(brick.color);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    Rectangle(hdc,
        (int)brick.pos.x, (int)brick.pos.y,
        (int)brick.pos.x + BRICK_WIDTH, (int)brick.pos.y + BRICK_HEIGHT);

    HBRUSH hLight = CreateSolidBrush(RGB(
        min(GetRValue(brick.color) + 50, 255),
        min(GetGValue(brick.color) + 50, 255),
        min(GetBValue(brick.color) + 50, 255)
    ));
    SelectObject(hdc, hLight);
    Rectangle(hdc,
        (int)brick.pos.x + 2, (int)brick.pos.y + 2,
        (int)brick.pos.x + BRICK_WIDTH - 2, (int)brick.pos.y + 4);
    DeleteObject(hLight);

    HBRUSH hDark = CreateSolidBrush(RGB(
        max(GetRValue(brick.color) - 50, 0),
        max(GetGValue(brick.color) - 50, 0),
        max(GetBValue(brick.color) - 50, 0)
    ));
    SelectObject(hdc, hDark);
    Rectangle(hdc,
        (int)brick.pos.x + 2, (int)brick.pos.y + BRICK_HEIGHT - 4,
        (int)brick.pos.x + BRICK_WIDTH - 2, (int)brick.pos.y + BRICK_HEIGHT - 2);
    DeleteObject(hDark);

    if (brick.type == 2) {
        HPEN hWhitePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hWhitePen);

        MoveToEx(hdc, (int)brick.pos.x + 10, (int)brick.pos.y + 10, NULL);
        LineTo(hdc, (int)brick.pos.x + BRICK_WIDTH - 10, (int)brick.pos.y + BRICK_HEIGHT - 10);

        MoveToEx(hdc, (int)brick.pos.x + BRICK_WIDTH - 10, (int)brick.pos.y + 10, NULL);
        LineTo(hdc, (int)brick.pos.x + 10, (int)brick.pos.y + BRICK_HEIGHT - 10);

        SelectObject(hdc, hOldPen);
        DeleteObject(hWhitePen);

        // Отображение здоровья
        if (brick.health > 1) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            wchar_t healthText[10];
            swprintf(healthText, 10, L"%d", brick.health);
            RECT textRect = {
                (int)brick.pos.x,
                (int)brick.pos.y,
                (int)brick.pos.x + BRICK_WIDTH,
                (int)brick.pos.y + BRICK_HEIGHT
            };
            DrawText(hdc, healthText, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    SelectObject(hdc, hOldBrush);
    DeleteObject(hBrush);
}

// Рисование мяча
void DrawBall(HDC hdc) {
    // Градиентный мяч
    for (int i = BALL_SIZE; i > 0; i -= 2) {
        int colorValue = 255 - i * 10;
        HBRUSH hBrush = CreateSolidBrush(RGB(colorValue, colorValue, 255));
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);

        Ellipse(hdc,
            (int)g_ball.pos.x + (BALL_SIZE - i) / 2,
            (int)g_ball.pos.y + (BALL_SIZE - i) / 2,
            (int)g_ball.pos.x + (BALL_SIZE + i) / 2,
            (int)g_ball.pos.y + (BALL_SIZE + i) / 2);

        SelectObject(hdc, hOldBrush);
        DeleteObject(hBrush);
    }

    // Блик
    HBRUSH hHighlight = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hHighlight);
    Ellipse(hdc,
        (int)g_ball.pos.x + 3,
        (int)g_ball.pos.y + 3,
        (int)g_ball.pos.x + 7,
        (int)g_ball.pos.y + 7);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hHighlight);
}

// Рисование платформы
void DrawPaddle(HDC hdc) {
    // Основная часть
    HBRUSH hBrush = CreateSolidBrush(RGB(0, 200, 255));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    RoundRect(hdc,
        (int)g_paddle.pos.x,
        (int)g_paddle.pos.y,
        (int)g_paddle.pos.x + g_paddle.width,
        (int)g_paddle.pos.y + PADDLE_HEIGHT,
        10, 10);

    // Градиент сверху
    HBRUSH hTop = CreateSolidBrush(RGB(100, 240, 255));
    SelectObject(hdc, hTop);
    Rectangle(hdc,
        (int)g_paddle.pos.x + 2,
        (int)g_paddle.pos.y + 2,
        (int)g_paddle.pos.x + g_paddle.width - 2,
        (int)g_paddle.pos.y + PADDLE_HEIGHT / 2);
    DeleteObject(hTop);

    // Градиент снизу
    HBRUSH hBottom = CreateSolidBrush(RGB(0, 150, 200));
    SelectObject(hdc, hBottom);
    Rectangle(hdc,
        (int)g_paddle.pos.x + 2,
        (int)g_paddle.pos.y + PADDLE_HEIGHT / 2,
        (int)g_paddle.pos.x + g_paddle.width - 2,
        (int)g_paddle.pos.y + PADDLE_HEIGHT - 2);
    DeleteObject(hBottom);

    SelectObject(hdc, hOldBrush);
    DeleteObject(hBrush);

    HPEN hLinePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hLinePen);
    MoveToEx(hdc,
        (int)g_paddle.pos.x + g_paddle.width / 2,
        (int)g_paddle.pos.y + 5,
        NULL);
    LineTo(hdc,
        (int)g_paddle.pos.x + g_paddle.width / 2,
        (int)g_paddle.pos.y + PADDLE_HEIGHT - 5);
    SelectObject(hdc, hOldPen);
    DeleteObject(hLinePen);
}

void DrawUI(HDC hdc) {
    SetBkMode(hdc, TRANSPARENT);

    // Шрифт
    HFONT hFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    // Счет
    SetTextColor(hdc, RGB(255, 255, 255));
    wchar_t scoreText[50];
    swprintf(scoreText, 50, L"Счет: %d", g_score);
    TextOut(hdc, 20, 10, scoreText, (int)wcslen(scoreText));

    // Жизни
    swprintf(scoreText, 50, L"Жизни: %d", g_lives);
    TextOut(hdc, 20, 40, scoreText, (int)wcslen(scoreText));

    // Уровень
    swprintf(scoreText, 50, L"Уровень: %d/%d", g_level, MAX_LEVEL);
    TextOut(hdc, WIDTH - 200, 10, scoreText, (int)wcslen(scoreText));

    // Скорость мяча
    swprintf(scoreText, 50, L"Скорость: %.1f", g_ballSpeed);
    TextOut(hdc, WIDTH - 200, 40, scoreText, (int)wcslen(scoreText));

    // Управление
    SetTextColor(hdc, RGB(200, 200, 200));
    HFONT hSmallFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    SelectObject(hdc, hSmallFont);

    TextOut(hdc, 20, HEIGHT - 60, L"Управление: мышь или стрелки влево/вправо", 39);
    TextOut(hdc, 20, HEIGHT - 40, L"ПРОБЕЛ - старт, ENTER - следующий уровень", 41);
    TextOut(hdc, 20, HEIGHT - 20, L"R - рестарт, ESC - выход", 24);

    SelectObject(hdc, hOldFont);
    DeleteObject(hSmallFont);
    DeleteObject(hFont);

    // Большие сообщения
    HFONT hBigFont = CreateFont(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    SelectObject(hdc, hBigFont);

    // Сообщения
    if (!g_gameRunning && !g_gameOver && !g_levelComplete) {
        SetTextColor(hdc, RGB(255, 255, 0));
        TextOut(hdc, WIDTH / 2 - 180, HEIGHT / 2 - 50, L"АРКАНОИД", 8);

        HFONT hMediumFont = CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
        SelectObject(hdc, hMediumFont);
        TextOut(hdc, WIDTH / 2 - 150, HEIGHT / 2, L"Нажмите ПРОБЕЛ для старта", 25);
        DeleteObject(hMediumFont);
    }

    if (g_levelComplete) {
        SetTextColor(hdc, RGB(0, 255, 0));
        swprintf(scoreText, 50, L"Уровень %d пройден!", g_level);
        TextOut(hdc, WIDTH / 2 - 150, HEIGHT / 2 - 50, scoreText, (int)wcslen(scoreText));

        HFONT hMediumFont = CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
        SelectObject(hdc, hMediumFont);
        if (g_level < MAX_LEVEL) {
            TextOut(hdc, WIDTH / 2 - 200, HEIGHT / 2, L"Нажмите ENTER для следующего уровня", 36);
        }
        else {
            TextOut(hdc, WIDTH / 2 - 180, HEIGHT / 2, L"Поздравляем! Игра пройдена!", 28);
        }
        DeleteObject(hMediumFont);
    }

    if (g_gameOver) {
        SetTextColor(hdc, RGB(255, 0, 0));
        TextOut(hdc, WIDTH / 2 - 120, HEIGHT / 2 - 50, L"ИГРА ОКОНЧЕНА", 13);

        HFONT hMediumFont = CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
        SelectObject(hdc, hMediumFont);
        swprintf(scoreText, 50, L"Итоговый счет: %d", g_score);
        TextOut(hdc, WIDTH / 2 - 120, HEIGHT / 2, scoreText, (int)wcslen(scoreText));
        TextOut(hdc, WIDTH / 2 - 150, HEIGHT / 2 + 40, L"Нажмите R для рестарта", 22);
        DeleteObject(hMediumFont);
    }

    SelectObject(hdc, hOldFont);
    DeleteObject(hBigFont);

    SetTextColor(hdc, RGB(255, 255, 255));
    int remaining = 0;
    for (const auto& brick : g_bricks) {
        if (brick.visible) remaining++;
    }
    swprintf(scoreText, 50, L"Блоков осталось: %d", remaining);
    TextOut(hdc, WIDTH / 2 - 100, 10, scoreText, (int)wcslen(scoreText));
}