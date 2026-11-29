#include "reality_viewport.h"
#include "../third_party/imgui/imgui.h"
#include "../third_party/imgui/backends/imgui_impl_opengl3.h"
#include <GLES3/gl3.h>
#include <cmath>
#include <cstring>

namespace {
struct State {
    int width = 1280;
    int height = 720;
    float angle = 0.0f;
    GLuint program = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    bool initialized = false;
    RealityControlState controls = {
        1.2f,
        1.0f,
        {0.06f, 0.08f, 0.07f},
        {0.10f, 0.85f, 0.35f},
        0
    };
};

State g_state;

const char* kVertexShader = R"(#version 300 es
precision mediump float;

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 uMVP;
uniform mat4 uModel;

out vec3 vNormal;

void main() {
    vNormal = normalize(mat3(uModel) * aNormal);
    gl_Position = uMVP * vec4(aPos, 1.0);
}
)";

const char* kFragmentShader = R"(#version 300 es
precision mediump float;

in vec3 vNormal;
uniform vec3 uColor;

out vec4 FragColor;

void main() {
    vec3 lightDir = normalize(vec3(0.55, 0.75, 0.65));
    float diff = max(dot(normalize(vNormal), lightDir), 0.25);
    FragColor = vec4(uColor * diff, 1.0);
}
)";

void make_perspective(float fov_rad, float aspect, float near_z, float far_z, float* out) {
    std::memset(out, 0, sizeof(float) * 16);
    float f = 1.0f / std::tan(fov_rad * 0.5f);
    out[0] = f / aspect;
    out[5] = f;
    out[10] = (far_z + near_z) / (near_z - far_z);
    out[11] = -1.0f;
    out[14] = (2.0f * far_z * near_z) / (near_z - far_z);
}

void make_model_matrix(float scale, float yaw, float pitch, float* out) {
    float cy = std::cos(yaw), sy = std::sin(yaw);
    float cp = std::cos(pitch), sp = std::sin(pitch);

    out[0] = cy * scale;
    out[1] = 0.0f;
    out[2] = -sy * scale;
    out[3] = 0.0f;

    out[4] = sy * sp * scale;
    out[5] = cp * scale;
    out[6] = cy * sp * scale;
    out[7] = 0.0f;

    out[8] = sy * cp * scale;
    out[9] = -sp * scale;
    out[10] = cy * cp * scale;
    out[11] = 0.0f;

    out[12] = 0.0f;
    out[13] = 0.0f;
    out[14] = -3.8f;
    out[15] = 1.0f;
}

void multiply_mat4(const float* a, const float* b, float* out) {
    float temp[16];
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            temp[col * 4 + row] =
                a[0 * 4 + row] * b[col * 4 + 0] +
                a[1 * 4 + row] * b[col * 4 + 1] +
                a[2 * 4 + row] * b[col * 4 + 2] +
                a[3 * 4 + row] * b[col * 4 + 3];
        }
    }
    std::memcpy(out, temp, sizeof(float) * 16);
}

GLuint compile_shader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    return s;
}

void init_cube_mesh() {
    const float vertices[] = {
        -0.6f, -0.6f,  0.6f,  0.0f,  0.0f,  1.0f,
         0.6f, -0.6f,  0.6f,  0.0f,  0.0f,  1.0f,
         0.6f,  0.6f,  0.6f,  0.0f,  0.0f,  1.0f,
        -0.6f,  0.6f,  0.6f,  0.0f,  0.0f,  1.0f,

        -0.6f, -0.6f, -0.6f,  0.0f,  0.0f, -1.0f,
        -0.6f,  0.6f, -0.6f,  0.0f,  0.0f, -1.0f,
         0.6f,  0.6f, -0.6f,  0.0f,  0.0f, -1.0f,
         0.6f, -0.6f, -0.6f,  0.0f,  0.0f, -1.0f,

        -0.6f,  0.6f, -0.6f,  0.0f,  1.0f,  0.0f,
        -0.6f,  0.6f,  0.6f,  0.0f,  1.0f,  0.0f,
         0.6f,  0.6f,  0.6f,  0.0f,  1.0f,  0.0f,
         0.6f,  0.6f, -0.6f,  0.0f,  1.0f,  0.0f,

        -0.6f, -0.6f, -0.6f,  0.0f, -1.0f,  0.0f,
         0.6f, -0.6f, -0.6f,  0.0f, -1.0f,  0.0f,
         0.6f, -0.6f,  0.6f,  0.0f, -1.0f,  0.0f,
        -0.6f, -0.6f,  0.6f,  0.0f, -1.0f,  0.0f,

         0.6f, -0.6f, -0.6f,  1.0f,  0.0f,  0.0f,
         0.6f,  0.6f, -0.6f,  1.0f,  0.0f,  0.0f,
         0.6f,  0.6f,  0.6f,  1.0f,  0.0f,  0.0f,
         0.6f, -0.6f,  0.6f,  1.0f,  0.0f,  0.0f,

        -0.6f, -0.6f, -0.6f, -1.0f,  0.0f,  0.0f,
        -0.6f, -0.6f,  0.6f, -1.0f,  0.0f,  0.0f,
        -0.6f,  0.6f,  0.6f, -1.0f,  0.0f,  0.0f,
        -0.6f,  0.6f, -0.6f, -1.0f,  0.0f,  0.0f
    };

    const GLuint indices[] = {
         0,  1,  2,   2,  3,  0,
         4,  5,  6,   6,  7,  4,
         8,  9, 10,  10, 11,  8,
        12, 13, 14,  14, 15, 12,
        16, 17, 18,  18, 19, 16,
        20, 21, 22,  22, 23, 20
    };

    glGenVertexArrays(1, &g_state.vao);
    glGenBuffers(1, &g_state.vbo);
    glGenBuffers(1, &g_state.ebo);

    glBindVertexArray(g_state.vao);

    glBindBuffer(GL_ARRAY_BUFFER, g_state.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_state.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

    glBindVertexArray(0);
}

void draw_control_panel() {
    ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f), ImGuiCond_FirstUseEver);

    ImGui::Begin("3D Viewport Controls");
    ImGui::SliderFloat("Rotation Speed", &g_state.controls.rotation_speed, 0.0f, 6.0f);
    ImGui::SliderFloat("Cube Scale", &g_state.controls.cube_scale, 0.2f, 2.5f);
    ImGui::ColorEdit3("Cube Color", g_state.controls.cube_color);
    ImGui::ColorEdit3("BG Color", g_state.controls.bg_color);

    bool wire = (g_state.controls.wire_mode != 0);
    if (ImGui::Checkbox("Line Mode", &wire)) {
        g_state.controls.wire_mode = wire ? 1 : 0;
    }

    ImGui::Separator();
    ImGui::Text("Viewport: %dx%d", g_state.width, g_state.height);
    ImGui::End();
}
} // namespace

