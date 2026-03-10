CXX := g++
TARGET := ./bin/unpacker
OBJDIR := obj

ROOTCFLAGS := $(shell root-config --cflags)
ROOTLIBS   := $(shell root-config --libs)

TCLINCLUDES := -I/usr/include/tcl8.6
TCLLIBS := -L/usr/lib/x86_64-linux-gnu -ltk8.6 -lX11 -lXss -lXext -lXft -lfontconfig -lfreetype -lfontconfig -lpthread -ldl -lz -lpthread -lm -L/usr/lib/x86_64-linux-gnu -ltcl8.6 -ldl -lz -lpthread -lm -lm -ldl

CXXFLAGS := -g -O2 -Wall $(ROOTCFLAGS)
CPPFLAGS := -I./include -I./modules/include $(TCLINCLUDES)
LDFLAGS  := $(ROOTLIBS) $(TCLLIBS)

SOURCES := \
	main.cxx \
	src/EventData.cpp \
	src/EventReader.cpp \
	src/EventParser.cpp \
	src/InputAction.cpp \
	src/OutputAction.cpp \
	src/StackAction.cpp \
	src/TreeAction.cpp \
	src/DisplayAction.cpp \
	src/Unpacker.cpp \
	modules/src/ADCV792.cpp \
	modules/src/TDC1190.cpp

OBJECTS := \
	$(OBJDIR)/main.o \
	$(OBJDIR)/EventData.o \
	$(OBJDIR)/EventReader.o \
	$(OBJDIR)/EventParser.o \
	$(OBJDIR)/InputAction.o \
	$(OBJDIR)/OutputAction.o \
	$(OBJDIR)/StackAction.o \
	$(OBJDIR)/TreeAction.o \
	$(OBJDIR)/DisplayAction.o \
	$(OBJDIR)/Unpacker.o \
	$(OBJDIR)/ADCV792.o \
	$(OBJDIR)/TDC1190.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(OBJDIR)/main.o: main.cxx | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/EventData.o: src/EventData.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/EventReader.o: src/EventReader.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/EventParser.o: src/EventParser.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/InputAction.o: src/InputAction.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/OutputAction.o: src/OutputAction.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/StackAction.o: src/StackAction.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/TreeAction.o: src/TreeAction.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/DisplayAction.o: src/DisplayAction.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/Unpacker.o: src/Unpacker.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/ADCV792.o: modules/src/ADCV792.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/TDC1190.o: modules/src/TDC1190.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean distclean
