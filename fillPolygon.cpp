#include <Windows.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <stack>
#include <ctime>
#include <chrono>
#include <thread>

using namespace std;

struct Point
{
    int x;
    int y;
};

vector<Point> points;

void drawLinesimpleDDA(HDC hdc, int x1, int y1, int x2, int y2, COLORREF color)
{
    int dx = x2 - x1;
    int dy = y2 - y1;

    int steps = max(abs(dx), abs(dy));

    float m = (dx != 0) ? (float)dy / dx : 0;
    float invm = (dy != 0) ? (float)dx / dy : 0;

    SetPixel(hdc, x1, y1, color);
    float x = x1;
    float y = y1;

    for (int i = 0; i < steps; i++) {
        if (abs(m) > 1) {
            y += (dy > 0) ? 1 : -1;
            x = x1 + (y - y1) * invm;
            SetPixel(hdc, round(x), y, color);
        } else {
            x += (dx > 0) ? 1 : -1;
            y = y1 + (x - x1) * m;
            SetPixel(hdc, x, round(y), color);
        }
    }
}

Point computeCenteroid(const vector<Point>& pts)
{
    Point c{0,0};

    for(const auto& p : pts)
    {
        c.x += p.x;
        c.y += p.y;
    }

    c.x /= pts.size();
    c.y /= pts.size();

    return c;
}

void sort(vector<Point>& pts)
{
    Point center = computeCenteroid(pts);

    sort(pts.begin(), pts.end(), [center](Point a, Point b)
    {
        double angleA = atan2(a.y - center.y, a.x - center.x);
        double angleB = atan2(b.y - center.y, b.x - center.x);

        return angleA < angleB;
    });
}


void drawPolygon(HDC hdc)
{
    sort(points);
    COLORREF colors[10] =
    {
        RGB(255,0,0),
        RGB(0,255,0),
        RGB(0,150,255),
        RGB(255,255,0),
    };

    drawLinesimpleDDA(hdc, points[0].x, points[0].y, points[1].x, points[1].y, colors[0]);
    drawLinesimpleDDA(hdc, points[1].x, points[1].y, points[2].x, points[2].y, colors[1]);
    drawLinesimpleDDA(hdc, points[2].x, points[2].y, points[3].x, points[3].y, colors[2]);
    drawLinesimpleDDA(hdc, points[3].x, points[3].y, points[0].x, points[0].y, colors[3]);
}

void floodFill(HDC hdc, int x, int y, COLORREF targetColor, COLORREF replacementColor)
{
    std::stack<Point> s;
    s.push({x,y});
    while(!s.empty())
    {
        Point p = s.top();
        s.pop();

        COLORREF currentColor = GetPixel(hdc, p.x, p.y);
        if(currentColor == targetColor)
        {
            SetPixel(hdc, p.x, p.y, replacementColor);
            if (GetPixel(hdc, p.x+1, p.y) == targetColor)
                s.push({p.x+1, p.y});
            if (GetPixel(hdc, p.x-1, p.y) == targetColor)
                s.push({p.x-1, p.y});
            if (GetPixel(hdc, p.x, p.y+1) == targetColor)
                s.push({p.x, p.y+1});
            if (GetPixel(hdc, p.x, p.y-1) == targetColor)
                s.push({p.x, p.y-1});
        }
    }
}

LRESULT WINAPI WndProc(HWND hwnd, UINT mcode, WPARAM wp, LPARAM lp)
{
    HDC hdc;

    switch (mcode)
    {
    case WM_RBUTTONDOWN:
    {
        points.clear();
        int x = LOWORD(lp);
        int y = HIWORD(lp);
        thread fillThread([hwnd, x, y]() {
            HDC hdc = GetDC(hwnd);
            floodFill(hdc, x, y, RGB(0,0,0), RGB(255,0,255));
            ReleaseDC(hwnd, hdc);
        });
        fillThread.detach();
        break;
    }
    case WM_RBUTTONDBLCLK:
    {
        points.clear();
        InvalidateRect(hwnd, NULL, TRUE);
        break;
    }

    case WM_LBUTTONDOWN:
    {
        int x = LOWORD(lp);
        int y = HIWORD(lp);

        if(points.size() == 4)
            points.clear();

        points.push_back({ x,y });

        if (points.size() == 4)
        {
            hdc = GetDC(hwnd);
            drawPolygon(hdc);
            ReleaseDC(hwnd, hdc);
        }
        break;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, mcode, wp, lp);
    }

    return 0;
}

int APIENTRY WinMain(HINSTANCE h, HINSTANCE p, LPSTR c, int nsh)
{
    WNDCLASS wc;

    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hbrBackground = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hInstance = h;
    wc.lpfnWndProc = WndProc;
    wc.lpszMenuName = NULL;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpszClassName = "myclass";

    RegisterClass(&wc);

    HWND hwnd = CreateWindow(
        wc.lpszClassName,
        "DDA Star Drawing",
        WS_OVERLAPPEDWINDOW,
        0, 0, 800, 600,
        NULL, NULL, h, 0
    );

    ShowWindow(hwnd, nsh);
    UpdateWindow(hwnd);

    MSG msg;

    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}