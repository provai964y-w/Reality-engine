#ifndef REALITY_VIEWPORT_H
#define REALITY_VIEWPORT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RealityControlState {
    float rotation_speed;
    float cube_scale;
    float bg_color[3];
    float cube_color[3];
    int wire_mode;
} RealityControlState;

void reality_init(int width, int height);
void reality_resize(int width, int height);
void reality_render_frame(float delta_time, RealityControlState* io_state);
void reality_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
