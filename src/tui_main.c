#ifdef TUI
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#else
#define _DEFAULT_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <signal.h>
#include <inttypes.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <locale.h>
#include <unistd.h>
#include <assert.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <time.h>

#include <palerain.h>
#include <tui.h>

#ifdef __APPLE__
int proc_pidpath(int pid, void * buffer, uint32_t buffersize);
#endif

static int tui_state = 0;

int tui_x_offset = 0;
int tui_y_offset = 0;

bool supports_bright_colors = true;

static struct termios saved_termios;

int redraw_screen(void) {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) < 0) return -1;

    SETCOLOR(FG_BRIGHT_WHITE, BG_BLACK);
    CLEAR_SCREEN;
    MOVETO(0, 0);
    if (w.ws_col < 80 || w.ws_row < 24) {
        LOG(LOG_FATAL, "Terminal size must be at least 80x24");
        printf("\033[37;41mERROR: Terminal size must be at least 80x24!");
        fflush(stdout);
        return -1;
    }
    tui_y_offset = (w.ws_row - 24) / 2;
    for (int i = 0; i < tui_y_offset; i++) {
        printf("\n");
    }
    tui_x_offset = (w.ws_col - 80) / 2;
    
    const char* tui_version = TUI_VERSION;
    if (tui_version[0] == 'v') tui_version++;

    tui_draw_rectangle(0, 0, 79, 23);
    MOVETOT((int)(80 - (strlen("[palera1n - Version ]") + strlen(tui_version) ) - 1), 1);
    printf("[palera1n - Version %s]", tui_version);
    SETCOLOR(FG_WHITE, BG_BLACK);
    switch(tui_state) {
    case MAIN_SCREEN:
        tui_screen_main_redraw();
        break;
    case OPTIONS_SCREEN:
        tui_screen_options_redraw();
        break;
    case ENTER_RECOVERY_SCREEN:
        tui_screen_enter_recovery_redraw();
        break;
    case ENTER_DFU_SCREEN:
        tui_screen_enter_dfu_redraw();
        break;
    case JAILBREAK_SCREEN:
        tui_screen_jailbreak_redraw();
        break;
    }
    fflush(stdout);
    return 0;
}

static int destroy_window(void) {
    if (!tui_started) return 0;
    tui_started = false;
    tcsetattr(STDIN_FILENO, TCSANOW, &saved_termios);
    MOUSEOFF;
    CLEAR_SCREEN;

    MOVETO(0, 0);
    RMCUP;
    CNORM;
    fflush(stdout);

    return 0;
}

static int init_window(void) {
    setlocale(LC_ALL, NULL);

    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) < 0) {
        LOG(LOG_FATAL, "Failed to read terminal size: %s", strerror(errno));
        return -1;
    }
    if (w.ws_col < 80 || w.ws_row < 24) {
        LOG(LOG_FATAL, "Terminal size must be at least 80x24");
        return -1;
    }
    if (tcgetattr(STDIN_FILENO, &saved_termios) < 0) {
        LOG(LOG_FATAL, "Failed to read terminal settings: %s", strerror(errno));
        return -1;
    }
    struct termios term = saved_termios;
    cfmakeraw(&term);
    term.c_lflag |= ISIG;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &term) < 0) {
        LOG(LOG_FATAL, "Failed to set terminal mode: %s", strerror(errno));
        return -1;
    }

    tui_started = true;
    SMCUP;
    CIVIS;
    MOUSEON;
    fflush(stdout);

    return 0;
}

bool tui_is_restarting = false;

extern int saved_argc;
extern char** saved_argv;
extern char** saved_envp;

