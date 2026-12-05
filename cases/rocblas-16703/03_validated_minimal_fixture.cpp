/* ************************************************************************
 * Copyright (C) 2018-2024 Advanced Micro Devices, Inc. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell cop-
 * ies of the Software, and to permit persons to whom the Software is furnished
 * to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IM-
 * PLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNE-
 * CTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * ************************************************************************ */
#include "rocblas_vector.hpp"
#include "rocblas.hpp"
#include "client_utility.hpp"
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
namespace {
    // Exact scaled 3-4-5 norms: avoid reference BLAS overflow/underflow
    // and size-dependent absolute tolerances masking a zero result.
    template <typename T>
    void exact_range_nrm2(int exponent)
    {
        rocblas_local_handle handle;
        for(int n : {2, 4097})
        {
            host_vector<T> hx(n);
            device_vector<T> dx(n);
            device_vector<T> dr(1);
            ASSERT_EQ(dx.memcheck(), hipSuccess);
            ASSERT_EQ(dr.memcheck(), hipSuccess);
            for(bool zero : {false, true})
            {
                for(int i = 0; i < n; ++i)
                    hx[i] = T(0);
                if(!zero)
                {
                    hx[0] = std::ldexp(T(3), exponent);
                    hx[n - 1] = std::ldexp(T(-4), exponent);
                }
                const T expected = zero ? T(0) : std::ldexp(T(5), exponent);
                ASSERT_EQ(dx.transfer_from(hx), hipSuccess);
                for(bool i64 : {false, true})
                    for(auto mode : {rocblas_pointer_mode_host, rocblas_pointer_mode_device})
                    {
                        SCOPED_TRACE(::testing::Message() << "n=" << n << " exponent=" << exponent
                                     << " zero=" << zero << " i64=" << i64 << " mode=" << mode);
                        T actual = std::numeric_limits<T>::quiet_NaN();
                        ASSERT_EQ(rocblas_set_pointer_mode(handle, mode), rocblas_status_success);
                        T* result = &actual;
                        if(mode == rocblas_pointer_mode_device)
                        {
                            ASSERT_EQ(hipMemcpy(dr, &actual, sizeof(T), hipMemcpyHostToDevice), hipSuccess);
                            result = dr;
                        }
                        const auto status = i64
                            ? rocblas_nrm2_64<T>(handle, n, dx, 1, result)
                            : rocblas_nrm2<T>(handle, n, dx, 1, result);
                        ASSERT_EQ(status, rocblas_status_success);
                        if(mode == rocblas_pointer_mode_device)
                            ASSERT_EQ(hipMemcpy(&actual, dr, sizeof(T), hipMemcpyDeviceToHost), hipSuccess);
                        ASSERT_TRUE(std::isfinite(actual));
                        if(zero)
                            EXPECT_EQ(actual, T(0));
                        else
                        {
                            ASSERT_GT(actual, T(0));
                            const T lo = std::nextafter(std::nextafter(expected, T(0)), T(0));
                            const T hi = std::nextafter(std::nextafter(expected, std::numeric_limits<T>::infinity()),
                                                        std::numeric_limits<T>::infinity());
                            EXPECT_GE(actual, lo);
                            EXPECT_LE(actual, hi);
                        }
                    }
            }
        }
    }

    TEST(nrm2_exact_range, single)
    {
        exact_range_nrm2<float>(-100);
        exact_range_nrm2<float>(100);
    }

    TEST(nrm2_exact_range, double_precision)
    {
        exact_range_nrm2<double>(-900);
        exact_range_nrm2<double>(900);
    }

} // namespace
