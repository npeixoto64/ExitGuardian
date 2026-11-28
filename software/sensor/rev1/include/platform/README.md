# Platform boundary

Declare narrow hardware-facing functions using portable C types here. The
firmware and host tests provide different implementations at link time. Never
expose memory-mapped addresses or compiler-specific qualifiers through this API.