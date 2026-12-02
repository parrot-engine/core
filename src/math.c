#include "parrot/core/math.h"
#include "parrot/core/util.h"
#include <math.h>
#include <stddef.h>

extern uint16_t ParrotReal_sine_table[512];

ParrotReal ParrotReal_sin(ParrotReal x) {
#if defined(PARROT_FIXED_OVERRIDE_FIXED)
    ParrotReal quarter = ParrotReal_PI / 2;
    size_t entry_count = PARROT_ARRAY_LEN(ParrotReal_sine_table);
    ParrotReal entry_count_real = ParrotReal_from((ParrotReal)entry_count);

    ParrotReal scaled = x / quarter * entry_count;
    ParrotReal index = ParrotReal_mod(scaled, entry_count * 4);

    bool flip = false;

    if (index >= entry_count_real * 2) {
        flip = true;
        index -= entry_count * 2;
    }

    if (index >= entry_count_real) {
        index = entry_count_real - (index - entry_count_real);
    }

    size_t next_index = PARROT_MIN(ParrotReal_double(index) + 1, entry_count);
    ParrotReal v0 = ParrotReal_from(ParrotReal_sine_table[index] / (float)UINT16_MAX);
    ParrotReal v1 = ParrotReal_from(ParrotReal_sine_table[next_index] / (float)UINT16_MAX);

    ParrotReal value = ParrotReal_lerp(v0, v1, index);
    return flip ? -value : value;
#elif defined(PARROT_FIXED_OVERRIDE_DOUBLE)
    return sin(x);
#else
    return sinf(x);
#endif
}

ParrotReal ParrotReal_cos(ParrotReal x) {
#if defined(PARROT_FIXED_OVERRIDE_FIXED)
    return ParrotReal_sin(x + ParrotReal_PI / 2);
#elif defined(PARROT_FIXED_OVERRIDE_DOUBLE)
    return sin(x);
#else
    return sinf(x);
#endif
}

ParrotReal ParrotReal_sqrt(ParrotReal x) {
#if defined(PARROT_FIXED_OVERRIDE_FIXED)
    if (x <= 0) {
        return ParrotReal_from(0);
    }

    ParrotReal guess = x / 2;
    for (int i = 0; i < 16; i++) {
        ParrotReal next = (guess + x / guess) / 2;
        if (next == guess) {
            break;
        }
        guess = next;
    }

    return guess;
#elif defined(PARROT_FIXED_OVERRIDE_DOUBLE)
    return sqrt(x);
#else
    return sqrtf(x);
#endif
}

ParrotReal ParrotReal_abs(ParrotReal x) {
    return x < 0 ? -x : x;
}

ParrotReal ParrotReal_mod(ParrotReal x, ParrotReal y) {
#if defined(PARROT_FIXED_OVERRIDE_FIXED)
    bool flip = x < 0;
    if (flip) {
        x = -x;
    }

    while (x >= y) {
        x -= y;
    }

    return !flip ? x : -x;
#elif defined(PARROT_FIXED_OVERRIDE_DOUBLE)
    return fmod(x, y);
#else
    return fmodf(x, y);
#endif
}

ParrotReal ParrotReal_lerp(ParrotReal a, ParrotReal b, ParrotReal t) {
    return (ParrotReal_from(1) - t) * a + t * b;
}

float Parrot_lerpf(float a, float b, float t) {
    return (1 - t) * a + t * b;
}

double Parrot_lerp(double a, double b, double t) {
    return (1 - t) * a + t * b;
}

ParrotVec2 ParrotVec2_n(ParrotReal n) {
    return (ParrotVec2){n, n};
}

ParrotVec2 ParrotVec2_add(ParrotVec2 a, ParrotVec2 b) {
    return (ParrotVec2){a.x + b.x, a.y + b.y};
}

ParrotVec2 ParrotVec2_sub(ParrotVec2 a, ParrotVec2 b) {
    return (ParrotVec2){a.x - b.x, a.y - b.y};
}

ParrotVec2 ParrotVec2_mul(ParrotVec2 a, ParrotVec2 b) {
    return (ParrotVec2){a.x * b.x, a.y * b.y};
}

ParrotVec2 ParrotVec2_div(ParrotVec2 a, ParrotVec2 b) {
    return (ParrotVec2){a.x / b.x, a.y / b.y};
}

ParrotVec2 ParrotVec2_scale(ParrotVec2 a, ParrotReal b) {
    return (ParrotVec2){a.x * b, a.y * b};
}

