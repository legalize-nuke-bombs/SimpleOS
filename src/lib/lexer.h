//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_LEXER_H
#define SIMPLEOS_LEXER_H

#include "types.h"

struct lexer {
    const char *cursor;
};

struct token {
    const char *ptr;
    uint64_t len;
};

struct token lexer_next(struct lexer *lex);

#endif //SIMPLEOS_LEXER_H
