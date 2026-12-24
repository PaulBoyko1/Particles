#include "Matrices.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace Matrices;
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
template<class Operation> void invalid(Operation op) {
    try { op(); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("expected invalid_argument");
}
int main(int argc, char**) {
    if (argc == 2) {
        invalid([] { Matrix m(-1, 2); });
        invalid([] { Matrix m(2, -1); });
        invalid([] { TranslationMatrix m(0, 0, -1); });
        return 0;
    }
    Matrix a(2, 1), b(2, 1);
    a(0, 0) = 2; a(1, 0) = 3;
    b(0, 0) = 2; b(1, 0) = 3;
    require(a == b, "equal matrices");
    b(0,0) += 0.0001;
    require(a == b, "small roundoff");
    b(0, 0) = std::numeric_limits<double>::quiet_NaN();
    require(a != b && b != a, "NaN not equal");
    b(0, 0) = std::numeric_limits<double>::infinity();
    require(a != b && b != b, "infinite values not equal");
    invalid([] { Matrix a(-1, 0); });
    invalid([] { Matrix a(1, -1); });
    invalid([] { TranslationMatrix m(0, 0, -1); });
    Matrix expected(2,1);
    expected(0,0) = -3; expected(1,0) = 2;
    require(RotationMatrix(std::acos(-1.0)/2) * a == expected, "rotation");
    expected(0,0) = 4; expected(1,0) = 6;
    require(ScalingMatrix(2) * a == expected, "scale");
    expected(0,0) = 7; expected(1,0) = 2;
    require(a + TranslationMatrix(5, -1, 1) == expected, "translation");
    require(Matrix(0, 2) == Matrix(0, 2), "empty rows");
    require(Matrix(2, 0) * Matrix(0, 1) == Matrix(2, 1), "empty product");
    invalid([] { Matrix(1,2) + Matrix(2,1); });
    invalid([] { Matrix(1,2) * Matrix(1,2); });
    std::cout << "Matrix regressions passed\n";
}
