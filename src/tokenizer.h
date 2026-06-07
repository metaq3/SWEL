#ifndef SWEL_TOKENIZER_H
#define SWEL_TOKENIZER_H

#include <stddef.h>
#include <stdint.h>

struct SWEL_Tokenizer_s;
struct SWEL_Token_s;

typedef struct SWEL_Tokenizer_s SWEL_Tokenizer_t;
typedef struct SWEL_Token_s SWEL_Token_t;

struct SWEL_Token_s {
  const char* tokenName;
  int tokenId;
  const char* begin;
  const char* end;
  SWEL_Token_t *children;
  SWEL_Token_t *next;
};

SWEL_Tokenizer_t* SWEL_CreateTokenizer();
void SWEL_DestroyTokenizer(SWEL_Tokenizer_t* tokenizer);

void SWEL_AddToken(SWEL_Tokenizer_t* tokenizer, const char *name, int tokenId, const char* const *syntax, uint8_t isPrivate);

void SWEL_FinishTokenizer(SWEL_Tokenizer_t *tokenizer);

SWEL_Token_t* SWEL_Tokenize(const char* source, SWEL_Tokenizer_t* tokenizer);

#endif