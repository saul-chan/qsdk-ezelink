.PHONY : clean

CFLAGS  = -O0 -g -I/usr/include/json/ -I./eze 
CPPFLAGS = -Wall -g -O0 -std=c++11 -I/usr/include/json/ -I./eze 
LDFLAGS =

CPPSOURCES = main.cpp
CSOURCES = base64.c

CPPOBJECTS = $(CPPSOURCES:.cpp=.o)
COBJECTS = $(CSOURCES:.c=.o)

EZEOBJ  = $(wildcard eze/*.o)
LIBS = -ljson-c -lmbedcrypto

TARGET=ezemon

all: $(TARGET)

.PHONY : ezelibs
ezelibs:
	$(MAKE) -C eze 

clean:
	$(MAKE) -C eze clean
	rm -f $(COBJECTS) $(CPPOBJECTS) $(TARGET) 

$(TARGET):ezelibs $(CPPOBJECTS)
	$(CXX) $(CPPFLAGS) -o $@ $(CPPOBJECTS) $(EZEOBJ) $(LDFLAGS) $(LIBS)

.cpp.o:
	$(CXX) $(CPPFLAGS) -c $<  -o $@

.c.o:
	$(CC) $(CFLAGS) -c $<  -o $@

#log.o: $(CXX) log.cpp $(CFLAGS) $(LDFLAGS) $(LIBS) $(PAROBJ)
#radconn.o:  $(CFLAGS) $(OBJECTS) $(LIBS) $(PAROBJ)
#radiusd.o:  $(CFLAGS) $(OBJECTS) $(LDFLAGS) $(LIBS) $(PAROBJ)
	
# Show variables (for debug use only.)
show:
	@echo 'TARGET       :' $(TARGET)
	@echo 'CFLAGS       :' $(CFLAGS)
	@echo 'CPPFLAGS     :' $(CPPFLAGS)
	@echo 'LDFLAGS      :' $(LDFLAGS)
	@echo 'CSOURCES     :' $(CSOURCES)
	@echo 'CPPSOURCES   :' $(CPPSOURCES)
	@echo 'COBJECTS     :' $(COBJECTS)
	@echo 'CPPOBJECTS   :' $(CPPOBJECTS)
	@echo 'LIBS         :' $(LIBS)
	@echo 'CC           :' $(CC)
	@echo 'CXX          :' $(CXX)

## End of the Makefile ##  Suggestions are welcome  ## All rights reserved ##
############################################################################# 
