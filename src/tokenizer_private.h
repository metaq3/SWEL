#ifndef SWEL_TOKENIZER_PRIVATE_H
#define SWEL_TOKENIZER_PRIVATE_H

#include <re.h>
#include <stdint.h>
#include <swel.h>

struct SWEL_TokenSynax_s;

typedef struct SWEL_TokenSyntaxElement_s SWEL_TokenSyntaxElement_t;
typedef struct SWEL_TokenSyntaxUnion_s SWEL_TokenSyntaxUnion_t;
typedef struct SWEL_TokenTraits_s SWEL_TokenTraits_t;

typedef enum {
  SWEL_TOKENIZER_SEQUENCE,
  SWEL_TOKENIZER_TOKEN,
  SWEL_TOKENIZER_REGEX
} SWEL_TokenSyntaxElementType_t;

struct SWEL_TokenSyntaxElement_s {
  SWEL_TokenSyntaxElementType_t type;
  const char* text;
  SWEL_TokenTraits_t *token;
  re_t regex;
  const char* occupiedOn;

  SWEL_TokenSyntaxElement_t *next;
};

struct SWEL_TokenSyntaxUnion_s {
  SWEL_TokenSyntaxElement_t *elements;
  SWEL_TokenSyntaxUnion_t *next;
};

struct SWEL_TokenTraits_s {
  const char* name;
  int tokenId;
  uint8_t private;
  SWEL_TokenSyntaxUnion_t *syntax;
  SWEL_TokenTraits_t *next;
};

struct SWEL_Tokenizer_s {
  SWEL_TokenTraits_t* tokenTraits;
};

const char* SWEL_IgnoreWhitespaces(const char* text);

#endif