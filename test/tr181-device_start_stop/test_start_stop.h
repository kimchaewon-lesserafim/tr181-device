#ifndef __TEST_START_STOP_H__
#define __TEST_START_STOP_H__

int test_setup(void** state);
int test_teardown(void** state);

void test_can_start_plugin(void** state);
void test_can_stop_plugin(void** state);

#endif
