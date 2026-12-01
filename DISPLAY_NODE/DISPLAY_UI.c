/*
 * ============================================================================
 *  DISPLAY_UI.c  -  Blind-spot status screen for the 3.5" ST7796 SPI TFT
 *                   (320 x 480, TM4C123, SSI0 on Port A)
 * ============================================================================
 *  AI NOTICE: This file was generated with the assistance of an AI
 *  (Claude, by Anthropic). Review and test it on your hardware before
 *  relying on it.
 *
 *  This file does NOT replace any of your original code. It only adds new
 *  functions that are built on top of your existing:
 *      SSI_Send(), LCD_Command(), LCD_Data(), LCD_SetWindow()
 *  and your existing pin macros (GPIODATA, PA6 = D/C).
 *
 *  Screen layout (matches the sketch, header pins at the top):
 *
 *      +---------------------------------+
 *      | [ L ]    Blind     [ R ]        |   <- L / R boxes turn green / red
 *      |          Spot                   |
 *      |                                 |
 *      | Left                            |
 *      | Status: X1                      |
 *      | DIST:   Y1                      |
 *      | Moving: Z1                      |
 *      |                Right            |
 *      |    Status: X2                   |
 *      |    DIST:   Y2                   |
 *      |    Moving: Z2                   |
 *      +---------------------------------+
 *
 *  Typical use in main():
 *
 *      SSI_Init();                 // your code: SSI0 + LCD reset/sleep-out/display-on
 *      Display_Init();             // new: draws the whole screen
 *
 *      while (1) {
 *          Display_UpdateLeft ("CLEAR", 120, "NO");
 *          Display_UpdateRight("ALERT",  35, "YES");
 *          Display_SetBoxAlert(DISPLAY_LEFT,  0);   // left box green
 *          Display_SetBoxAlert(DISPLAY_RIGHT, 1);   // right box red
 *      }
 * ============================================================================
 */
#include <TM4C123.h>
#include "DISPLAY.h"
#include "DISPLAY_UI.h"

/* ===========================================================================
 *  Layout constants - change these to move things around on the screen
 * ========================================================================= */

/* Corner boxes ("L" and "R") */
#define BOX_SIZE        110
#define BOX_Y           10
#define BOX_L_X         10
#define BOX_R_X         (LCD_WIDTH - 10 - BOX_SIZE)   /* = 200 */
#define BOX_LETTER_SCALE 6                            /* letter = 30 x 42 px */

/* "Blind Spot" text between the boxes */
#define BLIND_SCALE     2
#define BLIND_Y         40

/* Text sizes */
#define HEAD_SCALE      4      /* "Left" / "Right" headings: 24 x 32 px cells */
#define TEXT_SCALE      3      /* labels and values:          18 x 24 px cells */

/* A font cell is 6 x 8 pixels (5 x 7 glyph + 1 px spacing) before scaling */
#define FONT_CELL_W     6
#define FONT_CELL_H     8
#define TEXT_CHAR_W     (FONT_CELL_W * TEXT_SCALE)    /* 18 px */

/* Values start this many characters after the label's x position
 * ("Moving: " is 8 characters, so all values line up in one column)      */
#define VALUE_COL_CHARS 8

/* Per-side positions, index 0 = DISPLAY_LEFT, 1 = DISPLAY_RIGHT          */
static const unsigned short headX[2]  = { 10, 170 };   /* "Left" / "Right"     */
static const unsigned short headY[2]  = { 140, 300 };
static const unsigned short labelX[2] = { 10,  60 };   /* right block indented */

/* Row offsets below each heading: Status, DIST, Moving                   */
#define ROW_STATUS_DY   45
#define ROW_DIST_DY     80
#define ROW_MOVING_DY   115

/* Colors used for the text */
#define BIG_COLOR        COLOR_BLACK
#define HEAD_COLOR      COLOR_YELLOW
#define LABEL_COLOR     COLOR_WHITE
#define VALUE_COLOR     COLOR_WHITE

/* ===========================================================================
 *  5 x 7 ASCII font, characters 0x20 (space) to 0x7E (~)
 *  Each character is 5 columns; bit 0 of each byte is the TOP pixel.
 * ========================================================================= */
