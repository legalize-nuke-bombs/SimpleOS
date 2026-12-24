//
// Created by nikita on 23.12.2026.
//

#pragma once

void printer_create();
void printer_destroy();

void printer_put_char(char c);
void printer_print(const char* str);
void printer_println(const char* str);
void printer_flush();
