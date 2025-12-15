noinst_LIBRARIES = libeng_websrv.a

libeng_websrv_a_SOURCES = eng_websrv_lib.h eng_websrv_lib.cpp \
	eng_websrv_d.h eng_websrv_d.cpp


EXTRA_DIST = eng_websrv_lib.vcproj test_websrv_lib.vcproj test_websrv_lib.sln

noinst_PROGRAMS = test_websrv_lib
test_websrv_lib_SOURCES = test_websrv_lib.cpp
test_websrv_lib_LDADD = libeng_websrv.a
test_websrv_lib_LDFLAGS = -static


