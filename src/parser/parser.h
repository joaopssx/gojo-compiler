#ifndef PARSER_H
#define PARSER_H

#include "../lexer/lexer.h"

typedef enum {
    NODE_WINDOW,
    NODE_DIV,
    NODE_H1,
    NODE_H2,
    NODE_H3,
    NODE_P,
    NODE_BUTTON,
    NODE_INPUT,
    NODE_TEXTAREA,
    NODE_SELECT,
    NODE_OPTION,
    NODE_LABEL,
    NODE_IMG,
    NODE_SPAN,
    NODE_TEXT_HTML,
    NODE_UNKNOWN
} NodeType;

typedef struct {
    int width;
    int height;
    int margin_top;
    int margin_bottom;
    int margin_left;
    int margin_right;
    int padding_top;
    int padding_bottom;
    int padding_left;
    int padding_right;
    unsigned int color;
    unsigned int background_color;
    int font_size;
    int font_weight;
    int text_align; // 0 = left, 1 = center, 2 = right
    int display_flex; // 0 = block, 1 = flex
    int has_color;
    int has_bgcolor;
} CSSStyle;

typedef struct ASTNode {
    NodeType type;
    char tag_name[32];
    char id[128];
    char classes[8][64];
    int class_count;
    char text_content[1024];
    char input_type[32];
    char src[256];
    CSSStyle style;
    struct ASTNode* children[32];
    int child_count;
    struct ASTNode* parent;
} ASTNode;

ASTNode* ast_node_create(NodeType type);
void ast_node_add_child(ASTNode* parent, ASTNode* child);
void ast_free(ASTNode* node);
unsigned int css_color_to_colorref(const char* color_str);
NodeType tag_name_to_node_type(const char* tag);

typedef struct {
    Lexer* lexer;
    Token current;
    Token previous;
    const char* filename;
} Parser;

Parser* parser_init(Lexer* lexer, const char* filename);
ASTNode* parser_parse(Parser* parser);
void parser_free(Parser* parser);

void ast_print(ASTNode* node, int depth);

#endif // PARSER_H
