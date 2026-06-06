#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ==========================================
// 1. Canvas Definition & Management
// ==========================================

typedef struct {
  int width;
  int height;
  char **grid;
} Canvas;

// Dynamically allocate memory for a Canvas
Canvas *create_canvas(int width, int height) {
  if (width <= 0 || height <= 0)
    return NULL;
  Canvas *c = (Canvas *)malloc(sizeof(Canvas));
  if (!c)
    return NULL;

  c->width = width;
  c->height = height;

  c->grid = (char **)malloc(height * sizeof(char *));
  if (!c->grid) {
    free(c);
    return NULL;
  }

  for (int i = 0; i < height; i++) {
    c->grid[i] = (char *)malloc(width * sizeof(char));
    if (!c->grid[i]) {
      // Roll back allocation on failure
      for (int j = 0; j < i; j++) {
        free(c->grid[j]);
      }
      free(c->grid);
      free(c);
      return NULL;
    }
    memset(c->grid[i], '_', width);
  }
  return c;
}

// Free memory associated with Canvas
void free_canvas(Canvas *c) {
  if (!c)
    return;
  for (int i = 0; i < c->height; i++) {
    free(c->grid[i]);
  }
  free(c->grid);
  free(c);
}

// Clear grid back to background character '_'
void clear_canvas(Canvas *c) {
  if (!c)
    return;
  for (int i = 0; i < c->height; i++) {
    memset(c->grid[i], '_', c->width);
  }
}

// Set a single character at coordinates (x, y) if in-bounds
void draw_pixel(Canvas *c, int x, int y, char ch) {
  if (!c)
    return;
  if (x >= 0 && x < c->width && y >= 0 && y < c->height) {
    c->grid[y][x] = ch;
  }
}

// Display/Print the grid contents
void display_canvas(Canvas *c) {
  if (!c)
    return;
  for (int y = 0; y < c->height; y++) {
    for (int x = 0; x < c->width; x++) {
      putchar(c->grid[y][x]);
    }
    putchar('\n');
  }
}

// ==========================================
// 2. Shape Drawing Algorithms
// ==========================================

// Helper functions for triangle drawing logic
static int sign_val(int px, int py, int x1, int y1, int x2, int y2) {
  return (px - x2) * (y1 - y2) - (x1 - x2) * (py - y2);
}

static int is_inside(int px, int py, int x1, int y1, int x2, int y2, int x3,
                     int y3) {
  int d1 = sign_val(px, py, x1, y1, x2, y2);
  int d2 = sign_val(px, py, x2, y2, x3, y3);
  int d3 = sign_val(px, py, x3, y3, x1, y1);
  int has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
  int has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
  return !(has_neg && has_pos);
}

static int min3(int a, int b, int c) {
  int m = a;
  if (b < m)
    m = b;
  if (c < m)
    m = c;
  return m;
}

static int max3(int a, int b, int c) {
  int m = a;
  if (b > m)
    m = b;
  if (c > m)
    m = c;
  return m;
}

// Draw a line using Bresenham's algorithm
void draw_line(Canvas *c, int x1, int y1, int x2, int y2) {
  int dx = abs(x2 - x1);
  int dy = abs(y2 - y1);
  int sx = (x1 < x2) ? 1 : -1;
  int sy = (y1 < y2) ? 1 : -1;
  int err = dx - dy;

  while (1) {
    draw_pixel(c, x1, y1, '*');
    if (x1 == x2 && y1 == y2) {
      break;
    }
    int e2 = 2 * err;
    if (e2 > -dy) {
      err -= dy;
      x1 += sx;
    }
    if (e2 < dx) {
      err += dx;
      y1 += sy;
    }
  }
}

