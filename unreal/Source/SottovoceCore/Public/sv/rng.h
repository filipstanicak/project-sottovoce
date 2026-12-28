// The match's one source of chance. PCG32, seeded as the reference build seeds it, so a seed
// deals the same contracts in both and a recorded match can be replayed across the change.
// No other generator is used: the sequences of the standard ones and the engine's are not specified.
#pragma once

#include <cstdint>

namespace sv {

class Rng {
public:
	explicit Rng(std::uint64_t seed) {
		state_ = 0;
		next();
		state_ += seed;
		next();
	}

	/// Uniform over [low, high], both ends included.
	int range(int low, int high) {
		if (low == high) return low;
		if (low > high) { const int held = low; low = high; high = held; }
		return low + static_cast<int>(bounded(static_cast<std::uint32_t>(high - low) + 1u));
	}

private:
	static constexpr std::uint64_t kStream = (1442695040888963407ULL << 1) | 1ULL;

	std::uint32_t next() {
		const std::uint64_t old = state_;
		state_ = old * 6364136223846793005ULL + kStream;
		const auto shifted = static_cast<std::uint32_t>(((old >> 18) ^ old) >> 27);
		const auto turn = static_cast<std::uint32_t>(old >> 59);
		return (shifted >> turn) | (shifted << ((0u - turn) & 31u));
	}

	/// Rejects the few values that would favour the low end.
	std::uint32_t bounded(std::uint32_t bound) {
		const std::uint32_t threshold = (0u - bound) % bound;
		for (;;) {
			const std::uint32_t drawn = next();
			if (drawn >= threshold) return drawn % bound;
		}
	}

	std::uint64_t state_ = 0;
};

}  // namespace sv