void reality_init(int width, int height) {
    if (g_state.initialized) {
        reality_resize(width, height);
        return;
    }

    g_state.width = (width > 0) ? width : 1280;
    g_state.height = (height > 0) ? height : 720;

    GLuint vs = compile_shader(GL_VERTEX_SHADER, kVertexShader);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, kFragmentShader);
    g_state.program = glCreateProgram();
    glAttachShader(g_state.program, vs);
    glAttachShader(g_state.program, fs);
    glLinkProgram(g_state.program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    init_cube_mesh();
    glEnable(GL_DEPTH_TEST);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2((float)g_state.width, (float)g_state.height);

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.03f, 0.05f, 0.04f, 0.90f);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.10f, 0.95f, 0.35f, 1.0f);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.10f, 0.85f, 0.35f, 1.0f);

    ImGui_ImplOpenGL3_Init("#version 300 es");
    g_state.initialized = true;
}

void reality_resize(int width, int height) {
    g_state.width = (width > 0) ? width : 1;
    g_state.height = (height > 0) ? height : 1;
    glViewport(0, 0, g_state.width, g_state.height);

    if (g_state.initialized) {
        ImGui::GetIO().DisplaySize = ImVec2((float)g_state.width, (float)g_state.height);
    }
}

void reality_render_frame(float delta_time, RealityControlState* io_state) {
    if (!g_state.initialized) {
        reality_init(g_state.width, g_state.height);
    }

    if (io_state != nullptr) {
        g_state.controls = *io_state;
    }

    g_state.angle += g_state.controls.rotation_speed * ((delta_time > 0.0f) ? delta_time : 0.016f);

    glViewport(0, 0, g_state.width, g_state.height);
    glClearColor(
        g_state.controls.bg_color[0],
        g_state.controls.bg_color[1],
        g_state.controls.bg_color[2],
        1.0f
    );
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(g_state.program);
    float proj[16], model[16], mvp[16];
    float aspect = (float)g_state.width / (float)g_state.height;
    make_perspective(0.785398f, aspect, 0.1f, 100.0f, proj);
    make_model_matrix(g_state.controls.cube_scale, g_state.angle, g_state.angle * 0.65f, model);
    multiply_mat4(proj, model, mvp);

    glUniformMatrix4fv(glGetUniformLocation(g_state.program, "uMVP"), 1, GL_FALSE, mvp);
    glUniformMatrix4fv(glGetUniformLocation(g_state.program, "uModel"), 1, GL_FALSE, model);
    glUniform3fv(glGetUniformLocation(g_state.program, "uColor"), 1, g_state.controls.cube_color);

    glBindVertexArray(g_state.vao);
    GLenum draw_mode = (g_state.controls.wire_mode != 0) ? GL_LINES : GL_TRIANGLES;
    glDrawElements(draw_mode, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = (delta_time > 0.0f) ? delta_time : (1.0f / 60.0f);
    io.DisplaySize = ImVec2((float)g_state.width, (float)g_state.height);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    draw_control_panel();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    if (io_state != nullptr) {
        *io_state = g_state.controls;
    }
}

void reality_shutdown(void) {
    if (!g_state.initialized) return;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui::DestroyContext();

    if (g_state.vbo) glDeleteBuffers(1, &g_state.vbo);
    if (g_state.ebo) glDeleteBuffers(1, &g_state.ebo);
    if (g_state.vao) glDeleteVertexArrays(1, &g_state.vao);
    if (g_state.program) glDeleteProgram(g_state.program);

    g_state.initialized = false;
}
