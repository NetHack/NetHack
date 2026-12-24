/* $NHDT-Header: NetHack 5.0 mhfont.c 2026/06/20_22:26:43 NetHack-5.0:1.36 $ */
/* Copyright (C) 2001 by Alex Kompel */
/* NetHack may be freely redistributed.  See license for details. */

/* font management and such */

#include "win10.h"
#include "winos.h"
#include "mhfont.h"

/* font table - 64 fonts ought to be enough */
#define MAXFONTS 64

static cached_font font_table[MAXFONTS];
static int font_table_size = 0;

#define NHFONT_CODE(win, attr) (((attr & 0xFF) << 8) | (win_type & 0xFF))

static void __cdecl font_table_cleanup(void);

HFONT
mswin_create_splashfont(HWND hWnd)
{
    HDC hdc = GetDC(hWnd);
    double scale = win10_monitor_scale(hWnd);
    LOGFONT lgfnt;
    ZeroMemory(&lgfnt, sizeof(lgfnt));
    lgfnt.lfHeight = -(int)(80 * scale);       // height of font
    lgfnt.lfWidth = 0;                         // average character width
    lgfnt.lfEscapement = 0;                    // angle of escapement
    lgfnt.lfOrientation = 0;                   // base-line orientation angle
    lgfnt.lfWeight = FW_BOLD;                  // font weight
    lgfnt.lfItalic = FALSE;                    // italic attribute option
    lgfnt.lfUnderline = FALSE;                 // underline attribute option
    lgfnt.lfStrikeOut = FALSE;                 // strikeout attribute option
    lgfnt.lfCharSet = ANSI_CHARSET;            // character set identifier
    lgfnt.lfOutPrecision = OUT_DEFAULT_PRECIS; // output precision
    lgfnt.lfClipPrecision = CLIP_DEFAULT_PRECIS; // clipping precision
    lgfnt.lfQuality = DEFAULT_QUALITY;           // output quality
    lgfnt.lfPitchAndFamily = DEFAULT_PITCH;      // pitch and family
    NH_A2W("Times New Roman", lgfnt.lfFaceName, LF_FACESIZE);
    HFONT font = CreateFontIndirect(&lgfnt);
    ReleaseDC(hWnd, hdc);

    return font;
}

BOOL 
mswin_font_supports_unicode(HFONT hFont)
{
    for (int i = 0; i < font_table_size; i++)
        if (font_table[i].hFont == hFont)
            return font_table[i].supportsUnicode;

    return FALSE;
}

/* create font based on window type, character attributes and
   window device context */
