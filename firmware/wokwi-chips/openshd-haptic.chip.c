#include "wokwi-api.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum {
    WIDTH = 236, HEIGHT = 148,
    STATUS = 0x00, MODE = 0x01, RTP = 0x02, LIBRARY = 0x03,
    WAVE_FIRST = 0x04, WAVE_LAST = 0x0b, GO = 0x0c,
    FEEDBACK = 0x1a, CONTROL2 = 0x1c, CONTROL3 = 0x1d, CONTROL5 = 0x1f,
    REG_COUNT = 0x23, DEVICE_ADDRESS = 0x5a
};

enum { INTERNAL = 0, RTP_MODE = 5, DIAGNOSTIC = 6, CALIBRATION = 7, STANDBY = 0x40 };
enum shape { QUIET, CLICK, DOUBLE, TRIPLE, ALERT, PULSE, HUM, RAMP_UP, RAMP_DOWN, HOLD };

typedef struct { uint8_t r, g, b, a; } rgba_t;
typedef struct { enum shape shape; float power; unsigned length; } effect_t;
typedef struct {
    uint8_t regs[REG_COUNT];
    unsigned reg, position, elapsed, procedure_ms;
    bool address_byte;
    effect_t effect;
    float speed, angle, wave;
    unsigned rpm;
    uint32_t rpm_attr;
    buffer_t display;
    rgba_t frame[WIDTH * HEIGHT];
} haptic_t;

static const float tau = 6.28318530717958647692f;

static float unit(float n) { return n < 0 ? 0 : n > 1 ? 1 : n; }

static void reset_registers(haptic_t *chip) {
    static const uint8_t defaults[REG_COUNT] = {
        [STATUS] = 0xe0, [MODE] = STANDBY, [LIBRARY] = 1, [WAVE_FIRST] = 1,
        [0x11] = 0x05, [0x12] = 0x19, [0x13] = 0xff, [0x14] = 0x19, [0x15] = 0xff,
        [0x16] = 0x3e, [0x17] = 0x8c, [0x18] = 0x0c, [0x19] = 0x6c,
        [FEEDBACK] = 0x36, [0x1b] = 0x93,
        [CONTROL2] = 0xf5, [CONTROL3] = 0xa0, [0x1e] = 0x20, [CONTROL5] = 0x80, [0x20] = 0x33
    };
    memcpy(chip->regs, defaults, sizeof(defaults));
    chip->position = chip->elapsed = chip->procedure_ms = 0;
    chip->effect = (effect_t){0};
}

static effect_t effect_for(unsigned id) {
    if (id >= 1 && id <= 9) {
        static const float strengths[] = {1.f, .6f, .3f};
        return (effect_t){CLICK, strengths[(id - 1) % 3], id >= 7 ? 100 : 65};
    }
    if (id == 10 || id == 11) return (effect_t){DOUBLE, id == 10 ? 1.f : .6f, 220};
    if (id == 12) return (effect_t){TRIPLE, 1, 320};
    if (id == 13 || id == 14) return (effect_t){HUM, id == 13 ? .6f : 1.f, 300};
    if (id == 15 || id == 16) return (effect_t){ALERT, 1, id == 15 ? 750 : 1000};
    if (id >= 17 && id <= 26) {
        static const float click_levels[] = {1, .8f, .6f, .3f, 1, .8f, .6f, 1, .8f, .6f};
        return (effect_t){CLICK, click_levels[id - 17], id >= 24 ? 45 : 65};
    }
    if (id >= 27 && id <= 46) {
        static const float double_levels[] = {1, .8f, .6f, .3f, 1, .8f, .6f, 1, .8f, .6f};
        return (effect_t){DOUBLE, double_levels[(id - 27) % 10], id < 37 ? 165 : 265};
    }
    if (id >= 47 && id <= 51) return (effect_t){HUM, 1 - .2f * (id - 47), 260};
    if (id >= 52 && id <= 57) return (effect_t){PULSE, id % 2 ? .6f : 1.f, 550};
    if (id >= 58 && id <= 69) {
        static const float transition_levels[] = {1, .8f, .6f, .4f, .2f, .1f};
        return (effect_t){id < 64 ? CLICK : HUM, transition_levels[(id - 58) % 6], id < 64 ? 55 : 350};
    }
    if (id >= 70 && id <= 117) {
        const unsigned band = (id - 70) % 12;
        const unsigned lengths[] = {620, 330, 150};
        const enum shape shape = ((id - 70) / 12) % 2 ? RAMP_UP : RAMP_DOWN;
        return (effect_t){shape, id >= 94 ? .5f : 1.f, lengths[(band % 6) / 2]};
    }
    if (id == 118) return (effect_t){HOLD, 1, 0};
    if (id >= 119 && id <= 123) return (effect_t){HUM, (124 - id) / 10.f, 420};
    return (effect_t){QUIET, 0, 5};
}

