CC = gcc
CFLAGS = -O0 -g -Wall -Wextra
BUILD = build
OBJECTS = $(BUILD)/main.o $(BUILD)/light.o

$(BUILD)/light: $(OBJECTS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: %.c light.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

.PHONY: clean
clean:
	$(RM) build/main.o build/light.o build/light build-arm/main.o build-arm/light.o build-arm/light
