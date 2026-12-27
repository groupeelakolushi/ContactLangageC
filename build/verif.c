#include <windows.h>
#include <stdio.h>

int main(void)
{
    static const char *noms[] = {
        "CreateSolidBrush", "CreatePen", "CreateFontW", "SelectObject",
        "DeleteObject", "DeleteDC", "SetTextColor", "SetBkColor", "SetBkMode",
        "DrawTextW", "GetDeviceCaps", "IntersectClipRect", "SelectClipRgn",
        "RoundRect", "CreateCompatibleDC", "CreateCompatibleBitmap", "BitBlt"
    };
    HMODULE gdi = LoadLibraryW(L"gdi32.dll");
    HMODULE com = LoadLibraryW(L"comctl32.dll");
    int i;
    printf("gdi32=%p comctl32=%p\n", (void *)gdi, (void *)com);
    for (i = 0; i < (int)(sizeof(noms) / sizeof(noms[0])); ++i) {
        if (!GetProcAddress(gdi, noms[i])) printf("MANQUE gdi32 : %s\n", noms[i]);
    }
    if (!GetProcAddress(com, "InitCommonControls")) printf("MANQUE comctl32 : InitCommonControls\n");
    printf("verification terminee\n");
    return 0;
}
