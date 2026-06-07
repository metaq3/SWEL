# SWEL Tokenizer

## The purpose

Tokenizer is used to parse syntax in declarative, tree-like format. With correct declarations, you're able to tokenize even C++, but this is not the main purpose of this thing ( it would be painfully slow ).

It's used for lightweight languages, like HTML or CSS. For this languages, it's primarily $`\mathcal{O}\left(n\right)`$.

## Creating the tokenizer

For each language, a corresponding tokenizer shall be created. This is done through `SWEL_CreateTokenizer()`.

Then, tokens must be declared through `SWEL_AddToken`. When all tokens are declared, tokenier shall be finished through `SWEL_FinishTokenizer(tokenizer)`.

```cpp
SWEL_Tokenizer_t *tokenizer = SWEL_CreateTokenizer();

// Declare tokens...

SWEL_FininshTokenizer(tokenizer);
```

### Token declaration syntax

Token is declared as some syntax linked to token's name and it's numeric synonym.

Syntax is a sequence of symbols and other tokens that must occur in the way of tokenizer to register the token. Token can have several syntaxes and tokenizer will try all of them until a match is found.

This is an example syntax of token, that accepts some fixed set of strings:

```c
SWEL_AddToken(
  tokenizer,
  "data_type",
  TOKEN_DATA_TYPE,
  {
    "float",
    "double",
    "int",
    "unsigned int",
    "signed int",
    NULL
  }
);
```

Token syntax supports regex, as shown in the example of `variable_name`:

```c
SWEL_AddToken(
  tokenizer,
  "variable_name",
  TOKEN_VARIABLE_NAME,
  {
    // Restrict number as first symbol
    "</[a-zA-Z][a-zA-Z0-9]+/>",
    // But allow one-symbol variable names
    "</[a-zA-Z]/>",
    NULL
  }
);
```

Token may refer to other tokens. In that case, a traverse tree is produced for that token.

Take this example of variable declaration, referring to `data_type` token:

```c
SWEL_AddToken(
  tokenizer,
  "qualifier",
  TOKEN_QUALIFIER,
  {
    "const",
    NULL
  }
);

SWEL_AddToken(
  tokenizer,
  "type",
  TOKEN_TYPE,
  {
    "<data_type>",
    "<qualifier> <data_type>",
    NULL
  }
);

SWEL_AddToken(
  tokenizer,
  "variable_declaration",
  TOKEN_VARIABLE_DECLARATION,
  {
    "<type> <variable_name>",
    NULL
  }
);
```

As you can see, `<variable_declaration>` includes another token into syntax. If, for some reason, you desire to include arrows without including another token, use `\<` and `\>` syntax.

## Using the tokenizer

Tokenizer operates on some raw text input, returning sequence of tokens:

```cpp
SWEL_Token_t *tokens = SWEL_Tokenize(text, tokenizer);
```

`SWEL_Token_t` is a forward list node. For this case, `tokens` is the root of this list.

Take a closer look at the `SWEL_Token_t`:

```c
struct SWEL_Token_t {
  // This is a token name used when declaring this token
  const char* tokenName;

  // Synonym ID
  int tokenId;

  // This is the string span this token corresponds to.
  // Theese are not allocated strings, just the pointers to the
  // original one.
  const char* begin;
  const char* end;

  // This token may include other tokens in the syntax. They're
  // all listed here.
  SWEL_Token_t *children;
  
  // Next token in the list
  SWEL_Token_t *next;
}
```

Basically, this is a large tree. We can print that with the code below:

```c
void printTokenLevel(SWEL_Token_t *tokens, int level) {
  char buffer[4096];

  SWEL_Token_t *child;
  int i;

  for (i = 1; i < level; i++) {
    printf("  | ");
  }

  if (level != 0) {
    printf("  . ");
  }

  if (!tokens) {
    printf("<null>\n");
    return;
  }

  memset(buffer, 0, sizeof(buffer));
  memcpy(buffer, tokens->begin, tokens->end - tokens->begin);

  printf("%s: %s\n", tokens->tokenName, buffer);

  if (tokens->children) {
    printTokenLevel(tokens->children, level + 1);
  }

  if (tokens->next) {
    printTokenLevel(tokens->next, level);
  }
}
```

So, let's print token tree with `printTokenLevel(tokens, 0)`:

Input:
```
const double asdf
```

Output:
```
variable_definition: const double asdf
  . variable_declaration: const double asdf
  |   . type: const double
  |   |   . qualifier: const
  |   |   . data_type: double
  |   . variable_name: asdf
```

This is a pretty-printed representation of the tree returned by `SWEL_Tokenize`. As you can see, each token has children, corresponding to other tokens declared in its syntax. Text sequences and regex are not part of children, but you can make separate tokens for those.

Also, every token has an ID synonym you provided earlier. This is used for easier code parsing, but was ommited in this pretty-printed tree.