#ifndef CORE_MATH_H
#define CORE_MATH_H

#include <cmath>
#include <string>
#include <array>

namespace recon::core {

/**
 * 3D Float Vector representing coordinates in Camera space or World space.
 * 
 * COORDINATE SYSTEM CONVENTION (OpenCV style):
 * - X-axis: Points right in the image plane
 * - Y-axis: Points down in the image plane
 * - Z-axis: Points forward (optical axis/depth direction)
 */
struct Vector3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vector3() = default;
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}

    // Vector operations
    Vector3 operator+(const Vector3& other) const {
        return {x + other.x, y + other.y, z + other.z};
    }

    Vector3 operator-(const Vector3& other) const {
        return {x - other.x, y - other.y, z - other.z};
    }

    Vector3 operator*(float scalar) const {
        return {x * scalar, y * scalar, z * scalar};
    }

    Vector3 operator/(float scalar) const {
        return {x / scalar, y / scalar, z / scalar};
    }

    bool operator==(const Vector3& other) const {
        const float eps = 1e-5f;
        return std::abs(x - other.x) < eps && std::abs(y - other.y) < eps && std::abs(z - other.z) < eps;
    }

    float dot(const Vector3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }

    Vector3 cross(const Vector3& other) const {
        return {
            y * other.z - z * other.y,
            z * other.x - x * other.z,
            x * other.y - y * other.x
        };
    }

    float lengthSquared() const {
        return x * x + y * y + z * z;
    }

    float length() const {
        return std::sqrt(lengthSquared());
    }

    Vector3 normalized() const {
        float len = length();
        if (len > 1e-6f) {
            return *this / len;
        }
        return {0.0f, 0.0f, 0.0f};
    }
};

inline Vector3 operator*(float scalar, const Vector3& vec) {
    return vec * scalar;
}

/**
 * 4x4 Row-Major Transformation Matrix representing translation, rotation, and camera projection.
 */
struct Matrix4 {
    std::array<float, 16> m = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    Matrix4() = default;
    Matrix4(const std::array<float, 16>& values) : m(values) {}

    static Matrix4 identity() {
        return Matrix4();
    }

    float operator()(int row, int col) const {
        return m[row * 4 + col];
    }

    float& operator()(int row, int col) {
        return m[row * 4 + col];
    }

    // Matrix-Matrix Multiplication
    Matrix4 operator*(const Matrix4& other) const {
        Matrix4 res;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += (*this)(r, k) * other(k, c);
                }
                res(r, c) = sum;
            }
        }
        return res;
    }

    // Matrix-Vector3 transform (homogeneous coordinate w = 1 assumed)
    Vector3 transformPoint(const Vector3& p) const {
        float w = (*this)(3, 0) * p.x + (*this)(3, 1) * p.y + (*this)(3, 2) * p.z + (*this)(3, 3);
        if (std::abs(w) < 1e-6f) w = 1.0f;
        
        return {
            ((*this)(0, 0) * p.x + (*this)(0, 1) * p.y + (*this)(0, 2) * p.z + (*this)(0, 3)) / w,
            ((*this)(1, 0) * p.x + (*this)(1, 1) * p.y + (*this)(1, 2) * p.z + (*this)(1, 3)) / w,
            ((*this)(2, 0) * p.x + (*this)(2, 1) * p.y + (*this)(2, 2) * p.z + (*this)(2, 3)) / w
        };
    }

    // Transform direction (rigid translation ignored, homogeneous coordinate w = 0)
    Vector3 transformDirection(const Vector3& d) const {
        return {
            (*this)(0, 0) * d.x + (*this)(0, 1) * d.y + (*this)(0, 2) * d.z,
            (*this)(1, 0) * d.x + (*this)(1, 1) * d.y + (*this)(1, 2) * d.z,
            (*this)(2, 0) * d.x + (*this)(2, 1) * d.y + (*this)(2, 2) * d.z
        };
    }

    Matrix4 transposed() const {
        Matrix4 res;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                res(c, r) = (*this)(r, c);
            }
        }
        return res;
    }

    /**
     * Compute matrix inverse. Specifically optimized for 3D rigid transformations SE(3).
     * Inverse of a homogeneous rigid body transform:
     * [ R  t ]^-1 = [ R^T  -R^T * t ]
     * [ 0  1 ]      [  0       1    ]
     */
    Matrix4 inverseRigid() const {
        Matrix4 res = Matrix4::identity();
        
        // Transpose top-left 3x3 rotation matrix
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                res(c, r) = (*this)(r, c);
            }
        }

        // Translation vector t
        float tx = (*this)(0, 3);
        float ty = (*this)(1, 3);
        float tz = (*this)(2, 3);

        // Inverse translation is -R^T * t
        res(0, 3) = -(res(0, 0) * tx + res(0, 1) * ty + res(0, 2) * tz);
        res(1, 3) = -(res(1, 0) * tx + res(1, 1) * ty + res(1, 2) * tz);
        res(2, 3) = -(res(2, 0) * tx + res(2, 1) * ty + res(2, 2) * tz);

        return res;
    }
};

/**
 * Pinhole Camera projection equations.
 * Projects camera-space coordinate [X, Y, Z] to image-space coordinates [u, v].
 */
inline bool project(const Vector3& p, float fx, float fy, float cx, float cy, float& u, float& v) {
    if (p.z < 1e-4f) {
        return false; // Point is behind the camera or too close
    }
    u = (fx * p.x / p.z) + cx;
    v = (fy * p.y / p.z) + cy;
    return true;
}

/**
 * Pinhole camera back-projection / re-projection equation.
 * Back-projects pixel [u, v] at specific depth z to a camera-space Vector3 [X, Y, Z].
 */
inline Vector3 reproject(float u, float v, float z, float fx, float fy, float cx, float cy) {
    return {
        (u - cx) * z / fx,
        (v - cy) * z / fy,
        z
    };
}

} // namespace recon::core

#endif // CORE_MATH_H