static const unsigned char Font5x7[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /* ' ' */  {0x00,0x00,0x5F,0x00,0x00}, /* ! */
    {0x00,0x07,0x00,0x07,0x00}, /* "   */  {0x14,0x7F,0x14,0x7F,0x14}, /* # */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* $   */  {0x23,0x13,0x08,0x64,0x62}, /* % */
    {0x36,0x49,0x55,0x22,0x50}, /* &   */  {0x00,0x05,0x03,0x00,0x00}, /* ' */
    {0x00,0x1C,0x22,0x41,0x00}, /* (   */  {0x00,0x41,0x22,0x1C,0x00}, /* ) */
    {0x08,0x2A,0x1C,0x2A,0x08}, /* *   */  {0x08,0x08,0x3E,0x08,0x08}, /* + */
    {0x00,0x50,0x30,0x00,0x00}, /* ,   */  {0x08,0x08,0x08,0x08,0x08}, /* - */
    {0x00,0x60,0x60,0x00,0x00}, /* .   */  {0x20,0x10,0x08,0x04,0x02}, /* / */
    {0x3E,0x51,0x49,0x45,0x3E}, /* 0   */  {0x00,0x42,0x7F,0x40,0x00}, /* 1 */
    {0x42,0x61,0x51,0x49,0x46}, /* 2   */  {0x21,0x41,0x45,0x4B,0x31}, /* 3 */
    {0x18,0x14,0x12,0x7F,0x10}, /* 4   */  {0x27,0x45,0x45,0x45,0x39}, /* 5 */
    {0x3C,0x4A,0x49,0x49,0x30}, /* 6   */  {0x01,0x71,0x09,0x05,0x03}, /* 7 */
    {0x36,0x49,0x49,0x49,0x36}, /* 8   */  {0x06,0x49,0x49,0x29,0x1E}, /* 9 */
    {0x00,0x36,0x36,0x00,0x00}, /* :   */  {0x00,0x56,0x36,0x00,0x00}, /* ; */
    {0x08,0x14,0x22,0x41,0x00}, /* <   */  {0x14,0x14,0x14,0x14,0x14}, /* = */
    {0x00,0x41,0x22,0x14,0x08}, /* >   */  {0x02,0x01,0x51,0x09,0x06}, /* ? */
    {0x32,0x49,0x79,0x41,0x3E}, /* @   */  {0x7E,0x11,0x11,0x11,0x7E}, /* A */
    {0x7F,0x49,0x49,0x49,0x36}, /* B   */  {0x3E,0x41,0x41,0x41,0x22}, /* C */
    {0x7F,0x41,0x41,0x22,0x1C}, /* D   */  {0x7F,0x49,0x49,0x49,0x41}, /* E */
    {0x7F,0x09,0x09,0x09,0x01}, /* F   */  {0x3E,0x41,0x49,0x49,0x7A}, /* G */
    {0x7F,0x08,0x08,0x08,0x7F}, /* H   */  {0x00,0x41,0x7F,0x41,0x00}, /* I */
    {0x20,0x40,0x41,0x3F,0x01}, /* J   */  {0x7F,0x08,0x14,0x22,0x41}, /* K */
    {0x7F,0x40,0x40,0x40,0x40}, /* L   */  {0x7F,0x02,0x0C,0x02,0x7F}, /* M */
    {0x7F,0x04,0x08,0x10,0x7F}, /* N   */  {0x3E,0x41,0x41,0x41,0x3E}, /* O */
    {0x7F,0x09,0x09,0x09,0x06}, /* P   */  {0x3E,0x41,0x51,0x21,0x5E}, /* Q */
    {0x7F,0x09,0x19,0x29,0x46}, /* R   */  {0x46,0x49,0x49,0x49,0x31}, /* S */
    {0x01,0x01,0x7F,0x01,0x01}, /* T   */  {0x3F,0x40,0x40,0x40,0x3F}, /* U */
    {0x1F,0x20,0x40,0x20,0x1F}, /* V   */  {0x3F,0x40,0x38,0x40,0x3F}, /* W */
    {0x63,0x14,0x08,0x14,0x63}, /* X   */  {0x07,0x08,0x70,0x08,0x07}, /* Y */
    {0x61,0x51,0x49,0x45,0x43}, /* Z   */  {0x00,0x7F,0x41,0x41,0x00}, /* [ */
    {0x02,0x04,0x08,0x10,0x20}, /* \   */  {0x00,0x41,0x41,0x7F,0x00}, /* ] */
    {0x04,0x02,0x01,0x02,0x04}, /* ^   */  {0x40,0x40,0x40,0x40,0x40}, /* _ */
    {0x00,0x01,0x02,0x04,0x00}, /* `   */  {0x20,0x54,0x54,0x54,0x78}, /* a */
    {0x7F,0x48,0x44,0x44,0x38}, /* b   */  {0x38,0x44,0x44,0x44,0x20}, /* c */
    {0x38,0x44,0x44,0x48,0x7F}, /* d   */  {0x38,0x54,0x54,0x54,0x18}, /* e */
    {0x08,0x7E,0x09,0x01,0x02}, /* f   */  {0x0C,0x52,0x52,0x52,0x3E}, /* g */
    {0x7F,0x08,0x04,0x04,0x78}, /* h   */  {0x00,0x44,0x7D,0x40,0x00}, /* i */
    {0x20,0x40,0x44,0x3D,0x00}, /* j   */  {0x7F,0x10,0x28,0x44,0x00}, /* k */
    {0x00,0x41,0x7F,0x40,0x00}, /* l   */  {0x7C,0x04,0x18,0x04,0x78}, /* m */
    {0x7C,0x08,0x04,0x04,0x78}, /* n   */  {0x38,0x44,0x44,0x44,0x38}, /* o */
    {0x7C,0x14,0x14,0x14,0x08}, /* p   */  {0x08,0x14,0x14,0x18,0x7C}, /* q */
    {0x7C,0x08,0x04,0x04,0x08}, /* r   */  {0x48,0x54,0x54,0x54,0x20}, /* s */
    {0x04,0x3F,0x44,0x40,0x20}, /* t   */  {0x3C,0x40,0x40,0x20,0x7C}, /* u */
    {0x1C,0x20,0x40,0x20,0x1C}, /* v   */  {0x3C,0x40,0x30,0x40,0x3C}, /* w */
    {0x44,0x28,0x10,0x28,0x44}, /* x   */  {0x0C,0x50,0x50,0x50,0x3C}, /* y */
    {0x44,0x64,0x54,0x4C,0x44}, /* z   */  {0x00,0x08,0x36,0x41,0x00}, /* { */
    {0x00,0x00,0x7F,0x00,0x00}, /* |   */  {0x00,0x41,0x36,0x08,0x00}, /* } */
    {0x08,0x04,0x08,0x10,0x08}  /* ~   */
};

