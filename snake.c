#include <ncurses.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#define MAX 2000
#define tick 200

typedef struct {
  int y;
  int x;
} Point;

typedef struct {
  int dy;
  int dx;
  char snake_head;
} DirVec;

typedef struct {
  Point body[MAX];
  int dy;
  int dx;
  int len;
  char head;
} Snake;

typedef enum { RIGHT, LEFT, UP, DOWN } Direction;

static const DirVec DIR_MAP[4] = {
    [RIGHT] = {0, 1, '>'},
    [LEFT] = {0, -1, '<'},
    [UP] = {-1, 0, '^'},
    [DOWN] = {1, 0, 'v'},
};

bool gameover = false;
Direction dir = RIGHT;

void gameloop(Snake *snake, Point *food, int score, int H, int W);
void draw(Snake *snake, Point *food, int score, int H, int W, Direction dir);
void move_snake(Snake *snake, Direction dir);
void wall_collision(int next_y, int next_x, int H, int W);
void self_collision(Snake *snake, int next_y, int next_x, bool will_eat);
void make_food(int H, int W, Snake *snake, Point *food);
void grow_snake(Snake *snake);
void eat(int H, int W, Snake *snake, Point *food, Point old_tail, bool will_eat,
         int *score);

void make_food(int H, int W, Snake *snake, Point *food) {
  food->y = 1 + rand() % (H / 2);
  food->x = 1 + rand() % (W / 2);
}

void eat(int H, int W, Snake *snake, Point *food, Point old_tail, bool will_eat,
         int *score) {

  if (!will_eat) {
    return;
  }

  if (snake->len >= MAX) {
    gameover = true;
    return;
  }

  snake->body[snake->len] = old_tail;
  snake->len += 1;
  (*score) += 1;
  make_food(H, W, snake, food);
}

void gameloop(Snake *snake, Point *food, int score, int H, int W) {
  timeout(tick);
  draw(snake, food, score, H, W, dir);

  while (!gameover) {
    int ch = getch();

    if (ch == 'q') {
      gameover = true;
      break;
    } else if (ch == KEY_RIGHT && dir != LEFT) {
      dir = RIGHT;
    } else if (ch == KEY_LEFT && dir != RIGHT) {
      dir = LEFT;
    } else if (ch == KEY_UP && dir != DOWN) {
      dir = UP;
    } else if (ch == KEY_DOWN && dir != UP) {
      dir = DOWN;
    }

    snake->dy = DIR_MAP[dir].dy;
    snake->dx = DIR_MAP[dir].dx;
    snake->head = DIR_MAP[dir].snake_head;

    int next_y = snake->body[0].y + snake->dy;
    int next_x = snake->body[0].x + snake->dx;
    bool will_eat = (next_y == food->y && next_x == food->x);

    wall_collision(next_y, next_x, H, W);
    if (gameover)
      break;

    self_collision(snake, next_y, next_x, will_eat);
    if (gameover)
      break;

    Point old_tail = snake->body[snake->len - 1];
    move_snake(snake, dir);
    eat(H, W, snake, food, old_tail, will_eat, &score);
    draw(snake, food, score, H, W, dir);
  }
}

void move_snake(Snake *snake, Direction dir) {
  int next_dy = DIR_MAP[dir].dy;
  int next_dx = DIR_MAP[dir].dx;
  int cur_dy = snake->dy;
  int cur_dx = snake->dx;

  if (cur_dy != -next_dy || cur_dx != -next_dx) {
    snake->dy = next_dy;
    snake->dx = next_dx;
    snake->head = DIR_MAP[dir].snake_head;
  }

  for (int i = snake->len - 1; i > 0; i--) {
    snake->body[i] = snake->body[i - 1];
  }

  snake->body[0].y += snake->dy;
  snake->body[0].x += snake->dx;
}

void draw(Snake *snake, Point *food, int score, int H, int W, Direction dir) {
  erase();
  box(stdscr, 0, 0);
  mvaddch(food->y, food->x, 'o');

  mvprintw(0, 2, " score %d ", score);

  for (int i = 0; i < snake->len; i++) {
    mvaddch(snake->body[i].y, snake->body[i].x, i ? '*' : snake->head);
  }

  mvprintw(0, 16, "y: %d x: %d ", snake->body[0].y, snake->body[0].x);
  mvprintw(0, 32, "cur dy: %d | cur dx: %d ", snake->dy, snake->dx);
  mvprintw(0, 48, "food (y: %d , x: %d)", food->y, food->x);

  refresh();
}

void wall_collision(int next_y, int next_x, int H, int W) {
  if (1 > next_y || next_y > H - 2 || 1 > next_x || next_x > W - 2) {
    gameover = true;
    return;
  }
};

void self_collision(Snake *snake, int next_y, int next_x, bool will_eat) {
  int limit = will_eat ? snake->len : snake->len - 1;
  for (int i = 1; i < limit; i++) {
    if (next_y == snake->body[i].y && next_x == snake->body[i].x) {
      gameover = true;
      return;
    }
  }
}

int main() {
  srand((unsigned int)time(NULL));
  int H, W;

  initscr();
  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);

  getmaxyx(stdscr, H, W);

  int score = 0;

  Snake snake = {
      .dy = 0,
      .dx = 1,
      .len = 3,
  };
  for (int i = 0; i < snake.len; i++) {
    snake.body[i] = (Point){
        H / 2,
        W / 2 - i,
    };
  }

  Point food = {.y = 1 + rand() % (H - 2), .x = 1 + rand() % (W - 2)};

  gameloop(&snake, &food, score, H, W);

  endwin();
  return 0;
}
