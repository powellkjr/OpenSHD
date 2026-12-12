#include "wokwi-api.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { WIDTH = 160, HEIGHT = 112 };
static const float pi = 3.14159265359f;

typedef struct { float x, y, z; } vec_t;
typedef struct { float w, x, y, z; } quat_t;

typedef struct {
    uint8_t regs[128], cursor;
    bool pointer_pending, present, inertial;
} sensor_t;

typedef struct {
    sensor_t lsm, qmc;
    uint32_t pitch, roll, heading, scenario, fault;
    uint32_t elapsed, last_scenario;
    quat_t pose;
    bool have_pose;
    float shown_heading, shown_pitch, shown_roll;
    buffer_t display;
    uint32_t pixels[WIDTH * HEIGHT];
} imu_t;

static quat_t multiply(quat_t a, quat_t b) {
    return (quat_t){a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z, a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
                    a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x, a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};
}
static quat_t conjugate(quat_t q) { return (quat_t){q.w,-q.x,-q.y,-q.z}; }
static vec_t rotate(quat_t q, vec_t v) {
    quat_t r = multiply(multiply(q, (quat_t){0,v.x,v.y,v.z}), conjugate(q));
    return (vec_t){r.x,r.y,r.z};
}
static void put_vector(uint8_t *out, vec_t v, float counts) {
    const float values[] = {v.x, v.y, v.z};
    for (unsigned i = 0; i < 3; ++i) {
        const float raw = values[i] * counts;
        const uint16_t word = (uint16_t)(int16_t)lroundf(fmaxf(-32768, fminf(32767, raw)));
        out[2*i] = word & 255;
        out[2*i+1] = word >> 8;
    }
}

static void reset(sensor_t *sensor) {
    memset(sensor->regs, 0, sizeof(sensor->regs));
    sensor->regs[sensor->inertial ? 0x0f : 0x00] = sensor->inertial ? 0x6a : 0x80;
    if (sensor->inertial) sensor->regs[0x12] = 0x04;
}

static bool connect(void *context, uint32_t address, bool read) {
    (void)address;
    sensor_t *sensor = context;
    if (!read) sensor->pointer_pending = true;
    return sensor->present;
}
static void advance_cursor(sensor_t *sensor) {
    if (!sensor->inertial || (sensor->regs[0x12] & 4)) sensor->cursor = (sensor->cursor + 1) & 127;
}
static uint8_t read_byte(void *context) {
    sensor_t *sensor = context;
    const uint8_t value = sensor->regs[sensor->cursor];
    advance_cursor(sensor);
    return value;
}
static bool write_byte(void *context, uint8_t value) {
    sensor_t *sensor = context;
    if (sensor->pointer_pending) {
        sensor->cursor = value & 127;
        sensor->pointer_pending = false;
        return true;
    }
    const uint8_t reg = sensor->cursor;
    if (sensor->inertial && reg >= 0x10 && reg <= 0x12) {
        if (reg == 0x12 && (value & 1)) reset(sensor);
        else sensor->regs[reg] = value;
    }
    if (!sensor->inertial && (reg == 0x0a || reg == 0x0b || reg == 0x29)) {
        if (reg == 0x0b && (value & 0x80)) reset(sensor);
        else sensor->regs[reg] = value;
    }
    advance_cursor(sensor);
    return true;
}

static float slew(float current, float target, bool wrap) {
    float delta = target - current;
    if (wrap) delta = remainderf(delta, 360);
    return current + fmaxf(-1.2f, fminf(1.2f, delta));
}

static void sample(void *context) {
    imu_t *imu = context;
    const unsigned scenario = attr_read(imu->scenario);
    const unsigned fault = attr_read(imu->fault);
    imu->elapsed = scenario == imu->last_scenario ? imu->elapsed + 10 : 0;
    imu->last_scenario = scenario;
    const float time = imu->elapsed / 1000.f;
    float pitch = (int)attr_read(imu->pitch) - 90;
    const float roll = (int)attr_read(imu->roll) - 180;
    float heading = (float)attr_read(imu->heading);
    if (scenario == 1) pitch += 55 * sinf(2 * pi * time / 4);
    if (scenario == 2) heading += 45 * time;
    imu->shown_pitch = imu->have_pose ? slew(imu->shown_pitch, pitch, false) : pitch;
    imu->shown_roll = imu->have_pose ? slew(imu->shown_roll, roll, true) : roll;
    imu->shown_heading = imu->have_pose ? slew(imu->shown_heading, heading, true) : heading;
    imu->shown_heading = fmodf(imu->shown_heading + 360, 360);
    const float p = imu->shown_pitch * pi / 360, r = imu->shown_roll * pi / 360;
    const float h = -imu->shown_heading * pi / 360;
    const quat_t pose = multiply((quat_t){cosf(h),0,0,sinf(h)},
                                multiply((quat_t){cosf(p),sinf(p),0,0}, (quat_t){cosf(r),0,sinf(r),0}));
    const quat_t inv_pose = conjugate(pose);
    vec_t gyro = {0};
    if (imu->have_pose) {
        const quat_t delta = multiply(conjugate(imu->pose), pose);
        const float magnitude = sqrtf(delta.x*delta.x + delta.y*delta.y + delta.z*delta.z);
        if (magnitude > .00001f) {
            const float rate = 200 * atan2f(magnitude, fabsf(delta.w)) / magnitude;
            const float sign = delta.w < 0 ? -1 : 1;
            gyro = (vec_t){delta.x * rate * sign, delta.y * rate * sign, delta.z * rate * sign};
        }
    }
    imu->pose = pose;
    imu->have_pose = true;
    const unsigned phase = imu->elapsed % 3000;
    float g = 1;
    if (scenario == 3 && phase >= 100 && phase < 550 && (phase - 100) % 160 < 65) g = 1.9f;
    if (scenario == 4 && ((phase >= 100 && phase < 150) || (phase >= 290 && phase < 340))) g = 3.1f;
    if (scenario == 5 && phase >= 100 && phase < 360) g = phase < 300 ? .12f : 3.5f;
    const vec_t accel = rotate(inv_pose, (vec_t){0,0,g});
    const vec_t field = rotate(inv_pose, (vec_t){0,fault == 1 ? 170 : 35,-28});
    imu->lsm.present = fault != 3;
    imu->qmc.present = fault != 2;
    const bool acc_on = imu->lsm.regs[0x10] >> 4;
    const bool gyro_on = imu->lsm.regs[0x11] >> 4;
    const float accel_scale = (imu->lsm.regs[0x10] & 12) == 8 ? .000122f : .000061f;
    imu->lsm.regs[0x1e] = (acc_on ? 1 : 0) | (gyro_on ? 2 : 0);
    put_vector(&imu->lsm.regs[0x22], gyro, gyro_on ? 1 / (.00875f * pi/180) : 0);
    put_vector(&imu->lsm.regs[0x28], accel, acc_on ? 1 / accel_scale : 0);
    const bool mag_on = imu->qmc.regs[0x0a] & 3;
    const float ranges[] = {150.f, 25.f, 37.5f, 10.f};
    imu->qmc.regs[0x09] = !mag_on ? 0 : fault == 4 ? 3 : 1;
    put_vector(&imu->qmc.regs[0x01], field, mag_on ? ranges[(imu->qmc.regs[0x0b] >> 2) & 3] : 0);
}

