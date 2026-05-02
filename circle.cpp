#include <Windows.h>
#include <vector>
#include <cmath>
#include <algorithm>

using namespace std;

class Point
{
public:
	double x;
	double y;

	Point() : x(0), y(0) {}
	Point(double x, double y) : x(x), y(y) {}

	Point operator-(const Point& other) const {
		return { x - other.x, y - other.y };
	}
	Point operator*(int scalar) const {
		return { x * scalar, y * scalar };
	}
};

vector<Point> points;

double calculateRadius() {
    double dx = abs(points[1].x - points[0].x);
    double dy = abs(points[1].y - points[0].y);
    return max(dx, dy) + (0.375f * min(dx, dy)); // Linear Approximation instead of sqrt(dx*dx + dy*dy)
}

void drawCirclePolar(HDC hdc) {
    // polar coordinates
    double radius = calculateRadius();
    double step = 1.0 / radius;
    for (double radian = 0; radian < 2*3.14159265358979323846; radian += step) {
        double x = (points[0].x + radius * cos(radian));
        double y = (points[0].y + radius * sin(radian));
        SetPixel(hdc, int(x), int(y), RGB(255, 0, 0));
    }
}

void drawLine(HDC hdc, Point p0, Point p1) {
    int dx = p1.x - p0.x;
    int dy = p1.y - p0.y;

    int steps = max(abs(dx), abs(dy));

    float m = (dx != 0) ? (float)dy / dx : 1e9;
    float invm = (dy != 0) ? (float)dx / dy : 1e9;

    SetPixel(hdc, p0.x, p0.y, RGB(255, 0, 0));
    float x = p0.x;
    float y = p0.y;

    for (int i = 0; i < steps; i++) {
        if (abs(m) > 1) {
            y += (dy > 0) ? 1 : -1;
            x = p0.x + (y - p0.y) * invm;
            SetPixel(hdc, round(x), y, RGB(255, 0, 0));
        } else {
            x += (dx > 0) ? 1 : -1;
            y = p0.y + (x - p0.x) * m;
            SetPixel(hdc, x, round(y), RGB(255, 0, 0));
        }
    }
}


void drawCircle(HDC hdc) {
    // iterative polar coordinates
    double radius = calculateRadius();
    double deltaTheta = 1.0 / radius;
    double cosDelta = cos(deltaTheta);
    double sinDelta = sin(deltaTheta);
    double x = radius;
    double y = 0;
    int d = (int)(cos(3.14159265358979323846/4) * radius);
    for (double radian = 0; radian < 3.14159265358979323846/4 ; radian += deltaTheta) {
        Point octet1 = { (points[0].x + x), (points[0].y + y) };
        Point octet2 = { (points[0].x + x), (points[0].y - y) };
        Point octet3 = { (points[0].x - x), (points[0].y + y) };
        Point octet4 = { (points[0].x - x), (points[0].y - y) };
        Point octet5 = { (points[0].x + y), (points[0].y + x) };
        Point octet6 = { (points[0].x + y), (points[0].y - x) };
        Point octet7 = { (points[0].x - y), (points[0].y + x) };
        Point octet8 = { (points[0].x - y), (points[0].y - x) };
        SetPixel(hdc, octet1.x, octet1.y, RGB(255, 0, 0));
        SetPixel(hdc, octet2.x, octet2.y, RGB(255, 0, 0));
        SetPixel(hdc, octet3.x, octet3.y, RGB(255, 0, 0));
        SetPixel(hdc, octet4.x, octet4.y, RGB(255, 0, 0));
        SetPixel(hdc, octet5.x, octet5.y, RGB(255, 0, 0));
        SetPixel(hdc, octet6.x, octet6.y, RGB(255, 0, 0));
        SetPixel(hdc, octet7.x, octet7.y, RGB(255, 0, 0));
        SetPixel(hdc, octet8.x, octet8.y, RGB(255, 0, 0));
        double newX = x * cosDelta - y * sinDelta;
        double newY = x * sinDelta + y * cosDelta;
        x = newX;
        y = newY;
    }
    // 1. Horizontal Diameter (0° to 180°)
    drawLine(hdc, {points[0].x - radius, points[0].y}, {points[0].x + radius, points[0].y});
    // 2. Vertical Diameter (90° to 270°)
    drawLine(hdc, {points[0].x, points[0].y - radius}, {points[0].x, points[0].y + radius});
    // 3. Main Diagonal (45° to 225°)
    drawLine(hdc, {points[0].x - d, points[0].y - d}, {points[0].x + d, points[0].y + d});
    // 4. Anti-Diagonal (135° to 315°)
    drawLine(hdc, {points[0].x + d, points[0].y - d}, {points[0].x - d, points[0].y + d});
}

LRESULT WINAPI WndProc(HWND hwnd, UINT mcode, WPARAM wp, LPARAM lp)
{
    HDC hdc;

    switch (mcode)
    {
    /*
        case WM_RBUTTONDOWN:
        {
            points.clear();
            InvalidateRect(hwnd, NULL, TRUE);
            break;
        }
        case WM_LBUTTONDOWN:
        {
            double x = LOWORD(lp);
            double y = HIWORD(lp);
    
            if(points.size() == 2)
                points.clear();
    
            points.push_back({ x,y });
    
            if (points.size() == 2)
            {
                hdc = GetDC(hwnd);
                drawCircle(hdc);
                ReleaseDC(hwnd, hdc);
            }
            break;
        }
    */
    case WM_RBUTTONDOWN:
    {
        double x = LOWORD(lp);
        double y = HIWORD(lp);
        points.push_back({ x,y });
        if (points.size() == 2) {
            drawCircle(GetDC(hwnd));
            ReleaseDC(hwnd, GetDC(hwnd));
        }
        break;
    }
    case WM_LBUTTONDOWN:
    {
        points.clear();
        double x = LOWORD(lp);
        double y = HIWORD(lp);
        points.push_back({ x,y });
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
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpszClassName = "myclass";

    RegisterClass(&wc);

    HWND hwnd = CreateWindow(
        wc.lpszClassName,
        "circle Drawing",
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