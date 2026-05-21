#include "parser.h"
#include "../terminal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// C99 strict case insensitive string comparison utilities
static int my_strcasecmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        int diff = tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
        if (diff != 0) return diff;
        s1++;
        s2++;
    }
    return tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
}

static int my_strncasecmp(const char *s1, const char *s2, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (!s1[i] || !s2[i]) {
            return tolower((unsigned char)s1[i]) - tolower((unsigned char)s2[i]);
        }
        int diff = tolower((unsigned char)s1[i]) - tolower((unsigned char)s2[i]);
        if (diff != 0) return diff;
    }
    return 0;
}

ASTNode* ast_node_create(NodeType type) {
    ASTNode* node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) return NULL;
    
    node->type = type;
    node->tag_name[0] = '\0';
    node->id[0] = '\0';
    node->class_count = 0;
    node->text_content[0] = '\0';
    node->input_type[0] = '\0';
    node->src[0] = '\0';
    node->child_count = 0;
    node->parent = NULL;
    
    // Initialize CSSStyle
    node->style.width = -1;
    node->style.height = -1;
    node->style.margin_top = 0;
    node->style.margin_bottom = 0;
    node->style.margin_left = 0;
    node->style.margin_right = 0;
    node->style.padding_top = 0;
    node->style.padding_bottom = 0;
    node->style.padding_left = 0;
    node->style.padding_right = 0;
    node->style.color = 0x00000000;
    node->style.background_color = 0x00000000;
    node->style.font_size = 12;
    node->style.font_weight = 400;
    node->style.text_align = 0;
    node->style.display_flex = 0;
    node->style.has_color = 0;
    node->style.has_bgcolor = 0;
    
    for (int i = 0; i < 32; i++) {
        node->children[i] = NULL;
    }
    
    return node;
}

void ast_node_add_child(ASTNode* parent, ASTNode* child) {
    if (!parent || !child) return;
    if (parent->child_count < 32) {
        parent->children[parent->child_count++] = child;
        child->parent = parent;
    }
}

void ast_free(ASTNode* node) {
    if (!node) return;
    for (int i = 0; i < node->child_count; i++) {
        ast_free(node->children[i]);
    }
    free(node);
}

unsigned int css_color_to_colorref(const char* color_str) {
    if (!color_str) return 0;
    
    while (isspace((unsigned char)*color_str)) color_str++;
    
    if (my_strcasecmp(color_str, "red") == 0) return 0x000000FF;
    if (my_strcasecmp(color_str, "green") == 0) return 0x00008000;
    if (my_strcasecmp(color_str, "blue") == 0) return 0x00FF0000;
    if (my_strcasecmp(color_str, "white") == 0) return 0x00FFFFFF;
    if (my_strcasecmp(color_str, "black") == 0) return 0x00000000;
    if (my_strcasecmp(color_str, "gray") == 0) return 0x00808080;
    if (my_strcasecmp(color_str, "yellow") == 0) return 0x0000FFFF;
    if (my_strcasecmp(color_str, "orange") == 0) return 0x0000A5FF;
    if (my_strcasecmp(color_str, "purple") == 0) return 0x00800080;
    if (my_strcasecmp(color_str, "pink") == 0) return 0x00CBC0FF;
    if (my_strcasecmp(color_str, "cyan") == 0) return 0x00FFFF00;
    if (my_strcasecmp(color_str, "brown") == 0) return 0x002A2AA5;

    if (color_str[0] == '#') {
        int len = 0;
        while (isalnum((unsigned char)color_str[1+len])) len++;
        if (len == 6) {
            unsigned int r, g, b;
            if (sscanf(color_str + 1, "%02x%02x%02x", &r, &g, &b) == 3) {
                return (b << 16) | (g << 8) | r;
            }
        } else if (len == 3) {
            unsigned int r, g, b;
            if (sscanf(color_str + 1, "%1x%1x%1x", &r, &g, &b) == 3) {
                r = (r << 4) | r;
                g = (g << 4) | g;
                b = (b << 4) | b;
                return (b << 16) | (g << 8) | r;
            }
        }
    }
    
    if (my_strncasecmp(color_str, "rgb(", 4) == 0) {
        unsigned int r, g, b;
        if (sscanf(color_str + 4, "%u , %u , %u", &r, &g, &b) == 3) {
            return (b << 16) | (g << 8) | r;
        }
    }
    
    return 0x00000000;
}

