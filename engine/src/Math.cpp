#include "Core/Math.h"

#include <cmath>

namespace Engine::Math {

    float Vector2::Length() const noexcept {
        return std::sqrt(LengthSquared());
    }

    Vector2 Vector2::Normalized() const noexcept {
        const float length = Length();
        return length > Epsilon ? *this / length : Vector2{};
    }

    Vector2 Vector2::Rotated(float radians) const noexcept {
        const float cosine = std::cos(radians);
        const float sine = std::sin(radians);
        return {
            X * cosine - Y * sine,
            X * sine + Y * cosine
        };
    }

    float Vector2::Distance(const Vector2& a, const Vector2& b) noexcept {
        return (b - a).Length();
    }

    float Vector3::Length() const noexcept {
        return std::sqrt(LengthSquared());
    }

    Vector3 Vector3::Normalized() const noexcept {
        const float length = Length();
        return length > Epsilon ? *this / length : Vector3{};
    }

    float Vector3::Distance(const Vector3& a, const Vector3& b) noexcept {
        return (b - a).Length();
    }

    Matrix3 Matrix3::Translation(const Vector2& translation) noexcept {
        Matrix3 result;
        result(0, 2) = translation.X;
        result(1, 2) = translation.Y;
        return result;
    }

    Matrix3 Matrix3::Rotation(float radians) noexcept {
        const float cosine = std::cos(radians);
        const float sine = std::sin(radians);

        Matrix3 result;
        result(0, 0) = cosine;
        result(0, 1) = -sine;
        result(1, 0) = sine;
        result(1, 1) = cosine;
        return result;
    }

    Matrix3 Matrix3::Scaling(const Vector2& scale) noexcept {
        Matrix3 result;
        result(0, 0) = scale.X;
        result(1, 1) = scale.Y;
        return result;
    }

    Matrix3 Matrix3::operator*(const Matrix3& rhs) const noexcept {
        Matrix3 result;

        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 3; ++column) {
                result(row, column) = 0.0f;

                for (int index = 0; index < 3; ++index) {
                    result(row, column) += (*this)(row, index) * rhs(index, column);
                }
            }
        }

        return result;
    }

    Vector2 Matrix3::TransformPoint(const Vector2& point) const noexcept {
        const float x = (*this)(0, 0) * point.X
                      + (*this)(0, 1) * point.Y
                      + (*this)(0, 2);
        const float y = (*this)(1, 0) * point.X
                      + (*this)(1, 1) * point.Y
                      + (*this)(1, 2);
        const float w = (*this)(2, 0) * point.X
                      + (*this)(2, 1) * point.Y
                      + (*this)(2, 2);

        if (std::fabs(w) <= Epsilon) {
            return {x, y};
        }

        return {x / w, y / w};
    }

    Vector2 Matrix3::TransformVector(const Vector2& vector) const noexcept {
        return {
            (*this)(0, 0) * vector.X + (*this)(0, 1) * vector.Y,
            (*this)(1, 0) * vector.X + (*this)(1, 1) * vector.Y
        };
    }

    float Matrix3::Determinant() const noexcept {
        return
            (*this)(0, 0) * ((*this)(1, 1) * (*this)(2, 2) - (*this)(1, 2) * (*this)(2, 1))
          - (*this)(0, 1) * ((*this)(1, 0) * (*this)(2, 2) - (*this)(1, 2) * (*this)(2, 0))
          + (*this)(0, 2) * ((*this)(1, 0) * (*this)(2, 1) - (*this)(1, 1) * (*this)(2, 0));
    }

    bool Matrix3::TryInverse(Matrix3& result) const noexcept {
        const float determinant = Determinant();
        if (std::fabs(determinant) <= Epsilon) {
            return false;
        }

        const float inverseDeterminant = 1.0f / determinant;

        Matrix3 inverse;
        inverse(0, 0) =  ((*this)(1, 1) * (*this)(2, 2) - (*this)(1, 2) * (*this)(2, 1)) * inverseDeterminant;
        inverse(0, 1) = -((*this)(0, 1) * (*this)(2, 2) - (*this)(0, 2) * (*this)(2, 1)) * inverseDeterminant;
        inverse(0, 2) =  ((*this)(0, 1) * (*this)(1, 2) - (*this)(0, 2) * (*this)(1, 1)) * inverseDeterminant;

        inverse(1, 0) = -((*this)(1, 0) * (*this)(2, 2) - (*this)(1, 2) * (*this)(2, 0)) * inverseDeterminant;
        inverse(1, 1) =  ((*this)(0, 0) * (*this)(2, 2) - (*this)(0, 2) * (*this)(2, 0)) * inverseDeterminant;
        inverse(1, 2) = -((*this)(0, 0) * (*this)(1, 2) - (*this)(0, 2) * (*this)(1, 0)) * inverseDeterminant;

        inverse(2, 0) =  ((*this)(1, 0) * (*this)(2, 1) - (*this)(1, 1) * (*this)(2, 0)) * inverseDeterminant;
        inverse(2, 1) = -((*this)(0, 0) * (*this)(2, 1) - (*this)(0, 1) * (*this)(2, 0)) * inverseDeterminant;
        inverse(2, 2) =  ((*this)(0, 0) * (*this)(1, 1) - (*this)(0, 1) * (*this)(1, 0)) * inverseDeterminant;

        result = inverse;
        return true;
    }

}
