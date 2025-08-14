#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Platform-specific includes and implementations
#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
    void usleep(__int64 usec) {
        HANDLE timer;
        LARGE_INTEGER ft;
        ft.QuadPart = -(10 * usec);
        timer = CreateWaitableTimer(NULL, TRUE, NULL);
        SetWaitableTimer(timer, &ft, 0, NULL, NULL, 0);
        WaitForSingleObject(timer, INFINITE);
        CloseHandle(timer);
    }
#else
    #include <unistd.h>
    #include <termios.h>
    #include <fcntl.h>
    #include <sys/types.h>
    #include <sys/time.h>
#endif

// Function declarations for input handling
int kbhit(void);
int getch(void);

// Game constants
#define WIDTH 20          // Game board width in characters
#define HEIGHT 10         // Game board height in characters
#define MAX_LENGTH 100    // Maximum length the snake can grow to
#define HIGHSCORE_FILE "highscore.txt"
#define SPEED_START 150000  // Initial game speed (microseconds per frame)
#define SPEED_STEP 10000   // Speed increase per level (microseconds)
#define SCORE_STEP 3       // Points needed to increase speed
#define MIN_DELAY 50000    // Maximum speed (minimum delay in microseconds)

#if defined(__unix__) || defined(__APPLE__)
int kbhit(void) {
    struct termios oldt, newt;
    int ch;
    int oldf;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    if (ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
}

int getch(void) {
    int ch;
    struct termios oldattr, newattr;
    tcgetattr(STDIN_FILENO, &oldattr);
    newattr = oldattr;
    newattr.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newattr);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldattr);
    return ch;
}
#endif

// Load high score from file
int loadHighScore() {
    FILE *f = fopen(HIGHSCORE_FILE, "r");
    int highscore = 0;
    if (f) {
        fscanf(f, "%d", &highscore);
        fclose(f);
    }
    return highscore;
}

// Save high score to file
void saveHighScore(int score) {
    FILE *f = fopen(HIGHSCORE_FILE, "w");
    if (f) {
        fprintf(f, "%d", score);
        fclose(f);
    }
}

int main() {
    int snakeX[MAX_LENGTH], snakeY[MAX_LENGTH];
    int length = 3;
    int foodX, foodY;
    int dirX = 1, dirY = 0; // start moving right
    int score = 0;
    int gameOver = 0;
    int delay = SPEED_START;

    int highscore = loadHighScore();

    srand((unsigned int)time(NULL));

    // initial snake position
    for (int i = 0; i < length; i++) {
        snakeX[i] = WIDTH / 2 - i;
        snakeY[i] = HEIGHT / 2;
    }

    // place first food
    foodX = rand() % WIDTH;
    foodY = rand() % HEIGHT;

    while (!gameOver) {
        system("clear||cls");

        // Draw score and speed
        printf("Score: %d | High Score: %d | Speed: %.2fx\n", 
               score, highscore, (double)SPEED_START / delay);

        // Draw game board
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                char cell = '.';
                if (x == foodX && y == foodY) {
                    cell = 'X';
                } else {
                    for (int i = 0; i < length; i++) {
                        if (snakeX[i] == x && snakeY[i] == y) {
                            cell = (i == 0) ? 'O' : 'o';
                            break;
                        }
                    }
                }
                printf("%c", cell);
            }
            printf("\n");
        }

        // Input (non-blocking)
        if (kbhit()) {
            char c = getch();
            if (c == 'w' && dirY != 1) { dirX = 0; dirY = -1; }
            if (c == 's' && dirY != -1) { dirX = 0; dirY = 1; }
            if (c == 'a' && dirX != 1) { dirX = -1; dirY = 0; }
            if (c == 'd' && dirX != -1) { dirX = 1; dirY = 0; }
            if (c == 'q') break;
        }

        // Move snake body
        for (int i = length - 1; i > 0; i--) {
            snakeX[i] = snakeX[i - 1];
            snakeY[i] = snakeY[i - 1];
        }

        // Move head with wrap-around
        snakeX[0] += dirX;
        snakeY[0] += dirY;
        if (snakeX[0] < 0) snakeX[0] = WIDTH - 1;
        if (snakeX[0] >= WIDTH) snakeX[0] = 0;
        if (snakeY[0] < 0) snakeY[0] = HEIGHT - 1;
        if (snakeY[0] >= HEIGHT) snakeY[0] = 0;

        // Check collision with self
        for (int i = 1; i < length; i++) {
            if (snakeX[0] == snakeX[i] && snakeY[0] == snakeY[i])
                gameOver = 1;
        }

        // Check food
        if (snakeX[0] == foodX && snakeY[0] == foodY) {
            if (length < MAX_LENGTH) length++;
            score++;
            if (score > highscore) {
                highscore = score; // live update high score
            }
            foodX = rand() % WIDTH;
            foodY = rand() % HEIGHT;

            // Speed up every SCORE_STEP points
            if (score % SCORE_STEP == 0 && delay > MIN_DELAY) {
                delay -= SPEED_STEP;
                if (delay < MIN_DELAY) delay = MIN_DELAY;
            }
        }

        usleep(delay);
    }

    printf("Game Over! Final Score: %d\n", score);
    if (score > loadHighScore()) {
        printf("New High Score! Saving...\n");
        saveHighScore(score);
    }

    return 0;
}