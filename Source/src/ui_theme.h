/* Palette and controls follow Genesis 0.11.0. All rows use the same
 * geometry and input handling. The resources are released by ui_end. */
#include "ui_font_data.h"
#include "ui_cursor.h"
typedef struct UiPalette {
    COLORREF ink, frame, paper, button, hover, pressed;
    COLORREF teal, selected, disabled, muted, border, accent;
} UiPalette;
static const UiPalette ui_palettes[] = {
    [LOOK_CLASSIC] = {
        RGB(5,6,113), RGB(106,130,196), RGB(153,170,227), RGB(174,189,255),
        RGB(196,208,255), RGB(139,160,228), RGB(121,182,201), RGB(148,208,220),
        RGB(177,182,202), RGB(69,77,114), RGB(5,6,113), RGB(5,6,113),
    },
    [LOOK_STARSHIP] = {
        RGB(236,243,255), RGB(35,39,58), RGB(35,39,58), RGB(56,63,86),
        RGB(52,79,96), RGB(37,63,80), RGB(52,59,80), RGB(54,87,104),
        RGB(43,48,69), RGB(160,171,195), RGB(104,117,143), RGB(156,234,216),
    },
    [LOOK_CLEAN] = {
        RGB(27,36,84), RGB(220,223,238), RGB(220,223,238), RGB(245,246,251),
        RGB(237,246,234), RGB(213,230,214), RGB(245,246,251), RGB(220,231,241),
        RGB(226,229,238), RGB(97,106,131), RGB(178,184,204), RGB(55,104,53),
    },
    [LOOK_PINK] = {
        RGB(101,35,73), RGB(248,222,234), RGB(248,222,234), RGB(255,246,250),
        RGB(255,209,228), RGB(249,184,210), RGB(255,248,252), RGB(244,188,215),
        RGB(238,212,223), RGB(128,85,104), RGB(196,129,162), RGB(144,36,82),
    },
};
#define UI_INK (ui_palettes[g_ui.look].ink)
#define UI_FRAME (ui_palettes[g_ui.look].frame)
#define UI_PAPER (ui_palettes[g_ui.look].paper)
#define UI_BUTTON (ui_palettes[g_ui.look].button)
#define UI_HOVER (ui_palettes[g_ui.look].hover)
#define UI_PRESSED (ui_palettes[g_ui.look].pressed)
#define UI_TEAL (ui_palettes[g_ui.look].teal)
#define UI_SELECTED (ui_palettes[g_ui.look].selected)
#define UI_DISABLED (ui_palettes[g_ui.look].disabled)
#define UI_MUTED (ui_palettes[g_ui.look].muted)
#define UI_BORDER (ui_palettes[g_ui.look].border)
#define UI_ACCENT (ui_palettes[g_ui.look].accent)

enum { FONT_COUNT = 4 };
typedef struct UiTheme {
    UiLook look;
    HWND dialog, hover;
    HANDLE font_resource;
    HFONT font[FONT_COUNT], fallback[FONT_COUNT];
    HBRUSH paper, teal;
    unsigned dpi;
    const wchar_t *title;
} UiTheme;
static UiTheme g_ui;
static LRESULT CALLBACK ui_child_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

