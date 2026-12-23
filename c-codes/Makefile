PROJECT := core

SRC_DIR   := src
INC_DIR   := include
BUILD_DIR := build
PACKAGES  :=

CC       := cc
CXX      := c++
CFLAGS   := -O2 -Wall -Wextra $(shell pkg-config --cflags $(PACKAGES))
CXXFLAGS := $(CFLAGS) -std=c++20
LDFLAGS  :=
LDLIBS   := $(shell pkg-config --libs $(PACKAGES))

OBJS     := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(wildcard $(SRC_DIR)/*.c))
OBJS     += $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(wildcard $(SRC_DIR)/*.cpp))
DEPS     := $(patsubst %.o,%.d,$(OBJS))

TARGET    := $(BUILD_DIR)/$(PROJECT)

Q := @
E := $(Q)echo

all: $(TARGET)

$(BUILD_DIR):
	$(Q) mkdir -p $@

$(TARGET): $(OBJS)
	$(E) "  LINK     " $@
	$(Q) $(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(E) "  CC       " $<
	$(Q) $(CC) $(CFLAGS) -I$(INC_DIR) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(E) "  CXX      " $<
	$(Q) $(CXX) $(CXXFLAGS) -I$(INC_DIR) -MMD -MP -c $< -o $@

clean:
	$(E) "  CLEAN"
	$(Q) rm -rf $(BUILD_DIR)

-include $(DEPS)

.PHONY: all clean
