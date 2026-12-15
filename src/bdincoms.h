#pragma once

#include <avr/pgmspace.h>
#include <stdint.h>
#include "vm.h"

void command_ls(const char* path);
void command_cat(const char* path);
void command_write(const char* filename, const char* content);
void command_write_hex(const char* filename, const char* hex);