#include "picture.h"
#include "helper.h"
#include <iostream>
#include <raylib.h>
#include <vector>
#include <cmath>
#include <cstdlib>
using namespace std;

Picture img;
Picture original_pic;
Picture tint_pic;
Picture grey_pic;
Picture red_pic;

void copy_picture(Picture &source, Picture &destination)
{
    destination.W = source.W;
    destination.H = source.H;

    int y = 0;
    while (y < source.H) {
        int x = 0;
        while (x < source.W) {
            destination.pic[y][x][0] = source.pic[y][x][0];
            destination.pic[y][x][1] = source.pic[y][x][1];
            destination.pic[y][x][2] = source.pic[y][x][2];
            x++;
        }
        y++;
    }
}

void grey(Picture &p)
{
    int y = 0;
    while (y < p.H) {
        int x = 0;
        while (x < p.W) {
            int avg = (p.pic[y][x][0] + p.pic[y][x][1] +
                       p.pic[y][x][2]) / 3;

            p.pic[y][x][0] = avg;
            p.pic[y][x][1] = avg;
            p.pic[y][x][2] = avg;
            x++;
        }
        y++;
    }
}

void red(Picture &p)
{
    int y = 0;
    while (y < p.H) {
        int x = 0;
        while (x < p.W) {
            int intensity = (p.pic[y][x][0] + p.pic[y][x][1] +
                             p.pic[y][x][2]) / 3;

            p.pic[y][x][0] = intensity;
            p.pic[y][x][1] = 0;
            p.pic[y][x][2] = 0;
            x++;
        }
        y++;
    }
}

bool stretch_menu_open = false;
bool scale_menu_open = false;
bool crop_menu_open = false;
bool border_frame_menu_open = false;
bool filters_menu_open = false;

bool has_border = false;
int current_border_thickness = 0;
unsigned char border_r = 0, border_g = 0, border_b = 0;

bool has_frame = false;
vector<unsigned char> frame_backup;

int frame_backup_w = 0;
int frame_backup_h = 0;

int current_frame_thickness = 25;
unsigned char frame_r = 0, frame_g = 0, frame_b = 0;

bool text_mode = false;
bool text_input_active = false;

bool shape_menu_open = false;
int selected_shape = 0;

bool drawing_shape = false;

int shape_start_x = 0;
int shape_start_y = 0;
int shape_end_x = 0;
int shape_end_y = 0;

Picture shape_backup;

char canvas_text[200] = "";
int text_x = 0;
int text_y = 0;
int text_length = 0;

const int MAX_H = 1280;
const int MAX_W = 720;

vector<unsigned char> original_canvas;
int original_w = 0;
int original_h = 0;
double zoom_level = 1.0;
bool zoom_backup_saved = false;


// --------------------------------------------------
// PIXEL FUNCTIONS
// --------------------------------------------------

void clear_zoom_backup() {

    original_canvas.clear();

    original_w = 0;
    original_h = 0;

    zoom_level = 1.0;
    zoom_backup_saved = false;
}

void set_pixel(Picture &screen, int x, int y,
               unsigned char r,
               unsigned char g,
               unsigned char b) {

    if (x >= 0 && x < screen.W &&
        y >= 70 && y < screen.H) {

        screen.pic[y][x][0] = r;
        screen.pic[y][x][1] = g;
        screen.pic[y][x][2] = b;
    }
}

void put_pixel(int x, int y,
               unsigned char r,
               unsigned char g,
               unsigned char b) {

    set_pixel(img, x, y, r, g, b);
}


// --------------------------------------------------
// LINE
// --------------------------------------------------

void line(Picture &screen,
          int x1, int y1,
          int x2, int y2,
          unsigned char red,
          unsigned char green,
          unsigned char blue) {

    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);

    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;

    int error = dx - dy;

    while (true) {

        set_pixel(screen, x1, y1,
                  red, green, blue);

        if (x1 == x2 && y1 == y2) {
            break;
        }

        int e2 = 2 * error;

        if (e2 > -dy) {
            error -= dy;
            x1 += sx;
        }

        if (e2 < dx) {
            error += dx;
            y1 += sy;
        }
    }
}


// --------------------------------------------------
// RECTANGLE
// --------------------------------------------------

void rectangle(Picture &screen,
               int x1, int y1,
               int x2, int y2,
               unsigned char red,
               unsigned char green,
               unsigned char blue) {

    if (x1 > x2) {
        int temp = x1;
        x1 = x2;
        x2 = temp;
    }

    if (y1 > y2) {
        int temp = y1;
        y1 = y2;
        y2 = temp;
    }

    line(screen, x1, y1, x2, y1, red, green, blue);
    line(screen, x1, y2, x2, y2, red, green, blue);
    line(screen, x1, y1, x1, y2, red, green, blue);
    line(screen, x2, y1, x2, y2, red, green, blue);
}


// --------------------------------------------------
// CIRCLE
// --------------------------------------------------

