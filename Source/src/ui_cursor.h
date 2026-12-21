/* Own a temporary copy of the game thread's current cursor. Capture before
 * DialogBox creates its Windows surfaces; never replace a system cursor or
 * destroy the game's original. Missing/copy-failed cursors use native defaults.
 */
static HCURSOR g_modal_cursor, g_previous_cursor;
static void __attribute__((noinline, used)) ui_cursor_end(void) {
    if (g_modal_cursor) {
        if (GetCursor() == g_modal_cursor) SetCursor(g_previous_cursor);
        DestroyCursor(g_modal_cursor);
    }
    g_modal_cursor = g_previous_cursor = NULL;
}
static void __attribute__((noinline, used)) ui_cursor_begin(void) {
    ui_cursor_end();
    g_previous_cursor = GetCursor();
    if (g_previous_cursor)
        g_modal_cursor = (HCURSOR)CopyImage(g_previous_cursor, IMAGE_CURSOR, 0, 0, 0);
}
static BOOL ui_cursor_set(LPARAM hit) {
    unsigned area = LOWORD(hit);
    if (!g_modal_cursor || (area != HTCLIENT && area != HTCAPTION)) return FALSE;
    SetCursor(g_modal_cursor);
    return TRUE;
}
