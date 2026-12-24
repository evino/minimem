#pragma once

// Detects the CPU's cache sizes, then measures latency for buffers that double
// in size from well inside L1d to well past the last cache level, printing one
// row per size and then a bar chart of the medians. Returns 0 on success, or prints an error and returns -1.
int Sweep(void);
