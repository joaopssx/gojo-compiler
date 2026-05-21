#ifndef LEXER_H
#define LEXER_H

typedef enum {
    TOKEN_TAG_OPEN,
    TOKEN_TAG_CLOSE,
    TOKEN_TAG_SELF_CLOSE,
    TOKEN_ATTR_NAME,
    TOKEN_ATTR_VALUE,
    TOKEN_TEXT,
    TOKEN_CSS_PROP,
    TOKEN_CSS_VALUE,
    TOKEN_STYLE_BLOCK_START,
    TOKEN_STYLE_BLOCK_END,
    TOKEN_DOCTYPE,
    TOKEN_COMMENT,
    TOKEN_EOF
} GojoTokenType;

typedef struct {
    GojoTokenType type;
    char value[512];
    int line;
    int col;
} Token;

typedef struct {
    char* source;
    int pos;
    int line;
    int col;
    int length;
    
    int in_tag;
    int is_style_tag;
    int in_style_block;
    int in_css_rule;
    int in_style_attr;
    char style_quote_char;
    int expected_css_value;
    char pending_attr_name[512];
} Lexer;

Lexer* lexer_init(const char* source);
Token lexer_next_token(Lexer* lexer);
void lexer_free(Lexer* lexer);
const char* token_type_name(GojoTokenType type);

#endif // LEXER_H
