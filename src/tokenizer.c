#include "tokenizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <swel.h>
#include <tokenizer_private.h>
#include <regex.h>


static SWEL_Token_t* SWEL_AllocateToken() {
  SWEL_Token_t* token;

  token = malloc(sizeof(SWEL_Token_t));

  memset(token, 0, sizeof(SWEL_Token_t));

  return token;
}

static void SWEL_DeallocateToken(SWEL_Token_t* token) {
  free(token);
}

static void SWEL_DestroyToken(SWEL_Token_t* token) {
  if (!token) return;

  while (token->children) {
    SWEL_Token_t* next = token->children->next;

    SWEL_DestroyToken(token->children);

    token->children = next;
  }

  SWEL_DeallocateToken(token);
}

int tokenCalls = 0;

typedef struct SWEL_TokenTrialIterator_s SWEL_TokenTrialIterator_t;

struct SWEL_TokenTrialIterator_s {
  SWEL_TokenSyntaxElement_t *element;
  SWEL_TokenSyntaxUnion_t *syntax;
  const char* source;

  SWEL_TokenTrialIterator_t *children[2];
};

static SWEL_TokenTrialIterator_t* SWEL_CreateTokenTrialIterator() {
  SWEL_TokenTrialIterator_t *out = malloc(sizeof(SWEL_TokenTrialIterator_t));

  memset(out, 0, sizeof(SWEL_TokenTrialIterator_t));

  return out;
}

static void SWEL_DestroyTokenTrialIterator(SWEL_TokenTrialIterator_t* iter) {
  if (!iter) return;

  SWEL_DestroyTokenTrialIterator(iter->children[0]);
  SWEL_DestroyTokenTrialIterator(iter->children[1]);

  free(iter);
}

static int SWEL_TrialIteratorNext(SWEL_TokenTrialIterator_t *iter) {
  if (!iter) return 0;

  if (SWEL_TrialIteratorNext(iter->children[1])) {
    return 1;
  }

  SWEL_DestroyTokenTrialIterator(iter->children[1]);
  iter->children[1] = NULL;
  
  if (SWEL_TrialIteratorNext(iter->children[0])) {
    return 1;
  }

  SWEL_DestroyTokenTrialIterator(iter->children[0]);
  iter->children[0] = NULL;

  if (iter->syntax && iter->syntax->next) {
    iter->syntax = iter->syntax->next;
    return 1;
  }

  iter->syntax = NULL;

  if (iter->element && iter->element->next) {
    iter->element = iter->element->next;
    return 1;
  }

  iter->element = NULL;

  return 0;
}

static int SWEL_TryTokenizerSequence(const char* p, const char* text) {
  int i;

  for (i = 0; text[i]; i++) {
    if (p[i] != text[i]) {
      return -1;
    }
  }

  return i;
}

static SWEL_Token_t* SWEL_TryToken(const char* source, SWEL_TokenSyntaxElement_t* elements, SWEL_TokenTrialIterator_t *iter);

static int SWEL_TryTokenizerToken(const char* p, SWEL_TokenSyntaxElement_t *current, SWEL_Token_t ***nextChildren, SWEL_TokenTrialIterator_t *iter) {
  SWEL_TokenSyntaxUnion_t *syntax = iter->syntax;

  if (!syntax) {
    syntax = current->token->syntax;
  }

  for (; syntax; syntax = syntax->next) {
    if (!iter->children[0])
      iter->children[0] = SWEL_CreateTokenTrialIterator();

    SWEL_Token_t *token = SWEL_TryToken(p, syntax->elements, iter->children[0]);

    if (!token) {
      SWEL_DestroyTokenTrialIterator(iter->children[0]);
      SWEL_DestroyTokenTrialIterator(iter->children[1]);
      iter->children[0] = iter->children[1] = NULL;
      continue;
    }

    token->tokenId = current->token->tokenId;
    token->tokenName = current->token->name;

    if (!current->next) {
      iter->syntax = syntax;
      **nextChildren = token;
      *nextChildren = &token->next;
      return token->end - p;
    }

    if (!iter->children[1])
      iter->children[1] = SWEL_CreateTokenTrialIterator();

    SWEL_Token_t *continued = SWEL_TryToken(SWEL_IgnoreWhitespaces(token->end), current->next, iter->children[1]);

    if (!continued) {
      SWEL_DestroyToken(token);
      SWEL_DestroyTokenTrialIterator(iter->children[0]);
      SWEL_DestroyTokenTrialIterator(iter->children[1]);
      iter->children[0] = iter->children[1] = NULL;
      continue;
    }
    
    **nextChildren = token;
    *nextChildren = &token->next;

    if (continued->children) {
      **nextChildren = continued->children;
      *nextChildren = &continued->children->next;

      for (; **nextChildren; *nextChildren = &(**nextChildren)->next);
    }

    iter->syntax = syntax;
    return continued->end - p;
  }

  iter->syntax = syntax;

  return -1;
}

