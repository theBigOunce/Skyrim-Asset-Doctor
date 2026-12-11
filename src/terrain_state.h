#pragma once

#include <cstdint>

namespace AssetDoctor::TerrainState
{
	// Caller serializes this small gate with its state mutex.
	class RequestGate
	{
	public:
		[[nodiscard]] bool TryQueue(std::uint64_t& token) noexcept
		{
			if (suspended_ || pending_) { return false; }
			pending_ = true;
			token = generation_;
			return true;
		}

		[[nodiscard]] bool MayRun(std::uint64_t token) const noexcept
		{
			return pending_ && !suspended_ && token == generation_;
		}

		[[nodiscard]] bool IsCurrent(std::uint64_t token) const noexcept
		{
			return !suspended_ && token == generation_;
		}

		void Finish() noexcept { pending_ = false; }
		void Reset() noexcept { ++generation_; }
		void Suspend() noexcept { suspended_ = true; ++generation_; }
		void Resume() noexcept { suspended_ = false; ++generation_; }
		[[nodiscard]] bool Pending() const noexcept { return pending_; }

	private:
		std::uint64_t generation_{};
		bool pending_{};
		bool suspended_{};
	};
}
