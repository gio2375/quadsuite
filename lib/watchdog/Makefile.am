noinst_LIBRARIES = libwatchdog.a

libwatchdog_a_SOURCES = \
	wd_thread.h \
	wd_thread.cpp \
	watchdog.h \
	watchdog.cpp \
	watchdog_flag.h \
	watchdog_flag.cpp \
	watchdog_file.h \
	watchdog_file.cpp


EXTRA_DIST = libwatchdog.vcproj

INCLUDES = -I$(top_srcdir)/include



noinst_PROGRAMS = test
test_SOURCES = test.cpp
test_LDADD = libwatchdog.a -lpthread
test_LDFLAGS = -static