// Draw a rectangle (outline or filled)
void draw_rectangle(Canvas *c, int x, int y, int w, int h, int hollow) {
  if (w <= 0 || h <= 0)
    return;
  if (hollow) {
    // Draw top and bottom edges
    for (int i = 0; i < w; i++) {
      draw_pixel(c, x + i, y, '*');
      draw_pixel(c, x + i, y + h - 1, '*');
    }
    // Draw left and right edges
    for (int i = 0; i < h; i++) {
      draw_pixel(c, x, y + i, '*');
      draw_pixel(c, x + w - 1, y + i, '*');
    }
  } else {
    // Draw filled rectangle with bounds checking optimization
    int start_x = (x < 0) ? 0 : x;
    int end_x = (x + w > c->width) ? c->width : x + w;
    int start_y = (y < 0) ? 0 : y;
    int end_y = (y + h > c->height) ? c->height : y + h;
    for (int j = start_y; j < end_y; j++) {
      for (int i = start_x; i < end_x; i++) {
        draw_pixel(c, i, j, '*');
      }
    }
  }
}

// Draw a circle (outline or filled)
void draw_circle(Canvas *c, int xc, int yc, int r, int hollow) {
  if (r < 0)
    return;
  if (hollow) {
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;

#define PLOT_8(xc, yc, x, y)                                                   \
  do {                                                                         \
    draw_pixel(c, (xc) + (x), (yc) + (y), '*');                                \
    draw_pixel(c, (xc) - (x), (yc) + (y), '*');                                \
    draw_pixel(c, (xc) + (x), (yc) - (y), '*');                                \
    draw_pixel(c, (xc) - (x), (yc) - (y), '*');                                \
    draw_pixel(c, (xc) + (y), (yc) + (x), '*');                                \
    draw_pixel(c, (xc) - (y), (yc) + (x), '*');                                \
    draw_pixel(c, (xc) + (y), (yc) - (x), '*');                                \
    draw_pixel(c, (xc) - (y), (yc) - (x), '*');                                \
  } while (0)

    PLOT_8(xc, yc, x, y);
    while (y >= x) {
      x++;
      if (d > 0) {
        y--;
        d = d + 4 * (x - y) + 10;
      } else {
        d = d + 4 * x + 6;
      }
      PLOT_8(xc, yc, x, y);
    }
#undef PLOT_8
  } else {
    // Filled Circle with bounds checking optimization
    int start_x = (xc - r < 0) ? 0 : xc - r;
    int end_x = (xc + r >= c->width) ? c->width - 1 : xc + r;
    int start_y = (yc - r < 0) ? 0 : yc - r;
    int end_y = (yc + r >= c->height) ? c->height - 1 : yc + r;

    for (int y_coord = start_y; y_coord <= end_y; y_coord++) {
      for (int x_coord = start_x; x_coord <= end_x; x_coord++) {
        int dx = x_coord - xc;
        int dy = y_coord - yc;
        if (dx * dx + dy * dy <= r * r) {
          draw_pixel(c, x_coord, y_coord, '*');
        }
      }
    }
  }
}

// Draw a triangle (outline or filled)
void draw_triangle(Canvas *c, int x1, int y1, int x2, int y2, int x3, int y3,
                   int hollow) {
  if (hollow) {
    draw_line(c, x1, y1, x2, y2);
    draw_line(c, x2, y2, x3, y3);
    draw_line(c, x3, y3, x1, y1);
  } else {
    // Find bounding box and clip it to canvas boundaries
    int min_x = min3(x1, x2, x3);
    int max_x = max3(x1, x2, x3);
    int min_y = min3(y1, y2, y3);
    int max_y = max3(y1, y2, y3);

    if (min_x < 0)
      min_x = 0;
    if (max_x >= c->width)
      max_x = c->width - 1;
    if (min_y < 0)
      min_y = 0;
    if (max_y >= c->height)
      max_y = c->height - 1;

    for (int y = min_y; y <= max_y; y++) {
      for (int x = min_x; x <= max_x; x++) {
        if (is_inside(x, y, x1, y1, x2, y2, x3, y3)) {
          draw_pixel(c, x, y, '*');
        }
      }
    }
  }
}

// ==========================================
// 3. Shape Management & Data Models
// ==========================================

typedef enum {
  SHAPE_LINE,
  SHAPE_RECTANGLE,
  SHAPE_CIRCLE,
  SHAPE_TRIANGLE
} ShapeType;

typedef struct {
  int x1, y1;
  int x2, y2;
} LineData;

typedef struct {
  int x, y;
  int width, height;
  int hollow;
} RectangleData;

