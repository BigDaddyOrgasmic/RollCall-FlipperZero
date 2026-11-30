#include "../helpers/rc_logic.h"
#include <stdio.h>

static int failures, checks;
#define CHECK(c, ...)       \
    do {                    \
        checks++;           \
        if(!(c)) {          \
            failures++;     \
            printf("  FAIL %s:%d ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                         \
            printf("\n");                                \
        }                   \
    } while(0)

int main(void) {
    CHECK(rc_is_new_press(false, 5, 0, 100, 0, 500), "first press must register");
    CHECK(rc_is_new_press(true, 6, 5, 100, 90, 500), "different parcel must register");
    CHECK(!rc_is_new_press(true, 5, 5, 100, 90, 500), "same parcel inside the gap is one press");
    CHECK(rc_is_new_press(true, 5, 5, 900, 300, 500), "same parcel after the gap is a new press");
    CHECK(rc_fingerprint(0, 24) != rc_fingerprint(0, 32), "length must separate fps");
    CHECK(rc_fingerprint(0, 24) != rc_fingerprint(1, 24), "hash must separate fps");
    CHECK((rc_fingerprint(0, 24) & 0xFF) != 0, "low byte must not be empty");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
