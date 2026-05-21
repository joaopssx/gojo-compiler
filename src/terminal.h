#ifndef TERMINAL_H
#define TERMINAL_H

#include <windows.h>
#include <stdio.h>

static int g_color_supported = -1;

static inline int terminal_supports_color() {
    if (g_color_supported != -1) return g_color_supported;
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) {
        g_color_supported = 0;
        return 0;
    }
    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode)) {
        g_color_supported = 0;
        return 0;
    }
    
    dwMode |= 0x0004; // ENABLE_VIRTUAL_TERMINAL_PROCESSING
    SetConsoleMode(hOut, dwMode);
    
    SetConsoleOutputCP(CP_UTF8);
    
    g_color_supported = 1;
    return 1;
}

static inline const char* c_reset()  { return terminal_supports_color() ? "\033[0m" : ""; }
static inline const char* c_red()    { return terminal_supports_color() ? "\033[31m" : ""; }
static inline const char* c_green()  { return terminal_supports_color() ? "\033[32m" : ""; }
static inline const char* c_yellow() { return terminal_supports_color() ? "\033[33m" : ""; }
static inline const char* c_blue()   { return terminal_supports_color() ? "\033[34m" : ""; }
static inline const char* c_purple() { return terminal_supports_color() ? "\033[35m" : ""; }
static inline const char* c_cyan()   { return terminal_supports_color() ? "\033[36m" : ""; }
static inline const char* c_gray()   { return terminal_supports_color() ? "\033[90m" : ""; }

#endif // TERMINAL_H
