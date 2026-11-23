#ifndef BTW_GUI_PREFERENCES175_H
#define BTW_GUI_PREFERENCES175_H

enum { GUI_QUICK_ACCESS, GUI_CHAT_TABS, GUI_EMOJI_PICKER, GUI_PREF_COUNT };
#ifdef __cplusplus
extern "C" {
#endif
int BTWGuiPreference175(int key,int fallback);
void BTWSetGuiPreference175(int key,int visible);
int BTWQuickAccessF1175(int repeat);
int BTWViewDistance212(int direction,int repeat);
#ifdef __cplusplus
}
#endif
#endif
