noinst_LIBRARIES = libtlab_config.a

libtlab_config_a_SOURCES = tlab_config.h tlab_config.c

INCLUDES = -I@top_srcdir@/


noinst_PROGRAMS = test \
	config_set_value config_get_value config_del_value

test_SOURCES = test.c
test_LDADD = libtlab_config.a

config_set_value_SOURCES = config_set_value.cpp
config_set_value_LDADD = libtlab_config.a

config_get_value_SOURCES = config_get_value.cpp
config_get_value_LDADD = libtlab_config.a

config_del_value_SOURCES = config_del_value.cpp
config_del_value_LDADD = libtlab_config.a

EXTRA_DIST = tlab_config.vcproj
