#pragma once
#include <cmath>
#include <cstddef>

struct Vec3f {
    float x, y, z;

    constexpr Vec3f() : x(0), y(0), z(0) {}
    constexpr Vec3f(float x, float y, float z) : x(x), y(y), z(z) {}

    [[nodiscard]] constexpr Vec3f operator+(const Vec3f& other) const {
        return Vec3f(x + other.x, y + other.y, z + other.z);
    }

    [[nodiscard]] constexpr Vec3f operator-(const Vec3f& other) const {
        return Vec3f(x - other.x, y - other.y, z - other.z);
    }

    [[nodiscard]] constexpr Vec3f operator*(float scalar) const {
        return Vec3f(x * scalar, y * scalar, z * scalar);
    }

    [[nodiscard]] constexpr float dot(const Vec3f& other) const {
        return (x * other.x) + (y * other.y) + (z * other.z);
    }

    [[nodiscard]] constexpr Vec3f cross(const Vec3f& other) const {
        return Vec3f(
            y * other.z - z * other.y,
            z * other.x - x * other.z,
            x * other.y - y * other.x
        );
    }

    [[nodiscard]] float length() const {
        return std::sqrt(x * x + y * y + z * z);
    }

    [[nodiscard]] Vec3f normalized() const {
        float len = length();
        if (len < 1e-8f) return Vec3f(0, 0, 0);
        return Vec3f(x / len, y / len, z / len);
    }
};

struct Vec4f {
    float x, y, z, w;

    constexpr Vec4f() : x(0), y(0), z(0), w(0) {}
    constexpr Vec4f(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    constexpr Vec4f(const Vec3f& v, float w) : x(v.x), y(v.y), z(v.z), w(w) {}

    [[nodiscard]] constexpr Vec4f operator+(const Vec4f& other) const {
        return Vec4f(x + other.x, y + other.y, z + other.z, w + other.w);
    }

    [[nodiscard]] constexpr Vec4f operator-(const Vec4f& other) const {
        return Vec4f(x - other.x, y - other.y, z - other.z, w - other.w);
    }

    [[nodiscard]] constexpr Vec4f operator*(float scalar) const {
        return Vec4f(x * scalar, y * scalar, z * scalar, w * scalar);
    }

    [[nodiscard]] constexpr float dot(const Vec4f& other) const {
        return (x * other.x) + (y * other.y) + (z * other.z) + (w * other.w);
    }

    [[nodiscard]] constexpr Vec3f toVec3f() const {
        return Vec3f(x, y, z);
    }

    [[nodiscard]] constexpr Vec3f perspectiveDivide() const {
        if (w == 0.0f) return Vec3f(x, y, z);
        return Vec3f(x / w, y / w, z / w);
    }
};

struct Mat4x4 {
    float m[4][4];

    constexpr Mat4x4() : m{} {}

    [[nodiscard]] static constexpr Mat4x4 identity() {
        Mat4x4 result;
        result.m[0][0] = 1.0f;
        result.m[1][1] = 1.0f;
        result.m[2][2] = 1.0f;
        result.m[3][3] = 1.0f;
        return result;
    }

    [[nodiscard]] constexpr Vec4f operator*(const Vec4f& v) const {
        return Vec4f(
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
            m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w
        );
    }

    [[nodiscard]] constexpr Mat4x4 operator*(const Mat4x4& other) const {
        Mat4x4 result;
        for (size_t i = 0; i < 4; ++i) {
            for (size_t j = 0; j < 4; ++j) {
                result.m[i][j] = 0.0f;
                for (size_t k = 0; k < 4; ++k) {
                    result.m[i][j] += m[i][k] * other.m[k][j];
                }
            }
        }
        return result;
    }

    [[nodiscard]] static constexpr Mat4x4 viewport(int x, int y, int w, int h) {
        Mat4x4 result = identity();
        result.m[0][0] = w / 2.0f;
        result.m[0][3] = x + w / 2.0f;
        result.m[1][1] = h / 2.0f;
        result.m[1][3] = y + h / 2.0f;
        result.m[2][2] = 1.0f;
        return result;
    }

    [[nodiscard]] static Mat4x4 lookAt(const Vec3f& eye, const Vec3f& center, const Vec3f& up) {
        Vec3f z = (eye - center).normalized();
        Vec3f x = up.cross(z).normalized();
        Vec3f y = z.cross(x).normalized();

        Mat4x4 result = identity();
        result.m[0][0] = x.x; result.m[0][1] = x.y; result.m[0][2] = x.z;
        result.m[1][0] = y.x; result.m[1][1] = y.y; result.m[1][2] = y.z;
        result.m[2][0] = z.x; result.m[2][1] = z.y; result.m[2][2] = z.z;
        result.m[0][3] = -(x.dot(eye));
        result.m[1][3] = -(y.dot(eye));
        result.m[2][3] = -(z.dot(eye));
        return result;
    }

    [[nodiscard]] static Mat4x4 perspective(float fov, float aspect, float near, float far) {
        float tanHalf = std::tan(fov / 2.0f);
        Mat4x4 result;
        result.m[0][0] = 1.0f / (aspect * tanHalf);
        result.m[1][1] = 1.0f / tanHalf;
        result.m[2][2] = -(far + near) / (far - near);
        result.m[2][3] = -(2.0f * far * near) / (far - near);
        result.m[3][2] = -1.0f;
        return result;
    }

    [[nodiscard]] static constexpr Mat4x4 translation(float tx, float ty, float tz) {
        Mat4x4 result = identity();
        result.m[0][3] = tx;
        result.m[1][3] = ty;
        result.m[2][3] = tz;
        return result;
    }

    [[nodiscard]] static constexpr Mat4x4 scale(float sx, float sy, float sz) {
        Mat4x4 result;
        result.m[0][0] = sx;
        result.m[1][1] = sy;
        result.m[2][2] = sz;
        result.m[3][3] = 1.0f;
        return result;
    }
};
