//
// Created by nikita on 07.12.2026.
//


#include "lexer.h"


struct token lexer_next(struct lexer *lex) {
    while (*lex->cursor == ' ' || *lex->cursor == '\t' || *lex->cursor == '\r' || *lex->cursor == '\n') {
        lex->cursor++;
    }
    const char *start = lex->cursor;
    while (*lex->cursor != '\0' && *lex->cursor != ' ' && *lex->cursor != '\t' && *lex->cursor != '\r' && *lex->cursor != '\n') {
        lex->cursor++;
    }
    return (struct token){ .ptr = start, .len = (uint64_t)(lex->cursor - start) };
}