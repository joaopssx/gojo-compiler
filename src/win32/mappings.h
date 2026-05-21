#ifndef MAPPINGS_H
#define MAPPINGS_H

#include <windows.h>
#include "../parser/parser.h"
#include <string.h>
#include <ctype.h>

static inline int m_strcasecmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        int diff = tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
        if (diff != 0) return diff;
        s1++;
        s2++;
    }
    return tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
}

static inline const char* node_to_win32_class(ASTNode* node) {
    if (!node) return NULL;
    switch (node->type) {
        case NODE_BUTTON: return "BUTTON";
        case NODE_INPUT: {
            if (m_strcasecmp(node->input_type, "checkbox") == 0 ||
                m_strcasecmp(node->input_type, "radio") == 0) {
                return "BUTTON";
            }
            return "EDIT";
        }
        case NODE_TEXTAREA: return "EDIT";
        case NODE_SELECT: return "COMBOBOX";
        case NODE_H1:
        case NODE_H2:
        case NODE_H3:
        case NODE_P:
        case NODE_LABEL:
        case NODE_SPAN:
            return "STATIC";
        case NODE_DIV: return NULL;
        default: return NULL;
    }
}

static inline DWORD node_to_win32_style(ASTNode* node) {
    if (!node) return 0;
    DWORD style = WS_CHILD | WS_VISIBLE;
    
    switch (node->type) {
        case NODE_BUTTON:
            style |= BS_PUSHBUTTON | BS_TEXT;
            break;
        case NODE_INPUT: {
            if (m_strcasecmp(node->input_type, "checkbox") == 0) {
                style |= BS_AUTOCHECKBOX | BS_TEXT;
            } else if (m_strcasecmp(node->input_type, "radio") == 0) {
                style |= BS_AUTORADIOBUTTON | BS_TEXT;
            } else {
                style |= ES_LEFT | WS_BORDER | ES_AUTOHSCROLL;
                if (m_strcasecmp(node->input_type, "password") == 0) {
                    style |= ES_PASSWORD;
                }
            }
            break;
        }
        case NODE_TEXTAREA:
            style |= ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER;
            break;
        case NODE_SELECT:
            style |= CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL;
            break;
        case NODE_H1:
        case NODE_H2:
        case NODE_H3:
        case NODE_P:
        case NODE_LABEL:
        case NODE_SPAN: {
            if (node->style.text_align == 1) style |= SS_CENTER;
            else if (node->style.text_align == 2) style |= SS_RIGHT;
            else style |= SS_LEFT;
            break;
        }
        default: break;
    }
    
    return style;
}

static inline void node_default_size(ASTNode* node, int* out_width, int* out_height) {
    int w = 0, h = 0;
    switch (node->type) {
        case NODE_BUTTON: w = 120; h = 32; break;
        case NODE_INPUT: w = 200; h = 28; break;
        case NODE_TEXTAREA: w = 300; h = 120; break;
        case NODE_SELECT: w = 180; h = 28; break;
        case NODE_H1: w = 400; h = 44; break;
        case NODE_H2: w = 400; h = 36; break;
        case NODE_H3: w = 400; h = 30; break;
        case NODE_P:
        case NODE_LABEL:
        case NODE_SPAN: w = 300; h = 24; break;
        case NODE_DIV: w = 400; h = 200; break;
        default: w = 100; h = 24; break;
    }
    
    if (node->style.width != -1) w = node->style.width;
    if (node->style.height != -1) h = node->style.height;
    
    *out_width = w;
    *out_height = h;
}

typedef struct {
    int x, y, width, height;
} LayoutRect;

static inline int _layout_node_index_recursive(ASTNode* current, ASTNode* target, int* current_idx) {
    if (current == target) return *current_idx;
    (*current_idx)++;
    
    for (int i = 0; i < current->child_count; i++) {
        int found = _layout_node_index_recursive(current->children[i], target, current_idx);
        if (found != -1) return found;
    }
    return -1;
}

static inline int layout_node_index(ASTNode* root, ASTNode* target) {
    int idx = 0;
    return _layout_node_index_recursive(root, target, &idx);
}

static inline void _traverse_and_layout(ASTNode* root, ASTNode* node, int window_width, int window_height, LayoutRect* rects, int start_x, int start_y, int* out_bottom_y, int* out_right_x) {
    int my_idx = layout_node_index(root, node);
    
    int w, h;
    node_default_size(node, &w, &h);
    
    if (node->style.width == -1) {
        if (node->type == NODE_DIV || node->type == NODE_P || node->type == NODE_H1 || node->type == NODE_H2 || node->type == NODE_H3) {
            w = window_width - 32;
        }
    }
    
    rects[my_idx].x = start_x;
    rects[my_idx].y = start_y;
    rects[my_idx].width = w;
    rects[my_idx].height = h;
    
    int child_x = start_x;
    int child_y = start_y;
    
    if (node->type == NODE_WINDOW) {
        child_x = 16;
        child_y = 16;
    }
    
    int max_bottom = child_y + h;
    int max_right = child_x + w;
    
    for (int i = 0; i < node->child_count; i++) {
        ASTNode* child = node->children[i];
        int child_bottom = 0;
        int child_right = 0;
        
        int cx = child_x + child->style.margin_left;
        int cy = child_y + child->style.margin_top;
        
        _traverse_and_layout(root, child, window_width, window_height, rects, cx, cy, &child_bottom, &child_right);
        
        int c_idx = layout_node_index(root, child);
        int actual_w = rects[c_idx].width;
        int actual_h = rects[c_idx].height;
        
        if (node->style.display_flex == 1) {
            child_x = cx + actual_w + 8 + child->style.margin_right;
            if (child_bottom > max_bottom) max_bottom = child_bottom;
        } else {
            child_y = cy + actual_h + 8 + child->style.margin_bottom;
            if (child_right > max_right) max_right = child_right;
        }
    }
    
    *out_bottom_y = max_bottom;
    *out_right_x = max_right;
}

static inline void layout_calculate(ASTNode* root, int window_width, int window_height, LayoutRect* rects) {
    if (!root) return;
    int dummy_bottom, dummy_right;
    _traverse_and_layout(root, root, window_width, window_height, rects, 0, 0, &dummy_bottom, &dummy_right);
}

#endif // MAPPINGS_H
