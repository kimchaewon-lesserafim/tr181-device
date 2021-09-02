#include <stdlib.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include "test_start_stop.h"

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_can_start_plugin),
        cmocka_unit_test(test_can_stop_plugin),
    };
    return cmocka_run_group_tests(tests, test_setup, test_teardown);
}