typedef struct {
  int xc, yc;
  int radius;
  int hollow;
} CircleData;

typedef struct {
  int x1, y1;
  int x2, y2;
  int x3, y3;
  int hollow;
} TriangleData;

typedef struct {
  ShapeType type;
  union {
    LineData line;
    RectangleData rect;
    CircleData circle;
    TriangleData triangle;
  } data;
} Shape;

// Render all shapes to the canvas sequentially
void render_shapes(Canvas *c, Shape *shapes, int shape_count) {
  if (!c)
    return;
  clear_canvas(c);
  for (int i = 0; i < shape_count; i++) {
    Shape s = shapes[i];
    switch (s.type) {
    case SHAPE_LINE:
      draw_line(c, s.data.line.x1, s.data.line.y1, s.data.line.x2,
                s.data.line.y2);
      break;
    case SHAPE_RECTANGLE:
      draw_rectangle(c, s.data.rect.x, s.data.rect.y, s.data.rect.width,
                     s.data.rect.height, s.data.rect.hollow);
      break;
    case SHAPE_CIRCLE:
      draw_circle(c, s.data.circle.xc, s.data.circle.yc, s.data.circle.radius,
                  s.data.circle.hollow);
      break;
    case SHAPE_TRIANGLE:
      draw_triangle(c, s.data.triangle.x1, s.data.triangle.y1,
                    s.data.triangle.x2, s.data.triangle.y2, s.data.triangle.x3,
                    s.data.triangle.y3, s.data.triangle.hollow);
      break;
    }
  }
}

// ==========================================
// 4. Interactive CLI Menu
// ==========================================

#ifndef TEST_BUILD

static Shape *shapes = NULL;
static int shape_count = 0;
static int shape_capacity = 0;

// Helper to flush remaining characters in stdin
static void clear_input_buffer() {
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}

// Safely get an integer from user input, exits program on EOF
static int get_int(const char *prompt, int *val) {
  printf("%s", prompt);
  int res = scanf("%d", val);
  if (res == EOF) {
    exit(0);
  }
  if (res != 1) {
    clear_input_buffer();
    return 0;
  }
  return 1;
}

// Safely get fill mode from user input, exits program on EOF
static int get_hollow(int *hollow) {
  int choice;
  printf("Select fill mode:\n  1. Hollow (Outline)\n  2. Filled\nChoice: ");
  int res = scanf("%d", &choice);
  if (res == EOF) {
    exit(0);
  }
  if (res != 1) {
    clear_input_buffer();
    return 0;
  }
  if (choice == 2) {
    *hollow = 0;
  } else {
    *hollow = 1;
  }
  return 1;
}

// Print information about all current shapes
static void list_shapes() {
  if (shape_count == 0) {
    printf("\nNo objects in the picture.\n");
    return;
  }
  printf("\n--- Objects List ---\n");
  for (int i = 0; i < shape_count; i++) {
    Shape s = shapes[i];
    printf("[%d] ", i);
    switch (s.type) {
    case SHAPE_LINE:
      printf("Line: (%d, %d) to (%d, %d)\n", s.data.line.x1, s.data.line.y1,
             s.data.line.x2, s.data.line.y2);
      break;
    case SHAPE_RECTANGLE:
      printf("Rectangle: top-left (%d, %d), size %dx%d (%s)\n", s.data.rect.x,
             s.data.rect.y, s.data.rect.width, s.data.rect.height,
             s.data.rect.hollow ? "Hollow" : "Filled");
      break;
    case SHAPE_CIRCLE:
      printf("Circle: center (%d, %d), radius %d (%s)\n", s.data.circle.xc,
             s.data.circle.yc, s.data.circle.radius,
             s.data.circle.hollow ? "Hollow" : "Filled");
      break;
    case SHAPE_TRIANGLE:
      printf("Triangle: vertices (%d, %d), (%d, %d), (%d, %d) (%s)\n",
             s.data.triangle.x1, s.data.triangle.y1, s.data.triangle.x2,
             s.data.triangle.y2, s.data.triangle.x3, s.data.triangle.y3,
             s.data.triangle.hollow ? "Hollow" : "Filled");
      break;
    }
  }
  printf("-------------------\n");
}

