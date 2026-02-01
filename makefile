ifeq ($(OS), Windows_NT)
	LIBS = lib/winlibraylib.a -lopengl32 -lgdi32 -lwinmm
else
	UNAME_S = $(shell uname -s)
	ifeq ($(UNAME_S), Linux)
		LIBS = lib/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11
	endif
endif

SRC = src/main.cpp

TARGET = main
	
all: $(TARGET)

$(TARGET): $(SRC)
	g++ -std=c++17 -Iincludes $(SRC) -o $(TARGET) $(LIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f main