NodeType tag_name_to_node_type(const char* tag) {
    if (my_strcasecmp(tag, "div") == 0) return NODE_DIV;
    if (my_strcasecmp(tag, "h1") == 0) return NODE_H1;
    if (my_strcasecmp(tag, "h2") == 0) return NODE_H2;
    if (my_strcasecmp(tag, "h3") == 0) return NODE_H3;
    if (my_strcasecmp(tag, "p") == 0) return NODE_P;
    if (my_strcasecmp(tag, "button") == 0) return NODE_BUTTON;
    if (my_strcasecmp(tag, "input") == 0) return NODE_INPUT;
    if (my_strcasecmp(tag, "textarea") == 0) return NODE_TEXTAREA;
    if (my_strcasecmp(tag, "select") == 0) return NODE_SELECT;
    if (my_strcasecmp(tag, "option") == 0) return NODE_OPTION;
    if (my_strcasecmp(tag, "label") == 0) return NODE_LABEL;
    if (my_strcasecmp(tag, "img") == 0) return NODE_IMG;
    if (my_strcasecmp(tag, "span") == 0) return NODE_SPAN;
    
    return NODE_UNKNOWN;
}

static void advance(Parser* parser) {
    parser->previous = parser->current;
    parser->current = lexer_next_token(parser->lexer);
}

Parser* parser_init(Lexer* lexer, const char* filename) {
    Parser* p = (Parser*)malloc(sizeof(Parser));
    if (!p) return NULL;
    p->lexer = lexer;
    p->current.type = TOKEN_EOF;
    p->previous.type = TOKEN_EOF;
    p->filename = filename;
    advance(p); // Load first token
    return p;
}

void parser_free(Parser* parser) {
    if (parser) free(parser);
}

static void apply_css_property(CSSStyle* style, const char* prop, const char* val) {
    if (!style || !prop || !val) return;
    
    char clean_val[512];
    strncpy(clean_val, val, sizeof(clean_val)-1);
    clean_val[sizeof(clean_val)-1] = '\0';
    
    char* px = strstr(clean_val, "px");
    if (px) *px = '\0';
    char* pt = strstr(clean_val, "pt");
    if (pt) *pt = '\0';
    
    int num_val = atoi(clean_val);

    if (my_strcasecmp(prop, "width") == 0) style->width = num_val;
    else if (my_strcasecmp(prop, "height") == 0) style->height = num_val;
    else if (my_strcasecmp(prop, "margin") == 0) {
        style->margin_top = num_val;
        style->margin_bottom = num_val;
        style->margin_left = num_val;
        style->margin_right = num_val;
    }
    else if (my_strcasecmp(prop, "margin-top") == 0) style->margin_top = num_val;
    else if (my_strcasecmp(prop, "margin-bottom") == 0) style->margin_bottom = num_val;
    else if (my_strcasecmp(prop, "margin-left") == 0) style->margin_left = num_val;
    else if (my_strcasecmp(prop, "margin-right") == 0) style->margin_right = num_val;
    else if (my_strcasecmp(prop, "padding") == 0) {
        style->padding_top = num_val;
        style->padding_bottom = num_val;
        style->padding_left = num_val;
        style->padding_right = num_val;
    }
    else if (my_strcasecmp(prop, "padding-top") == 0) style->padding_top = num_val;
    else if (my_strcasecmp(prop, "padding-bottom") == 0) style->padding_bottom = num_val;
    else if (my_strcasecmp(prop, "padding-left") == 0) style->padding_left = num_val;
    else if (my_strcasecmp(prop, "padding-right") == 0) style->padding_right = num_val;
    else if (my_strcasecmp(prop, "font-size") == 0) style->font_size = num_val;
    else if (my_strcasecmp(prop, "font-weight") == 0) {
        if (my_strcasecmp(clean_val, "bold") == 0) style->font_weight = 700;
        else style->font_weight = num_val;
    }
    else if (my_strcasecmp(prop, "text-align") == 0) {
        if (my_strcasecmp(clean_val, "center") == 0) style->text_align = 1;
        else if (my_strcasecmp(clean_val, "right") == 0) style->text_align = 2;
        else style->text_align = 0;
    }
    else if (my_strcasecmp(prop, "display") == 0) {
        if (my_strcasecmp(clean_val, "flex") == 0) style->display_flex = 1;
        else style->display_flex = 0;
    }
    else if (my_strcasecmp(prop, "color") == 0) {
        style->color = css_color_to_colorref(val);
        style->has_color = 1;
    }
    else if (my_strcasecmp(prop, "background-color") == 0 || my_strcasecmp(prop, "background") == 0) {
        style->background_color = css_color_to_colorref(val);
        style->has_bgcolor = 1;
    }
}