// Interactive menu to add a shape
static void add_shape_menu() {
  printf("\nSelect shape type to add:\n");
  printf("  1. Line\n");
  printf("  2. Rectangle\n");
  printf("  3. Circle\n");
  printf("  4. Triangle\n");
  int choice;
  if (!get_int("Enter choice (1-4): ", &choice)) {
    printf("Invalid input.\n");
    return;
  }

  Shape s;
  if (choice == 1) {
    s.type = SHAPE_LINE;
    if (!get_int("Enter x1: ", &s.data.line.x1) ||
        !get_int("Enter y1: ", &s.data.line.y1) ||
        !get_int("Enter x2: ", &s.data.line.x2) ||
        !get_int("Enter y2: ", &s.data.line.y2)) {
      printf("Invalid coordinates.\n");
      return;
    }
  } else if (choice == 2) {
    s.type = SHAPE_RECTANGLE;
    if (!get_int("Enter top-left x: ", &s.data.rect.x) ||
        !get_int("Enter top-left y: ", &s.data.rect.y) ||
        !get_int("Enter width: ", &s.data.rect.width) ||
        !get_int("Enter height: ", &s.data.rect.height) ||
        !get_hollow(&s.data.rect.hollow)) {
      printf("Invalid rectangle inputs.\n");
      return;
    }
  } else if (choice == 3) {
    s.type = SHAPE_CIRCLE;
    if (!get_int("Enter center x: ", &s.data.circle.xc) ||
        !get_int("Enter center y: ", &s.data.circle.yc) ||
        !get_int("Enter radius: ", &s.data.circle.radius) ||
        !get_hollow(&s.data.circle.hollow)) {
      printf("Invalid circle inputs.\n");
      return;
    }
  } else if (choice == 4) {
    s.type = SHAPE_TRIANGLE;
    if (!get_int("Enter x1: ", &s.data.triangle.x1) ||
        !get_int("Enter y1: ", &s.data.triangle.y1) ||
        !get_int("Enter x2: ", &s.data.triangle.x2) ||
        !get_int("Enter y2: ", &s.data.triangle.y2) ||
        !get_int("Enter x3: ", &s.data.triangle.x3) ||
        !get_int("Enter y3: ", &s.data.triangle.y3) ||
        !get_hollow(&s.data.triangle.hollow)) {
      printf("Invalid triangle inputs.\n");
      return;
    }
  } else {
    printf("Invalid selection.\n");
    return;
  }

  // Grow list if capacity is reached
  if (shape_count >= shape_capacity) {
    shape_capacity = (shape_capacity == 0) ? 4 : shape_capacity * 2;
    Shape *temp = realloc(shapes, shape_capacity * sizeof(Shape));
    if (!temp) {
      printf("Out of memory error.\n");
      return;
    }
    shapes = temp;
  }

  shapes[shape_count++] = s;
  printf("Object added successfully.\n");
}

