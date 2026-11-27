
#ifndef KEYBOARD_H
#define KEYBOARD_H

/* Initialize the keyboard driver */
void keyboard_initialize(void);

/* Retrieve a character from the keyboard buffer.
   Returns -1 if the buffer is empty. */
int keyboard_getchar(void);

#endif