typedef struct {
    char selector[64];
    CSSStyle style;
} CSSRule;

static void collect_style_rules(Parser* parser, CSSRule rules[], int* rule_count) {
    advance(parser); // consume STYLE_BLOCK_START
    
    while (parser->current.type != TOKEN_EOF && parser->current.type != TOKEN_STYLE_BLOCK_END) {
        if (parser->current.type == TOKEN_TEXT) {
            char selector[128];
            strncpy(selector, parser->current.value, sizeof(selector)-1);
            selector[sizeof(selector)-1] = '\0';
            advance(parser); // consume selector
            
            char* trimmed = selector;
            while(isspace((unsigned char)*trimmed)) trimmed++;
            int len = strlen(trimmed);
            while(len > 0 && isspace((unsigned char)trimmed[len-1])) {
                trimmed[len-1] = '\0';
                len--;
            }
            
            if (len == 0) continue;
            
            CSSStyle rule_style;
            rule_style.width = -1;
            rule_style.height = -1;
            rule_style.margin_top = -9999;
            rule_style.margin_bottom = -9999;
            rule_style.margin_left = -9999;
            rule_style.margin_right = -9999;
            rule_style.padding_top = -9999;
            rule_style.padding_bottom = -9999;
            rule_style.padding_left = -9999;
            rule_style.padding_right = -9999;
            rule_style.color = 0;
            rule_style.background_color = 0;
            rule_style.font_size = -1;
            rule_style.font_weight = -1;
            rule_style.text_align = -1;
            rule_style.display_flex = -1;
            rule_style.has_color = 0;
            rule_style.has_bgcolor = 0;
            
            while (parser->current.type == TOKEN_CSS_PROP) {
                char prop[512];
                strcpy(prop, parser->current.value);
                advance(parser);
                
                char val[512] = "";
                if (parser->current.type == TOKEN_CSS_VALUE) {
                    strcpy(val, parser->current.value);
                    advance(parser);
                }
                apply_css_property(&rule_style, prop, val);
            }
            
            if (*rule_count < 64) {
                strncpy(rules[*rule_count].selector, trimmed, 63);
                rules[*rule_count].selector[63] = '\0';
                rules[*rule_count].style = rule_style;
                (*rule_count)++;
            }
        } else {
            advance(parser);
        }
    }
    
    if (parser->current.type == TOKEN_STYLE_BLOCK_END) {
        advance(parser); // consume END
    }
}

static void apply_style_rules(ASTNode* node, CSSRule rules[], int rule_count) {
    if (!node) return;
    
    for (int i = 0; i < rule_count; i++) {
        CSSRule* rule = &rules[i];
        int matches = 0;
        
        if (rule->selector[0] == '.') {
            for (int c = 0; c < node->class_count; c++) {
                if (my_strcasecmp(node->classes[c], rule->selector + 1) == 0) {
                    matches = 1; break;
                }
            }
        } else if (rule->selector[0] == '#') {
            if (my_strcasecmp(node->id, rule->selector + 1) == 0) matches = 1;
        } else {
            if (my_strcasecmp(node->tag_name, rule->selector) == 0) matches = 1;
        }
        
        if (matches) {
            if (node->style.width == -1 && rule->style.width != -1) node->style.width = rule->style.width;
            if (node->style.height == -1 && rule->style.height != -1) node->style.height = rule->style.height;
            if (node->style.margin_top == 0 && rule->style.margin_top != -9999) node->style.margin_top = rule->style.margin_top;
            if (node->style.margin_bottom == 0 && rule->style.margin_bottom != -9999) node->style.margin_bottom = rule->style.margin_bottom;
            if (node->style.margin_left == 0 && rule->style.margin_left != -9999) node->style.margin_left = rule->style.margin_left;
            if (node->style.margin_right == 0 && rule->style.margin_right != -9999) node->style.margin_right = rule->style.margin_right;
            if (node->style.padding_top == 0 && rule->style.padding_top != -9999) node->style.padding_top = rule->style.padding_top;
            if (node->style.padding_bottom == 0 && rule->style.padding_bottom != -9999) node->style.padding_bottom = rule->style.padding_bottom;
            if (node->style.padding_left == 0 && rule->style.padding_left != -9999) node->style.padding_left = rule->style.padding_left;
            if (node->style.padding_right == 0 && rule->style.padding_right != -9999) node->style.padding_right = rule->style.padding_right;
            
            if (node->style.font_size == 12 && rule->style.font_size != -1) node->style.font_size = rule->style.font_size;
            if (node->style.font_weight == 400 && rule->style.font_weight != -1) node->style.font_weight = rule->style.font_weight;
            if (node->style.text_align == 0 && rule->style.text_align != -1) node->style.text_align = rule->style.text_align;
            if (node->style.display_flex == 0 && rule->style.display_flex != -1) node->style.display_flex = rule->style.display_flex;
            
            if (!node->style.has_color && rule->style.has_color) {
                node->style.color = rule->style.color;
                node->style.has_color = 1;
            }
            if (!node->style.has_bgcolor && rule->style.has_bgcolor) {
                node->style.background_color = rule->style.background_color;
                node->style.has_bgcolor = 1;
            }
        }
    }
    
    for (int i = 0; i < node->child_count; i++) {
        apply_style_rules(node->children[i], rules, rule_count);
    }
}