// Interactive menu to modify an existing shape
static void modify_shape_menu() {
  list_shapes();
  if (shape_count == 0)
    return;

  int index;
  if (!get_int("Enter index of object to modify: ", &index)) {
    printf("Invalid input.\n");
    return;
  }
  if (index < 0 || index >= shape_count) {
    printf("Object index out of bounds.\n");
    return;
  }

  Shape *s = &shapes[index];
  printf("\nModifying object [%d]...\n", index);

  switch (s->type) {
  case SHAPE_LINE:
    if (!get_int("Enter new x1: ", &s->data.line.x1) ||
        !get_int("Enter new y1: ", &s->data.line.y1) ||
        !get_int("Enter new x2: ", &s->data.line.x2) ||
        !get_int("Enter new y2: ", &s->data.line.y2)) {
      printf("Failed to modify line coordinates.\n");
    } else {
      printf("Line modified.\n");
    }
    break;
  case SHAPE_RECTANGLE:
    if (!get_int("Enter new top-left x: ", &s->data.rect.x) ||
        !get_int("Enter new top-left y: ", &s->data.rect.y) ||
        !get_int("Enter new width: ", &s->data.rect.width) ||
        !get_int("Enter new height: ", &s->data.rect.height) ||
        !get_hollow(&s->data.rect.hollow)) {
      printf("Failed to modify rectangle.\n");
    } else {
      printf("Rectangle modified.\n");
    }
    break;
  case SHAPE_CIRCLE:
    if (!get_int("Enter new center x: ", &s->data.circle.xc) ||
        !get_int("Enter new center y: ", &s->data.circle.yc) ||
        !get_int("Enter new radius: ", &s->data.circle.radius) ||
        !get_hollow(&s->data.circle.hollow)) {
      printf("Failed to modify circle.\n");
    } else {
      printf("Circle modified.\n");
    }
    break;
  case SHAPE_TRIANGLE:
    if (!get_int("Enter new x1: ", &s->data.triangle.x1) ||
        !get_int("Enter new y1: ", &s->data.triangle.y1) ||
        !get_int("Enter new x2: ", &s->data.triangle.x2) ||
        !get_int("Enter new y2: ", &s->data.triangle.y2) ||
        !get_int("Enter new x3: ", &s->data.triangle.x3) ||
        !get_int("Enter new y3: ", &s->data.triangle.y3) ||
        !get_hollow(&s->data.triangle.hollow)) {
      printf("Failed to modify triangle.\n");
    } else {
      printf("Triangle modified.\n");
    }
    break;
  }
}

// Interactive menu to delete a shape
static void delete_shape_menu() {
  list_shapes();
  if (shape_count == 0)
    return;

  int index;
  if (!get_int("Enter index of object to delete: ", &index)) {
    printf("Invalid input.\n");
    return;
  }
  if (index < 0 || index >= shape_count) {
    printf("Object index out of bounds.\n");
    return;
  }

  for (int i = index; i < shape_count - 1; i++) {
    shapes[i] = shapes[i + 1];
  }
  shape_count--;
  printf("Object deleted successfully.\n");
}

int main() {
  int width = 60;
  int height = 20;

  Canvas *c = create_canvas(width, height);
  if (!c) {
    fprintf(stderr, "Fatal: could not initialize canvas.\n");
    return 1;
  }

  printf("Welcome to the 2D ASCII Graphics Editor!\n");

  while (1) {
    printf("\n=====================================\n");
    printf("1. Add object\n");
    printf("2. Delete object\n");
    printf("3. Modify object\n");
    printf("4. List objects\n");
    printf("5. Display picture\n");
    printf("6. Resize Canvas (current: %dx%d)\n", width, height);
    printf("7. Delete all objects\n");
    printf("8. Exit\n");
    printf("=====================================\n");

    int choice;
    if (!get_int("Select choice (1-8): ", &choice)) {
      printf("Invalid menu option. Try again.\n");
      continue;
    }

    if (choice == 1) {
      add_shape_menu();
    } else if (choice == 2) {
      delete_shape_menu();
    } else if (choice == 3) {
      modify_shape_menu();
    } else if (choice == 4) {
      list_shapes();
    } else if (choice == 5) {
      printf("\n");
      render_shapes(c, shapes, shape_count);
      display_canvas(c);
    } else if (choice == 6) {
      int new_w, new_h;
      if (get_int("Enter new width: ", &new_w) &&
          get_int("Enter new height: ", &new_h)) {
        if (new_w > 0 && new_h > 0) {
          free_canvas(c);
          width = new_w;
          height = new_h;
          c = create_canvas(width, height);
          if (!c) {
            fprintf(stderr, "Fatal: could not resize canvas.\n");
            if (shapes)
              free(shapes);
            return 1;
          }
          printf("Canvas successfully resized to %dx%d.\n", width, height);
        } else {
          printf("Error: dimensions must be positive values.\n");
        }
      } else {
        printf("Error: invalid inputs.\n");
      }
    } else if (choice == 7) {
      shape_count = 0;
      printf("All objects deleted.\n");
    } else if (choice == 8) {
      printf("Goodbye!\n");
      break;
    } else {
      printf("Invalid choice. Please select 1-8.\n");
    }
  }

  free_canvas(c);
  if (shapes) {
    free(shapes);
  }
  return 0;
}

#endif // TEST_BUILd