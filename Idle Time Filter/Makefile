NAME = Hailo_IdleTime_Filter
TARGET_DIR = ..
TYPE = SHARED
SRCS = HailoIdleTimeFilter.cpp
LIBS = be
ifeq ($(DEBUG), 1)
	DEBUGGER = TRUE
endif
WARNINGS = ALL

## Include the Makefile-Engine
DEVEL_DIRECTORY := \
	$(shell findpaths -r "makefile_engine" B_FIND_PATH_DEVELOP_DIRECTORY)
include $(DEVEL_DIRECTORY)/etc/makefile-engine
