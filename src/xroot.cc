#include "core_globals.h"
#include "core_helpers.h"
#include "core_variables.h"

// The Free42 dispatcher checks that X and Y are both real before calling us.
int cg50_xroot(arg_struct *)
{
    const double degree = reinterpret_cast<const vartype_real *>(stack[sp])->x;
    const double radicand = reinterpret_cast<const vartype_real *>(stack[sp - 1])->x;
    if (degree == 0 || !isfinite(degree) || !isfinite(radicand))
        return ERR_INVALID_DATA;
    if (radicand == 0 && degree < 0)
        return ERR_DIVIDE_BY_0;
    if (radicand < 0 && fmod(fabs(degree), 2.0) != 1.0)
        return ERR_INVALID_DATA;

    double magnitude;
    if (fabs(degree) == 3) {
        magnitude = cbrt(fabs(radicand));
        if (degree < 0)
            magnitude = 1.0 / magnitude;
    } else {
        magnitude = radicand == 0 ? 0 : pow(fabs(radicand), 1.0 / degree);
    }
    if (!isfinite(magnitude))
        return ERR_OUT_OF_RANGE;

    vartype *result = new_real(radicand < 0 ? -magnitude : magnitude);
    return result == nullptr ? ERR_INSUFFICIENT_MEMORY : binary_result(result);
}

int cg50_cbrt(arg_struct *)
{
    const double input = reinterpret_cast<const vartype_real *>(stack[sp])->x;
    if (!isfinite(input))
        return ERR_INVALID_DATA;

    vartype *result = new_real(cbrt(input));
    if (result == nullptr)
        return ERR_INSUFFICIENT_MEMORY;
    unary_result(result);
    return ERR_NONE;
}

int cg50_imaginary_unit(arg_struct *)
{
    vartype *result = new_complex(0, 1);
    return result == nullptr ? ERR_INSUFFICIENT_MEMORY : recall_result(result);
}
