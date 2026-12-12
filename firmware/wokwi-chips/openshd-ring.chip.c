#include "wokwi-api.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum {
    FRAME_SIZE = 192,
    ANGLE_SAMPLES = 512,
    MAX_LEDS = 64,
    BITS_PER_LED = 24,
    RESET_NS = 50000
};

enum ring_mode { RAW_LEDS, SOLID_SEGMENTS, BLENDED_DIFFUSER };

static const float full_turn = 6.28318530717958647692f;

typedef struct { uint8_t r, g, b; } rgb_t;
typedef struct { uint8_t r, g, b, a; } rgba_t;

typedef struct {
    uint16_t sample;
    uint8_t band_alpha;
    uint8_t dot_alpha;
} mapping_t;

typedef struct {
    uint32_t count, inner, outer, rotation, clockwise, diffusion, mode;
} view_t;

typedef struct {
    uint32_t count, inner, outer, rotation, clockwise, diffusion, mode;
} attributes_t;

typedef struct {
    buffer_t display;
    timer_t reset_timer;
    attributes_t attrs;
    view_t view;
    bool mapped;
    mapping_t map[FRAME_SIZE * FRAME_SIZE];
    rgba_t frame[FRAME_SIZE * FRAME_SIZE];
    rgb_t displayed[MAX_LEDS];
    rgb_t pending[MAX_LEDS];
    uint32_t bits, word;
    uint64_t rise, fall;
    bool high, have_fall, reset_armed, malformed;
} ring_t;

static unsigned bound(unsigned value, unsigned min, unsigned max) {
    return value < min ? min : value > max ? max : value;
}

static float unit(float value) {
    return value < 0 ? 0 : value > 1 ? 1 : value;
}

static view_t read_view(const ring_t *ring) {
    const attributes_t a = ring->attrs;
    const uint32_t outer = bound(attr_read(a.outer), 8, FRAME_SIZE - 4);
    return (view_t) {
        .count = bound(attr_read(a.count), 1, MAX_LEDS),
        .inner = bound(attr_read(a.inner), 0, outer - 4),
        .outer = outer,
        .rotation = attr_read(a.rotation) % 360,
        .clockwise = bound(attr_read(a.clockwise), 0, 1),
        .diffusion = bound(attr_read(a.diffusion), 0, 100),
        .mode = bound(attr_read(a.mode), RAW_LEDS, BLENDED_DIFFUSER)
    };
}

static void map_geometry(ring_t *ring) {
    const view_t v = ring->view;
    const float inner = v.inner / 2.f;
    const float outer = v.outer / 2.f;
    const float center_radius = (inner + outer) / 2;
    const float spacing = full_turn * center_radius / v.count;
    const float dot_radius = fminf((outer - inner) * 0.39f, spacing * 0.33f);
    const float offset = v.rotation / 360.f;
    const float direction = v.clockwise ? 1 : -1;
    float led_x[MAX_LEDS], led_y[MAX_LEDS];
    for (unsigned i = 0; i < v.count; ++i) {
        const float angle = full_turn * (offset + direction * i / v.count);
        led_x[i] = center_radius * sinf(angle);
        led_y[i] = -center_radius * cosf(angle);
    }

    for (unsigned y = 0; y < FRAME_SIZE; ++y) {
        for (unsigned x = 0; x < FRAME_SIZE; ++x) {
            mapping_t *pixel = &ring->map[y * FRAME_SIZE + x];
            *pixel = (mapping_t){0};
            const float dx = x + 0.5f - FRAME_SIZE / 2;
            const float dy = y + 0.5f - FRAME_SIZE / 2;
            const float radius = sqrtf(dx * dx + dy * dy);
            const float inner_alpha = inner == 0 ? 1 : radius - inner + 0.5f;
            const float band_alpha = unit(fminf(inner_alpha, outer - radius + 0.5f));
            if (band_alpha == 0) continue;

            float angle = atan2f(dx, -dy) / full_turn;
            if (angle < 0) angle += 1;
            angle = direction * (angle - offset);
            if (angle < 0) angle += 1;
            pixel->band_alpha = (uint8_t)(band_alpha * 255 + 0.5f);
            pixel->sample = (unsigned)(angle * ANGLE_SAMPLES + 0.5f) % ANGLE_SAMPLES;

            const unsigned nearest = (unsigned)(angle * v.count + 0.5f) % v.count;
            const float ox = dx - led_x[nearest];
            const float oy = dy - led_y[nearest];
            const float dot_alpha = unit(dot_radius + 0.5f - sqrtf(ox * ox + oy * oy));
            pixel->dot_alpha = (uint8_t)(dot_alpha * 255 + 0.5f);
        }
    }
    ring->mapped = true;
}

static uint8_t mix(uint8_t a, uint8_t b, float amount) {
    return (uint8_t)(a + (b - a) * amount + 0.5f);
}

