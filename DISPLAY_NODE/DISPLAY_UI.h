/*
 * ============================================================================
 *  DISPLAY_UI.h  -  Blind-spot status screen for the 3.5" ST7796 SPI TFT
 * ============================================================================
 *  AI NOTICE: This file was generated with the assistance of an AI
 *  (Claude, by Anthropic). Review and test it on your hardware before
 *  relying on it. Your original DISPLAY.c code is unchanged; this file only
 *  adds new functions that call your existing LCD_Command(), LCD_Data(),
 *  LCD_SetWindow() and SSI_Send().
 * ============================================================================
 */
#ifndef DISPLAY_UI_H
#define DISPLAY_UI_H

/* ---------------------------------------------------------------------------
 * Panel geometry (portrait, header pins at the top)
 * ------------------------------------------------------------------------- */
#define LCD_WIDTH        320
#define LCD_HEIGHT       480

/* MADCTL (0x36) value. 0x48 = column-address mirror + BGR order, which gives
 * portrait mode with the header pins at the top on most of these modules.
 * If the picture is mirrored try 0x08; if red and blue are swapped, toggle
 * bit 3 (0x48 <-> 0x40).                                                    */
#define LCD_MADCTL_VALUE 0x48

/* Some ST7796 modules come out with inverted colors (black looks white).
 * If that happens on yours, change this to 1.                              */
#define LCD_INVERT_COLORS 0

/* Text appended after the distance number, e.g. " cm" or " in".           */
#define DISPLAY_DIST_UNITS ""

/* ---------------------------------------------------------------------------
 * 16-bit RGB565 colors
 * ------------------------------------------------------------------------- */
#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x07E0
#define COLOR_BLUE    0x001F
#define COLOR_YELLOW  0xFFE0
#define COLOR_GRAY    0x8410

/* Which side of the vehicle a function call refers to                      */
#define DISPLAY_LEFT   0
#define DISPLAY_RIGHT  1

/* ---------------------------------------------------------------------------
 * Low-level drawing helpers
 * ------------------------------------------------------------------------- */
void LCD_ConfigDisplay(void);   /* 16-bit color + orientation; call once after SSI_Init() */
void LCD_FillRect(unsigned short x, unsigned short y,
                  unsigned short w, unsigned short h, unsigned short color);
void LCD_FillScreen(unsigned short color);
void LCD_DrawChar(unsigned short x, unsigned short y, char c,
                  unsigned short fg, unsigned short bg, unsigned char scale);
unsigned short LCD_DrawString(unsigned short x, unsigned short y, const char *s,
                              unsigned short fg, unsigned short bg, unsigned char scale);

/* ---------------------------------------------------------------------------
 * Screen-layout functions (the ones you call from main)
 * ------------------------------------------------------------------------- */
void Display_Init(void);        /* draws the whole screen: green boxes, labels, "---" values */

/* Box color: pass COLOR_GREEN / COLOR_RED (or any RGB565 color)            */
void Display_SetBox(unsigned char side, unsigned short color);
/* Shortcut: alert = 0 -> green, alert != 0 -> red                          */
void Display_SetBoxAlert(unsigned char side, unsigned char alert);

/* Update all three values for one side at once:
 *   status -> X1 / X2 (text), dist -> Y1 / Y2 (number), moving -> Z1 / Z2 (text) */
void Display_UpdateLeft (const char *status, int dist, const char *moving);
void Display_UpdateRight(const char *status, int dist, const char *moving);

/* Update just one value on one side                                        */
void Display_SetStatus(unsigned char side, const char *status);
void Display_SetDist  (unsigned char side, int dist);
void Display_SetMoving(unsigned char side, const char *moving);

#endif /* DISPLAY_UI_H */