static void stop(haptic_t *chip) {
    chip->regs[GO] = 0;
    chip->procedure_ms = 0;
    chip->effect = (effect_t){0};
}

static void load_step(haptic_t *chip) {
    if (chip->position > WAVE_LAST) {
        stop(chip);
        return;
    }
    const uint8_t item = chip->regs[chip->position++];
    chip->elapsed = 0;
    if (item == 0) {
        stop(chip);
    } else if (item & 0x80) {
        chip->effect = (effect_t){QUIET, 0, (item & 0x7f) * 10U};
    } else {
        const unsigned library = chip->regs[LIBRARY] & 7;
        chip->effect = library != 0 && library != 6 ? effect_for(item) : (effect_t){QUIET, 0, 5};
    }
}

static void write_register(haptic_t *chip, unsigned reg, uint8_t value) {
    if (reg == STATUS || reg >= 0x21) return;
    if (reg == MODE) {
        if (value & 0x80) {
            reset_registers(chip);
            return;
        }
        const uint8_t next = value & 0x47;
        if (next != chip->regs[MODE]) stop(chip);
        chip->regs[MODE] = next;
    } else if (reg == GO) {
        if (!(value & 1)) {
            stop(chip);
        } else if (!(chip->regs[MODE] & STANDBY) && !chip->regs[GO]) {
            switch (chip->regs[MODE] & 7) {
                case INTERNAL:
                    chip->regs[GO] = 1;
                    chip->position = WAVE_FIRST;
                    load_step(chip);
                    break;
                case DIAGNOSTIC:
                case CALIBRATION:
                    chip->regs[GO] = 1;
                    chip->procedure_ms = 100;
                    break;
                default: break;
            }
        }
    } else {
        chip->regs[reg] = reg == LIBRARY ? value & 0x17 : value;
    }
}

static bool connect_bus(void *context, uint32_t address, bool read) {
    haptic_t *chip = context;
    if (address != DEVICE_ADDRESS) return false;
    chip->address_byte = !read;
    return true;
}

static bool write_bus(void *context, uint8_t value) {
    haptic_t *chip = context;
    if (chip->address_byte) {
        chip->reg = value;
        chip->address_byte = false;
    } else {
        write_register(chip, chip->reg, value);
        chip->reg = (chip->reg + 1) & 0xff;
    }
    return true;
}

static uint8_t read_bus(void *context) {
    haptic_t *chip = context;
    const unsigned reg = chip->reg;
    chip->reg = (reg + 1) & 0xff;
    return reg < REG_COUNT ? chip->regs[reg] : 0;
}