cached_font *
mswin_get_font(int win_type, int attr, HDC hdc, BOOL replace)
{
    HFONT fnt = NULL;
    LOGFONT lgfnt;
    int font_size;
    int font_index;
    static BOOL once = FALSE;

    if (!once) {
        once = TRUE;
        atexit(font_table_cleanup);
    }

    ZeroMemory(&lgfnt, sizeof(lgfnt));

    /* try find font in the table */
    for (font_index = 0; font_index < font_table_size; font_index++)
        if (NHFONT_CODE(win_type, attr) == font_table[font_index].code)
            break;

    if (!replace && font_index < font_table_size)
        return &font_table[font_index];

    switch (win_type) {
    case NHW_STATUS:
        font_size = (attr == ATR_BOLD) ? iflags.wc_fontsiz_status + 1
                                       : iflags.wc_fontsiz_status;
        lgfnt.lfHeight = -font_size * GetDeviceCaps(hdc, LOGPIXELSY)
                         / 72;   // height of font
        lgfnt.lfWidth = 0;       // average character width
        lgfnt.lfEscapement = 0;  // angle of escapement
        lgfnt.lfOrientation = 0; // base-line orientation angle
        lgfnt.lfWeight =
            (attr == ATR_BOLD) ? FW_BOLD : FW_NORMAL; // font weight
        lgfnt.lfItalic = FALSE;            // italic attribute option
        lgfnt.lfUnderline = (attr == ATR_ULINE); // underline attribute option
        lgfnt.lfStrikeOut = FALSE;         // strikeout attribute option
        lgfnt.lfCharSet = mswin_charset(); // character set identifier
        lgfnt.lfOutPrecision = OUT_DEFAULT_PRECIS;   // output precision
        lgfnt.lfClipPrecision = CLIP_DEFAULT_PRECIS; // clipping precision
        lgfnt.lfQuality = DEFAULT_QUALITY;           // output quality
        if (iflags.wc_font_status && *iflags.wc_font_status) {
            lgfnt.lfPitchAndFamily = DEFAULT_PITCH; // pitch and family
            NH_A2W(iflags.wc_font_status, lgfnt.lfFaceName, LF_FACESIZE);
        } else {
            lgfnt.lfPitchAndFamily = FIXED_PITCH; // pitch and family
        }
        break;

    case NHW_MENU:
        lgfnt.lfHeight = -iflags.wc_fontsiz_menu
                         * GetDeviceCaps(hdc, LOGPIXELSY)
                         / 72;   // height of font
        lgfnt.lfWidth = 0;       // average character width
        lgfnt.lfEscapement = 0;  // angle of escapement
        lgfnt.lfOrientation = 0; // base-line orientation angle
        lgfnt.lfWeight = (attr == ATR_BOLD || attr == ATR_INVERSE)
                             ? FW_BOLD
                             : FW_NORMAL; // font weight
        lgfnt.lfItalic =
            (attr == ATR_BLINK) ? TRUE : FALSE; // italic attribute option
        lgfnt.lfUnderline =
            (attr == ATR_ULINE) ? TRUE : FALSE; // underline attribute option
        lgfnt.lfStrikeOut = FALSE;              // strikeout attribute option
        lgfnt.lfCharSet = mswin_charset();      // character set identifier
        lgfnt.lfOutPrecision = OUT_DEFAULT_PRECIS;   // output precision
        lgfnt.lfClipPrecision = CLIP_DEFAULT_PRECIS; // clipping precision
        lgfnt.lfQuality = DEFAULT_QUALITY;           // output quality
        if (iflags.wc_font_menu && *iflags.wc_font_menu) {
            lgfnt.lfPitchAndFamily = DEFAULT_PITCH; // pitch and family
            NH_A2W(iflags.wc_font_menu, lgfnt.lfFaceName, LF_FACESIZE);
        } else {
            lgfnt.lfPitchAndFamily = FIXED_PITCH; // pitch and family
        }
        break;

    case NHW_MESSAGE:
        font_size = (attr == ATR_INVERSE) ? iflags.wc_fontsiz_message + 1
                                          : iflags.wc_fontsiz_message;
        lgfnt.lfHeight = -font_size * GetDeviceCaps(hdc, LOGPIXELSY)
                         / 72;   // height of font
        lgfnt.lfWidth = 0;       // average character width
        lgfnt.lfEscapement = 0;  // angle of escapement
        lgfnt.lfOrientation = 0; // base-line orientation angle
        lgfnt.lfWeight = (attr == ATR_BOLD || attr == ATR_INVERSE)
                             ? FW_BOLD
                             : FW_NORMAL; // font weight
        lgfnt.lfItalic =
            (attr == ATR_BLINK) ? TRUE : FALSE; // italic attribute option
        lgfnt.lfUnderline =
            (attr == ATR_ULINE) ? TRUE : FALSE; // underline attribute option
        lgfnt.lfStrikeOut = FALSE;              // strikeout attribute option
        lgfnt.lfCharSet = mswin_charset();      // character set identifier
        lgfnt.lfOutPrecision = OUT_DEFAULT_PRECIS;   // output precision
        lgfnt.lfClipPrecision = CLIP_DEFAULT_PRECIS; // clipping precision
        lgfnt.lfQuality = DEFAULT_QUALITY;           // output quality
        if (iflags.wc_font_message && *iflags.wc_font_message) {
            lgfnt.lfPitchAndFamily = DEFAULT_PITCH; // pitch and family
            NH_A2W(iflags.wc_font_message, lgfnt.lfFaceName, LF_FACESIZE);
        } else {
            lgfnt.lfPitchAndFamily = VARIABLE_PITCH; // pitch and family
        }
        break;

    case NHW_TEXT:
        lgfnt.lfHeight = -iflags.wc_fontsiz_text
                         * GetDeviceCaps(hdc, LOGPIXELSY)
                         / 72;   // height of font
        lgfnt.lfWidth = 0;       // average character width
        lgfnt.lfEscapement = 0;  // angle of escapement
        lgfnt.lfOrientation = 0; // base-line orientation angle
        lgfnt.lfWeight = (attr == ATR_BOLD || attr == ATR_INVERSE)
                             ? FW_BOLD
                             : FW_NORMAL; // font weight
        lgfnt.lfItalic =
            (attr == ATR_BLINK) ? TRUE : FALSE; // italic attribute option
        lgfnt.lfUnderline =
            (attr == ATR_ULINE) ? TRUE : FALSE; // underline attribute option
        lgfnt.lfStrikeOut = FALSE;              // strikeout attribute option
        lgfnt.lfCharSet = mswin_charset();      // character set identifier
        lgfnt.lfOutPrecision = OUT_DEFAULT_PRECIS;   // output precision
        lgfnt.lfClipPrecision = CLIP_DEFAULT_PRECIS; // clipping precision
        lgfnt.lfQuality = DEFAULT_QUALITY;           // output quality
        if (iflags.wc_font_text && *iflags.wc_font_text) {
            lgfnt.lfPitchAndFamily = DEFAULT_PITCH; // pitch and family
            NH_A2W(iflags.wc_font_text, lgfnt.lfFaceName, LF_FACESIZE);
        } else {
            lgfnt.lfPitchAndFamily = FIXED_PITCH; // pitch and family
        }
        break;
    }

    fnt = CreateFontIndirect(&lgfnt);

    /* add font to the table */
    if (font_index == font_table_size) {
        if (font_table_size >= MAXFONTS)
            panic("font table overflow!");
        font_table_size++;
    } else {
        DeleteObject(font_table[font_index].hFont);
    }

    font_table[font_index].code = NHFONT_CODE(win_type, attr);
    font_table[font_index].hFont = fnt;
    font_table[font_index].supportsUnicode = winos_font_support_cp437(fnt);

    HGDIOBJ savedFont = SelectObject(hdc, fnt);
    SIZE size;
    GetTextExtentPoint32A(hdc, " ", 1, &size);
    SelectObject(hdc, savedFont);

    font_table[font_index].height = size.cy;
    font_table[font_index].width = size.cx;

    return &font_table[font_index];
}