/* ===========================================================================
 *  Low-level helpers
 * ========================================================================= */

/* ---------------------------------------------------------------------------
 * LCD_ConfigDisplay
 *   Sets the pixel format to 16 bits/pixel (RGB565) and the orientation.
 *   Your LCD_Reset() leaves the ST7796 in its default 18-bit mode, which
 *   would garble the 2-byte colors used below, so call this once right
 *   after SSI_Init(). Display_Init() already calls it for you.
 * ------------------------------------------------------------------------- */
void LCD_ConfigDisplay(void)
{
    LCD_Command(0x3A);              /* COLMOD: interface pixel format      */
    LCD_Data(0x55);                 /* 16 bits per pixel (RGB565)          */

    LCD_Command(0x36);              /* MADCTL: memory access control       */
    LCD_Data(LCD_MADCTL_VALUE);     /* portrait, pins at top, BGR order    */

#if LCD_INVERT_COLORS
    LCD_Command(0x21);              /* INVON: display inversion on         */
#else
    LCD_Command(0x20);              /* INVOFF: display inversion off       */
#endif

    LCD_Command(0x13);              /* NORON: normal display mode on       */
    delayMs(10);
}

/* ---------------------------------------------------------------------------
 * LCD_PushColor (internal)
 *   Sends the same 16-bit color 'count' times. D/C is set high once and
 *   SSI_Send() is called directly, which is much faster than calling
 *   LCD_Data() for every byte.
 *   Must be called right after LCD_SetWindow() (which ends with RAMWR).
 * ------------------------------------------------------------------------- */
static void LCD_PushColor(unsigned short color, unsigned long count)
{
    unsigned char hi = (unsigned char)(color >> 8);
    unsigned char lo = (unsigned char)(color & 0xFF);

    GPIODATA |= PA6;                /* D/C = 1 -> data                     */
    while (count--) {
        SSI_Send(hi);               /* high byte first (RRRRRGGG)          */
        SSI_Send(lo);               /* then low byte   (GGGBBBBB)          */
    }
}

