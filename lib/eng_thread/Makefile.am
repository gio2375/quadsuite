noinst_LIBRARIES = libeng_thread.a

libeng_thread_a_SOURCES = eng_thread.h eng_thread.cpp \
			eng_message_thread.h eng_message_thread.cpp \
			eng_thread_msg_queue.h eng_thread_msg_queue.cpp \
			eng_thread_sync.h

INCLUDES = -I@top_srcdir@/

noinst_PROGRAMS = test_eng_message_thread test_eng_thread

test_eng_message_thread_SOURCES = test_eng_message_thread.cpp
test_eng_message_thread_LDADD = libeng_thread.a -lpthread

test_eng_thread_SOURCES = test_eng_thread.cpp
test_eng_thread_LDADD = libeng_thread.a -lpthread

EXTRA_DIST = test_eng_message_thread.sln eng_thread.vcproj \
		test_eng_message_thread.vcproj test_eng_thread.vcproj