static float drive(const haptic_t *chip) {
    if ((chip->regs[MODE] & STANDBY) || (chip->regs[LIBRARY] & 0x10)) return 0;
    if ((chip->regs[MODE] & 7) == RTP_MODE) {
        const int value = chip->regs[RTP];
        if (!(chip->regs[CONTROL3] & 8)) return (value < 128 ? value : value - 256) / 127.f;
        if (chip->regs[CONTROL2] & 0x80) return (value - 128) / 127.f;
        return value / 255.f;
    }
    if ((chip->regs[MODE] & 7) != INTERNAL || !chip->regs[GO]) return 0;
    const effect_t fx = chip->effect;
    const unsigned t = chip->elapsed;
    switch (fx.shape) {
        case QUIET: return 0;
        case DOUBLE:
            return t < (fx.length < 200 ? 45U : 65U) || t >= fx.length - 70 ? fx.power : 0;
        case TRIPLE: return t % 110 < 65 ? fx.power : 0;
        case ALERT: return t % 250 < 155 ? fx.power : 0;
        case PULSE: return t < 65 ? fx.power : t >= 145 && t < 220 ? fx.power * .7f : 0;
        case RAMP_UP: return fx.power * t / fx.length;
        case RAMP_DOWN: return fx.power * (1 - (float)t / fx.length);
        case CLICK:
        case HUM:
        case HOLD:
            return fx.power;
    }
    return 0;
}

static void advance_motor(void *context) {
    haptic_t *chip = context;
    if (chip->procedure_ms) {
        chip->procedure_ms -= 5;
        if (!chip->procedure_ms) stop(chip);
    } else if (chip->regs[GO] && chip->effect.shape != HOLD) {
        chip->elapsed += 5;
        // Wait registers can encode zero time. A sequencer pass has at most eight entries.
        while (chip->regs[GO] && chip->effect.shape != HOLD && chip->elapsed >= chip->effect.length) {
            const unsigned excess = chip->elapsed - chip->effect.length;
            load_step(chip);
            chip->elapsed = excess;
        }
    }

    const float signal = drive(chip);
    const float target = unit(signal);
    const bool coasting = (chip->regs[MODE] & STANDBY) || (chip->regs[LIBRARY] & 0x10) ||
                          ((chip->regs[FEEDBACK] >> 4) & 7) == 7;
    const float time_ms = target >= chip->speed ? 55 : coasting ? 125 : signal < 0 ? 12 : 26;
    chip->speed += (target - chip->speed) * 5 / (time_ms + 5);
    if (chip->speed < .005f && target == 0) chip->speed = 0;

    // Use physical RPM for the speed estimate. Slow the display rotor by a factor of 64.
    chip->angle += tau * chip->rpm * chip->speed / (60.f * 64.f * 200.f);
    if (chip->angle >= tau) chip->angle -= tau;
    chip->wave += (.5f + 2.8f * chip->speed) / 200;
    if (chip->wave >= 1) chip->wave -= 1;
}

static void pixel(haptic_t *chip, int x, int y, rgba_t color) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT || !color.a) return;
    rgba_t *old = &chip->frame[y * WIDTH + x];
    if (color.a == 255 || old->a == 0) {
        *old = color;
        return;
    }
    const unsigned remain = old->a * (255 - color.a) / 255;
    const unsigned alpha = color.a + remain;
    *old = (rgba_t){
        (old->r * remain + color.r * color.a) / alpha,
        (old->g * remain + color.g * color.a) / alpha,
        (old->b * remain + color.b * color.a) / alpha,
        alpha
    };
}

static void rect(haptic_t *chip, int x, int y, int width, int height, rgba_t color) {
    for (int j = y; j < y + height; ++j) {
        for (int i = x; i < x + width; ++i) pixel(chip, i, j, color);
    }
}

static void circle(haptic_t *chip, float x, float y, float outer, float inner, rgba_t color) {
    for (int j = (int)(y - outer - 1); j <= (int)(y + outer + 1); ++j) {
        for (int i = (int)(x - outer - 1); i <= (int)(x + outer + 1); ++i) {
            const float dx = i + .5f - x, dy = j + .5f - y;
            const float distance = sqrtf(dx * dx + dy * dy);
            const float edge = inner ? fminf(outer - distance, distance - inner) : outer - distance;
            rgba_t dot = color;
            dot.a = (uint8_t)(unit(edge + .5f) * color.a);
            pixel(chip, i, j, dot);
        }
    }
}