static ASTNode* parse_element(Parser* parser, CSSRule rules[], int* rule_count) {
    if (parser->current.type == TOKEN_TEXT) {
        ASTNode* node = ast_node_create(NODE_TEXT_HTML);
        strncpy(node->text_content, parser->current.value, sizeof(node->text_content)-1);
        node->text_content[sizeof(node->text_content)-1] = '\0';
        advance(parser);
        return node;
    }
    
    if (parser->current.type == TOKEN_TAG_OPEN) {
        char tag_raw[32];
        strncpy(tag_raw, parser->current.value + 1, sizeof(tag_raw)-1);
        tag_raw[sizeof(tag_raw)-1] = '\0';
        
        NodeType ntype = tag_name_to_node_type(tag_raw);
        ASTNode* node = ast_node_create(ntype);
        strncpy(node->tag_name, tag_raw, sizeof(node->tag_name)-1);
        node->tag_name[sizeof(node->tag_name)-1] = '\0';
        
        advance(parser); // consume TAG_OPEN
        
        while (parser->current.type == TOKEN_ATTR_NAME) {
            char attr_name[512];
            strcpy(attr_name, parser->current.value);
            advance(parser);
            
            if (my_strcasecmp(attr_name, "style") == 0) {
                while (parser->current.type == TOKEN_CSS_PROP) {
                    char prop[512];
                    strcpy(prop, parser->current.value);
                    advance(parser);
                    
                    char val[512] = "";
                    if (parser->current.type == TOKEN_CSS_VALUE) {
                        strcpy(val, parser->current.value);
                        advance(parser);
                    }
                    apply_css_property(&node->style, prop, val);
                }
            } else if (parser->current.type == TOKEN_ATTR_VALUE) {
                char attr_val[1024];
                strcpy(attr_val, parser->current.value);
                advance(parser);
                
                if (my_strcasecmp(attr_name, "id") == 0) {
                    strncpy(node->id, attr_val, sizeof(node->id)-1);
                    node->id[sizeof(node->id)-1] = '\0';
                } else if (my_strcasecmp(attr_name, "class") == 0) {
                    char* token = strtok(attr_val, " \t\n");
                    while (token && node->class_count < 8) {
                        strncpy(node->classes[node->class_count], token, 63);
                        node->classes[node->class_count][63] = '\0';
                        node->class_count++;
                        token = strtok(NULL, " \t\n");
                    }
                } else if (my_strcasecmp(attr_name, "type") == 0) {
                    strncpy(node->input_type, attr_val, sizeof(node->input_type)-1);
                    node->input_type[sizeof(node->input_type)-1] = '\0';
                } else if (my_strcasecmp(attr_name, "src") == 0) {
                    strncpy(node->src, attr_val, sizeof(node->src)-1);
                    node->src[sizeof(node->src)-1] = '\0';
                }
            }
        }
        
        if (parser->current.type == TOKEN_TAG_SELF_CLOSE) {
            advance(parser);
            return node;
        }
        
        int implicit_self_close = (my_strcasecmp(tag_raw, "img") == 0 || 
                                   my_strcasecmp(tag_raw, "input") == 0 || 
                                   my_strcasecmp(tag_raw, "br") == 0);
                                   
        if (implicit_self_close) {
            return node;
        }
        
        while (parser->current.type != TOKEN_EOF && parser->current.type != TOKEN_TAG_CLOSE) {
            if (parser->current.type == TOKEN_COMMENT || parser->current.type == TOKEN_DOCTYPE) {
                advance(parser);
                continue;
            }
            
            if (parser->current.type == TOKEN_STYLE_BLOCK_START) {
                collect_style_rules(parser, rules, rule_count);
                continue;
            }
            
            ASTNode* child = parse_element(parser, rules, rule_count);
            if (child) {
                ast_node_add_child(node, child);
            } else {
                advance(parser);
            }
        }
        
        if (parser->current.type == TOKEN_TAG_CLOSE) {
            char closing_tag[32];
            strncpy(closing_tag, parser->current.value + 2, sizeof(closing_tag)-1); 
            closing_tag[sizeof(closing_tag)-1] = '\0';
            
            char* ptr = strchr(closing_tag, '>');
            if (ptr) *ptr = '\0';
            
            if (my_strcasecmp(closing_tag, tag_raw) != 0) {
                printf("\n%sWarning%s  %s%s:%d:%d%s  unexpected closing tag </%s>\n", 
                       c_yellow(), c_reset(), c_gray(), parser->filename, parser->current.line, parser->current.col, c_reset(), closing_tag);
            }
            advance(parser); // Consume TAG_CLOSE
        }
        
        return node;
    }
    
    advance(parser);
    return NULL;
}