void draw_circle(Picture &screen,
                 int x1, int y1,
                 int x2, int y2,
                 unsigned char red,
                 unsigned char green,
                 unsigned char blue) {

    int left = x1;
    int right = x2;
    int top = y1;
    int bottom = y2;

    if (left > right) {
        int temp = left;
        left = right;
        right = temp;
    }

    if (top > bottom) {
        int temp = top;
        top = bottom;
        bottom = temp;
    }

    double rx = (right - left) / 2.0;
    double ry = (bottom - top) / 2.0;

    if (rx == 0 || ry == 0) {
        line(screen, x1, y1, x2, y2,
             red, green, blue);
        return;
    }

    double cx = (left + right) / 2.0;
    double cy = (top + bottom) / 2.0;

    int angle = 0;

    while (angle <= 360) {

        double rad = angle * 3.141592653589793 / 180.0;

        int x = (int)(cx + rx * cos(rad));
        int y = (int)(cy + ry * sin(rad));

        set_pixel(screen, x, y,
                  red, green, blue);

        angle++;
    }
}


// --------------------------------------------------
// TRIANGLE
// --------------------------------------------------

void triangle(Picture &screen,
              int x1, int y1,
              int x2, int y2,
              unsigned char red,
              unsigned char green,
              unsigned char blue) {

    int left = x1;
    int right = x2;
    int top = y1;
    int bottom = y2;

    if (left > right) {
        int temp = left;
        left = right;
        right = temp;
    }

    if (top > bottom) {
        int temp = top;
        top = bottom;
        bottom = temp;
    }

    int middle = (left + right) / 2;

    line(screen, middle, top,
         left, bottom, red, green, blue);

    line(screen, left, bottom,
         right, bottom, red, green, blue);

    line(screen, right, bottom,
         middle, top, red, green, blue);
}


// --------------------------------------------------
// ARC
// --------------------------------------------------

void arc(Picture &screen,
         int x1, int y1,
         int x2, int y2,
         unsigned char red,
         unsigned char green,
         unsigned char blue) {

    int left = x1;
    int right = x2;
    int top = y1;
    int bottom = y2;

    if (left > right) {
        int temp = left;
        left = right;
        right = temp;
    }

    if (top > bottom) {
        int temp = top;
        top = bottom;
        bottom = temp;
    }

    double rx = (right - left) / 2.0;
    double ry = (bottom - top) / 2.0;

    if (rx <= 0 || ry <= 0) return;

    double cx = (left + right) / 2.0;
    double cy = (top + bottom) / 2.0;

    int angle = 0;

    while (angle <= 180) {

        double rad = angle * 3.141592653589793 / 180.0;

        int x = (int)(cx + rx * cos(rad));
        int y = (int)(cy - ry * sin(rad));

        set_pixel(screen, x, y,
                  red, green, blue);

        angle++;
    }
}


// --------------------------------------------------
// COLOR BOX
// --------------------------------------------------

void color_box(int start_x, int start_y,
               int end_x, int end_y,
               unsigned char red,
               unsigned char green,
               unsigned char blue) {

    int y = start_y;

    while (y < end_y && y < img.H) {

        int x = start_x;

        while (x < end_x && x < img.W) {

            if (x >= 0 && y >= 0) {

                img.pic[y][x][0] = red;
                img.pic[y][x][1] = green;
                img.pic[y][x][2] = blue;
            }

            x++;
        }

        y++;
    }
}


// --------------------------------------------------
// LABEL
// --------------------------------------------------

void draw_label(Picture &screen,
                int width, int height,
                Color background,
                const char *label_text,
                int textX, int textY,
                int fontSize,
                Color textColor,
                int screenX, int screenY,
                int &r, int &c) {

    Image label = GenImageColor(width, height, background);

    ImageDrawText(&label, label_text,
                  textX, textY, fontSize, textColor);

    Color *pixels = LoadImageColors(label);

    if (pixels != nullptr) {

        r = 0;

        while (r < height) {

            c = 0;

            while (c < width) {

                int x = screenX + c;
                int y = screenY + r;

                if (x >= 0 && x < screen.W &&
                    y >= 0 && y < screen.H) {

                    Color pixel = pixels[r * width + c];

                    screen.pic[y][x][0] = pixel.r;
                    screen.pic[y][x][1] = pixel.g;
                    screen.pic[y][x][2] = pixel.b;
                }

                c++;
            }

            r++;
        }

        UnloadImageColors(pixels);
    }

    UnloadImage(label);
}


// --------------------------------------------------
// TOOLBAR
// --------------------------------------------------

