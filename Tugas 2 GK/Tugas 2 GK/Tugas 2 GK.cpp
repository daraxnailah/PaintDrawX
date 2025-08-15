// Dara Nailah Ikhsyan - 220401010091

#include <windows.h> // Mengimpor Windows API untuk buat window, GDI, event, dll
#include <commdlg.h> // Common dialog untuk dialog warna (color picker)

// ID unik untuk menu dan bentuk
#define ID_COLOR_BLACK 1 
#define ID_COLOR_RED 2
#define ID_COLOR_GREEN 3
#define ID_COLOR_BLUE 4
#define ID_COLOR_PICKER 5
#define ID_SHAPE_RECTANGLE 6
#define ID_SHAPE_CIRCLE 7
#define ID_SHAPE_TRIANGLE 8
#define ID_DRAW_FREEHAND 9
#define ID_CLEAR_CANVAS 10

// Fungsi callback untuk menangani semua pesan (event) dari Windows (klik, geser, gambar, dll)
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

COLORREF currentColor = RGB(0, 0, 0); // Menyimpan warna default (hitam)
int currentShape = ID_DRAW_FREEHAND; // Menyimpan bentuk default (freehand)

// Membuat Menu GUI 
void AddMenus(HWND hwnd) { //  Membuat menu utama dan submenu warna, bentuk, clear
    HMENU hMenubar = CreateMenu(); // Menubar utama
    HMENU hColorMenu = CreateMenu(); // Submenu warna
    HMENU hShapeMenu = CreateMenu(); // Submenu bentuk
    HMENU hClearMenu = CreateMenu(); // Submenu hapus

    // Tambahkan item warna ke menu "Colors"
    AppendMenu(hColorMenu, MF_STRING, ID_COLOR_BLACK, L"Black");
    AppendMenu(hColorMenu, MF_STRING, ID_COLOR_RED, L"Red");
    AppendMenu(hColorMenu, MF_STRING, ID_COLOR_GREEN, L"Green");
    AppendMenu(hColorMenu, MF_STRING, ID_COLOR_BLUE, L"Blue");
    AppendMenu(hColorMenu, MF_STRING, ID_COLOR_PICKER, L"Pick Color...");

    // Tambahkan bentuk ke menu "Shapes"
    AppendMenu(hShapeMenu, MF_STRING, ID_DRAW_FREEHAND, L"Freehand");
    AppendMenu(hShapeMenu, MF_STRING, ID_SHAPE_RECTANGLE, L"Rectangle");
    AppendMenu(hShapeMenu, MF_STRING, ID_SHAPE_CIRCLE, L"Circle");
    AppendMenu(hShapeMenu, MF_STRING, ID_SHAPE_TRIANGLE, L"Triangle");

    // Menu untuk hapus canvas
    AppendMenu(hClearMenu, MF_STRING, ID_CLEAR_CANVAS, L"Clear Canvas");

    // Gabungkan semua menu ke menubar
    AppendMenu(hMenubar, MF_POPUP, (UINT_PTR)hColorMenu, L"Colors");
    AppendMenu(hMenubar, MF_POPUP, (UINT_PTR)hShapeMenu, L"Shapes");
    AppendMenu(hMenubar, MF_POPUP, (UINT_PTR)hClearMenu, L"Clear");

    SetMenu(hwnd, hMenubar); // Tampilkan menu ke window
}

// Fungsi menggambar bentuk (persegi, lingkaran, segitiga, atau garis bebas)
void DrawShape(HDC hdc, int shape, POINT start, POINT end, HPEN hPen) {
    SelectObject(hdc, hPen); // Pilih pena/warna untuk menggambar
    HBRUSH hBrush = (HBRUSH)GetStockObject(NULL_BRUSH); // Tidak mengisi bentuk (hanya garis luar)
    SelectObject(hdc, hBrush); // Terapkan brush tanpa isi

    switch (shape) {
    case ID_SHAPE_RECTANGLE:
        Rectangle(hdc, start.x, start.y, end.x, end.y); // Gambar persegi panjang
        break;
    case ID_SHAPE_CIRCLE:
        Ellipse(hdc, start.x, start.y, end.x, end.y); // Gambar lingkaran
        break;
    case ID_SHAPE_TRIANGLE: {
        POINT vertices[3] = {
            { (start.x + end.x) / 2, start.y },
            { start.x, end.y },
            { end.x, end.y }
        };
        Polygon(hdc, vertices, 3); // Gambar segitiga
        break;
    }
    case ID_DRAW_FREEHAND:
        MoveToEx(hdc, start.x, start.y, NULL); // Pindah ke titik awal
        LineTo(hdc, end.x, end.y); // Gambar garis ke titik akhir
        break;
    }
}

