#ifndef FRAME_BUFFER_H
#define FRAME_BUFFER_H

void fb_clear(void);
void fb_write_char(char character);
void fb_write(const char* text);
void fb_write_int(int number);
void fb_move(unsigned short x, unsigned short y);
void fb_set_colour(unsigned char foreground, unsigned char background);
void fb_backspace(void);
void fb_newline(void);

#endif