#include <stdio.h>
#include <string.h>
#include <swel.h>
#include <stdlib.h>
#include <tokenizer_private.h>

SWEL_Tokenizer_t* SWEL_CreateTokenizer() {
  SWEL_Tokenizer_t* tokenizer = malloc(sizeof(SWEL_Tokenizer_t));

  tokenizer->tokenTraits = NULL;

  return tokenizer;
}

static void SWEL_DestroySyntaxElementList(SWEL_TokenSyntaxElement_t* list) {
  while (list) {
    SWEL_TokenSyntaxElement_t *next = list->next;

    free((void*)list->text);
    free(list);

    list = next;
  }
}

static void SWEL_DestroySyntaxUnion(SWEL_TokenSyntaxUnion_t* syntax) {
  while (syntax) {
    SWEL_TokenSyntaxUnion_t *next = syntax->next;

    SWEL_DestroySyntaxElementList(syntax->elements);
    free(syntax);

    syntax = next;
  }
}

static void SWEL_DestroyTokenTraits(SWEL_TokenTraits_t* traits) {
  while (traits) {
    SWEL_TokenTraits_t *next = traits->next;

    SWEL_DestroySyntaxUnion(traits->syntax);
    free(traits);

    traits = next;
  }
}

void SWEL_DestroyTokenizer(SWEL_Tokenizer_t* tokenizer) {
  if (!tokenizer) return;

  SWEL_DestroyTokenTraits(tokenizer->tokenTraits);

  free(tokenizer);
}

const char* SWEL_IgnoreWhitespaces(const char* p) {
  while (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r') p++;

  return p;
}

static SWEL_TokenSyntaxElement_t* SWEL_ParseTokenSyntaxElement(const char** syntax) {
  char text[4096];
  SWEL_TokenSyntaxElement_t current;
  SWEL_TokenSyntaxElement_t *out;
  const char* p = *syntax;
  int length = 0;

  memset(text, 0, sizeof(text));
  memset(&current, 0, sizeof(current));

  if (*p == '<') {
    p++;

    if (*p == '/') {
      p++;
      current.type = SWEL_TOKENIZER_REGEX;
    } else {
      current.type = SWEL_TOKENIZER_TOKEN;
    }
  } else {
    current.type = SWEL_TOKENIZER_SEQUENCE;
  }

  for (; *p && *p != ' ' && length + 1 < sizeof(text); p++) {
    switch (current.type) {
      case SWEL_TOKENIZER_SEQUENCE: {
        break;
      }

      case SWEL_TOKENIZER_TOKEN: {
        if (*p == '>') {
          continue;
        }

        break;
      }

      case SWEL_TOKENIZER_REGEX: {
        if (*p == '/' && *(p + 1) == '>') {
          p++;
          continue;
        }
        break;
      }
    }

    if (*p == '\\' && *(p + 1) != '\0') {
      p++;
    }
  
    text[length] = *p;
    length++;
  }

  text[length] = '\0';

  *syntax = p;

  out = malloc(sizeof(SWEL_TokenSyntaxElement_t));

  char* content = malloc(sizeof(char) * (length + 1));
  memcpy(content, text, length + 1);

  current.text = content;

  *out = current;

  return out;
}

static SWEL_TokenSyntaxUnion_t* SWEL_ParseTokenSyntax(const char* syntax) {
  const char* p;
  SWEL_TokenSyntaxUnion_t *out = malloc(sizeof(SWEL_TokenSyntaxUnion_t));
  SWEL_TokenSyntaxElement_t **nextElement = &out->elements;

  out->next = NULL;
  out->elements = NULL;
  
  p = SWEL_IgnoreWhitespaces(syntax);

  for (p = syntax; *p; p = SWEL_IgnoreWhitespaces(p)) {
    SWEL_TokenSyntaxElement_t *element = SWEL_ParseTokenSyntaxElement(&p);

    if (!element) {
      break;
    }

    *nextElement = element;
    nextElement = &element->next;
  }

  return out;
}

void SWEL_AddToken(SWEL_Tokenizer_t* tokenizer, const char *name, int tokenId, const char* const *syntax, uint8_t isPrivate) {
  SWEL_TokenTraits_t *traits = malloc(sizeof(SWEL_TokenTraits_t));  
  SWEL_TokenSyntaxUnion_t **nextUnion = &traits->syntax;
  SWEL_TokenSyntaxUnion_t *syntaxUnion;

  traits->name = name;
  traits->tokenId = tokenId;
  traits->private = isPrivate;

  for (; *syntax; syntax++) {
    syntaxUnion = SWEL_ParseTokenSyntax(*syntax);

    *nextUnion = syntaxUnion;
    nextUnion = &syntaxUnion->next;
  }

  traits->next = tokenizer->tokenTraits;
  tokenizer->tokenTraits = traits;
}

void SWEL_FinishTokenizer(SWEL_Tokenizer_t *tokenizer) {
  SWEL_TokenTraits_t* traits;
  SWEL_TokenSyntaxUnion_t* syntax;
  SWEL_TokenSyntaxElement_t* element;
  SWEL_TokenTraits_t* token;

  for (traits = tokenizer->tokenTraits; traits; traits = traits->next) {
    for (syntax = traits->syntax; syntax; syntax = syntax->next) {
      for (element = syntax->elements; element; element = element->next) {
        switch (element->type) {
          default: continue;

          case SWEL_TOKENIZER_TOKEN: {
            if (element->token) continue;

            for (token = tokenizer->tokenTraits; token; token = token->next) {
              if (strcmp(token->name, element->text)) continue;

              element->token = token;
              break;
            }
            break;
          }

          case SWEL_TOKENIZER_REGEX: {
            if (element->regex) continue;
            break;
          }
        }
      }
    }
  }
}