UINT
mswin_charset(void)
{
    CHARSETINFO cis;
    if (SYMHANDLING(H_IBM))
        if (TranslateCharsetInfo((DWORD *) (uintptr_t) GetOEMCP(), &cis, TCI_SRCCODEPAGE))
            return cis.ciCharset;
        else
            return OEM_CHARSET;
    else if (TranslateCharsetInfo((DWORD *) (uintptr_t) GetACP(), &cis, TCI_SRCCODEPAGE))
        return cis.ciCharset;
    else
        return ANSI_CHARSET;
}

/* Convert text of len bytes to UTF-16, which never needs more units than
   that, and return its length.  If a translation is loaded the text can hold
   UTF-8.  All other bytes, as in a text typed by the player, are of the code
   page that Windows would take the text for. */
int
mswin_text_to_wide(const char *text, int len, WCHAR *wide, int size,
                   UINT codepage)
{
    const char *p, *end = text + len;
    boolean utf8 = *i18n_language() != '\0';
    int n = 0, letter = 0, bytes;

    --size; /* for the terminator */
    while (text < end && n < size) {
        for (bytes = 0, p = text; p < end; ++p)
            if (utf8 && (bytes = utf8_decode(p, &letter)) > 1)
                break;
        if (p > text)
            n += MultiByteToWideChar(codepage, 0, text, (int) (p - text),
                                     wide + n, size - n);
        if (p < end) {
            if (letter > 0xFFFF && n < size) { /* a surrogate pair */
                wide[n++] = (WCHAR) ((letter >> 10) + 0xD7C0);
                letter = (letter & 0x3FF) + 0xDC00;
            }
            if (n < size)
                wide[n++] = (WCHAR) letter;
            p += bytes;
        }
        text = p;
    }
    wide[n] = L'\0';
    return n;
}

