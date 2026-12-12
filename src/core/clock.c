#include "core/clock.h"

#include <time.h>

double clock_now_s(void) {
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return now.tv_sec + now.tv_nsec / 1e9;
}

void sleep_ms(int ms) {
	const struct timespec time = {ms / 1000, (ms % 1000) * 1000000L};
	nanosleep(&time, NULL);
}
