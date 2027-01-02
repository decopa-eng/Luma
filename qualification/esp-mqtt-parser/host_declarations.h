#pragma once
/* Host compile-only declarations for the actual pinned mqtt_msg.c TU.
 * No platform, transport, SDK or networking implementation is supplied.
 * Linker GC must remove unused outbound code requiring platform_random.
 */
#include <stdlib.h>
int platform_random(int max);