void draw_toolbar() {

    color_box(0, 0, img.W, 70, 211, 211, 211);

    // COLORS
    color_box(0, 0, 50, 35, 0, 0, 0);
    color_box(50, 0, 100, 35, 0, 255, 0);
    color_box(100, 0, 150, 35, 0, 0, 255);
    color_box(150, 0, 200, 35, 255, 165, 0);
    color_box(200, 0, 250, 35, 255, 192, 203);
    color_box(250, 0, 300, 35, 165, 42, 42);
    color_box(300, 0, 350, 35, 255, 0, 0);

    int r = 0;
    int c = 0;

    draw_label(img, 90, 35, LIGHTGRAY, "STRETCH",
               10, 5, 16, BLACK, 350, 0, r, c);

    draw_label(img, 80, 35, LIGHTGRAY, "SCALE",
               10, 5, 16, BLACK, 440, 0, r, c);

    draw_label(img, 80, 35, LIGHTGRAY, "CROP",
               10, 5, 16, BLACK, 520, 0, r, c);

    draw_label(img, 150, 35, LIGHTGRAY, "BORDER | FRAME",
               5, 8, 16, BLACK, 600, 0, r, c);

    draw_label(img, 150, 35, LIGHTGRAY, "TEXT",
               5, 8, 16, BLACK, 750, 0, r, c);

    draw_label(img, 100, 35, LIGHTGRAY, "SHAPE",
               10, 8, 16, BLACK, 900, 0, r, c);
  draw_label(img, 100, 35, LIGHTGRAY, "FILTER",
               10, 8, 16, BLACK, 900, 30, r, c);


    // FILTERS MENU
    // FILTERS MENU
    if (filters_menu_open) {

        draw_label(img, 100, 30, LIGHTGRAY, "TINT",
                   25, 6, 16, BLACK, 900, 65, r, c);

        draw_label(img, 100, 30, LIGHTGRAY, "RED",
                   30, 6, 16, BLACK, 900, 95, r, c);

        draw_label(img, 100, 30, LIGHTGRAY, "GREY",
                   25, 6, 16, BLACK, 900, 125, r, c);
    }


    // STRETCH MENU
    if (stretch_menu_open) {

        draw_label(img, 100, 35, LIGHTGRAY, "1:1",
                   25, 10, 20, BLACK, 0, 35, r, c);

        draw_label(img, 100, 35, LIGHTGRAY, "4:3",
                   25, 10, 20, BLACK, 100, 35, r, c);

        draw_label(img, 100, 35, LIGHTGRAY, "16:9",
                   25, 10, 20, BLACK, 200, 35, r, c);

        draw_label(img, 100, 35, LIGHTGRAY, "3:2",
                   25, 10, 20, BLACK, 300, 35, r, c);
    }


    // SCALE MENU
    if (scale_menu_open) {

        draw_label(img, 100, 35, LIGHTGRAY, "+",
                   25, 5, 30, BLACK, 0, 35, r, c);

        draw_label(img, 100, 35, LIGHTGRAY, "-",
                   25, 5, 30, BLACK, 100, 35, r, c);
    }


    // CROP MENU
    if (crop_menu_open) {

        draw_label(img, 100, 35, LIGHTGRAY, "LEFT",
                   25, 10, 20, BLACK, 0, 35, r, c);

        draw_label(img, 100, 35, LIGHTGRAY, "RIGHT",
                   25, 10, 20, BLACK, 100, 35, r, c);

        draw_label(img, 100, 35, LIGHTGRAY, "TOP",
                   25, 10, 20, BLACK, 200, 35, r, c);

        draw_label(img, 100, 35, LIGHTGRAY, "DOWN",
                   25, 10, 20, BLACK, 300, 35, r, c);
    }


    // BORDER / FRAME MENU
    if (border_frame_menu_open) {

        draw_label(img, 200, 35, LIGHTGRAY, "BORDER",
                   55, 8, 20, BLACK, 0, 35, r, c);

        draw_label(img, 200, 35, LIGHTGRAY, "FRAME",
                   65, 8, 20, BLACK, 200, 35, r, c);
    }


    // SHAPE MENU
    if (shape_menu_open) {

        draw_label(img, 100, 35, LIGHTGRAY, "BRUSH",
                   15, 8, 18, BLACK, 0, 35, r, c);

        draw_label(img, 150, 35, LIGHTGRAY, "RECTANGLE",
                   10, 8, 18, BLACK, 100, 35, r, c);

        draw_label(img, 150, 35, LIGHTGRAY, "CIRCLE",
                   25, 8, 18, BLACK, 250, 35, r, c);

        draw_label(img, 150, 35, LIGHTGRAY, "TRIANGLE",
                   10, 8, 18, BLACK, 400, 35, r, c);

        draw_label(img, 150, 35, LIGHTGRAY, "ARC",
                   35, 8, 18, BLACK, 550, 35, r, c);

        draw_label(img, 150, 35, LIGHTGRAY, "LINE",
                   35, 8, 18, BLACK, 700, 35, r, c);
    }
}


// --------------------------------------------------
// RESIZE FUNCTIONS
// --------------------------------------------------

void fill_new_area(int old_w, int old_h) {

    int y = 70;

    while (y < img.H) {

        int x = 0;

        while (x < img.W) {

            if (x >= old_w || y >= old_h) {
                put_pixel(x, y, 255, 255, 255);
            }

            x++;
        }

        y++;
    }
}

