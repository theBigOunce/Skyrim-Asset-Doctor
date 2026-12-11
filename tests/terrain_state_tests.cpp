#include "../src/terrain_state.h"

#include <cassert>
#include <cstdint>

int main()
{
	using AssetDoctor::TerrainState::RequestGate;
	RequestGate gate;
	std::uint64_t request{};

	assert(gate.TryQueue(request));
	assert(gate.MayRun(request));
	assert(!gate.TryQueue(request)); // at most one pending or in-flight request

	gate.Reset();
	assert(!gate.TryQueue(request)); // reset cannot abandon an already queued task
	assert(!gate.MayRun(0)); // pre-reset work cannot enter engine inspection
	gate.Finish();
	assert(gate.TryQueue(request));
	assert(gate.MayRun(request));

	gate.Suspend();
	assert(!gate.MayRun(request));
	gate.Resume();
	assert(!gate.MayRun(request)); // resumed session still rejects the prior token
	assert(!gate.TryQueue(request));
	gate.Finish();
	assert(gate.TryQueue(request));
	assert(gate.MayRun(request));
	gate.Finish();
}
