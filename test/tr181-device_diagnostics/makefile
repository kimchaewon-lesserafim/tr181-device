include ../test_defines.mk

DUMMY_BE_SRC_DIR = ../dummy_back_end
DUMMY_BE_SOURCES = $(wildcard $(DUMMY_BE_SRC_DIR)/*.c)

TARGET = run_test
SOURCES += $(wildcard ./*.c) $(DUMMY_BE_SOURCES)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o))) 

WRAP_FUNC=-Wl,--wrap=amxm_execute_function,--wrap=amxp_subproc_find,--wrap=amxp_slot_connect,--wrap=debug_info_start,--wrap=amxb_call
MOCK_WRAP=amxm_execute_function, debug_info_start, amxb_call

LDFLAGS += -g $(WRAP_FUNC)

include ../test_targets.mk
