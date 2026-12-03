#ifndef EK_CLIENT_UI_HELP_H
#define EK_CLIENT_UI_HELP_H

typedef enum {
    HELP_TAB_RULES = 0,
    HELP_TAB_CARDS,
    HELP_TAB_LOG,
    HELP_TAB_COUNT
} help_tab_t;

/* Ecranul de Ajutor / Jurnal (taburi: Reguli, Carti, Jurnal). */
void ui_help_run(help_tab_t start_tab);

#endif /* EK_CLIENT_UI_HELP_H */