void tui_terminate(int sig) {
    destroy_window();
    if (sig == SIGHUP) exit(1);
    if (tui_is_restarting) {
#ifdef __APPLE__
        sem_close(tui_event_semaphore);
        char pathbuf[4096];
        if (proc_pidpath(getpid(), pathbuf, sizeof(pathbuf)) <= 0) {
            LOG(LOG_FATAL, "Failed to get path of running executable");
            exit(1);
        }

        execve(pathbuf, saved_argv, saved_envp);
#elif defined(__linux__)
        execve("/proc/self/exe", saved_argv, saved_envp);
#endif
        LOG(LOG_FATAL, "Failed to restart: %s", strerror(errno));
        exit(1);
    }
    exit(0);
}

static void resize_handler(int sig) {
    redraw_screen();
}

static int init_event_semaphore(void) {
#ifdef __APPLE__
    char name[sizeof("/0000000000000000")];
    snprintf(name, sizeof(name), "/%08x%08x", arc4random(), arc4random());
    tui_event_semaphore = sem_open(name, O_CREAT | O_EXCL, 0600, 0);
    if (tui_event_semaphore == SEM_FAILED) return -1;

    // keep the semaphore open without leaving a name behind
    if (sem_unlink(name) < 0) {
        int err = errno;
        sem_close(tui_event_semaphore);
        errno = err;
        return -1;
    }
    return 0;
#else
    static sem_t event_semaphore;
    tui_event_semaphore = &event_semaphore;
    return sem_init(tui_event_semaphore, 0, 0);
#endif
}

int tui(void) {
    const char *term = getenv("TERM");
    supports_bright_colors = term && strncmp(term, "xterm", 5) == 0;
    srand(time(NULL));
    int ret = 0;
    if ((ret = init_window())) return ret;
    signal(SIGINT, tui_terminate);
    signal(SIGTERM, tui_terminate);
    signal(SIGQUIT, tui_terminate);
    signal(SIGWINCH, resize_handler);

    if (init_event_semaphore() < 0) {
        int err = errno;
        destroy_window();
        LOG(LOG_FATAL, "Failed to create event semaphore: %s", strerror(err));
        return -1;
    }

    pthread_t input_thread;
    ret = pthread_create(&input_thread, NULL, tui_input_thread, NULL);
    if (ret != 0) {
#ifdef __APPLE__
        sem_close(tui_event_semaphore);
#else
        sem_destroy(tui_event_semaphore);
#endif
        destroy_window();
        LOG(LOG_FATAL, "Failed to start input thread: %s", strerror(ret));
        return -1;
    }

    tui_devhelper();

    tui_state = MAIN_SCREEN;
    while (1) {
        switch (tui_state) {
        case ERROR_SCREEN:
        case EXIT_SCREEN:
            goto out;
            break;
        case MAIN_SCREEN:
            tui_state = tui_screen_main();
            break;
        case OPTIONS_SCREEN:
            tui_state = tui_screen_options();
            break;
        case ENTER_RECOVERY_SCREEN:
            tui_state = tui_screen_enter_recovery();
            break;
        case ENTER_DFU_SCREEN:
            tui_state = tui_screen_enter_dfu();
            break;
        case JAILBREAK_SCREEN:
            tui_state = tui_screen_jailbreak();
            break;
        default:
            assert(0);
            goto out;
        }
    }
out:
    destroy_window();
    return 0;
}

void tui_draw_rectangle(int x1, int y1, int x2, int y2) {
    if (x1 == x2 || y1 == y2) return;
    DSGON;
    MOVETOT(x1 + 1, y1 + 1);
    printf("%c", 0x6C);
    for (int x = x1 + 1; x < x2; x++) {
        putchar(0x71);
    }
    putchar(0x6B);
    MOVETOT(x1 + 1, y2 + 1);
    putchar(0x6D);
    for (int x = x1 + 1; x < x2; x++) {
        putchar(0x71);
    }
    putchar(0x6A);
    for (int y = y1 + 1; y < y2; y++) {
        PRINTATT(x1 + 1, y + 1, "\x78");
        PRINTATT(x2 + 1, y + 1, "\x78");
    }
    DSGOFF;
    fflush(stdout);
}

#else
/* ISO C forbids an empty translation unit */
extern char** environ;
#endif
