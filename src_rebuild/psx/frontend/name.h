/* name.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_NAME_H
#define DR_FRONTEND_NAME_H

extern int name_length;                                                         /* 0x1CEE30 */
extern char name_invalid_chars[3];                                              /* 0x1CEE34 */
extern char name_cursor_blink;                                                  /* 0x1CEE37 */
extern char name_keyboard_layout[31];                                           /* 0x1CEE38 */
extern unsigned char name_navigation_pairs[5][2];                               /* 0x1CEE58 */
extern int name_entry_char;                                                     /* 0x1D30D8 */
extern char name_entry_buffer[8];                                               /* 0x1D30E0 */
extern int name_repeat_timer;                                                   /* 0x1D30E8 */

int SetupEnterPlayerName(char *nameBuffer);                                     /* 0x1C8330 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
