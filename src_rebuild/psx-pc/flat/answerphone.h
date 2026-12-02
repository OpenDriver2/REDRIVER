/* answerphone.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FLAT_ANSWERPHONE_H
#define DR_FLAT_ANSWERPHONE_H

extern int answerphone_initialized;                                             /* 0x1CF098 */
extern int answerphone_highlighted_icon;                                        /* 0x1CF09C */
extern int answerphone_current_message;                                         /* 0x1CF0A0 */
extern int answerphone_unplayed_messages;                                       /* 0x1CF0A4 */
extern int answerphone_flash_value;                                             /* 0x1CF0A8 */
extern int answerphone_flash_direction;                                         /* 0x1CF0AC */
extern FE_TEXT answerphone_textitems[2];                                        /* 0x1CF0B8 */
extern int answerphone_fade_music;                                              /* 0x1CF0D8 */
extern int answerphone_wait_frames;                                             /* 0x1CF0DC */
extern int answerphone_rew_x;                                                   /* 0x1CF0E0 */
extern int answerphone_play_x;                                                  /* 0x1CF0E4 */
extern int answerphone_ffwd_x;                                                  /* 0x1CF0E8 */
extern int answerphone_accept_x;                                                /* 0x1CF0EC */
extern int answerphone_xa[8];                                                   /* 0x1CF0F0 */
extern int answerphone_message_count;                                           /* 0x1CF288 */

int DoMotelAnswerphone(void);                                                   /* 0x1CA600 */
void SetupMotelAnswerphone(void);                                               /* 0x1CA7EC */
int CheckMotelAnswerphoneKeys(void);                                            /* 0x1CA834 */
void DrawMotelAnswerphone(void);                                                /* 0x1CAA0C */
void SetOptionsMotelAnswerphone(void);                                          /* 0x1CAC70 */
void PlayCurrentMessage(int type);                                              /* 0x1CACE0 */
void InitAnswerphoneMessages(void);                                             /* 0x1CAE64 */
void LoadMotelAnswerphoneIcons(void);                                           /* 0x1CBA18 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
