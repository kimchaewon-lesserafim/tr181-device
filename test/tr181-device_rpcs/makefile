include ../test_defines.mk

DUMMY_BE_SRC_DIR = ../dummy_back_end
DUMMY_BE_SOURCES = $(wildcard $(DUMMY_BE_SRC_DIR)/*.c)

TARGET = run_test
SOURCES += $(wildcard ./*.c) $(DUMMY_BE_SOURCES)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o))) 

include ../test_targets.mk