static void trace(haptic_t *chip, float x, float y, float end_x, float end_y, float radius, rgba_t color) {
    const float vx = end_x - x, vy = end_y - y;
    const float length2 = vx * vx + vy * vy;
    for (int j = (int)(fminf(y, end_y) - radius - 1); j <= (int)(fmaxf(y, end_y) + radius + 1); ++j) {
        for (int i = (int)(fminf(x, end_x) - radius - 1); i <= (int)(fmaxf(x, end_x) + radius + 1); ++i) {
            const float px = i + .5f - x, py = j + .5f - y;
            const float fraction = length2 ? unit((px * vx + py * vy) / length2) : 0;
            const float dx = px - fraction * vx, dy = py - fraction * vy;
            rgba_t dot = color;
            dot.a = (uint8_t)(unit(radius + .5f - sqrtf(dx * dx + dy * dy)) * color.a);
            pixel(chip, i, j, dot);
        }
    }
}

#define RGBA(r, g, b) ((rgba_t){r, g, b, 255})

static void text(haptic_t *chip, int x, int y, const char *message, rgba_t color) {
    static const uint8_t glyphs[26][7] = {
        ['G'-'A'] = {14, 17, 16, 23, 17, 17, 14}, ['H'-'A'] = {17, 17, 17, 31, 17, 17, 17},
        ['I'-'A'] = {14, 4, 4, 4, 4, 4, 14}, ['L'-'A'] = {16, 16, 16, 16, 16, 16, 31},
        ['M'-'A'] = {17, 27, 21, 17, 17, 17, 17}, ['O'-'A'] = {14, 17, 17, 17, 17, 17, 14},
        ['P'-'A'] = {30, 17, 17, 30, 16, 16, 16}, ['S'-'A'] = {15, 16, 16, 14, 1, 1, 30},
        ['T'-'A'] = {31, 4, 4, 4, 4, 4, 4}, ['U'-'A'] = {17, 17, 17, 17, 17, 17, 14},
        ['W'-'A'] = {17, 17, 17, 21, 21, 27, 17},
        ['D'-'A'] = {30, 17, 17, 17, 17, 17, 30}, ['E'-'A'] = {31, 16, 16, 30, 16, 16, 31}
    };
    for (; *message; ++message, x += 6) {
        if (*message < 'A' || *message > 'Z') continue;
        const uint8_t *glyph = glyphs[*message - 'A'];
        for (int j = 0; j < 7; ++j)
            for (int i = 0; i < 5; ++i)
                if (glyph[j] & (1U << (4 - i))) pixel(chip, x + i, y + j, color);
    }
}

static void draw_board(haptic_t *chip) {
    const rgba_t brass = RGBA(204, 173, 105), copper = RGBA(51, 125, 99);
    rect(chip, 8, 28, 74, 91, RGBA(13, 47, 40));
    rect(chip, 9, 29, 72, 88, RGBA(23, 81, 62));
    rect(chip, 10, 30, 70, 1, RGBA(102, 175, 143));
    circle(chip, 18, 39, 4.5f, 2.9f, brass);
    circle(chip, 72, 107, 4.5f, 2.9f, brass);
    for (int i = 0; i < 4; ++i) {
        const int y = 54 + 11 * i;
        circle(chip, 17, y + 1, 3.4f, 1.2f, brass);
        trace(chip, 21, y + 1, 30, y + 1, 1, copper);
        trace(chip, 30, y + 1, 40, 66 + 4 * i, 1, copper);
        rect(chip, 37, 65 + 4 * i, 6, 2, RGBA(196, 200, 199));
        rect(chip, 58, 65 + 4 * i, 5, 2, RGBA(196, 200, 199));
    }
    rect(chip, 42, 61, 17, 24, RGBA(26, 32, 33));
    rect(chip, 44, 63, 13, 1, RGBA(74, 82, 82));
    circle(chip, 46, 66, 1.2f, 0, RGBA(157, 168, 161));
    rect(chip, 69, 66, 8, 5, brass);
    rect(chip, 69, 76, 8, 5, brass);
}

