#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

static char peek(Lexer* lexer) {
    if (lexer->pos >= lexer->length) return '\0';
    return lexer->source[lexer->pos];
}

static char peek_next(Lexer* lexer) {
    if (lexer->pos + 1 >= lexer->length) return '\0';
    return lexer->source[lexer->pos + 1];
}

static char advance(Lexer* lexer) {
    if (lexer->pos >= lexer->length) return '\0';
    char c = lexer->source[lexer->pos++];
    if (c == '\n') {
        lexer->line++;
        lexer->col = 1;
    } else {
        lexer->col++;
    }
    return c;
}

static void skip_whitespace(Lexer* lexer) {
    while (isspace((unsigned char)peek(lexer))) {
        advance(lexer);
    }
}

static bool starts_with(Lexer* lexer, const char* str) {
    int len = strlen(str);
    if (lexer->pos + len > lexer->length) return false;
    return strncmp(lexer->source + lexer->pos, str, len) == 0;
}

static bool starts_with_ignore_case(Lexer* lexer, const char* str) {
    int len = strlen(str);
    if (lexer->pos + len > lexer->length) return false;
    for (int i = 0; i < len; i++) {
        if (tolower((unsigned char)lexer->source[lexer->pos + i]) != tolower((unsigned char)str[i])) {
            return false;
        }
    }
    return true;
}

static void read_until(Lexer* lexer, const char* end_str, char* out_buf, int max_len) {
    int out_pos = 0;
    while (peek(lexer) != '\0' && !starts_with(lexer, end_str)) {
        char c = advance(lexer);
        if (out_pos < max_len - 1) {
            out_buf[out_pos++] = c;
        }
    }
    out_buf[out_pos] = '\0';
}

static void read_identifier(Lexer* lexer, char* out_buf, int max_len) {
    int out_pos = 0;
    while (isalnum((unsigned char)peek(lexer)) || peek(lexer) == '-' || peek(lexer) == '_') {
        char c = advance(lexer);
        if (out_pos < max_len - 1) {
            out_buf[out_pos++] = c;
        }
    }
    out_buf[out_pos] = '\0';
}

static void trim_trailing_whitespace(char* str) {
    int len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[len - 1] = '\0';
        len--;
    }
}

static void decode_html_entities(const char* in_buf, char* out_buf, int max_len) {
    int i = 0;
    int o = 0;
    while (in_buf[i] != '\0' && o < max_len - 1) {
        if (in_buf[i] == '&') {
            if (strncmp(&in_buf[i], "&amp;", 5) == 0) {
                out_buf[o++] = '&';
                i += 5;
            } else if (strncmp(&in_buf[i], "&lt;", 4) == 0) {
                out_buf[o++] = '<';
                i += 4;
            } else if (strncmp(&in_buf[i], "&gt;", 4) == 0) {
                out_buf[o++] = '>';
                i += 4;
            } else {
                out_buf[o++] = in_buf[i++];
            }
        } else {
            out_buf[o++] = in_buf[i++];
        }
    }
    out_buf[o] = '\0';
}

Lexer* lexer_init(const char* source) {
    Lexer* lexer = (Lexer*)malloc(sizeof(Lexer));
    if (!lexer) return NULL;
    
    lexer->length = strlen(source);
    lexer->source = (char*)malloc(lexer->length + 1);
    if (!lexer->source) {
        free(lexer);
        return NULL;
    }
    strcpy(lexer->source, source);
    
    lexer->pos = 0;
    lexer->line = 1;
    lexer->col = 1;
    
    lexer->in_tag = 0;
    lexer->is_style_tag = 0;
    lexer->in_style_block = 0;
    lexer->in_css_rule = 0;
    lexer->in_style_attr = 0;
    lexer->style_quote_char = '\0';
    lexer->expected_css_value = 0;
    lexer->pending_attr_name[0] = '\0';
    
    return lexer;
}

void lexer_free(Lexer* lexer) {
    if (lexer) {
        if (lexer->source) {
            free(lexer->source);
        }
        free(lexer);
    }
}