// Fungsi dialog pemilih warna
void ChooseColorDialog(HWND hwnd) { 
    CHOOSECOLOR cc = { sizeof(CHOOSECOLOR) }; 
    static COLORREF acrCustClr[16] = {};
    cc.hwndOwner = hwnd;
    cc.lpCustColors = acrCustClr;
    cc.rgbResult = currentColor;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;

    if (ChooseColor(&cc)) {
        currentColor = cc.rgbResult;
    }
}

// Fungsi Utama Aplikasi
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"PaintDrawXClass"; // Nama kelas window

    WNDCLASS wc = {}; // Struktur untuk window class
    wc.lpfnWndProc = WindowProc; // Fungsi callback
    wc.hInstance = hInstance; // Instance program
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); // Warna background putih
    wc.lpszClassName = CLASS_NAME; // Nama class window

    RegisterClass(&wc); // Daftarkan kelas window

    // Buat window
    HWND hwnd = CreateWindowEx(0, CLASS_NAME, L"PaintDrawX", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, NULL, NULL, hInstance, NULL);

    if (!hwnd) return 0;

    AddMenus(hwnd); // Tambahkan menu ke window
    ShowWindow(hwnd, nCmdShow); // Tampilkan window

    MSG msg = {}; // Struktur pesan
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg); // Terjemahkan input
        DispatchMessage(&msg); // Kirim ke WindowProc
    }
    return 0;
}



// Sabrina Zulfa Wahidah - 220401070413