ParrotVec2 ParrotVec2_normalize(ParrotVec2 self) {
    ParrotReal length = ParrotVec2_length(self);

    if (length == 0) {
        return ParrotVec2_n(0);
    }

    return (ParrotVec2){self.x / length, self.y / length};
}

ParrotReal ParrotVec2_length(ParrotVec2 self) {
    return ParrotReal_sqrt(self.x * self.x + self.y * self.y);
}

ParrotReal ParrotVec2_dot(ParrotVec2 self, ParrotVec2 other) {
    return self.x * other.x + self.y * other.y;
}

ParrotVec3 ParrotVec3_n(ParrotReal n) {
    return (ParrotVec3){n, n, n};
}

ParrotVec3 ParrotVec3_upgrade(ParrotVec2 v) {
    return (ParrotVec3){
        v.x,
        v.y,
        0,
    };
}

ParrotVec3 ParrotVec3_add(ParrotVec3 a, ParrotVec3 b) {
    return (ParrotVec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

ParrotVec3 ParrotVec3_sub(ParrotVec3 a, ParrotVec3 b) {
    return (ParrotVec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

ParrotVec3 ParrotVec3_mul(ParrotVec3 a, ParrotVec3 b) {
    return (ParrotVec3){a.x * b.x, a.y * b.y, a.z * b.z};
}

ParrotVec3 ParrotVec3_div(ParrotVec3 a, ParrotVec3 b) {
    return (ParrotVec3){a.x / b.x, a.y / b.y, a.z / b.z};
}

ParrotVec3 ParrotVec3_scale(ParrotVec3 a, ParrotReal b) {
    return (ParrotVec3){a.x * b, a.y * b, a.z * b};
}

ParrotVec3 ParrotVec3_normalize(ParrotVec3 self) {
    ParrotReal length = ParrotVec3_length(self);

    if (length == 0) {
        return ParrotVec3_n(0);
    }

    return (ParrotVec3){self.x / length, self.y / length, self.z / length};
}

ParrotReal ParrotVec3_length(ParrotVec3 self) {
    return ParrotReal_sqrt(self.x * self.x + self.y * self.y + self.z * self.z);
}

ParrotReal ParrotVec3_dot(ParrotVec3 self, ParrotVec3 other) {
    return self.x * other.x + self.y * other.y + self.z * other.z;
}

ParrotVec4 ParrotVec4_n(ParrotReal n) {
    return (ParrotVec4){n, n, n, n};
}

ParrotVec4 ParrotVec4_upgrade(ParrotVec3 v) {
    return (ParrotVec4){v.x, v.y, v.z, 0};
}

ParrotVec4 ParrotVec4_add(ParrotVec4 a, ParrotVec4 b) {
    return (ParrotVec4){a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
}

ParrotVec4 ParrotVec4_sub(ParrotVec4 a, ParrotVec4 b) {
    return (ParrotVec4){a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
}

ParrotVec4 ParrotVec4_mul(ParrotVec4 a, ParrotVec4 b) {
    return (ParrotVec4){a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w};
}

ParrotVec4 ParrotVec4_div(ParrotVec4 a, ParrotVec4 b) {
    return (ParrotVec4){a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w};
}

ParrotVec4 ParrotVec4_scale(ParrotVec4 a, ParrotReal b) {
    return (ParrotVec4){a.x * b, a.y * b, a.z * b, a.w * b};
}

ParrotVec4 ParrotVec4_normalize(ParrotVec4 self) {
    ParrotReal length = ParrotVec4_length(self);

    if (length == 0) {
        return ParrotVec4_n(0);
    }

    return (ParrotVec4){self.x / length, self.y / length, self.z / length, self.w / length};
}

ParrotReal ParrotVec4_length(ParrotVec4 self) {
    return ParrotReal_sqrt(self.x * self.x + self.y * self.y + self.z * self.z + self.w * self.w);
}

ParrotReal ParrotVec4_dot(ParrotVec4 self, ParrotVec4 other) {
    return self.x * other.x + self.y * other.y + self.z * other.z + self.w * other.w;
}

ParrotMat ParrotMat_identity(void) {
    ParrotMat result = {0};

    for (int x = 0; x < 4; x++) {
        for (int y = 0; y < 4; y++) {
            if (x == y) {
                result.data[x][y] = 1;
            }
        }
    }

    return result;
}

ParrotMat ParrotMat_inverse(ParrotMat matrix) {
    ParrotMat result = {0};

    float aug[4][8];
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            aug[y][x] = matrix.data[x][y];
            aug[y][x + 4] = (x == y) ? ParrotReal_from(1.0f) : ParrotReal_from(0.0f);
        }
    }

    for (int col = 0; col < 4; col++) {
        int pivot = col;
        for (int row = col + 1; row < 4; row++) {
            if (ParrotReal_abs(aug[row][col]) > ParrotReal_abs(aug[pivot][col]))
                pivot = row;
        }

        if (pivot != col) {
            for (int k = 0; k < 8; k++) {
                float tmp = aug[col][k];
                aug[col][k] = aug[pivot][k];
                aug[pivot][k] = tmp;
            }
        }

        if (ParrotReal_abs(aug[col][col]) < ParrotReal_from(1e-6)) {
            return result;
        }

        float scale = aug[col][col];
        for (int k = 0; k < 8; k++)
            aug[col][k] /= scale;

        for (int row = 0; row < 4; row++) {
            if (row == col) {
                continue;
            }
            float factor = aug[row][col];
            for (int k = 0; k < 8; k++) {
                aug[row][k] -= factor * aug[col][k];
            }
        }
    }

    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            result.data[x][y] = aug[y][x + 4];
        }
    }

    return result;
}

ParrotMat ParrotMat_transpose(ParrotMat matrix) {
    ParrotMat result = {0};

    for (int x = 0; x < 4; x++) {
        for (int y = 0; y < 4; y++) {
            result.data[x][y] = matrix.data[y][x];
        }
    }

    return result;
}

ParrotMat ParrotMat_add(ParrotMat a, ParrotMat b) {
    ParrotMat result = {0};

    for (int x = 0; x < 4; x++) {
        for (int y = 0; y < 4; y++) {
            result.data[x][y] = a.data[x][y] + b.data[x][y];
        }
    }

    return result;
}

ParrotMat ParrotMat_mul(ParrotMat a, ParrotMat b) {
    ParrotMat result = {0};

    for (int x = 0; x < 4; x++) {
        for (int y = 0; y < 4; y++) {
            for (int z = 0; z < 4; z++) {
                result.data[x][y] += a.data[z][y] * b.data[x][z];
            }
        }
    }

    return result;
}

ParrotVec3 ParrotMat_transform3(ParrotMat matrix, ParrotVec3 vec) {
    float w = matrix.data[0][3] * vec.x + matrix.data[1][3] * vec.y + matrix.data[2][3] * vec.z + matrix.data[3][3];
    PARROT_RET_COND_V(w == 0, ParrotVec3_n(0));
    return (ParrotVec3){
        .x = (matrix.data[0][0] * vec.x + matrix.data[1][0] * vec.y + matrix.data[2][0] * vec.z + matrix.data[3][0]) / w,
        .y = (matrix.data[0][1] * vec.x + matrix.data[1][1] * vec.y + matrix.data[2][1] * vec.z + matrix.data[3][1]) / w,
        .z = (matrix.data[0][2] * vec.x + matrix.data[1][2] * vec.y + matrix.data[2][2] * vec.z + matrix.data[3][2]) / w,
    };
}

ParrotVec2 ParrotMat_transform2(ParrotMat matrix, ParrotVec2 vec) {
    ParrotVec3 result = ParrotMat_transform3(matrix, ParrotVec3_upgrade(vec));
    return (ParrotVec2){result.x, result.y};
}

ParrotMat
ParrotMat_ortho(ParrotReal left, ParrotReal right, ParrotReal bottom, ParrotReal top, ParrotReal near, ParrotReal far) {
    ParrotMat matrix = {0};

    ParrotReal width = right - left;
    ParrotReal height = top - bottom;
    ParrotReal total_distance = far - near;

    matrix.data[0][0] = ParrotReal_from(2.0) / width;

    matrix.data[1][1] = ParrotReal_from(2.0) / height;

    matrix.data[2][2] = ParrotReal_from(-2.0) / total_distance;

    matrix.data[3][0] = -(right + left) / width;
    matrix.data[3][1] = -(top + bottom) / height;
    matrix.data[3][2] = -(far + near) / total_distance;
    matrix.data[3][3] = ParrotReal_from(1.0);

    return matrix;
}

ParrotMat ParrotMat_translation(ParrotVec3 position) {
    ParrotMat matrix = ParrotMat_identity();

    matrix.data[3][0] = position.x;
    matrix.data[3][1] = position.y;
    matrix.data[3][2] = position.z;

    return matrix;
}

ParrotMat ParrotMat_rotation(ParrotVec3 rotation) {
    ParrotMat matrix = ParrotMat_identity();

    ParrotReal sx = ParrotReal_sin(rotation.x), cx = ParrotReal_cos(rotation.x);
    ParrotReal sy = ParrotReal_sin(rotation.y), cy = ParrotReal_cos(rotation.y);
    ParrotReal sz = ParrotReal_sin(rotation.z), cz = ParrotReal_cos(rotation.z);

    matrix.data[0][0] = cz * cy;
    matrix.data[0][1] = sz * cy;
    matrix.data[0][2] = -sy;

    matrix.data[1][0] = cz * sy * sx - sz * cx;
    matrix.data[1][1] = sz * sy * sx + cz * cx;
    matrix.data[1][2] = cy * sx;

    matrix.data[2][0] = cz * sy * cx + sz * sx;
    matrix.data[2][1] = sz * sy * cx - cz * sx;
    matrix.data[2][2] = cy * cx;

    return matrix;
}

ParrotMat ParrotMat_scale(ParrotVec3 scale) {
    ParrotMat matrix = ParrotMat_identity();

    matrix.data[0][0] = scale.x;
    matrix.data[1][1] = scale.y;
    matrix.data[2][2] = scale.z;

    return matrix;
}

ParrotTransform ParrotTransform_new(void) {
    return (ParrotTransform){
        .matrix = ParrotMat_identity(),

        .scale = ParrotVec3_n(1),
    };
}

ParrotMat ParrotTransform_calculate_matrix(const ParrotTransform *self) {
    ParrotMat matrix = ParrotMat_identity();
    if (self->parent) {
        matrix = ParrotTransform_calculate_matrix(self->parent);
    }

    matrix = ParrotMat_mul(matrix, ParrotMat_translation(self->position));
    matrix = ParrotMat_mul(matrix, ParrotMat_rotation(self->rotation));
    matrix = ParrotMat_mul(matrix, ParrotMat_scale(self->scale));
    matrix = ParrotMat_mul(matrix, self->matrix);

    return matrix;
}

ParrotMat ParrotGMatSet_combine(const ParrotGMatSet *self) {
    return ParrotMat_mul(ParrotMat_mul(self->projection, self->view), self->model);
}

ParrotColor ParrotColor_new(uint8_t r, uint8_t g, uint8_t b) {
    return ParrotColor_newa(r, g, b, 255);
}

ParrotColor ParrotColor_newf(ParrotReal r, ParrotReal g, ParrotReal b) {
    return ParrotColor_newaf(r, g, b, ParrotReal_from(1));
}

ParrotColor ParrotColor_newa(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return (ParrotColor){
        .r = r,
        .g = g,
        .b = b,
        .a = a,
    };
}

ParrotColor ParrotColor_newaf(ParrotReal r, ParrotReal g, ParrotReal b, ParrotReal a) {
    return ParrotColor_newa(
        r * ParrotReal_from(255), g * ParrotReal_from(255), b * ParrotReal_from(255), a * ParrotReal_from(255));
}

ParrotColor ParrotColor_from(ParrotColorFormat format, uint32_t color) {
    switch (format) {
    case ParrotColorFormat_RGBA8888:
        return ParrotColor_newa(color >> 24, (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
    case ParrotColorFormat_BGRA8888:
        return ParrotColor_newa(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF, color >> 24);
    }
    return ParrotColor_CLEAR;
}

uint32_t ParrotColor_to(ParrotColor self, ParrotColorFormat format) {
    switch (format) {
    case ParrotColorFormat_RGBA8888: {
        return ((uint32_t)self.a << 24) | ((uint32_t)self.r << 16) | ((uint32_t)self.g << 8) | self.b;
    } break;
    case ParrotColorFormat_BGRA8888: {
        return ((uint32_t)self.a << 24) | ((uint32_t)self.b << 16) | ((uint32_t)self.g << 8) | self.r;
    } break;
    }
    return 0;
}

ParrotColor ParrotColor_mul(ParrotColor a, ParrotColor b) {
    return ParrotColor_newaf(a.r * b.r, a.g * b.g, a.b * b.b, a.a * b.a);
}

ParrotColor ParrotColor_blend(ParrotColor a, ParrotColor b) {
    return ParrotColor_lerp(a, b, ParrotReal_from(0.5));
}

ParrotColor ParrotColor_lerp(ParrotColor a, ParrotColor b, ParrotReal t) {
    return ParrotColor_newaf(ParrotReal_lerp(a.r, b.r, t),
                             ParrotReal_lerp(a.g, b.g, t),
                             ParrotReal_lerp(a.b, b.b, t),
                             ParrotReal_lerp(a.a, b.a, t));
}
