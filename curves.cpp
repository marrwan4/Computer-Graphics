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

void drawCurveHermite(HDC hdc, Point t0, Point t1) {
	double xt;
	double yt;
	for (double t = 0; t <= 1; t += 0.001) {
		double h0 = 2 * pow(t, 3) - 3 * pow(t, 2) + 1;
		double h1 = pow(t, 3) - 2 * pow(t, 2) + t;
		double h2 = -2 * pow(t, 3) + 3 * pow(t, 2);
		double h3 = pow(t, 3) - pow(t, 2);

		xt = h0 * points[0].x + h1 * t0.x + h2 * points[3].x + h3 * t1.x;
		yt = h0 * points[0].y + h1 * t0.y + h2 * points[3].y + h3 * t1.y;

		SetPixel(hdc, int(xt), int(yt), RGB(255, 0, 0));
	}
}

void drawCurveBezier(HDC hdc) {
	Point t0 = (points[1] - points[0]);
	t0 = t0 * 3;
	Point t1 = (points[3] - points[2]);
	t1 = t1 * 3;
	drawCurveHermite(hdc, t0, t1);
}

LRESULT WINAPI WndProc(HWND hwnd, UINT mcode, WPARAM wp, LPARAM lp)
{
    HDC hdc;

    switch (mcode)
    {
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

        if(points.size() == 4)
            points.clear();

        points.push_back({ x,y });

        if (points.size() == 4)
        {
            hdc = GetDC(hwnd);
            drawCurveBezier(hdc);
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
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpszClassName = "myclass";

    RegisterClass(&wc);

    HWND hwnd = CreateWindow(
        wc.lpszClassName,
        "curve Drawing",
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