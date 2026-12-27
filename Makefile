# Copyright (C) 2025 Robert Amstadt
# SPDX-License-Identifier: GPL-3.0-only

CC = gcc
CFLAGS = -std=c99 -Wall -fPIC -DPIC
LDFLAGS = -shared -lm
STRIP = strip

PLUGIN_NAME = lpf
PLUGIN_DIR = $(PLUGIN_NAME).lv2

# LV2 bundle build targets
all: $(PLUGIN_DIR)/$(PLUGIN_NAME).so

$(PLUGIN_DIR)/$(PLUGIN_NAME).so: $(PLUGIN_NAME).c
	@mkdir -p $(PLUGIN_DIR)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)
	$(STRIP) $@
	cp manifest.ttl $(PLUGIN_DIR)/
	cp $(PLUGIN_NAME).ttl $(PLUGIN_DIR)/

# Test target
test: $(PLUGIN_DIR)/$(PLUGIN_NAME).so test_$(PLUGIN_NAME)
	./test_$(PLUGIN_NAME)

test_$(PLUGIN_NAME): test_$(PLUGIN_NAME).c $(PLUGIN_NAME).c
	$(CC) $(CFLAGS) -o $@ $< $(PLUGIN_NAME).c -lm

install: all
	@mkdir -p $(HOME)/.lv2
	cp -r $(PLUGIN_DIR) $(HOME)/.lv2/

install-system: all
	@mkdir -p /usr/local/lib/lv2
	cp -r $(PLUGIN_DIR) /usr/local/lib/lv2/

clean:
	rm -rf $(PLUGIN_DIR)

.PHONY: all install install-system clean