static void line(imu_t *imu, int x, int y, int u, int v, uint32_t color) {
    const int steps = abs(u-x) > abs(v-y) ? abs(u-x) : abs(v-y);
    for (int i = 0; i <= steps; ++i) {
        const int px = steps ? x + (u-x)*i/steps : x;
        const int py = steps ? y + (v-y)*i/steps : y;
        if (px >= 0 && px < WIDTH && py >= 0 && py < HEIGHT) imu->pixels[py*WIDTH + px] = color;
    }
}

static void draw(void *context) {
    imu_t *imu = context;
    for (unsigned i = 0; i < WIDTH * HEIGHT; ++i) imu->pixels[i] = 0xff24180f;
    const vec_t axes[] = {{1,0,0}, {0,1,0}, {0,0,1}};
    const uint32_t colors[] = {0xff6156fc, 0xff6ce55b, 0xfff7ae69};
    for (unsigned i = 0; i < 3; ++i) {
        const vec_t a = rotate(imu->pose, axes[i]);
        const int x = (int)(38 + 25*a.x + 9*a.z), y = (int)(56 - 25*a.y + 12*a.z);
        line(imu, 38, 56, x, y, colors[i]);
        line(imu, x-1, y, x+1, y, colors[i]);
        line(imu, x, y-1, x, y+1, colors[i]);
    }
    for (unsigned i = 0; i < 360; i += 5) {
        const float angle = i*pi/180;
        const int outer_x = (int)(117 + 28*sinf(angle)), outer_y = (int)(56 - 28*cosf(angle));
        const int inner = i % 90 == 0 ? 23 : 27;
        line(imu, (int)(117 + inner*sinf(angle)), (int)(56 - inner*cosf(angle)), outer_x, outer_y, 0xff8d8172);
    }
    const unsigned fault = attr_read(imu->fault);
    if (fault == 0) {
        const float a = imu->shown_heading*pi/180;
        const int x = (int)(117 + 22*sinf(a)), y = (int)(56 - 22*cosf(a));
        for (int offset = -1; offset <= 1; ++offset) line(imu, 117+offset, 56, x+offset, y, 0xff4aa8ff);
    } else {
        line(imu, 103, 42, 131, 70, 0xff6156fc);
        line(imu, 131, 42, 103, 70, 0xff6156fc);
    }
    buffer_write(imu->display, 0, (uint8_t *)imu->pixels, sizeof(imu->pixels));
}

void chip_init(void) {
    imu_t *imu = calloc(1, sizeof(*imu));
    if (!imu) return;
    imu->pitch = attr_init("pitch", 90);
    imu->roll = attr_init("roll", 180);
    imu->heading = attr_init("heading", 0);
    imu->scenario = attr_init("scenario", 0);
    imu->fault = attr_init("fault", 0);
    imu->lsm.inertial = true;
    reset(&imu->lsm);
    reset(&imu->qmc);
    pin_init("VCC", INPUT);
    pin_init("GND", INPUT);
    const pin_t scl = pin_init("SCL", INPUT_PULLUP), sda = pin_init("SDA", INPUT_PULLUP);
    const i2c_config_t inertial = {.user_data = &imu->lsm, .address = 0x6a,
        .scl = scl, .sda = sda, .connect = connect, .read = read_byte, .write = write_byte};
    const i2c_config_t compass = {.user_data = &imu->qmc, .address = 0x1c,
        .scl = scl, .sda = sda, .connect = connect, .read = read_byte, .write = write_byte};
    i2c_init(&inertial);
    i2c_init(&compass);
    uint32_t width, height;
    imu->display = framebuffer_init(&width, &height);
    const timer_config_t physics = {.user_data = imu, .callback = sample};
    timer_start(timer_init(&physics), 10000, true);
    sample(imu);
    if (width == WIDTH && height == HEIGHT) {
        const timer_config_t render = {.user_data = imu, .callback = draw};
        timer_start(timer_init(&render), 33333, true);
        draw(imu);
    }
}