static void render(ring_t *ring) {
    const view_t v = ring->view;
    rgb_t samples[ANGLE_SAMPLES];
    for (unsigned i = 0; i < ANGLE_SAMPLES; ++i) {
        const float position = i * v.count / (float)ANGLE_SAMPLES;
        const unsigned left = (unsigned)position;
        const float fraction = position - left;
        const rgb_t a = ring->displayed[left];
        const rgb_t b = ring->displayed[(left + 1) % v.count];
        if (v.mode == BLENDED_DIFFUSER && v.diffusion != 0) {
            const float width = v.diffusion / 100.f;
            const float amount = unit((fraction - (1 - width) / 2) / width);
            samples[i] = (rgb_t){mix(a.r, b.r, amount), mix(a.g, b.g, amount), mix(a.b, b.b, amount)};
        } else {
            samples[i] = fraction < 0.5f ? a : b;
        }
    }
    for (unsigned i = 0; i < FRAME_SIZE * FRAME_SIZE; ++i) {
        const mapping_t map = ring->map[i];
        const rgb_t color = samples[map.sample];
        const uint8_t alpha = v.mode == RAW_LEDS ? map.dot_alpha : map.band_alpha;
        ring->frame[i] = alpha ? (rgba_t){color.r, color.g, color.b, alpha} : (rgba_t){0};
    }
    buffer_write(ring->display, 0, (uint8_t *)ring->frame, sizeof(ring->frame));
}

static void update_display(ring_t *ring, bool colors_changed) {
    const view_t next = read_view(ring);
    const bool remap = !ring->mapped || next.count != ring->view.count ||
        next.inner != ring->view.inner || next.outer != ring->view.outer ||
        next.rotation != ring->view.rotation || next.clockwise != ring->view.clockwise;
    if (!remap && !colors_changed && next.mode == ring->view.mode && next.diffusion == ring->view.diffusion) return;
    ring->view = next;
    if (remap) map_geometry(ring);
    render(ring);
}

static void refresh_controls(void *context) {
    update_display(context, false);
}

static void latch(ring_t *ring) {
    const unsigned count = ring->bits / BITS_PER_LED;
    if (!ring->malformed && count != 0) {
        const size_t bytes = count * sizeof(rgb_t);
        if (memcmp(ring->displayed, ring->pending, bytes) != 0) {
            memcpy(ring->displayed, ring->pending, bytes);
            update_display(ring, true);
        }
    }
    ring->bits = 0;
    ring->word = 0;
    ring->malformed = false;
    ring->have_fall = false;
}

static void arm_reset(ring_t *ring, uint64_t remaining_ns) {
    ring->reset_armed = true;
    timer_start(ring->reset_timer, (remaining_ns + 999) / 1000, false);
}

static void check_reset(void *context) {
    ring_t *ring = context;
    ring->reset_armed = false;
    if (ring->high || !ring->have_fall) return;
    const uint64_t low_ns = get_sim_nanos() - ring->fall;
    if (low_ns >= RESET_NS) latch(ring);
    else arm_reset(ring, RESET_NS - low_ns);
}

static void data_edge(void *context, pin_t pin, uint32_t value) {
    (void)pin;
    ring_t *ring = context;
    const uint64_t now = get_sim_nanos();
    if (value == HIGH) {
        if (ring->have_fall && now - ring->fall >= RESET_NS) {
            latch(ring);
        } else if (ring->have_fall) {
            const uint64_t period_ns = now - ring->rise;
            if (period_ns < 800 || period_ns > 1800) ring->malformed = true;
        }
        ring->rise = now;
        ring->high = true;
        return;
    }
    if (!ring->high) return;
    ring->high = false;
    const uint64_t high_ns = now - ring->rise;
    if (high_ns < 150 || high_ns > 1100) ring->malformed = true;
    if (!ring->malformed && ring->bits < MAX_LEDS * BITS_PER_LED) {
        ring->word = (ring->word << 1) | (high_ns >= 550);
        if (++ring->bits % BITS_PER_LED == 0) {
            // WS2812 transmits green, red and blue bytes, MSB first.
            ring->pending[ring->bits / BITS_PER_LED - 1] = (rgb_t){
                (uint8_t)(ring->word >> 8), (uint8_t)(ring->word >> 16), (uint8_t)ring->word
            };
            ring->word = 0;
        }
    }
    ring->fall = now;
    ring->have_fall = true;
    if (!ring->reset_armed) arm_reset(ring, RESET_NS);
}

void chip_init(void) {
    ring_t *ring = calloc(1, sizeof(*ring));
    if (!ring) return;
    uint32_t width, height;
    ring->display = framebuffer_init(&width, &height);
    if (width != FRAME_SIZE || height != FRAME_SIZE) return;

    ring->attrs = (attributes_t){
        .count = attr_init("ledCount", 16),
        .inner = attr_init("innerDiameter", 116),
        .outer = attr_init("outerDiameter", 172),
        .rotation = attr_init("rotation", 0),
        .clockwise = attr_init("clockwise", 1),
        .diffusion = attr_init("diffusion", 100),
        .mode = attr_init("mode", BLENDED_DIFFUSER)
    };
    pin_init("VCC", INPUT);
    pin_init("GND", INPUT);
    const pin_t din = pin_init("DIN", INPUT_PULLDOWN);
    const timer_config_t reset = {.user_data = ring, .callback = check_reset};
    ring->reset_timer = timer_init(&reset);
    const pin_watch_config_t edges = {.user_data = ring, .edge = BOTH, .pin_change = data_edge};
    pin_watch(din, &edges);

    const timer_config_t controls = {.user_data = ring, .callback = refresh_controls};
    timer_start(timer_init(&controls), 40000, true);
    update_display(ring, true);
}
