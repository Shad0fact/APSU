#include "detector.h"
#include "bit_stream.h"

int main(void) {
    return run_bit_stream(detector_read);
}
