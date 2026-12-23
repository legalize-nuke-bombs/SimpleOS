//
// Created by nikita on 23.12.2026.
//


// TODO probably pragma once should be used instead of this shit

#ifndef SIMPLEOS_VPRINTER_H
#define SIMPLEOS_VPRINTER_H

void printer_create();
void printer_destroy();

void printer_put_char(char c);
void printer_print(const char* str);
void printer_println(const char* str);
void printer_flush();

#endif //SIMPLEOS_VPRINTER_H