static int ui_px(int value) { return MulDiv(value, g_ui.dpi ? (int)g_ui.dpi : 96, 96); }
static HFONT ui_font(unsigned size, const wchar_t *text) {
    const wchar_t *p;
    if (size >= FONT_COUNT) size = 2;
    /* The exact BabyGenderChoice subset covers ASCII and German. Preserve
     * other names through Tahoma's system font fallback instead of .notdef.
     */
    for (p = text; p && *p; ++p)
        if (*p > 127 && *p != 160 && *p != 196 && *p != 214 && *p != 220 &&
            *p != 223 && *p != 228 && *p != 246 && *p != 252)
            return g_ui.fallback[size] ? g_ui.fallback[size] : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    return g_ui.font[size] ? g_ui.font[size] : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
}
static void __attribute__((noinline, used)) ui_end(void) {
    unsigned i;
    for (i = 0; i < FONT_COUNT; ++i) {
        if (g_ui.font[i]) DeleteObject(g_ui.font[i]);
        if (g_ui.fallback[i]) DeleteObject(g_ui.fallback[i]);
    }
    if (g_ui.paper) DeleteObject(g_ui.paper);
    if (g_ui.teal) DeleteObject(g_ui.teal);
    if (g_ui.font_resource) RemoveFontMemResourceEx(g_ui.font_resource);
    memset(&g_ui, 0, sizeof(g_ui));
}
static HWND child(HWND dialog, const wchar_t *class_name,
        const wchar_t *text, DWORD style, int id, int x, int y, int width, int height) {
    HWND control;
    DWORD_PTR kind = 0;
    unsigned size = 2;
    if (!lstrcmpW(class_name, L"BUTTON")) {
        style = (style & ~BS_TYPEMASK) | BS_OWNERDRAW;
        kind = 1;
    } else if (!lstrcmpW(class_name, L"COMBOBOX")) {
        style |= CBS_OWNERDRAWFIXED | CBS_HASSTRINGS;
        kind = 2;
    }
    control = CreateWindowExW(0, class_name, text, WS_CHILD | WS_VISIBLE | style,
        ui_px(x), ui_px(y), ui_px(x+width)-ui_px(x), ui_px(height), dialog,
        (HMENU)(uintptr_t)id, g_instance, NULL);
    if (!control) return NULL;
    if (id == NOTE) size = 3;
    SendMessageW(control, WM_SETFONT, (WPARAM)ui_font(size, text), TRUE);
    if (kind && !SetWindowSubclass(control, ui_child_proc, 1, kind)) {
        DestroyWindow(control); return NULL;
    }
    if (kind == 2) {
        SendMessageW(control, CB_SETITEMHEIGHT, (WPARAM)-1, ui_px(30));
        SendMessageW(control, CB_SETITEMHEIGHT, 0, ui_px(28));
        if (g_modal_cursor) {
            COMBOBOXINFO info = {.cbSize = sizeof(info)};
            if (GetComboBoxInfo(control, &info) && info.hwndList)
                SetWindowSubclass(info.hwndList, ui_child_proc, 1, 3);
        }
    }
    return control;
}
static HFONT make_font(int height, int weight, const wchar_t *face) {
    return CreateFontW(-ui_px(height), 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, FF_SWISS, face);
}
/* All rows have fixed logical sizes. Fit both axes before creating fonts. */
static BOOL ui_begin(HWND dialog, const wchar_t *title, int logical_height, UiLook look) {
    static const int heights[FONT_COUNT] = {22, 17, 15, 13};
    DWORD fonts = 0;
    RECT owner_rect, work;
    MONITORINFO monitor = {.cbSize = sizeof(monitor)};
    if (g_ui.dialog) return FALSE;
    g_ui.look = look;
    g_ui.dialog = dialog;
    g_ui.title = title; /* title_for always returns a string literal */
    SetWindowTextW(dialog, title);
    HDC dc = GetDC(dialog);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(dialog, dc);
    if (dpi < 72 || dpi > 384) dpi = 96;
    HWND owner = GetWindow(dialog, GW_OWNER);
    if (!owner) owner = dialog;
    if (!GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST), &monitor)) {
        if (!GetWindowRect(owner, &work)) return FALSE;
        owner_rect = work;
    } else {
        work = monitor.rcWork;
        if (!GetWindowRect(owner, &owner_rect)) owner_rect = work;
    }
    int fit_x = (work.right - work.left - 24) * 96 / 760;
    int fit_y = (work.bottom - work.top - 24) * 96 / logical_height;
    if (dpi > fit_x) dpi = fit_x;
    if (dpi > fit_y) dpi = fit_y;
    if (dpi < 64) return FALSE;
    g_ui.dpi = (unsigned)dpi;
    int width = ui_px(760), height = ui_px(logical_height);
    g_ui.font_resource = AddFontMemResourceEx((void *)genesis_ui_font,
        sizeof(genesis_ui_font), NULL, &fonts);
    for (unsigned i = 0; i < FONT_COUNT; ++i) {
        if (g_ui.font_resource && fonts)
            g_ui.font[i] = make_font(heights[i], FW_BOLD, L"BirthChoice Sims2 Heading");
        g_ui.fallback[i] = make_font(heights[i], i ? FW_NORMAL : FW_BOLD, L"Tahoma");
    }
    g_ui.paper = CreateSolidBrush(UI_PAPER); g_ui.teal = CreateSolidBrush(UI_TEAL);
    if (!g_ui.paper || !g_ui.teal) return FALSE;
    int x = owner_rect.left + (owner_rect.right - owner_rect.left - width) / 2;
    int y = owner_rect.top + (owner_rect.bottom - owner_rect.top - height) / 2;
    if (x < work.left) x = work.left;
    if (y < work.top) y = work.top;
    if (x + width > work.right) x = work.right - width;
    if (y + height > work.bottom) y = work.bottom - height;
    if (!SetWindowPos(dialog, HWND_TOPMOST, x, y, width, height, SWP_SHOWWINDOW)) return FALSE;
    HRGN rounded = CreateRoundRectRgn(0, 0, width + 1, height + 1, ui_px(24), ui_px(24));
    if (rounded && !SetWindowRgn(dialog, rounded, TRUE)) DeleteObject(rounded);
    return TRUE;
}
static void ui_round(HDC dc, RECT rect, COLORREF fill, COLORREF border, int line, int radius) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, line, border);
    HGDIOBJ old_brush = SelectObject(dc, brush), old_pen = SelectObject(dc, pen);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    SelectObject(dc, old_pen); SelectObject(dc, old_brush);
    if (pen) DeleteObject(pen);
    if (brush) DeleteObject(brush);
}
static void ui_label_color(HDC dc, const wchar_t *text, RECT rect, unsigned font, UINT format, COLORREF color) {
    HGDIOBJ old = SelectObject(dc, ui_font(font, text));
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, color);
    DrawTextW(dc, text, -1, &rect, format | DT_NOPREFIX);
    SelectObject(dc, old);
}
static void ui_label(HDC dc, const wchar_t *text, RECT rect, unsigned font, UINT format) {
    ui_label_color(dc, text, rect, font, format, UI_INK);
}
static void ui_frame(HWND dialog) {
    PAINTSTRUCT paint;
    RECT rect, title;
    HDC dc = BeginPaint(dialog, &paint);
    HBRUSH background = CreateSolidBrush(UI_FRAME);
    GetClientRect(dialog, &rect);
    if (background) { FillRect(dc, &rect, background); DeleteObject(background); }
    rect.right--; rect.bottom--;
    if (g_ui.look==LOOK_CLASSIC) {
        RECT inner=rect;
        ui_round(dc, rect, UI_FRAME, UI_BORDER, ui_px(1), ui_px(24));
        InflateRect(&inner,-ui_px(10),-ui_px(10));
        ui_round(dc, inner, UI_PAPER, UI_BORDER, ui_px(1), ui_px(14));
    } else {
        ui_round(dc, rect, UI_PAPER, UI_BORDER, ui_px(1), ui_px(24));
    }
    title = rect; title.left += ui_px(28); title.right -= ui_px(28);
    title.top = ui_px(22); title.bottom = ui_px(62);
    ui_label(dc, g_ui.title, title, 0, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    paint_edits(dialog, dc);
    EndPaint(dialog, &paint);
}
static void ui_button(const DRAWITEMSTRUCT *item) {
    if (item->CtlID >= FIRST && item->CtlID < FIRST+MAX_SLOTS*STRIDE &&
        (item->CtlID-FIRST)%STRIDE == ROLL) { die_button(item); return; }
    wchar_t text[256];
    RECT rect = item->rcItem, label;
    unsigned state = item->itemState;
    BOOL disabled = (state & ODS_DISABLED) != 0;
    BOOL active = (state & ODS_SELECTED) != 0 || g_ui.hover == item->hwndItem;
    COLORREF fill = disabled ? UI_DISABLED : state & ODS_SELECTED ? UI_PRESSED : g_ui.hover == item->hwndItem ? UI_HOVER : UI_BUTTON;
    COLORREF border = !disabled && (active || (state & ODS_FOCUS)) ? UI_ACCENT : UI_BORDER;
    COLORREF ink = disabled ? UI_MUTED : active ? UI_ACCENT : UI_INK;
    GetWindowTextW(item->hwndItem, text, 256);
    FillRect(item->hDC, &rect, g_ui.paper);
    rect.right--; rect.bottom--;
    BOOL primary = g_ui.look == LOOK_CLASSIC && item->CtlID == ACCEPT;
    ui_round(item->hDC, rect, fill, border, ui_px(primary ? 2 : 1), ui_px(10));
    label = rect;
    if (state & ODS_SELECTED) OffsetRect(&label, ui_px(1), ui_px(1));
    ui_label_color(item->hDC, text, label, 2, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS, ink);
    if (state & ODS_FOCUS) {
        InflateRect(&rect, -ui_px(5), -ui_px(5));
        DrawFocusRect(item->hDC, &rect);
    }
}
static void ui_combo_text(HWND combo, int index, wchar_t text[512]) {
    LRESULT count;
    text[0] = 0;
    if (index < 0) return;
    count = SendMessageW(combo, CB_GETLBTEXTLEN, (WPARAM)index, 0);
    if (count >= 0 && count < 512) SendMessageW(combo, CB_GETLBTEXT, (WPARAM)index, (LPARAM)text);
}
static void ui_combo(HWND combo) {
    PAINTSTRUCT paint;
    RECT rect, text_rect;
    wchar_t text[512];
    HDC dc = BeginPaint(combo, &paint);
    HPEN pen;
    HGDIOBJ old;
    int x, y;
    BOOL enabled = IsWindowEnabled(combo);
    GetClientRect(combo, &rect); rect.right--; rect.bottom--;
    FillRect(dc, &rect, g_ui.paper);
    ui_round(dc, rect, enabled ? UI_TEAL : UI_DISABLED, enabled ? UI_BORDER : UI_MUTED, ui_px(1), ui_px(10));
    text_rect = rect; text_rect.left += ui_px(10); text_rect.right -= ui_px(35);
    ui_combo_text(combo, (int)SendMessageW(combo, CB_GETCURSEL, 0, 0), text);
    ui_label_color(dc, text, text_rect, 2, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS,
        enabled ? UI_INK : UI_MUTED);
    x = rect.right - ui_px(17); y = (rect.top + rect.bottom) / 2;
    pen = CreatePen(PS_SOLID, ui_px(2), enabled ? UI_INK : UI_MUTED); old = SelectObject(dc, pen);
    MoveToEx(dc, x - ui_px(5), y - ui_px(2), NULL);
    LineTo(dc, x, y + ui_px(3)); LineTo(dc, x + ui_px(5), y - ui_px(2));
    SelectObject(dc, old); if (pen) DeleteObject(pen);
    EndPaint(combo, &paint);
}
static void ui_combo_item(const DRAWITEMSTRUCT *item) {
    wchar_t text[512];
    RECT rect = item->rcItem;
    BOOL disabled = (item->itemState & ODS_DISABLED) != 0;
    HBRUSH brush = CreateSolidBrush(disabled ? UI_DISABLED : item->itemState & ODS_SELECTED ? UI_SELECTED : UI_TEAL);
    FillRect(item->hDC, &rect, brush); if (brush) DeleteObject(brush);
    rect.left += ui_px(8);
    ui_combo_text(item->hwndItem, (int)item->itemID, text);
    ui_label_color(item->hDC, text, rect, 2, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS,
        disabled ? UI_MUTED : UI_INK);
    if (item->itemState & ODS_FOCUS) DrawFocusRect(item->hDC, &item->rcItem);
}
static LRESULT CALLBACK ui_child_proc(HWND control, UINT message, WPARAM wparam,
                                      LPARAM lparam, UINT_PTR subclass, DWORD_PTR kind) {
    if (message == WM_SETCURSOR && ui_cursor_set(lparam)) return TRUE;
    if (message == WM_NCDESTROY) RemoveWindowSubclass(control, ui_child_proc, subclass);
    /* The popup list keeps its native painting, erasing and input. */
    if (kind == 3) return DefSubclassProc(control, message, wparam, lparam);
    /* DefDlgProc can change default-button styles after initialization.
     * Keep our renderer when BM_SETSTYLE requests a normal/default button.
     */
    if (message == BM_SETSTYLE && kind == 1)
        return DefSubclassProc(control, message,
            (wparam & ~(WPARAM)BS_TYPEMASK) | BS_OWNERDRAW, lparam);
    if (message == WM_GETDLGCODE && kind == 1)
        return DLGC_BUTTON | (GetDlgCtrlID(control) == ACCEPT ? DLGC_DEFPUSHBUTTON : DLGC_UNDEFPUSHBUTTON);
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_PAINT && kind == 2) { ui_combo(control); return 0; }
    if (message == WM_MOUSEMOVE && kind == 1 && g_ui.hover != control) {
        TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, control, 0};
        g_ui.hover = control; TrackMouseEvent(&track); InvalidateRect(control, NULL, FALSE);
    }
    if (message == WM_MOUSELEAVE && g_ui.hover == control) {
        g_ui.hover = NULL; InvalidateRect(control, NULL, FALSE);
    }
    return DefSubclassProc(control, message, wparam, lparam);
}
static BOOL ui_dialog(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam, INT_PTR *out) {
    if (g_ui.dialog != dialog) return FALSE;
    INT_PTR result = TRUE;
    switch (message) {
    case WM_SETCURSOR:
        if (!ui_cursor_set(lparam)) return FALSE;
        break;
    case WM_PAINT: ui_frame(dialog); *out = TRUE; return TRUE;
    case WM_ERASEBKGND: {
        RECT rect;
        if (!wparam || !g_ui.paper || !GetClientRect(dialog, &rect) ||
            !FillRect((HDC)wparam, &rect, g_ui.paper)) return FALSE;
        break;
    }
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wparam, UI_INK);
        if (message == WM_CTLCOLOREDIT || message == WM_CTLCOLORLISTBOX) {
            SetBkMode((HDC)wparam, OPAQUE); SetBkColor((HDC)wparam, UI_TEAL);
            *out = (INT_PTR)g_ui.teal;
        } else {
            SetBkMode((HDC)wparam, TRANSPARENT); SetBkColor((HDC)wparam, UI_PAPER);
            *out = (INT_PTR)g_ui.paper;
        }
        return TRUE;
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *item = (const DRAWITEMSTRUCT *)lparam;
        if (!item) return FALSE;
        if (item->CtlType == ODT_BUTTON) ui_button(item);
        else if (item->CtlType == ODT_COMBOBOX) ui_combo_item(item);
        else return FALSE;
        break;
    }
    case WM_MEASUREITEM: {
        MEASUREITEMSTRUCT *item = (MEASUREITEMSTRUCT *)lparam;
        if (!item || item->CtlType != ODT_COMBOBOX) return FALSE;
        item->itemHeight = (UINT)ui_px(28);
        break;
    }
    case WM_NCHITTEST: {
        RECT rect;
        int x = (short)LOWORD(lparam), y = (short)HIWORD(lparam);
        if (!GetWindowRect(dialog, &rect) || y < rect.top || y >= rect.top + ui_px(70) ||
            x < rect.left || x >= rect.right - ui_px(64)) return FALSE;
        result = HTCAPTION;
        break;
    }
    default: return FALSE;
    }
    SetWindowLongPtrW(dialog, DWLP_MSGRESULT, result);
    *out = TRUE;
    return TRUE;
}
