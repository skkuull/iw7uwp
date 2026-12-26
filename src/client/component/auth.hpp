#pragma once

namespace auth
{
	// This player's id, the same kind iw7-mod uses (the hash of a key stored on this machine).
	// Servers and other players see it as "xuid".
	uint64_t get_guid();
}
