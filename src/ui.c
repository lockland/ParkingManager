#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
// platform-specific for getch / password
#if defined(_WIN32) || defined(_WIN64)
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#include <strings.h>
#endif

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#define STRNCASECMP _strnicmp
#else
#define STRNCASECMP strncasecmp
#endif

static void trim_newline(char* buffer) {
    if (buffer == NULL) {
        return;
    }
    size_t length = strlen(buffer);
    if (length == 0) {
        return;
    }
    if (buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    }
}

void ui_clear(void) {
    printf("\x1b[2J\x1b[H");
}

void ui_pause(void) {
    char buffer[16];
    printf("\nPressione ENTER para continuar...");
    if (fgets(buffer, sizeof buffer, stdin) == NULL) {
        buffer[0] = '\0';
    }
}

void ui_title(const char* title) {
    ui_clear();
    printf("===============================\n");
    printf("%s\n", title);
    printf("===============================\n\n");
}

void ui_message(const char* message) {
    if (message == NULL) {
        return;
    }
    printf("%s\n", message);
}

int ui_read_int(const char* prompt, int min, int max) {
    char buffer[64];
    long value;

    while (true) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof buffer, stdin)) {
            return min;
        }

        if (sscanf(buffer, "%ld", &value) == 1 && value >= min && value <= max) {
            return (int)value;
        }

        printf("Entrada invalida. Por favor, digite um valor entre %d e %d.\n", min, max);
    }
}

float ui_read_float(const char* prompt, float min) {
    char buffer[64];
    float value;

    while (true) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof buffer, stdin)) {
            return min;
        }

        if (sscanf(buffer, "%f", &value) == 1 && value >= min) {
            return value;
        }

        printf("Entrada invalida. Por favor, digite um valor maior ou igual a %.2f.\n", min);
    }
}

void ui_read_string(const char* prompt, char* buffer, size_t size) {
    if (buffer == NULL || size == 0) {
        return;
    }

    while (true) {
        printf("%s", prompt);
        if (!fgets(buffer, size, stdin)) {
            buffer[0] = '\0';
            return;
        }

        trim_newline(buffer);
        if (buffer[0] != '\0') {
            return;
        }

        printf("Entrada obrigatoria. Por favor, tente novamente.\n");
    }
}

int ui_getch(void) {
#if defined(_WIN32) || defined(_WIN64)
    return _getch();
#else
    struct termios oldt, newt;
    int ch;
    if (tcgetattr(STDIN_FILENO, &oldt) != 0) return EOF;
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    if (tcsetattr(STDIN_FILENO, TCSANOW, &newt) != 0) return EOF;
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

void ui_read_password(const char* prompt, char* buffer, size_t size) {
    if (buffer == NULL || size == 0) return;
    printf("%s", prompt);
#if defined(_WIN32) || defined(_WIN64)
    size_t pos = 0;
    int c;
    while ((c = _getch()) != '\r' && c != '\n' && c != EOF && pos < size - 1) {
        if (c == 8 || c == 127) { /* backspace */
            if (pos > 0) { pos--; printf("\b \b"); }
        } else {
            buffer[pos++] = (char)c;
            putchar('*'); fflush(stdout);
        }
    }
    buffer[pos] = '\0';
    putchar('\n');
#else
    struct termios oldt, newt;
    if (tcgetattr(STDIN_FILENO, &oldt) != 0) {
        buffer[0] = '\0';
        return;
    }
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    if (tcsetattr(STDIN_FILENO, TCSANOW, &newt) != 0) {
        buffer[0] = '\0';
        return;
    }

    size_t pos = 0;
    int c;
    while ((c = getchar()) != '\n' && c != '\r' && c != EOF && pos < size - 1) {
        if (c == 8 || c == 127) {
            if (pos > 0) {
                pos--; printf("\b \b"); fflush(stdout);
            }
        } else {
            buffer[pos++] = (char)c;
            putchar('*'); fflush(stdout);
        }
    }
    buffer[pos] = '\0';
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    putchar('\n');
#endif
}

void ui_gotoxy(int x, int y) {
#if defined(_WIN32) || defined(_WIN64)
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD coord;
    coord.X = (SHORT)x;
    coord.Y = (SHORT)y;
    SetConsoleCursorPosition(hOut, coord);
#else
    /* ANSI escape: row;col (1-based) */
    printf("\x1b[%d;%dH", y + 1, x + 1);
#endif
}

void ui_set_color(int fg, int bg) {
#if defined(_WIN32) || defined(_WIN64)
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    WORD attr = 0;
    /* support 0-15 color indexes (Windows attributes) */
    if (fg >= 0 && fg <= 15) attr |= (WORD)(fg & 0xF);
    if (bg >= 0 && bg <= 15) attr |= (WORD)((bg & 0xF) << 4);
    if (attr == 0) { /* default to gray on black */
        attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    }
    SetConsoleTextAttribute(hOut, attr);
#else
    /* ANSI codes: 30-37 fg, 40-47 bg; 90-97 bright fg; 100-107 bright bg */
    if (fg >= 0 && fg <= 7) printf("\x1b[%dm", 30 + fg);
    else if (fg >= 8 && fg <= 15) printf("\x1b[%dm", 90 + (fg - 8));
    if (bg >= 0 && bg <= 7) printf("\x1b[%dm", 40 + bg);
    else if (bg >= 8 && bg <= 15) printf("\x1b[%dm", 100 + (bg - 8));
#endif
}

void ui_reset_color(void) {
#if defined(_WIN32) || defined(_WIN64)
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
    printf("\x1b[0m");
#endif
}

void gotoxy(int x, int y) {
    ui_gotoxy(x, y);
}

static int hexchar_to_int(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    return -1;
}

void setColor(const char* code) {
    if (!code) return;
    /* Accept strings like "COLOR 3F" (Windows: BG FG hex) or numeric codes "3F" */
    const char* p = code;
    while (*p && isspace((unsigned char)*p)) p++;
    if (STRNCASECMP(p, "COLOR", 5) == 0) {
        p += 5;
        while (*p && isspace((unsigned char)*p)) p++;
    }

    if (!*p) return;

    /* Expect two hex digits */
    int bg = -1, fg = -1;
    if (p[0] && p[1]) {
        int a = hexchar_to_int(p[0]);
        int b = hexchar_to_int(p[1]);
        if (a >= 0 && b >= 0) {
            bg = a;
            fg = b;
        }
    }

    if (fg >= 0 || bg >= 0) {
        /* clamp to 0-15 */
        if (fg < 0) fg = -1; else fg = fg & 0xF;
        if (bg < 0) bg = -1; else bg = bg & 0xF;
        ui_set_color(fg, bg);
    }
}