/* the code page that Windows takes char text for when drawn in the font of
   this device context */
static UINT
font_codepage(HDC hdc)
{
    CHARSETINFO cis;
    int charset = GetTextCharset(hdc);

    if (charset == OEM_CHARSET)
        return GetOEMCP();
    if (TranslateCharsetInfo((DWORD *) (UINT_PTR) charset, &cis,
                             TCI_SRCCHARSET))
        return cis.ciACP;
    return CP_ACP;
}

/* mswin_text_to_wide() to memory that the caller has to free */
static WCHAR *
wide_text(const char *text, int *len, UINT codepage)
{
    WCHAR *wide = (WCHAR *) alloc((unsigned) ((*len + 1)
                                              * sizeof (WCHAR)));

    *len = mswin_text_to_wide(text, *len, wide, *len + 1, codepage);
    return wide;
}

int
mswin_DrawText(HDC hdc, const char *text, int len, RECT *rt, UINT format)
{
    WCHAR *wide;
    int res;

    if (!*i18n_language())
        return DrawTextA(hdc, text, len, rt, format);
    wide = wide_text(text, &len, font_codepage(hdc));
    res = DrawTextW(hdc, wide, len, rt, format);
    free((genericptr_t) wide);
    return res;
}

BOOL
mswin_GetTextExtentPoint32(HDC hdc, const char *text, int len, SIZE *size)
{
    WCHAR *wide;
    BOOL res;

    if (!*i18n_language())
        return GetTextExtentPoint32A(hdc, text, len, size);
    wide = wide_text(text, &len, font_codepage(hdc));
    res = GetTextExtentPoint32W(hdc, wide, len, size);
    free((genericptr_t) wide);
    return res;
}

/* *fit is a number of bytes; dx is for UTF-16 */
BOOL
mswin_GetTextExtentExPoint(HDC hdc, const char *text, int len, int maxwidth,
                           int *fit, int *dx, SIZE *size)
{
    WCHAR *wide;
    BOOL res;
    int i, units, letter = 0;

    if (!*i18n_language())
        return GetTextExtentExPointA(hdc, text, len, maxwidth, fit, dx, size);
    wide = wide_text(text, &len, font_codepage(hdc));
    res = GetTextExtentExPointW(hdc, wide, len, maxwidth, fit, dx, size);
    free((genericptr_t) wide);
    for (i = 0, units = *fit; units > 0; units -= (letter > 0xFFFF) ? 2 : 1)
        i += utf8_decode(text + i, &letter);
    *fit = i;
    return res;
}

BOOL
mswin_SetWindowText(HWND hWnd, const char *text)
{
    WCHAR *wide;
    BOOL res;
    int len = (int) strlen(text);

    if (!*i18n_language())
        return SetWindowTextA(hWnd, text);
    wide = wide_text(text, &len, CP_ACP);
    res = SetWindowTextW(hWnd, wide);
    free((genericptr_t) wide);
    return res;
}

int
mswin_MessageBox(HWND hWnd, const char *text, const char *title, UINT type)
{
    WCHAR *wide, *widetitle;
    int res, len = (int) strlen(text), titlelen = (int) strlen(title);

    if (!*i18n_language())
        return MessageBoxA(hWnd, text, title, type);
    wide = wide_text(text, &len, CP_ACP);
    widetitle = wide_text(title, &titlelen, CP_ACP);
    res = MessageBoxW(hWnd, wide, widetitle, type);
    free((genericptr_t) wide);
    free((genericptr_t) widetitle);
    return res;
}

void __cdecl font_table_cleanup(void)
{
    int i;
    for (i = 0; i < font_table_size; i++) {
        DeleteObject(font_table[i].hFont);
    }
    font_table_size = 0;
}
