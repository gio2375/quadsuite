noinst_LIBRARIES = libengpidprocess.a

libengpidprocess_a_SOURCES = \
	cenpidprocess.h cenpidprocess.cpp \
	eng_daemon_monitor.h eng_daemon_monitor.cpp

INCLUDES = -I@top_srcdir@/


noinst_PROGRAMS = test_enpidprocess test_daemon_monitor

test_enpidprocess_SOURCES = test_enpidprocess.cpp
test_enpidprocess_LDADD = libengpidprocess.a

test_daemon_monitor_SOURCES = test_daemon_monitor.cpp
test_daemon_monitor_LDADD = libengpidprocess.a


EXTRA_DIST = eng_pid_process.vcproj test_eng_pid_process.sln test_eng_pid_process.vcproj

