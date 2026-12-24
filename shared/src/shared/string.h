//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_SHARED_STRING_H
#define SIMPLEOS_SHARED_STRING_H

#include "types.h"
#include "string/printf/printf.h"

uint64_t strlen(const char* input);

int strcmp(const char *first, const char *second);
int strcmp_case_soft(const char *first, const char *second);

char *stpcpy(char *output, const char *input);
char* strdup(const char* string, void* (*alloc)(uint64_t));
unsigned long long strtoull(const char *input, char **end, int base);

bool string16_from_ascii(const char *input, char16_t *output, uint64_t capacity);
bool string16_to_ascii(const char16_t *input, char *output, uint64_t capacity);
bool string16_equals_ascii(const char16_t *input, const char *ascii);

bool is_space(char c);
char to_lower(char c);

// TODO мб сюда нужен какой-то абстрактный хелпер для примитивного парсинга.
// задача читать по словам чтобы распарсить аргументы есть уже в консоли загрузчика, в парсере конфигов ядра
// (с какими аргументами запускать init) и теперь в vterminal

#endif //SIMPLEOS_SHARED_STRING_H