void change_font(int i, int &width, int &height) {

    if (i == 1) {
        width = 1280;
        height = 720;
    }
    else if (i == 2) {
        width = 1200;
        height = 900;
    }
    else if (i == 3) {
        width = 800;
        height = 800;
    }
    else if (i == 4) {
        width = 1200;
        height = 800;
    }
}


// --------------------------------------------------
// FRAME BACKUP
// --------------------------------------------------

void save_frame_backup() {

    frame_backup_w = img.W;
    frame_backup_h = img.H;

    int canvas_h = img.H - 70;

    frame_backup.resize(img.W * canvas_h * 3);

    int y = 0;

    while (y < canvas_h) {

        int x = 0;

        while (x < img.W) {

            int index = (y * img.W + x) * 3;

            frame_backup[index] = img.pic[y + 70][x][0];
            frame_backup[index + 1] = img.pic[y + 70][x][1];
            frame_backup[index + 2] = img.pic[y + 70][x][2];

            x++;
        }

        y++;
    }
}

void remove_frame() {

    if (!has_frame) return;

    int canvas_h = frame_backup_h - 70;

    int y = 0;

    while (y < canvas_h) {

        int x = 0;

        while (x < frame_backup_w) {

            int index = (y * frame_backup_w + x) * 3;

            img.pic[y + 70][x][0] = frame_backup[index];
            img.pic[y + 70][x][1] = frame_backup[index + 1];
            img.pic[y + 70][x][2] = frame_backup[index + 2];

            x++;
        }

        y++;
    }

    frame_backup.clear();

    has_frame = false;
}


// --------------------------------------------------
// SCALE
// --------------------------------------------------

void scale_image(double factor) {

    if (!zoom_backup_saved) {

        original_w = img.W;
        original_h = img.H;

        int canvas_h = original_h - 70;

        original_canvas.resize(original_w * canvas_h * 3);

        int y = 0;

        while (y < canvas_h) {

            int x = 0;

            while (x < original_w) {

                int index = (y * original_w + x) * 3;

                original_canvas[index] = img.pic[y + 70][x][0];
                original_canvas[index + 1] = img.pic[y + 70][x][1];
                original_canvas[index + 2] = img.pic[y + 70][x][2];

                x++;
            }

            y++;
        }

        zoom_backup_saved = true;
    }

    double new_zoom = zoom_level * factor;

    if (new_zoom > 0.9999 && new_zoom < 1.0001) {

        img.W = original_w;
        img.H = original_h;

        int canvas_h = original_h - 70;

        int y = 0;

        while (y < canvas_h) {

            int x = 0;

            while (x < original_w) {

                int index = (y * original_w + x) * 3;

                img.pic[y + 70][x][0] = original_canvas[index];
                img.pic[y + 70][x][1] = original_canvas[index + 1];
                img.pic[y + 70][x][2] = original_canvas[index + 2];

                x++;
            }

            y++;
        }

        clear_zoom_backup();

        cout << "Original image restored\n";
        return;
    }

    int original_ch = original_h - 70;

    int new_w = (int)(original_w * new_zoom);
    int new_ch = (int)(original_ch * new_zoom);
    int new_h = new_ch + 70;

    if (new_w < 100 || new_ch < 100) return;
    if (new_w > MAX_W || new_h > MAX_H) return;

    img.W = new_w;
    img.H = new_h;

    int y = 0;

    while (y < new_ch) {

        int sy = y * original_ch / new_ch;

        int x = 0;

        while (x < new_w) {

            int sx = x * original_w / new_w;

            int index = (sy * original_w + sx) * 3;

            img.pic[y + 70][x][0] = original_canvas[index];
            img.pic[y + 70][x][1] = original_canvas[index + 1];
            img.pic[y + 70][x][2] = original_canvas[index + 2];

            x++;
        }

        y++;
    }

    zoom_level = new_zoom;
}


// --------------------------------------------------
// CROP
// --------------------------------------------------

void crop_image(int direction, int amount = 50) {

    int canvas_h = img.H - 70;

    if (amount <= 0) return;
    if (direction < 1 || direction > 4) return;

    if ((direction == 1 || direction == 2) &&
        img.W - amount < 100) return;

    if ((direction == 3 || direction == 4) &&
        canvas_h - amount < 100) return;


    if (direction == 1) {

        int y = 70;

        while (y < img.H) {

            int x = 0;

            while (x < img.W - amount) {

                put_pixel(x, y,
                    img.pic[y][x + amount][0],
                    img.pic[y][x + amount][1],
                    img.pic[y][x + amount][2]);

                x++;
            }

            y++;
        }

        img.W -= amount;
    }

    else if (direction == 2) {

        img.W -= amount;
    }

    else if (direction == 3) {

        int y = 70;

        while (y < img.H - amount) {

            int x = 0;

            while (x < img.W) {

                put_pixel(x, y,
                    img.pic[y + amount][x][0],
                    img.pic[y + amount][x][1],
                    img.pic[y + amount][x][2]);

                x++;
            }

            y++;
        }

        img.H -= amount;
    }

    else if (direction == 4) {

        img.H -= amount;
    }

    clear_zoom_backup();
}