static void draw_frame(void *context) {
    haptic_t *chip = context;
    const unsigned rpm = attr_read(chip->rpm_attr);
    chip->rpm = rpm < 1000 ? 1000 : rpm > 30000 ? 30000 : rpm;
    memset(chip->frame, 0, sizeof(chip->frame));

    const float intensity = unit(chip->speed * chip->rpm / 12000.f);
    const float x = 157 + sinf(chip->angle) * 4 * intensity;
    const float y = 72 + cosf(chip->angle) * 2.4f * intensity;
    if (intensity > .01f) {
        for (unsigned i = 0; i < 3; ++i) {
            float progress = chip->wave + i / 3.f;
            if (progress >= 1) progress -= 1;
            const float radius = 32 + 24 * progress;
            const rgba_t wave = {101, 210, 255, (uint8_t)(210 * (1 - progress) * intensity)};
            circle(chip, x, y, radius, radius - 1.5f, wave);
        }
    }
    trace(chip, 75, 68, 109, 64, 1.2f, RGBA(218, 79, 65));
    trace(chip, 75, 79, 110, 83, 1.2f, RGBA(70, 77, 85));
    trace(chip, 109, 64, x - 24, y - 10, 1.2f, RGBA(218, 79, 65));
    trace(chip, 110, 83, x - 25, y + 8, 1.2f, RGBA(70, 77, 85));
    draw_board(chip);
    circle(chip, x, y, 28, 0, RGBA(137, 150, 162));
    circle(chip, x, y, 26.5f, 24.5f, RGBA(207, 217, 223));
    circle(chip, x, y, 23.8f, 0, RGBA(26, 37, 49));
    circle(chip, x, y, 20.5f, 19.5f, RGBA(48, 63, 77));
    const float wx = x + 12 * cosf(chip->angle), wy = y + 12 * sinf(chip->angle);
    trace(chip, x, y, wx, wy, 5.3f, RGBA(168, 113, 42));
    circle(chip, wx, wy, 7.2f, 0, RGBA(229, 178, 82));
    circle(chip, wx, wy, 5.8f, 4.8f, RGBA(248, 207, 111));
    circle(chip, x, y, 3.5f, 0, RGBA(156, 170, 180));

    const unsigned stage = intensity < .02f ? 0 : intensity < .34f ? 1 : intensity < .68f ? 2 : 3;
    static const rgba_t status_colors[] = {
        {155, 168, 177, 255}, {121, 209, 176, 255}, {249, 194, 94, 255}, {255, 124, 93, 255}
    };
    static const char *labels[] = {"STOPPED", "LOW", "MEDIUM", "HIGH"};
    rect(chip, 101, 127, 112, 18, RGBA(23, 33, 43));
    circle(chip, 110, 136, 3, 0, status_colors[stage]);
    text(chip, 118, 133, labels[stage], status_colors[stage]);
    rect(chip, 165, 135, 40, 3, RGBA(62, 76, 88));
    rect(chip, 165, 135, (int)(40 * intensity + .5f), 3, status_colors[stage]);
    buffer_write(chip->display, 0, (uint8_t *)chip->frame, sizeof(chip->frame));
}

void chip_init(void) {
    haptic_t *chip = calloc(1, sizeof(*chip));
    if (!chip) return;
    uint32_t width, height;
    chip->display = framebuffer_init(&width, &height);
    if (width != WIDTH || height != HEIGHT) return;
    chip->rpm_attr = attr_init("ratedRpm", 12000);
    reset_registers(chip);
    pin_init("VCC", INPUT);
    pin_init("GND", INPUT);
    const i2c_config_t bus = {
        .user_data = chip, .address = DEVICE_ADDRESS,
        .scl = pin_init("SCL", INPUT_PULLUP), .sda = pin_init("SDA", INPUT_PULLUP),
        .connect = connect_bus, .read = read_bus, .write = write_bus
    };
    i2c_init(&bus);
    const timer_config_t physics = {.user_data = chip, .callback = advance_motor};
    const timer_config_t rendering = {.user_data = chip, .callback = draw_frame};
    timer_start(timer_init(&physics), 5000, true);
    timer_start(timer_init(&rendering), 33333, true);
    draw_frame(chip);
}