static SWEL_Token_t* SWEL_TryToken(const char* source, SWEL_TokenSyntaxElement_t* elements, SWEL_TokenTrialIterator_t *iter) {
  static const char *elementTypes[4];

  elementTypes[SWEL_TOKENIZER_TOKEN] = "SWEL_TOKENIZER_TOKEN";
  elementTypes[SWEL_TOKENIZER_REGEX] = "SWEL_TOKENIZER_REGEX";
  elementTypes[SWEL_TOKENIZER_SEQUENCE] = "SWEL_TOKENIZER_SEQUENCE";

  SWEL_Token_t out;
  SWEL_TokenSyntaxElement_t *current;
  SWEL_Token_t **nextChildren = &out.children;

  if (!iter->source) {
    iter->source = source;
  }

  out.begin = source;
  out.end = source;
  out.children = NULL;
  out.next = NULL;

  const char* p = iter->source;

  if (!iter->element) {
    iter->element = elements;
  }

  // printf("\033[35mSteps:\033[0m\n");

  for (current = iter->element; current; current = current->next) {
    // printf("\t\033[35m%s: %s\033[0m\n", elementTypes[current->type], current->text);
  }

  int success = 0;

  for (current = iter->element; current; current = current->next) {
    // printf("\033[34m[SWEL_TryToken]: %s on \"%s\"\033[0m\n", current->text, p);
    int valid = 0;
    const char* previousOccupation = current->occupiedOn;

    iter->source = p;
    tokenCalls++;
    current->occupiedOn = p;

    if (previousOccupation == p) {
      continue;
    }

    switch (current->type) {
      case SWEL_TOKENIZER_SEQUENCE: {
        int length = SWEL_TryTokenizerSequence(p, current->text);

        if (length != -1) {
          valid = 1;
          p += length;
        }

        break;
      }

      case SWEL_TOKENIZER_TOKEN: {
        int length = SWEL_TryTokenizerToken(p, current, &nextChildren, iter);

        if (length != -1) {
          valid = 1;
          success = 1;

          p += length;
        }

        break;
      }

      case SWEL_TOKENIZER_REGEX: {
        int matchIndex;
        int matchLength = 0;

        current->regex = re_compile(current->text);

        matchIndex = re_matchp(current->regex, p, &matchLength);
        
        // printf("Regex %llu: match at %i, %i characters\n", current->regex, matchIndex, matchLength);

        if (matchIndex) {
          break;
        }

        p += matchLength;
        valid = 1;
        break;
      }
    }

    current->occupiedOn = previousOccupation;

    if (!valid) {
      // printf("Failure on %s\n", current->text);
      SWEL_DestroyToken(out.children);
      return NULL;
    }

    // printf("Success on %s, new pos: %s\n", current->text, p);

    out.end = p;

    p = SWEL_IgnoreWhitespaces(p);

    if (success) break;
  }

  iter->element = current;

  // printf("Success\n");

  SWEL_Token_t *result = SWEL_AllocateToken();

  memcpy(result, &out, sizeof(SWEL_Token_t));

  return result;
}

SWEL_Token_t* SWEL_Tokenize(const char* source, SWEL_Tokenizer_t* tokenizer) {
  SWEL_Token_t *result;
  SWEL_TokenTraits_t* traits;
  SWEL_TokenSyntaxUnion_t* syntax;
  const char* newSource;
  int i = 0;

  for (traits = tokenizer->tokenTraits; traits; traits = traits->next) {
    i = 0;

    if (traits->private) continue;

    for (syntax = traits->syntax; syntax; syntax = syntax->next) {
      i++;
      SWEL_TokenTrialIterator_t *iter = SWEL_CreateTokenTrialIterator();

      int attempt = 0;

      while (1) {
        attempt++;

        // printf("\033[33mTrying %s/%i on string: \"%s\", attempt %i\033[0m\n", traits->name, i, source, attempt);
        result = SWEL_TryToken(source, syntax->elements, iter);

        if (!result) break;

        result->tokenId = traits->tokenId;
        result->tokenName = traits->name;

        newSource = SWEL_IgnoreWhitespaces(result->end);

        if (!*newSource) break;

        result->next = SWEL_Tokenize(newSource, tokenizer);

        if (result->next) break;

        SWEL_DestroyToken(result);
        result = NULL;

        if (!SWEL_TrialIteratorNext(iter)) {
          break;
        }
      }

      SWEL_DestroyTokenTrialIterator(iter);

      if (result) break;
    }

    if (result) break;
  }

  if (!result) return NULL;

  printf("Tokenization operations: %i\n", tokenCalls);

  return result;
}