#ifndef INPUT_BUFFER_H
#define INPUT_BUFFER_H

#define INPUT_BUFFER_SIZE 256

void input_buffer_add(char character);

int getc(void);

void readline(char* buffer, unsigned int size);

#endif