const char* token_type_name(GojoTokenType type) {
    switch (type) {
        case TOKEN_TAG_OPEN: return "TOKEN_TAG_OPEN";
        case TOKEN_TAG_CLOSE: return "TOKEN_TAG_CLOSE";
        case TOKEN_TAG_SELF_CLOSE: return "TOKEN_TAG_SELF_CLOSE";
        case TOKEN_ATTR_NAME: return "TOKEN_ATTR_NAME";
        case TOKEN_ATTR_VALUE: return "TOKEN_ATTR_VALUE";
        case TOKEN_TEXT: return "TOKEN_TEXT";
        case TOKEN_CSS_PROP: return "TOKEN_CSS_PROP";
        case TOKEN_CSS_VALUE: return "TOKEN_CSS_VALUE";
        case TOKEN_STYLE_BLOCK_START: return "TOKEN_STYLE_BLOCK_START";
        case TOKEN_STYLE_BLOCK_END: return "TOKEN_STYLE_BLOCK_END";
        case TOKEN_DOCTYPE: return "TOKEN_DOCTYPE";
        case TOKEN_COMMENT: return "TOKEN_COMMENT";
        case TOKEN_EOF: return "TOKEN_EOF";
        default: return "UNKNOWN";
    }
}

Token lexer_next_token(Lexer* lexer) {
    Token token;
    token.type = TOKEN_EOF;
    token.value[0] = '\0';
    
    while (1) {
        skip_whitespace(lexer);
        
        token.line = lexer->line;
        token.col = lexer->col;
        
        if (peek(lexer) == '\0') {
            token.type = TOKEN_EOF;
            strcpy(token.value, "EOF");
            return token;
        }

        if (lexer->in_style_attr) {
            if (peek(lexer) == lexer->style_quote_char) {
                advance(lexer); // consume quote
                lexer->in_style_attr = 0;
                lexer->expected_css_value = 0;
                continue;
            }
            
            if (lexer->expected_css_value) {
                int out_pos = 0;
                char buf[1024];
                while (peek(lexer) != '\0' && peek(lexer) != ';' && peek(lexer) != lexer->style_quote_char) {
                    if (out_pos < sizeof(buf) - 1) buf[out_pos++] = advance(lexer);
                    else advance(lexer);
                }
                buf[out_pos] = '\0';
                
                if (peek(lexer) == ';') {
                    advance(lexer);
                }
                
                trim_trailing_whitespace(buf);
                strncpy(token.value, buf, sizeof(token.value) - 1);
                token.value[sizeof(token.value) - 1] = '\0';
                token.type = TOKEN_CSS_VALUE;
                lexer->expected_css_value = 0;
                return token;
            } else {
                int out_pos = 0;
                char buf[1024];
                while (peek(lexer) != '\0' && peek(lexer) != ':' && peek(lexer) != lexer->style_quote_char) {
                    if (out_pos < sizeof(buf) - 1) buf[out_pos++] = advance(lexer);
                    else advance(lexer);
                }
                buf[out_pos] = '\0';
                
                if (peek(lexer) == ':') {
                    advance(lexer);
                    lexer->expected_css_value = 1;
                }
                
                trim_trailing_whitespace(buf);
                if (strlen(buf) > 0) {
                    strncpy(token.value, buf, sizeof(token.value) - 1);
                    token.value[sizeof(token.value) - 1] = '\0';
                    token.type = TOKEN_CSS_PROP;
                    return token;
                }
            }
        }
        
        if (lexer->in_tag) {
            if (peek(lexer) == '>') {
                advance(lexer);
                lexer->in_tag = 0;
                if (lexer->is_style_tag) {
                    lexer->in_style_block = 1;
                    lexer->is_style_tag = 0;
                }
                continue;
            }
            
            if (peek(lexer) == '/' && peek_next(lexer) == '>') {
                advance(lexer); // /
                advance(lexer); // >
                lexer->in_tag = 0;
                lexer->is_style_tag = 0;
                token.type = TOKEN_TAG_SELF_CLOSE;
                strcpy(token.value, "/>");
                return token;
            }
            
            if (peek(lexer) == '=') {
                advance(lexer); // =
                skip_whitespace(lexer);
                char quote = peek(lexer);
                if (quote == '"' || quote == '\'') {
                    advance(lexer); // quote
                    
                    if (strcmp(lexer->pending_attr_name, "style") == 0) {
                        lexer->in_style_attr = 1;
                        lexer->style_quote_char = quote;
                        lexer->expected_css_value = 0;
                        continue;
                    }
                    
                    int out_pos = 0;
                    char buf[1024];
                    while (peek(lexer) != '\0' && peek(lexer) != quote) {
                        if (out_pos < sizeof(buf) - 1) buf[out_pos++] = advance(lexer);
                        else advance(lexer);
                    }
                    buf[out_pos] = '\0';
                    if (peek(lexer) == quote) {
                        advance(lexer);
                    }
                    
                    strncpy(token.value, buf, sizeof(token.value) - 1);
                    token.value[sizeof(token.value) - 1] = '\0';
                    token.type = TOKEN_ATTR_VALUE;
                    return token;
                }
                // If there are no quotes
                int out_pos = 0;
                char buf[1024];
                while (peek(lexer) != '\0' && !isspace((unsigned char)peek(lexer)) && peek(lexer) != '>') {
                    if (out_pos < sizeof(buf) - 1) buf[out_pos++] = advance(lexer);
                    else advance(lexer);
                }
                buf[out_pos] = '\0';
                strncpy(token.value, buf, sizeof(token.value) - 1);
                token.value[sizeof(token.value) - 1] = '\0';
                token.type = TOKEN_ATTR_VALUE;
                return token;
            }
            
            char buf[512];
            read_identifier(lexer, buf, sizeof(buf));
            if (strlen(buf) > 0) {
                strncpy(token.value, buf, sizeof(token.value) - 1);
                token.value[sizeof(token.value) - 1] = '\0';
                token.type = TOKEN_ATTR_NAME;
                
                char lower_buf[512];
                for(int i = 0; buf[i]; i++){
                    lower_buf[i] = tolower((unsigned char)buf[i]);
                }
                lower_buf[strlen(buf)] = '\0';
                strcpy(lexer->pending_attr_name, lower_buf);
                return token;
            }
            
            advance(lexer);
            continue;
        }
        
        if (lexer->in_style_block) {
            if (starts_with_ignore_case(lexer, "</style>")) {
                advance(lexer); advance(lexer); advance(lexer); advance(lexer);
                advance(lexer); advance(lexer); advance(lexer); advance(lexer);
                lexer->in_style_block = 0;
                token.type = TOKEN_STYLE_BLOCK_END;
                strcpy(token.value, "</style>");
                return token;
            }
            
            if (lexer->in_css_rule) {
                if (peek(lexer) == '}') {
                    advance(lexer);
                    lexer->in_css_rule = 0;
                    continue;
                }
                
                if (lexer->expected_css_value) {
                    int out_pos = 0;
                    char buf[1024];
                    while (peek(lexer) != '\0' && peek(lexer) != ';' && peek(lexer) != '}') {
                        if (out_pos < sizeof(buf) - 1) buf[out_pos++] = advance(lexer);
                        else advance(lexer);
                    }
                    buf[out_pos] = '\0';
                    
                    if (peek(lexer) == ';') {
                        advance(lexer);
                    }
                    
                    trim_trailing_whitespace(buf);
                    strncpy(token.value, buf, sizeof(token.value) - 1);
                    token.value[sizeof(token.value) - 1] = '\0';
                    token.type = TOKEN_CSS_VALUE;
                    lexer->expected_css_value = 0;
                    return token;
                } else {
                    int out_pos = 0;
                    char buf[1024];
                    while (peek(lexer) != '\0' && peek(lexer) != ':' && peek(lexer) != '}') {
                        if (out_pos < sizeof(buf) - 1) buf[out_pos++] = advance(lexer);
                        else advance(lexer);
                    }
                    buf[out_pos] = '\0';
                    
                    if (peek(lexer) == ':') {
                        advance(lexer);
                        lexer->expected_css_value = 1;
                    }
                    
                    trim_trailing_whitespace(buf);
                    if (strlen(buf) > 0) {
                        strncpy(token.value, buf, sizeof(token.value) - 1);
                        token.value[sizeof(token.value) - 1] = '\0';
                        token.type = TOKEN_CSS_PROP;
                        return token;
                    }
                }
            } else {
                int out_pos = 0;
                char buf[1024];
                while (peek(lexer) != '\0' && peek(lexer) != '{' && !starts_with_ignore_case(lexer, "</style>")) {
                    if (out_pos < sizeof(buf) - 1) buf[out_pos++] = advance(lexer);
                    else advance(lexer);
                }
                buf[out_pos] = '\0';
                
                if (peek(lexer) == '{') {
                    advance(lexer);
                    lexer->in_css_rule = 1;
                    lexer->expected_css_value = 0;
                }
                
                trim_trailing_whitespace(buf);
                if (strlen(buf) > 0) {
                    strncpy(token.value, buf, sizeof(token.value) - 1);
                    token.value[sizeof(token.value) - 1] = '\0';
                    token.type = TOKEN_TEXT; 
                    return token;
                }
                continue;
            }
        }
        
        if (starts_with(lexer, "<!--")) {
            char buf[1024];
            read_until(lexer, "-->", buf, sizeof(buf));
            if (starts_with(lexer, "-->")) {
                advance(lexer); advance(lexer); advance(lexer);
                snprintf(token.value, sizeof(token.value), "%s-->", buf);
            } else {
                snprintf(token.value, sizeof(token.value), "%s", buf);
            }
            token.type = TOKEN_COMMENT;
            return token;
        }
        
        if (starts_with_ignore_case(lexer, "<!doctype")) {
            char buf[1024];
            read_until(lexer, ">", buf, sizeof(buf));
            if (peek(lexer) == '>') advance(lexer);
            snprintf(token.value, sizeof(token.value), "%s>", buf);
            token.type = TOKEN_DOCTYPE;
            return token;
        }
        
        if (starts_with(lexer, "</")) {
            advance(lexer); advance(lexer);
            char buf[512];
            read_identifier(lexer, buf, sizeof(buf));
            
            while (peek(lexer) != '\0' && peek(lexer) != '>') {
                advance(lexer);
            }
            if (peek(lexer) == '>') advance(lexer);
            
            char lower_buf[512];
            for(int i = 0; buf[i]; i++){
                lower_buf[i] = tolower((unsigned char)buf[i]);
            }
            lower_buf[strlen(buf)] = '\0';
            
            if (strcmp(lower_buf, "style") == 0) {
                token.type = TOKEN_STYLE_BLOCK_END;
                snprintf(token.value, sizeof(token.value), "</%s>", buf);
            } else {
                token.type = TOKEN_TAG_CLOSE;
                snprintf(token.value, sizeof(token.value), "</%s>", buf);
            }
            return token;
        }
        
        if (peek(lexer) == '<') {
            advance(lexer); // <
            char buf[512];
            read_identifier(lexer, buf, sizeof(buf));
            
            char lower_buf[512];
            for(int i = 0; buf[i]; i++){
                lower_buf[i] = tolower((unsigned char)buf[i]);
            }
            lower_buf[strlen(buf)] = '\0';
            
            if (strcmp(lower_buf, "style") == 0) {
                token.type = TOKEN_STYLE_BLOCK_START;
                snprintf(token.value, sizeof(token.value), "<%s", buf);
                lexer->in_tag = 1;
                lexer->is_style_tag = 1;
            } else {
                token.type = TOKEN_TAG_OPEN;
                snprintf(token.value, sizeof(token.value), "<%s", buf);
                lexer->in_tag = 1;
                lexer->is_style_tag = 0;
            }
            return token;
        }
        
        char buf[1024];
        read_until(lexer, "<", buf, sizeof(buf));
        trim_trailing_whitespace(buf);
        if (strlen(buf) > 0) {
            char decoded[1024];
            decode_html_entities(buf, decoded, sizeof(decoded));
            strncpy(token.value, decoded, sizeof(token.value) - 1);
            token.value[sizeof(token.value) - 1] = '\0';
            token.type = TOKEN_TEXT;
            return token;
        }
    }
    
    return token;
}
