#pragma once

#include "Hazel/Core/Base.h"

/* TODO
		Integrate nsimd library (https://github.com/agenium-scale/nsimd)
*/

namespace Hazel::Audio
{
	HZ_FORCE_INLINE bool IsAligned(const void* p) noexcept
	{
		return (((uintptr_t)p) & 31) == 0;
	}

	namespace Impl
	{
		HZ_FORCE_INLINE float FindMin(__m256 values) noexcept
		{
#ifdef __GNUC__
			return std::min({ values[0],values[1], values[2],values[3],
							values[4], values[5], values[6] , values[7] });
#else
			return std::min({ values.m256_f32[0],values.m256_f32[1], values.m256_f32[2],values.m256_f32[3],
							values.m256_f32[4], values.m256_f32[5], values.m256_f32[6] , values.m256_f32[7] });
#endif
		}
		HZ_FORCE_INLINE float FindMax(__m256 values) noexcept
		{
#ifdef __GNUC__
			return std::max({ values[0],values[1], values[2],values[3],
							values[4], values[5], values[6] , values[7] });
#else
			return std::max({ values.m256_f32[0],values.m256_f32[1], values.m256_f32[2],values.m256_f32[3],
							values.m256_f32[4], values.m256_f32[5], values.m256_f32[6] , values.m256_f32[7] });
#endif
		}
	} // namespace Impl

	static std::pair<float, float> FindMinAndMaxRange(const float* values, size_t numValues) noexcept
	{
		if (numValues <= 0)
			return std::pair<float, float>();

		const float first(*values++);
		std::pair<float, float> r(first, first);

		while (--numValues > 0)
		{
			const float v(*values++);

			if (r.second < v) r.second = v;
			if (v < r.first)  r.first = v;
		}

		return r;
	}

	class VectorizedOperation
	{
	private:
		VectorizedOperation() = delete;
	public:
		static std::pair<float, float> FindMinAndMax(const float* source, size_t numValues) noexcept
		{
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
			static constexpr int numParallelValues = 8;
			size_t numLongOperations = numValues / numParallelValues;

			if (numLongOperations > 1)
			{
				__m256 min, max;

				if (IsAligned(source))
				{
					min = _mm256_load_ps(source);
					max = min;

					while (--numLongOperations > 0)
					{
						source += numParallelValues;
						const __m256 v = _mm256_load_ps(source);
						min = _mm256_min_ps(min, v);
						max = _mm256_max_ps(max, v);
					}
				}
				else
				{
					min = _mm256_loadu_ps(source);
					max = min;

					while (--numLongOperations > 0)
					{
						source += numParallelValues;
						const __m256 v = _mm256_loadu_ps(source);
						min = _mm256_min_ps(min, v);
						max = _mm256_max_ps(max, v);
					}
				}

				std::pair<float, float> result(Impl::FindMin(min), Impl::FindMax(max));

				numValues &= (numParallelValues - 1);
				source += numParallelValues;

				for (size_t i = 0; i < numValues; ++i)
					result = std::pair<float, float>(std::min(source[i], result.first),
													 std::max(source[i], result.second));

				return result;
			}

			return FindMinAndMaxRange(source, numValues);
#else
			// Not implemented
			HZ_CORE_ASSERT(false);
			return {};
#endif
		}

		static void Add(float* destination, const float* source, size_t numValues)
		{
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
			static constexpr int numParallelValues = 8;
			size_t numLongOperations = numValues / numParallelValues;

			if (numLongOperations > 1)
			{
				__m256 a, b;

				auto loadSource = [&source, bSourceAligned = IsAligned(source)] { return bSourceAligned ? _mm256_load_ps(source) : _mm256_loadu_ps(source); };
				auto loadDestination = [&destination, bDestinationAligned = IsAligned(destination)] { return bDestinationAligned ? _mm256_load_ps(destination) : _mm256_loadu_ps(destination); };

				while (numLongOperations-- > 0)
				{
					a = loadSource();
					b = loadDestination();
					
					const __m256 res = _mm256_add_ps(a, b);
#ifdef __GNUC__
					std::memcpy(destination, &res, sizeof(res));
#else
					std::memcpy(destination, res.m256_f32, sizeof(res));
#endif

					source += numParallelValues;
					destination += numParallelValues;
				}

				numValues &= (numParallelValues - 1);
				source += numParallelValues;
				destination += numParallelValues;

				for (size_t i = 0; i < numValues; ++i, ++destination, ++source)
					*destination += *source;
			}
			else
			{
				for (size_t i = 0; i < numValues; ++i, ++destination, ++source)
					*destination += *source;
			}
#else
			// Not implemented
			HZ_CORE_ASSERT(false);
#endif
		}
	};

} // namespace Hazel::Audio