ASTNode* parser_parse(Parser* parser) {
    ASTNode* root = ast_node_create(NODE_WINDOW);
    CSSRule rules[64];
    int rule_count = 0;
    
    while (parser->current.type != TOKEN_EOF) {
        if (parser->current.type == TOKEN_STYLE_BLOCK_START) {
            collect_style_rules(parser, rules, &rule_count);
        } else if (parser->current.type == TOKEN_TAG_OPEN || parser->current.type == TOKEN_TEXT) {
            ASTNode* child = parse_element(parser, rules, &rule_count);
            if (child) ast_node_add_child(root, child);
        } else {
            advance(parser);
        }
    }
    
    apply_style_rules(root, rules, rule_count);
    return root;
}

const char* node_type_name(NodeType type) {
    switch (type) {
        case NODE_WINDOW: return "NODE_WINDOW";
        case NODE_DIV: return "NODE_DIV";
        case NODE_H1: return "NODE_H1";
        case NODE_H2: return "NODE_H2";
        case NODE_H3: return "NODE_H3";
        case NODE_P: return "NODE_P";
        case NODE_BUTTON: return "NODE_BUTTON";
        case NODE_INPUT: return "NODE_INPUT";
        case NODE_TEXTAREA: return "NODE_TEXTAREA";
        case NODE_SELECT: return "NODE_SELECT";
        case NODE_OPTION: return "NODE_OPTION";
        case NODE_LABEL: return "NODE_LABEL";
        case NODE_IMG: return "NODE_IMG";
        case NODE_SPAN: return "NODE_SPAN";
        case NODE_TEXT_HTML: return "NODE_TEXT_HTML";
        case NODE_UNKNOWN: return "NODE_UNKNOWN";
        default: return "UNKNOWN";
    }
}

void ast_print(ASTNode* node, int depth) {
    if (!node) return;
    
    for (int i = 0; i < depth * 2; i++) printf(" ");
    
    if (node->type == NODE_TEXT_HTML) {
        printf("\033[36m[%s]\033[0m \"%s\"\n", node_type_name(node->type), node->text_content);
    } else {
        printf("\033[36m[%s]\033[0m", node_type_name(node->type));
        if (strlen(node->tag_name) > 0) printf(" \033[33mtag=\033[0m\"%s\"", node->tag_name);
        if (strlen(node->id) > 0) printf(" \033[33mid=\033[0m\"%s\"", node->id);
        if (node->class_count > 0) {
            printf(" \033[33mclasses=\033[0m\"");
            for (int i = 0; i < node->class_count; i++) {
                printf("%s%s", node->classes[i], i < node->class_count - 1 ? " " : "");
            }
            printf("\"");
        }
        printf("\n");
        
        if (strlen(node->text_content) > 0 && node->type != NODE_TEXT_HTML) {
            for (int i = 0; i < (depth + 1) * 2; i++) printf(" ");
            printf("text: \"%s\"\n", node->text_content);
        }
        
        int has_any_style = (node->style.width != -1 || node->style.height != -1 || node->style.has_color || node->style.has_bgcolor);
        if (has_any_style) {
            for (int i = 0; i < (depth + 1) * 2; i++) printf(" ");
            printf("style:");
            if (node->style.has_bgcolor) printf(" bg=#%06X", node->style.background_color & 0xFFFFFF);
            if (node->style.has_color) printf(" color=#%06X", node->style.color & 0xFFFFFF);
            if (node->style.width != -1) printf(" width=%d", node->style.width);
            if (node->style.height != -1) printf(" height=%d", node->style.height);
            printf("\n");
        }
    }
    
    for (int i = 0; i < node->child_count; i++) {
        ast_print(node->children[i], depth + 1);
    }
}
