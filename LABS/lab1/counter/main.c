#include "counter.h"
#include "bit_stream.h"

int main(void) {
    return run_bit_stream(counter_read);
}
