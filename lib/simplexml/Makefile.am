noinst_LIBRARIES = libsimplexml.a

libsimplexml_a_SOURCES = EngXmlNotify.h EngXmlParser.h EngXmlUtil.h EngXmlStream.h EngXmlStream.cpp

INCLUDES = -I@top_srcdir@/


noinst_PROGRAMS = test
test_SOURCES = test.cpp EngXmlNotifySample.h
test_LDADD = libsimplexml.a

EXTRA_DIST = SimpleXMLlib.sln SimpleXMLlib.vcproj test.vcproj \
	SimpleXmlLib.dsw SimpleXmlLib.dsp test.dsp \
	test.xml