// Fungsi callback untuk menangani event Windows
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static bool isDrawing = false; // Status menggambar
    static POINT startPoint = {}, endPoint = {}; // Titik awal & tiitk akhir
    static HDC memDC = NULL, hdcTemp = NULL; // DC untuk gambar utama dan sementara
    static HBITMAP memBM = NULL, hbmTemp = NULL; // Bitmap untuk DC

    switch (uMsg) {
    case WM_CREATE: { // Saat jendela pertama kali dibuat
        HDC hdc = GetDC(hwnd); // Ambil device context
        RECT rect;
        GetClientRect(hwnd, &rect); // Ukuran client area

        memDC = CreateCompatibleDC(hdc); // Buat DC memori
        memBM = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);  // Buat bitmap
        SelectObject(memDC, memBM); // Pasang bitmap ke DC

        hdcTemp = CreateCompatibleDC(hdc); // DC sementara untuk preview
        hbmTemp = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
        SelectObject(hdcTemp, hbmTemp);

        HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 255)); // Brush putih
        FillRect(memDC, &rect, hBrush); // Isi background putih
        DeleteObject(hBrush); // Bersihkan brush
        ReleaseDC(hwnd, hdc); // Lepaskan DC
        break;
    }
    // Event menu / ketika user klik menu
    case WM_COMMAND: 
        switch (LOWORD(wParam)) {
        case ID_COLOR_BLACK: currentColor = RGB(0, 0, 0); break;
        case ID_COLOR_RED: currentColor = RGB(255, 0, 0); break;
        case ID_COLOR_GREEN: currentColor = RGB(0, 255, 0); break;
        case ID_COLOR_BLUE: currentColor = RGB(0, 0, 255); break;
        case ID_COLOR_PICKER: ChooseColorDialog(hwnd); break;
        case ID_DRAW_FREEHAND:
        case ID_SHAPE_RECTANGLE:
        case ID_SHAPE_CIRCLE:
        case ID_SHAPE_TRIANGLE:
            currentShape = LOWORD(wParam); break;
        // Hapus gambar dengan warna putih
        case ID_CLEAR_CANVAS: {
            RECT rect;
            GetClientRect(hwnd, &rect);
            HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 255));
            FillRect(memDC, &rect, hBrush);
            DeleteObject(hBrush);
            InvalidateRect(hwnd, NULL, TRUE); // Refresh tampilan
            break;
        }
        }
        break;
    case WM_LBUTTONDOWN: // Saat mouse diklik
        isDrawing = true; // Mulai menggambar
        startPoint.x = LOWORD(lParam); // Simpan titik awal
        startPoint.y = HIWORD(lParam);
        endPoint = startPoint; // Titik akhir = awal
        break;
    case WM_MOUSEMOVE: // Saat mouse digerakkan
        if (isDrawing) {
            endPoint.x = LOWORD(lParam);
            endPoint.y = HIWORD(lParam);

            HDC hdc = GetDC(hwnd); // Ambil DC layar
            HPEN hPen = CreatePen(PS_SOLID, 1, currentColor); // Buat pena

            if (currentShape == ID_DRAW_FREEHAND) {
                DrawShape(memDC, currentShape, startPoint, endPoint, hPen); // Gambar di memori
                DrawShape(hdc, currentShape, startPoint, endPoint, hPen); // Tampilkan langsung
                startPoint = endPoint; // Update titik awal
            }
            else {
                BitBlt(hdcTemp, 0, 0, 10000, 10000, memDC, 0, 0, SRCCOPY); // Copy gambar ke DC sementara
                DrawShape(hdcTemp, currentShape, startPoint, endPoint, hPen); // Gambar bentuk
                BitBlt(hdc, 0, 0, 10000, 10000, hdcTemp, 0, 0, SRCCOPY); // Tampilkan di layar
            }
            DeleteObject(hPen); // Bersihkan pena
            ReleaseDC(hwnd, hdc); // Lepaskan DC
        }
        break;
    case WM_LBUTTONUP: // Saat mouse dilepas
        if (isDrawing) {
            endPoint.x = LOWORD(lParam);
            endPoint.y = HIWORD(lParam);
            isDrawing = false; // Selesai menggambar

            HPEN hPen = CreatePen(PS_SOLID, 1, currentColor);
            DrawShape(memDC, currentShape, startPoint, endPoint, hPen); // Gambar final ke memori
            DeleteObject(hPen);
            InvalidateRect(hwnd, NULL, TRUE); // Refresh layar
        }
        break;
    case WM_PAINT: {  // Saat perlu repaint layar
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps); // Mulai paint
        BitBlt(hdc, 0, 0, ps.rcPaint.right, ps.rcPaint.bottom, memDC, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY); // Copy dari memori ke layar
        EndPaint(hwnd, &ps); // Selesai paint
        break;
    }
    case WM_DESTROY: // Saat jendela ditutup
        DeleteObject(memBM); // Hapus bitmap utama
        DeleteObject(hbmTemp); // Hapus bitmap sementara
        DeleteDC(memDC); // Hapus DC utama
        DeleteDC(hdcTemp); // Hapus DC sementara
        PostQuitMessage(0); // Keluar dari loop
        break;
    case WM_SIZE: { // Saat jendela di-resize
        RECT rect;
        GetClientRect(hwnd, &rect);
        HDC hdc = GetDC(hwnd);

        HBITMAP newBM = CreateCompatibleBitmap(hdc, rect.right, rect.bottom); // Buat bitmap baru
        SelectObject(memDC, newBM);
        DeleteObject(memBM);
        memBM = newBM;

        HBITMAP newTempBM = CreateCompatibleBitmap(hdc, rect.right, rect.bottom); // Bitmap sementara baru
        SelectObject(hdcTemp, newTempBM);
        DeleteObject(hbmTemp);
        hbmTemp = newTempBM;

        HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 255)); // Bersihkan canvas
        FillRect(memDC, &rect, hBrush);
        DeleteObject(hBrush);
        ReleaseDC(hwnd, hdc);
        InvalidateRect(hwnd, NULL, TRUE); // Refresh tampilan
        break;
    }
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam); // Proses default
}
