#include <math.h>
#include <malloc.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define DEBUG 1
#define FPS 30
#define USEC 1000000
#define ASCII_SPACE 32

#define USE_CIRCLE 1
#define USE_SQUARE 0

typedef unsigned short winmeter;

static int break_program = 0;
static char* fb = NULL;

static int print_frame(winmeter w, winmeter h) {
    for (winmeter row = 0; row < h; row++) {
        memset(fb + w * row, ASCII_SPACE, w - 1);
        fb[w * row + w] = '\n';
        fb[w * row + w - 1] = '|';
        fb[w * row] = '|';
    }

    winmeter x_center = w / 2;
    winmeter y_center = h / 2;
    double terminal_aspect_ratio = (double) w / h;
    double char_aspect_ratio = 21.0 / 9;
    double radius = 0.5;
    static unsigned int n_steps = 0;

#if USE_CIRCLE
    for (winmeter row = 0; row < h; row++) {
        double y = (double)(row - y_center) / h * char_aspect_ratio;
        y = y + cos((double)n_steps / FPS * M_PI);
        for (winmeter col = 0; col < w; col++) {
            double x = (double)(col - x_center) / w * terminal_aspect_ratio;
            x = x + sin((double)n_steps / FPS * M_PI);

            if (x * x + y * y < radius * radius) {
                fb[w * row + col] = '@';
            }
        }
    }
#endif

    n_steps++;
    printf("%s", fb);
    return 0;
}

static void free_fb() {
    if (fb) {
        free(fb);
        fb = NULL;
    }
}

static void handle_break() {
#if DEBUG
    printf("Catch break\n");
#endif
    free_fb();
    break_program = 1;
}

int main(int argc, char* argv) {
    int rc = 0;

    struct winsize winsize;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &winsize)) {
        fprintf(stderr, "Failed to get terminal size\n");
        return 1;
    }
#if DEBUG
    printf("width = %u height = %u\n", winsize.ws_col, winsize.ws_row);
#endif

    signal(SIGINT, handle_break);
    fb = (char*)(malloc((size_t)((winsize.ws_col + 1) * (winsize.ws_row + 1) * sizeof(char))));

    struct timeval start_time, end_time;
    suseconds_t diff;
    suseconds_t delay_time = (suseconds_t)(1.0 / FPS * USEC);
    while (!break_program) {
        /* Measure start time */
        gettimeofday(&start_time, NULL);

        /* Do here something */
        print_frame(winsize.ws_col, winsize.ws_row);

        /* Measure end time and do pause to preserve requested FPS */
        gettimeofday(&end_time, NULL);
        if (start_time.tv_usec > end_time.tv_usec) {
            diff = USEC + end_time.tv_usec - start_time.tv_usec;
        } else {
            diff = end_time.tv_usec - start_time.tv_usec;
        }

        if (diff < delay_time) {
            usleep(delay_time - diff);
        }
        else {
            printf("Calculation is too long\n");
            rc = 2;
            goto exit;
        }
#if DEBUG
        printf("Compute time is %ld us and delay time is %ld us\n", diff, delay_time);
#endif
    }

exit:
    free_fb();
    return rc;
}
