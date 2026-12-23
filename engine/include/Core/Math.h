#pragma once

namespace Engine::Math {

    constexpr float Pi = 3.14159265358979323846f;
    constexpr float Epsilon = 1.0e-6f;

    class Vector2 {
    public:
        float X = 0.0f;
        float Y = 0.0f;

        constexpr Vector2() = default;
        constexpr Vector2(float x, float y) : X(x), Y(y) {}

        constexpr Vector2 operator+() const noexcept { return *this; }
        constexpr Vector2 operator-() const noexcept { return {-X, -Y}; }

        constexpr Vector2 operator+(const Vector2& rhs) const noexcept { return {X + rhs.X, Y + rhs.Y}; }
        constexpr Vector2 operator-(const Vector2& rhs) const noexcept { return {X - rhs.X, Y - rhs.Y}; }
        constexpr Vector2 operator*(float scalar) const noexcept { return {X * scalar, Y * scalar}; }
        constexpr Vector2 operator/(float scalar) const noexcept { return {X / scalar, Y / scalar}; }

        constexpr Vector2& operator+=(const Vector2& rhs) noexcept { X += rhs.X; Y += rhs.Y; return *this; }
        constexpr Vector2& operator-=(const Vector2& rhs) noexcept { X -= rhs.X; Y -= rhs.Y; return *this; }
        constexpr Vector2& operator*=(float scalar) noexcept { X *= scalar; Y *= scalar; return *this; }
        constexpr Vector2& operator/=(float scalar) noexcept { X /= scalar; Y /= scalar; return *this; }

        constexpr bool operator==(const Vector2& rhs) const noexcept { return X == rhs.X && Y == rhs.Y; }
        constexpr bool operator!=(const Vector2& rhs) const noexcept { return !(*this == rhs); }

        constexpr float Dot(const Vector2& rhs) const noexcept { return X * rhs.X + Y * rhs.Y; }
        constexpr float Cross(const Vector2& rhs) const noexcept { return X * rhs.Y - Y * rhs.X; }
        constexpr float LengthSquared() const noexcept { return Dot(*this); }
        float Length() const noexcept;
        Vector2 Normalized() const noexcept;
        constexpr Vector2 Perpendicular() const noexcept { return {-Y, X}; }
        Vector2 Rotated(float radians) const noexcept;

        static float Distance(const Vector2& a, const Vector2& b) noexcept;
        static constexpr Vector2 Lerp(const Vector2& a, const Vector2& b, float t) noexcept {
            return a + (b - a) * t;
        }
    };

    constexpr Vector2 operator*(float scalar, const Vector2& vector) noexcept {
        return vector * scalar;
    }

    class Vector3 {
    public:
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;

        constexpr Vector3() = default;
        constexpr Vector3(float x, float y, float z) : X(x), Y(y), Z(z) {}

        constexpr Vector3 operator+() const noexcept { return *this; }
        constexpr Vector3 operator-() const noexcept { return {-X, -Y, -Z}; }

        constexpr Vector3 operator+(const Vector3& rhs) const noexcept { return {X + rhs.X, Y + rhs.Y, Z + rhs.Z}; }
        constexpr Vector3 operator-(const Vector3& rhs) const noexcept { return {X - rhs.X, Y - rhs.Y, Z - rhs.Z}; }
        constexpr Vector3 operator*(float scalar) const noexcept { return {X * scalar, Y * scalar, Z * scalar}; }
        constexpr Vector3 operator/(float scalar) const noexcept { return {X / scalar, Y / scalar, Z / scalar}; }

        constexpr Vector3& operator+=(const Vector3& rhs) noexcept { X += rhs.X; Y += rhs.Y; Z += rhs.Z; return *this; }
        constexpr Vector3& operator-=(const Vector3& rhs) noexcept { X -= rhs.X; Y -= rhs.Y; Z -= rhs.Z; return *this; }
        constexpr Vector3& operator*=(float scalar) noexcept { X *= scalar; Y *= scalar; Z *= scalar; return *this; }
        constexpr Vector3& operator/=(float scalar) noexcept { X /= scalar; Y /= scalar; Z /= scalar; return *this; }

        constexpr bool operator==(const Vector3& rhs) const noexcept { return X == rhs.X && Y == rhs.Y && Z == rhs.Z; }
        constexpr bool operator!=(const Vector3& rhs) const noexcept { return !(*this == rhs); }

        constexpr float Dot(const Vector3& rhs) const noexcept { return X * rhs.X + Y * rhs.Y + Z * rhs.Z; }
        constexpr Vector3 Cross(const Vector3& rhs) const noexcept {
            return {Y * rhs.Z - Z * rhs.Y, Z * rhs.X - X * rhs.Z, X * rhs.Y - Y * rhs.X};
        }
        constexpr float LengthSquared() const noexcept { return Dot(*this); }
        float Length() const noexcept;
        Vector3 Normalized() const noexcept;

        static float Distance(const Vector3& a, const Vector3& b) noexcept;
        static constexpr Vector3 Lerp(const Vector3& a, const Vector3& b, float t) noexcept {
            return a + (b - a) * t;
        }
    };

    constexpr Vector3 operator*(float scalar, const Vector3& vector) noexcept {
        return vector * scalar;
    }

    // Row-major storage; vectors are treated as column vectors.
    class Matrix3 {
    public:
        float Values[9];

        constexpr Matrix3() noexcept
            : Values{1.0f, 0.0f, 0.0f,
                     0.0f, 1.0f, 0.0f,
                     0.0f, 0.0f, 1.0f} {}

        constexpr explicit Matrix3(const float values[9]) noexcept
            : Values{values[0], values[1], values[2],
                     values[3], values[4], values[5],
                     values[6], values[7], values[8]} {}

        constexpr float& operator()(int row, int column) noexcept { return Values[row * 3 + column]; }
        constexpr float operator()(int row, int column) const noexcept { return Values[row * 3 + column]; }

        static constexpr Matrix3 Identity() noexcept { return {}; }
        static Matrix3 Translation(const Vector2& translation) noexcept;
        static Matrix3 Rotation(float radians) noexcept;
        static Matrix3 Scaling(const Vector2& scale) noexcept;

        Matrix3 operator*(const Matrix3& rhs) const noexcept;
        Vector2 TransformPoint(const Vector2& point) const noexcept;
        Vector2 TransformVector(const Vector2& vector) const noexcept;

        float Determinant() const noexcept;
        bool TryInverse(Matrix3& result) const noexcept;
    };

}
