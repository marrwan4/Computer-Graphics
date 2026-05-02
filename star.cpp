#include <Windows.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <stack>
#include <ctime>
#include <chrono>

using namespace std;

struct Point
{
    int x;
    int y;
};

vector<Point> points;

// void drawLineDDA(HDC hdc, int x1, int y1, int x2, int y2, COLORREF color)
// {
//     int dx = x2 - x1;
//     int dy = y2 - y1;

//     int steps = max(abs(dx), abs(dy));

//     float xi = dx / (float)steps;
//     float yi = dy / (float)steps;

//     float x = x1;
//     float y = y1;
    
//     for (int i = 0; i <= steps; i++)
//     {
//         SetPixel(hdc, round(x), round(y), color);
//         x += xi;
//         y += yi;
//     }
// }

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

Point intersection(Point a1, Point a2, Point b1, Point b2)
{
    float x1=a1.x, y1=a1.y;
    float x2=a2.x, y2=a2.y;
    float x3=b1.x, y3=b1.y;
    float x4=b2.x, y4=b2.y;

    float den = (x1-x2)*(y3-y4)-(y1-y2)*(x3-x4);

    Point p;

    p.x = ((x1*y2-y1*x2)*(x3-x4)-(x1-x2)*(x3*y4-y3*x4))/den;
    p.y = ((x1*y2-y1*x2)*(y3-y4)-(y1-y2)*(x3*y4-y3*x4))/den;

    return p;
}

vector<Point> computeInnerPoints(vector<Point>& outer)
{
    vector<Point> inner(5);

    for(int i=0;i<5;i++)
    {
        Point a1 = outer[i];
        Point a2 = outer[(i+2)%5];

        Point b1 = outer[(i+1)%5];
        Point b2 = outer[(i+4)%5];

        inner[i] = intersection(a1,a2,b1,b2);
    }

    return inner;
}

void drawPolygon(HDC hdc)
{
    COLORREF colors[10] =
    {
        RGB(255,0,0),
        RGB(0,255,0),
        RGB(0,150,255),
        RGB(255,255,0),
        RGB(80,45,140),
        RGB(171,200,255),
        RGB(225,218,189),
        RGB(0,5,220),
        RGB(155,4,100),
        RGB(255,0,235)
    };

    vector<Point> inner = computeInnerPoints(points);

    int c = 0;

    for(int i=0;i<5;i++)
    {
        Point outer1 = points[i];
        Point inner1 = inner[i];
        Point outer2 = points[(i+1)%5];

        drawLinesimpleDDA(hdc, outer1.x, outer1.y, inner1.x, inner1.y, colors[c++]);
        drawLinesimpleDDA(hdc, inner1.x, inner1.y, outer2.x, outer2.y, colors[c++]);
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
            s.push({p.x+1, p.y});
            s.push({p.x-1, p.y});
            s.push({p.x, p.y+1});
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
        floodFill(GetDC(hwnd), x, y, RGB(0,0,0), RGB(255,0,255));
        ReleaseDC(hwnd, GetDC(hwnd));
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

        if(points.size() == 5)
            points.clear();

        points.push_back({ x,y });

        if (points.size() == 5)
        {
            sort(points);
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