// --------------------------------------------------
// BORDER
// --------------------------------------------------

void apply_saved_border() {

    if (!has_border) return;

    int canvas_h = img.H - 70;
    int thickness = current_border_thickness;

    if (thickness <= 0 ||
        thickness * 2 >= img.W ||
        thickness * 2 >= canvas_h) return;

    color_box(0, 70, img.W, 70 + thickness,
              border_r, border_g, border_b);

    color_box(0, img.H - thickness, img.W, img.H,
              border_r, border_g, border_b);

    color_box(0, 70, thickness, img.H,
              border_r, border_g, border_b);

    color_box(img.W - thickness, 70, img.W, img.H,
              border_r, border_g, border_b);
}

void add_border(int thickness,
                unsigned char red,
                unsigned char green,
                unsigned char blue) {

    clear_zoom_backup();

    has_border = true;

    current_border_thickness = thickness;

    border_r = red;
    border_g = green;
    border_b = blue;

    apply_saved_border();
}


// --------------------------------------------------
// FRAME
// --------------------------------------------------

void add_frame(int thickness,
               unsigned char red,
               unsigned char green,
               unsigned char blue) {

    clear_zoom_backup();

    int canvas_h = img.H - 70;
    int outline = 3;

    if (thickness <= outline * 2 ||
        thickness * 2 >= img.W ||
        thickness * 2 >= canvas_h) return;

    if (has_frame) {
        remove_frame();
    }

    save_frame_backup();

    has_frame = true;

    current_frame_thickness = thickness;

    frame_r = red;
    frame_g = green;
    frame_b = blue;

    int y = 70;

    while (y < img.H) {

        int x = 0;

        while (x < img.W) {

            int cy = y - 70;

            bool frame_area =
                x < thickness ||
                x >= img.W - thickness ||
                cy < thickness ||
                cy >= canvas_h - thickness;

            if (frame_area) {

                put_pixel(x, y, 211, 211, 211);

                bool outer =
                    x < outline ||
                    x >= img.W - outline ||
                    cy < outline ||
                    cy >= canvas_h - outline;

                bool inner =
                    (x >= thickness - outline && x < thickness) ||
                    (x >= img.W - thickness &&
                     x < img.W - thickness + outline) ||
                    (cy >= thickness - outline && cy < thickness) ||
                    (cy >= canvas_h - thickness &&
                     cy < canvas_h - thickness + outline);

                if (outer || inner) {

                    put_pixel(x, y, red, green, blue);
                }
            }

            x++;
        }

        y++;
    }
}


// --------------------------------------------------
// GRAYSCALE
// --------------------------------------------------

void grey_image() {

    clear_zoom_backup();

    int y = 70;

    while (y < img.H) {

        int x = 0;

        while (x < img.W) {

            int red = img.pic[y][x][0];
            int green = img.pic[y][x][1];
            int blue = img.pic[y][x][2];

            int grey = (red + green + blue) / 3;

            put_pixel(x, y, grey, grey, grey);

            x++;
        }

        y++;
    }
}


// --------------------------------------------------
// TINT
// --------------------------------------------------

void tint_image(unsigned char tint_red,
                unsigned char tint_green,
                unsigned char tint_blue) {

    clear_zoom_backup();

    int y = 70;

    while (y < img.H) {

        int x = 0;

        while (x < img.W) {

            int r = img.pic[y][x][0];
            int g = img.pic[y][x][1];
            int b = img.pic[y][x][2];

            int new_red = (r + tint_red) / 2;
            int new_green = (g + tint_green) / 2;
            int new_blue = (b + tint_blue) / 2;

            put_pixel(x, y,
                      new_red,
                      new_green,
                      new_blue);

            x++;
        }

        y++;
    }
}


// --------------------------------------------------
// RED EFFECT
// --------------------------------------------------

void red_image() {

    clear_zoom_backup();

    int y = 70;

    while (y < img.H) {

        int x = 0;

        while (x < img.W) {

            int r = img.pic[y][x][0];
            int g = img.pic[y][x][1];
            int b = img.pic[y][x][2];

            int intensity = (r + g + b) / 3;

            put_pixel(x, y,
                      intensity,
                      0,
                      0);

            x++;
        }

        y++;
    }
}


// --------------------------------------------------
// TEXT
// --------------------------------------------------

void draw_text(Picture &screen,
               const char *text,
               int textX, int textY,
               int fontSize,
               Color textColor,
               int &r, int &c) {

    int w = MeasureText(text, fontSize) + 4;
    int h = fontSize + 4;

    Image label = GenImageColor(w, h, BLANK);

    ImageDrawText(&label, text, 0, 0,
                  fontSize, textColor);

    Color *pixels = LoadImageColors(label);

    if (pixels != nullptr) {

        r = 0;

        while (r < h) {

            c = 0;

            while (c < w) {

                Color pixel = pixels[r * w + c];

                int x = textX + c;
                int y = textY + r;

                if (pixel.a > 0 &&
                    x >= 0 && x < screen.W &&
                    y >= 70 && y < screen.H) {

                    screen.pic[y][x][0] = pixel.r;
                    screen.pic[y][x][1] = pixel.g;
                    screen.pic[y][x][2] = pixel.b;
                }

                c++;
            }

            r++;
        }

        UnloadImageColors(pixels);
    }

    UnloadImage(label);
}


// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main() {

    img.W = 1280;
    img.H = 720;

    unsigned char brush_red = 0;
    unsigned char brush_green = 0;
    unsigned char brush_blue = 0;

    cout << "Hold left mouse: paint | Click: print position | Q: quit\n";

    color_box(0, 0, img.W, img.H, 255, 255, 255);

    copy_picture(img, original_pic);
    copy_picture(img, tint_pic);
    copy_picture(img, grey_pic);
    copy_picture(img, red_pic);

    while (display(img, 60)) {

        draw_toolbar();


        // ------------------------------------------
        // TEXT INPUT
        // ------------------------------------------

        if (text_input_active) {

            int key = GetCharPressed();

            while (key > 0) {

                if (key >= 32 && key <= 126 &&
                    text_length < 199) {

                    canvas_text[text_length] = (char)key;

                    text_length++;

                    canvas_text[text_length] = '\0';
                }

                key = GetCharPressed();
            }

            if (IsKeyPressed(KEY_BACKSPACE) &&
                text_length > 0) {

                text_length--;

                canvas_text[text_length] = '\0';
            }

            if (IsKeyPressed(KEY_ENTER)) {

                if (text_length > 0) {

                    int r = 0;
                    int c = 0;

                    clear_zoom_backup();

                    draw_text(img, canvas_text,
                              text_x, text_y, 20,
                              BLACK, r, c);

                    cout << "Text added: " << canvas_text << "\n";
                }

                else {
                    cout << "No text entered\n";
                }

                text_input_active = false;
                text_mode = false;
            }
        }


        // ------------------------------------------
        // KEYBOARD
        // ------------------------------------------

        if (!text_mode && !text_input_active) {

            if (is_key_pressed('Q')) {

                close_display();
                break;
            }

            if (is_key_pressed('G')) {

                grey_image();

                cout << "Grayscale applied\n";
            }
        }


        // ------------------------------------------
        // MOUSE CLICK
        // ------------------------------------------

        if (is_mouse_left_pressed()) {

            Position pos = get_mouse_pos();

            cout << "Clicked at "
                 << pos.x << ", " << pos.y
                 << " after " << get_time()
                 << " seconds\n";


            // TEXT POSITION
            if (text_mode &&
                !text_input_active &&
                pos.y >= 70) {

                text_x = pos.x;
                text_y = pos.y;

                text_input_active = true;

                canvas_text[0] = '\0';
                text_length = 0;

                while (GetCharPressed() > 0) {}

                cout << "Text position selected. Type, then press Enter\n";
            }


            // TEXT BUTTON
            else if (pos.x >= 750 && pos.x < 850 &&
                     pos.y >= 0 && pos.y < 35) {

                text_mode = true;
                text_input_active = false;

                canvas_text[0] = '\0';
                text_length = 0;

                cout << "Text mode enabled\n";
            }
// FILTER BUTTON
else if (pos.x >= 900 && pos.x < 1000 &&
         pos.y >= 30 && pos.y < 65) {

    filters_menu_open = !filters_menu_open;

    stretch_menu_open = false;
    scale_menu_open = false;
    crop_menu_open = false;
    border_frame_menu_open = false;
    shape_menu_open = false;

    draw_toolbar();
}
// SHAPE BUTTON
            else if (pos.x >= 900 && pos.x < 1000 &&
                     pos.y >= 0 && pos.y < 35) {

                shape_menu_open = !shape_menu_open;

                stretch_menu_open = false;
                scale_menu_open = false;
                crop_menu_open = false;
                border_frame_menu_open = false;
                filters_menu_open = false;

                draw_toolbar();
            }


                      // FILTER OPTIONS
            else if (filters_menu_open) {

                // TINT
                if (pos.x >= 900 && pos.x < 1000 &&
                    pos.y >= 65 && pos.y < 95) {

                    tint_image(160, 190, 255);

                    cout << "Tint effect applied\n";
                }

                // RED
                else if (pos.x >= 900 && pos.x < 1000 &&
                         pos.y >= 95 && pos.y < 125) {

                    red_image();

                    cout << "Red effect applied\n";
                }

                // GREY
                else if (pos.x >= 900 && pos.x < 1000 &&
                         pos.y >= 125 && pos.y < 155) {

                    grey_image();

                    cout << "Grayscale effect applied\n";
                }

                else {
                    // Clicked outside the filter options
                    filters_menu_open = false;
                }

                filters_menu_open = false;

                draw_toolbar();
            }
            // SCALE BUTTON
            else if (pos.x >= 440 && pos.x < 520 &&
                     pos.y >= 0 && pos.y < 35) {

                scale_menu_open = !scale_menu_open;

                stretch_menu_open = false;
                crop_menu_open = false;
                border_frame_menu_open = false;
                shape_menu_open = false;
                filters_menu_open = false;

                draw_toolbar();
            }


            // CROP BUTTON
            else if (pos.x >= 520 && pos.x < 600 &&
                     pos.y >= 0 && pos.y < 35) {

                crop_menu_open = !crop_menu_open;

                stretch_menu_open = false;
                scale_menu_open = false;
                border_frame_menu_open = false;
                shape_menu_open = false;
                filters_menu_open = false;

                draw_toolbar();
            }


            // BORDER / FRAME BUTTON
            else if (pos.x >= 600 && pos.x < 750 &&
                     pos.y >= 0 && pos.y < 35) {

                border_frame_menu_open = !border_frame_menu_open;

                stretch_menu_open = false;
                scale_menu_open = false;
                crop_menu_open = false;
                shape_menu_open = false;
                filters_menu_open = false;

                draw_toolbar();
            }


            // STRETCH OPTIONS
            else if (stretch_menu_open &&
                     pos.y >= 35 && pos.y < 70) {

                bool reapply_frame = has_frame;

                if (has_frame) {
                    remove_frame();
                }

                int old_w = img.W;
                int old_h = img.H;

                clear_zoom_backup();

                if (pos.x >= 0 && pos.x < 100) {

                    change_font(1, img.W, img.H);

                    cout << "Selected ratio: 1:1\n";
                }

                else if (pos.x >= 100 && pos.x < 200) {

                    change_font(2, img.W, img.H);

                    cout << "Selected ratio: 4:3\n";
                }

                else if (pos.x >= 200 && pos.x < 300) {

                    change_font(3, img.W, img.H);

                    cout << "Selected ratio: 16:9\n";
                }

                else if (pos.x >= 300 && pos.x < 400) {

                    change_font(4, img.W, img.H);

                    cout << "Selected ratio: 3:2\n";
                }

                fill_new_area(old_w, old_h);

                apply_saved_border();

                if (reapply_frame) {

                    add_frame(current_frame_thickness,
                              frame_r, frame_g, frame_b);
                }

                stretch_menu_open = false;

                draw_toolbar();
            }
            // STRETCH BUTTON
else if (pos.x >= 350 && pos.x < 440 &&
         pos.y >= 0 && pos.y < 35) {

    stretch_menu_open = !stretch_menu_open;

    scale_menu_open = false;
    crop_menu_open = false;
    border_frame_menu_open = false;
    shape_menu_open = false;
    filters_menu_open = false;

    draw_toolbar();
}


            // SCALE OPTIONS
            else if (scale_menu_open &&
                     pos.y >= 35 && pos.y < 70) {

                if (pos.x >= 0 && pos.x < 100) {

                    scale_image(1.3);

                    cout << "Scale increased\n";
                }

                else if (pos.x >= 100 && pos.x < 200) {

                    scale_image(1.0 / 1.3);

                    cout << "Scale decreased\n";
                }

                scale_menu_open = false;

                draw_toolbar();
            }


            // CROP OPTIONS
            else if (crop_menu_open &&
                     pos.y >= 35 && pos.y < 70) {

                if (pos.x >= 0 && pos.x < 100) {

                    crop_image(1);

                    cout << "Crop LEFT applied\n";
                }

                else if (pos.x >= 100 && pos.x < 200) {

                    crop_image(2);

                    cout << "Crop RIGHT applied\n";
                }

                else if (pos.x >= 200 && pos.x < 300) {

                    crop_image(3);

                    cout << "Crop TOP applied\n";
                }

                else if (pos.x >= 300 && pos.x < 400) {

                    crop_image(4);

                    cout << "Crop DOWN applied\n";
                }

                crop_menu_open = false;

                draw_toolbar();
            }


            // BORDER / FRAME OPTIONS
            else if (border_frame_menu_open &&
                     pos.y >= 35 && pos.y < 70) {

                if (pos.x >= 0 && pos.x < 200) {

                    add_border(15,
                               brush_red,
                               brush_green,
                               brush_blue);

                    cout << "Border applied\n";
                }

                else if (pos.x >= 200 && pos.x < 400) {

                    add_frame(25,
                              brush_red,
                              brush_green,
                              brush_blue);

                    cout << "Frame applied\n";
                }

                border_frame_menu_open = false;

                draw_toolbar();
            }


            // --------------------------------------
            // SHAPE OPTIONS
            // --------------------------------------

            else if (shape_menu_open &&
                     pos.y >= 35 && pos.y < 70) {

                if (pos.x >= 0 && pos.x < 100) {

                    selected_shape = 0;

                    cout << "Brush selected\n";
                }

                else if (pos.x >= 100 && pos.x < 250) {

                    selected_shape = 1;

                    cout << "Rectangle selected\n";
                }

                else if (pos.x >= 250 && pos.x < 400) {

                    selected_shape = 2;

                    cout << "Circle selected\n";
                }

                else if (pos.x >= 400 && pos.x < 550) {

                    selected_shape = 3;

                    cout << "Triangle selected\n";
                }

                else if (pos.x >= 550 && pos.x < 700) {

                    selected_shape = 4;

                    cout << "Arc selected\n";
                }

                else if (pos.x >= 700 && pos.x < 850) {

                    selected_shape = 5;

                    cout << "Line selected\n";
                }

                shape_menu_open = false;

                draw_toolbar();
            }


            // --------------------------------------
            // SELECT BRUSH COLOR
            // --------------------------------------

            else if (pos.y >= 0 && pos.y < 35 &&
                     pos.x < 350) {

                if (pos.x < 50) {

                    brush_red = 0;
                    brush_green = 0;
                    brush_blue = 0;
                }

                else if (pos.x < 100) {

                    brush_red = 0;
                    brush_green = 255;
                    brush_blue = 0;
                }

                else if (pos.x < 150) {

                    brush_red = 0;
                    brush_green = 0;
                    brush_blue = 255;
                }

                else if (pos.x < 200) {

                    brush_red = 255;
                    brush_green = 165;
                    brush_blue = 0;
                }

                else if (pos.x < 250) {

                    brush_red = 255;
                    brush_green = 192;
                    brush_blue = 203;
                }

                else if (pos.x < 300) {

                    brush_red = 165;
                    brush_green = 42;
                    brush_blue = 42;
                }

                else if (pos.x < 350) {

                    brush_red = 255;
                    brush_green = 0;
                    brush_blue = 0;
                }
            }


            // --------------------------------------
            // START DRAWING A SHAPE
            // --------------------------------------

            else if (pos.y >= 70 &&
                     selected_shape != 0 &&
                     !text_mode &&
                     !text_input_active) {

                shape_start_x = pos.x;
                shape_start_y = pos.y;

                shape_end_x = pos.x;
                shape_end_y = pos.y;

                shape_backup = img;

                drawing_shape = true;
            }
        }


        // ------------------------------------------
        // SHAPE PREVIEW WHILE DRAGGING
        // ------------------------------------------

        if (drawing_shape &&
            IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {

            img = shape_backup;

            shape_end_x = GetMouseX();
            shape_end_y = GetMouseY();

            if (shape_end_y < 70) {
                shape_end_y = 70;
            }

            if (selected_shape == 1) {

                rectangle(img,
                          shape_start_x, shape_start_y,
                          shape_end_x, shape_end_y,
                          brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 2) {

                draw_circle(img,
                            shape_start_x, shape_start_y,
                            shape_end_x, shape_end_y,
                            brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 3) {

                triangle(img,
                         shape_start_x, shape_start_y,
                         shape_end_x, shape_end_y,
                         brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 4) {

                arc(img,
                    shape_start_x, shape_start_y,
                    shape_end_x, shape_end_y,
                    brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 5) {

                line(img,
                     shape_start_x, shape_start_y,
                     shape_end_x, shape_end_y,
                     brush_red, brush_green, brush_blue);
            }
        }


        // ------------------------------------------
        // FINISH SHAPE WHEN MOUSE IS RELEASED
        // ------------------------------------------

        if (drawing_shape &&
            IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {

            img = shape_backup;

            shape_end_x = GetMouseX();
            shape_end_y = GetMouseY();

            if (shape_end_y < 70) {
                shape_end_y = 70;
            }

            if (selected_shape == 1) {

                rectangle(img,
                          shape_start_x, shape_start_y,
                          shape_end_x, shape_end_y,
                          brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 2) {

                draw_circle(img,
                            shape_start_x, shape_start_y,
                            shape_end_x, shape_end_y,
                            brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 3) {

                triangle(img,
                         shape_start_x, shape_start_y,
                         shape_end_x, shape_end_y,
                         brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 4) {

                arc(img,
                    shape_start_x, shape_start_y,
                    shape_end_x, shape_end_y,
                    brush_red, brush_green, brush_blue);
            }

            else if (selected_shape == 5) {

                line(img,
                     shape_start_x, shape_start_y,
                     shape_end_x, shape_end_y,
                     brush_red, brush_green, brush_blue);
            }

            drawing_shape = false;

            clear_zoom_backup();

            cout << "Shape completed\n";
        }


        // ------------------------------------------
        // BRUSH DRAWING
        // ------------------------------------------

        if (is_mouse_left_down() &&
            !text_mode &&
            !text_input_active &&
            !drawing_shape &&
            selected_shape == 0) {

            Position pos = get_mouse_pos();

            if (pos.y >= 70) {

                clear_zoom_backup();

                int dy = -10;

                while (dy <= 10) {

                    int dx = -10;

                    while (dx <= 10) {

                        int px = pos.x + dx;
                        int py = pos.y + dy;

                        if (dx * dx + dy * dy <= 100) {

                            put_pixel(px, py,
                                      brush_red,
                                      brush_green,
                                      brush_blue);
                        }

                        dx++;
                    }

                    dy++;
                }
            }
        }
    }

    return 0;
}

/*
Build and run on Windows:
g++ paint.cpp helper.cpp -o paint_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./paint_app.exe
*/