/* ---------------------------------------------------------------------------
 * LCD_FillRect
 *   Fills a w x h rectangle at (x, y) with one color. Anything that runs
 *   past the edge of the screen is clipped.
 * ------------------------------------------------------------------------- */
void LCD_FillRect(unsigned short x, unsigned short y,
                  unsigned short w, unsigned short h, unsigned short color)
{
    if (w == 0 || h == 0 || x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    if (x + w > LCD_WIDTH)  w = LCD_WIDTH  - x;     /* clip right edge     */
    if (y + h > LCD_HEIGHT) h = LCD_HEIGHT - y;     /* clip bottom edge    */

    LCD_SetWindow(x, y, x + w - 1, y + h - 1);      /* your function       */
    LCD_PushColor(color, (unsigned long)w * h);
}

/* ---------------------------------------------------------------------------
 * LCD_FillScreen
 *   Paints the whole 320 x 480 screen one color.
 * ------------------------------------------------------------------------- */
void LCD_FillScreen(unsigned short color)
{
    LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

/* ---------------------------------------------------------------------------
 * LCD_DrawChar
 *   Draws one character with its top-left corner at (x, y).
 *   fg = text color, bg = background color, scale = 1, 2, 3 ... (each font
 *   pixel becomes a scale x scale block). The character cell, including
 *   background, is (6*scale) x (8*scale) pixels, so drawing a new character
 *   over an old one fully erases the old one.
 *   The whole cell is sent as one window, so it is fast.
 * ------------------------------------------------------------------------- */
void LCD_DrawChar(unsigned short x, unsigned short y, char c,
                  unsigned short fg, unsigned short bg, unsigned char scale)
{
    const unsigned char *glyph;
    unsigned short w, h, color;
    unsigned char row, col, sx, sy;

    if (scale == 0) scale = 1;
    if (c < 0x20 || c > 0x7E) c = '?';      /* unknown char -> '?'          */

    w = FONT_CELL_W * scale;
    h = FONT_CELL_H * scale;
    if (x + w > LCD_WIDTH || y + h > LCD_HEIGHT) return;   /* off screen    */

    glyph = Font5x7[c - 0x20];

    LCD_SetWindow(x, y, x + w - 1, y + h - 1);
    GPIODATA |= PA6;                         /* D/C = 1 -> data              */

    /* Walk the cell top-to-bottom, left-to-right (the order the ST7796
     * fills the window in), repeating each font pixel 'scale' times.      */
    for (row = 0; row < FONT_CELL_H; row++) {
        for (sy = 0; sy < scale; sy++) {
            for (col = 0; col < FONT_CELL_W; col++) {
                /* columns 0-4 / rows 0-6 are the glyph; the rest is spacing */
                if (col < 5 && row < 7 && ((glyph[col] >> row) & 0x01))
                    color = fg;
                else
                    color = bg;
                for (sx = 0; sx < scale; sx++) {
                    SSI_Send((unsigned char)(color >> 8));
                    SSI_Send((unsigned char)(color & 0xFF));
                }
            }
        }
    }
}

/* ---------------------------------------------------------------------------
 * LCD_DrawString
 *   Draws a null-terminated string starting at (x, y). Stops at the right
 *   edge of the screen. Returns the x position just after the last char.
 * ------------------------------------------------------------------------- */
unsigned short LCD_DrawString(unsigned short x, unsigned short y, const char *s,
                              unsigned short fg, unsigned short bg, unsigned char scale)
{
    unsigned short step = FONT_CELL_W * (scale ? scale : 1);

    while (*s && (x + step) <= LCD_WIDTH) {
        LCD_DrawChar(x, y, *s++, fg, bg, scale);
        x += step;
    }
    return x;
}

/* ===========================================================================
 *  Internal helpers for the status screen
 * ========================================================================= */

/* Converts a signed int to a decimal string. 'buf' must hold >= 12 chars. */
static void IntToStr(int value, char *buf)
{
    char tmp[11];
    unsigned int  u;
    unsigned char n = 0;

    if (value < 0) { *buf++ = '-'; u = (unsigned int)(-(value + 1)) + 1; }
    else           { u = (unsigned int)value; }

    do { tmp[n++] = (char)('0' + (u % 10)); u /= 10; } while (u);  /* reversed */
    while (n) *buf++ = tmp[--n];                                    /* un-reverse */
    *buf = '\0';
}

/* x position where the values (X, Y, Z) start for a side                  */
static unsigned short ValueX(unsigned char side)
{
    return labelX[side] + VALUE_COL_CHARS * TEXT_CHAR_W;
}

/* Number of characters that fit in a value field before the right edge    */
static unsigned char ValueMaxChars(unsigned char side)
{
    return (unsigned char)((LCD_WIDTH - 4 - ValueX(side)) / TEXT_CHAR_W);
}

/* ---------------------------------------------------------------------------
 * DrawValueField (internal)
 *   Writes 'text' into a value field and pads the rest of the field with
 *   spaces, so a shorter new value fully erases a longer old one
 *   (e.g. "ALERT" -> "OK" leaves no leftover "ERT").
 *   Text longer than the field is cut off.
 * ------------------------------------------------------------------------- */
static void DrawValueField(unsigned char side, unsigned short rowDy, const char *text)
{
    unsigned short x   = ValueX(side);
    unsigned short y   = headY[side] + rowDy;
    unsigned char  max = ValueMaxChars(side);
    unsigned char  i   = 0;

    if (text == 0) text = "";
    for (; i < max && text[i]; i++) {                    /* the text        */
        LCD_DrawChar(x, y, text[i], VALUE_COLOR, BIG_COLOR, TEXT_SCALE);
        x += TEXT_CHAR_W;
    }
    for (; i < max; i++) {                               /* blank padding   */
        LCD_DrawChar(x, y, ' ', VALUE_COLOR, BIG_COLOR, TEXT_SCALE);
        x += TEXT_CHAR_W;
    }
}

/* Draws the heading and the three labels for one side                     */
static void DrawSideLabels(unsigned char side)
{
    LCD_DrawString(headX[side], headY[side], (side == DISPLAY_LEFT) ? "Left" : "Right",
                   HEAD_COLOR, BIG_COLOR, HEAD_SCALE);
    LCD_DrawString(labelX[side], headY[side] + ROW_STATUS_DY, "Status:",
                   LABEL_COLOR, BIG_COLOR, TEXT_SCALE);
    LCD_DrawString(labelX[side], headY[side] + ROW_DIST_DY,   "DIST:",
                   LABEL_COLOR, BIG_COLOR, TEXT_SCALE);
    LCD_DrawString(labelX[side], headY[side] + ROW_MOVING_DY, "Moving:",
                   LABEL_COLOR, BIG_COLOR, TEXT_SCALE);
}

/* ===========================================================================
 *  Public status-screen functions
 * ========================================================================= */

/* ---------------------------------------------------------------------------
 * Display_SetBox
 *   Repaints the "L" (DISPLAY_LEFT) or "R" (DISPLAY_RIGHT) corner box in
 *   the given color and redraws the letter in black on top of it.
 *   Example: Display_SetBox(DISPLAY_RIGHT, COLOR_RED);
 * ------------------------------------------------------------------------- */
void Display_SetBox(unsigned char side, unsigned short color)
{
    unsigned short bx = (side == DISPLAY_LEFT) ? BOX_L_X : BOX_R_X;
    char letter       = (side == DISPLAY_LEFT) ? 'L' : 'R';

    /* the visible glyph is 5 x 7 font pixels; center it in the box        */
    unsigned short lx = bx    + (BOX_SIZE - 5 * BOX_LETTER_SCALE) / 2;
    unsigned short ly = BOX_Y + (BOX_SIZE - 7 * BOX_LETTER_SCALE) / 2;

    LCD_FillRect(bx, BOX_Y, BOX_SIZE, BOX_SIZE, color);          /* the box   */
    LCD_DrawChar(lx, ly, letter, COLOR_BLACK, color, BOX_LETTER_SCALE); /* letter */
}

/* ---------------------------------------------------------------------------
 * Display_SetBoxAlert
 *   alert = 0 -> box green (clear), alert != 0 -> box red (car detected).
 * ------------------------------------------------------------------------- */
void Display_SetBoxAlert(unsigned char side, unsigned char alert)
{
    Display_SetBox(side, alert ? COLOR_RED : COLOR_GREEN);
}

/* ---------------------------------------------------------------------------
 * Display_SetStatus / Display_SetDist / Display_SetMoving
 *   Update one value on one side. Only that field is redrawn, so these are
 *   quick enough to call every loop.
 * ------------------------------------------------------------------------- */
void Display_SetStatus(unsigned char side, const char *status)   /* X1 / X2 */
{
    DrawValueField(side, ROW_STATUS_DY, status);
}

void Display_SetDist(unsigned char side, int dist)               /* Y1 / Y2 */
{
    char buf[24];
    const char *units = DISPLAY_DIST_UNITS;
    unsigned char n;

    IntToStr(dist, buf);                                 /* number -> text  */
    for (n = 0; buf[n]; n++) { }                         /* find the end    */
    while (*units && n < sizeof(buf) - 1) buf[n++] = *units++;  /* add units */
    buf[n] = '\0';

    DrawValueField(side, ROW_DIST_DY, buf);
}

void Display_SetMoving(unsigned char side, const char *moving)   /* Z1 / Z2 */
{
    DrawValueField(side, ROW_MOVING_DY, moving);
}

/* ---------------------------------------------------------------------------
 * Display_UpdateLeft / Display_UpdateRight
 *   Update all three values on one side in a single call.
 *   Example: Display_UpdateLeft("ALERT", 42, "YES");
 *            -> Status: ALERT   DIST: 42   Moving: YES
 * ------------------------------------------------------------------------- */
void Display_UpdateLeft(const char *status, int dist, const char *moving)
{
    Display_SetStatus(DISPLAY_LEFT, status);
    Display_SetDist  (DISPLAY_LEFT, dist);
    Display_SetMoving(DISPLAY_LEFT, moving);
}

void Display_UpdateRight(const char *status, int dist, const char *moving)
{
    Display_SetStatus(DISPLAY_RIGHT, status);
    Display_SetDist  (DISPLAY_RIGHT, dist);
    Display_SetMoving(DISPLAY_RIGHT, moving);
}

/* ---------------------------------------------------------------------------
 * Display_Init
 *   Draws the whole screen from the sketch:
 *     - black background
 *     - green "L" and "R" boxes in the top corners
 *     - "Blind Spot" between the boxes
 *     - "Left" and "Right" blocks with Status / DIST / Moving labels
 *     - every value shown as "---" until you send real data
 *   Call once, after your SSI_Init().
 * ------------------------------------------------------------------------- */
void Display_Init(void)
{
    unsigned short gapCenter = (BOX_L_X + BOX_SIZE + BOX_R_X) / 2;  /* = 160 */
    unsigned short charW     = FONT_CELL_W * BLIND_SCALE;

    LCD_ConfigDisplay();                 /* 16-bit color + orientation       */
    LCD_FillScreen(BIG_COLOR);            /* clear the screen                 */

    /* Corner boxes start green */
    Display_SetBox(DISPLAY_LEFT,  COLOR_GREEN);
    Display_SetBox(DISPLAY_RIGHT, COLOR_GREEN);

    /* "Blind" / "Spot" centered in the gap between the boxes */
    LCD_DrawString(gapCenter - (5 * charW) / 2, BLIND_Y, "Blind",
                   COLOR_WHITE, BIG_COLOR, BLIND_SCALE);
    LCD_DrawString(gapCenter - (4 * charW) / 2, BLIND_Y + 10 * BLIND_SCALE + 4, "Spot",
                   COLOR_WHITE, BIG_COLOR, BLIND_SCALE);

    /* Labels for both sides */
    DrawSideLabels(DISPLAY_LEFT);
    DrawSideLabels(DISPLAY_RIGHT);

    /* Placeholder values until real data arrives */
    DrawValueField(DISPLAY_LEFT,  ROW_STATUS_DY, "---");
    DrawValueField(DISPLAY_LEFT,  ROW_DIST_DY,   "---");
    DrawValueField(DISPLAY_LEFT,  ROW_MOVING_DY, "---");
    DrawValueField(DISPLAY_RIGHT, ROW_STATUS_DY, "---");
    DrawValueField(DISPLAY_RIGHT, ROW_DIST_DY,   "---");
    DrawValueField(DISPLAY_RIGHT, ROW_MOVING_DY, "---");
}