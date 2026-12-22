/* fw_dialog_internal.h - Lo que comparten fw_dialog.c (logica) y fw_dialog_ui.c (caja). */
#ifndef FW_DIALOG_INTERNAL_H
#define FW_DIALOG_INTERNAL_H
#include "fw/fw.h"
#include <stdbool.h>

#define DIALOG_ID_LEN      64
#define DIALOG_MAX_CHOICES 9      /* las que se ven a la vez (teclas 1..9) */
#define DIALOG_MAX_EVENTS  16
#define DIALOG_EVENT_LEN   64

typedef struct { char *text, *to, *condition, *actions; } Choice;
typedef struct { char *to, *condition; } Jump;

typedef struct {
    char    id[DIALOG_ID_LEN];
    char   *speaker, *text, *actions;
    Choice *choices;
    int32_t nchoices, capchoices;
    Jump   *next;
    int32_t nnext, capnext;
} Node;

typedef struct {
    Node   *nodes;
    int32_t nnodes, capnodes;
    FwData  vars;
    bool    own_vars;
    int32_t current;                       /* -1: no hay conversacion */
    int32_t visible[DIALOG_MAX_CHOICES];   /* opciones que se cumplen */
    int32_t nvisible, selected;
    char   *full;                          /* texto con {x} reemplazadas */
    float   shown, speed;                  /* letras escritas y por segundo */
    char    events[DIALOG_MAX_EVENTS][DIALOG_EVENT_LEN];
    int32_t first_event, nevents;
    char    event_out[DIALOG_EVENT_LEN];
    char    choice_text[512];
    char    visible_text[2048];
    float   choice_y[DIALOG_MAX_CHOICES], choice_h[DIALOG_MAX_CHOICES];   /* donde se dibujo cada una */
    float   box_x, box_w;
    bool    drawn;                         /* choice_y/h valen para este nodo */
    int64_t started_frame;                 /* la tecla que abrio la charla no la avanza */
} Dialog;

Dialog     *fw__dialog_get(FwDialog h, const char *fn);
const char *fw__dialog_next_of(Dialog *d, const Node *n);
void        fw__dialog_ui_reset(void);

#endif
