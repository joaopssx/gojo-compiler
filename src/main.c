#include "terminal.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "codegen/codegen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>

char* read_file(const char* filepath) {
    FILE* f = fopen(filepath, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    char* buffer = (char*)malloc(length + 1);
    if (!buffer) {
        fclose(f);
        return NULL;
    }
    
    fread(buffer, 1, length, f);
    buffer[length] = '\0';
    fclose(f);
    return buffer;
}

static void print_banner() {
    printf("%s", c_purple());
    printf("  â–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ•—  â–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ•—      â–ˆâ–ˆâ•— â–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ•—\n");
    printf("  â–ˆâ–ˆâ•”â•â•â•â•â• â–ˆâ–ˆâ•”â•â•â•â–ˆâ–ˆâ•—    â–ˆâ–ˆâ•‘â–ˆâ–ˆâ•”â•â•â•â–ˆâ–ˆâ•—\n");
    printf("  â–ˆâ–ˆâ•‘  â–ˆâ–ˆâ–ˆâ•—â–ˆâ–ˆâ•‘   â–ˆâ–ˆâ•‘    â–ˆâ–ˆâ•‘â–ˆâ–ˆâ•‘   â–ˆâ–ˆâ•‘\n");
    printf("  â–ˆâ–ˆâ•‘   â–ˆâ–ˆâ•‘â–ˆâ–ˆâ•‘   â–ˆâ–ˆâ•‘â–ˆâ–ˆ  â–ˆâ–ˆâ•‘â–ˆâ–ˆâ•‘   â–ˆâ–ˆâ•‘\n");
    printf("  â•šâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ•”â•â•šâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ•”â•â•šâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ•”â•â•šâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ–ˆâ•”â•\n");
    printf("\n");
    printf("  gojo-compiler v0.1.0\n");
    printf("  break the rules of the world.\n");
    printf("%s\n", c_reset());
}

static void print_highlighted_c(const char* code) {
    const char* p = code;
    while (*p) {
        if (strncmp(p, "/*", 2) == 0) {
            printf("\033[90m"); // Gray
            while (*p && strncmp(p, "*/", 2) != 0) {
                putchar(*p++);
            }
            if (*p) { putchar(*p++); putchar(*p++); }
            printf("\033[0m");
        }
        else if (strncmp(p, "//", 2) == 0) {
            printf("\033[90m"); // Gray
            while (*p && *p != '\n') {
                putchar(*p++);
            }
            printf("\033[0m");
        }
        else if (*p == '"') {
            printf("\033[32m"); // Green
            putchar(*p++);
            while (*p && *p != '"') {
                if (*p == '\\' && *(p+1)) {
                    putchar(*p++);
                    putchar(*p++);
                } else {
                    putchar(*p++);
                }
            }
            if (*p == '"') putchar(*p++);
            printf("\033[0m");
        }
        else if (isalpha((unsigned char)*p) || *p == '_') {
            char word[64];
            int i = 0;
            while ((isalnum((unsigned char)*p) || *p == '_') && i < 63) {
                word[i++] = *p++;
            }
            word[i] = '\0';
            
            if (strcmp(word, "int") == 0 || strcmp(word, "void") == 0 ||
                strcmp(word, "HWND") == 0 || strcmp(word, "DWORD") == 0 ||
                strcmp(word, "HFONT") == 0 || strcmp(word, "LRESULT") == 0 ||
                strcmp(word, "CALLBACK") == 0 || strcmp(word, "UINT") == 0 ||
                strcmp(word, "WPARAM") == 0 || strcmp(word, "LPARAM") == 0 ||
                strcmp(word, "HDC") == 0 || strcmp(word, "HINSTANCE") == 0 ||
                strcmp(word, "LPSTR") == 0 || strcmp(word, "WINAPI") == 0 ||
                strcmp(word, "if") == 0 || strcmp(word, "else") == 0 ||
                strcmp(word, "for") == 0 || strcmp(word, "while") == 0 ||
                strcmp(word, "return") == 0 || strcmp(word, "switch") == 0 ||
                strcmp(word, "case") == 0 || strcmp(word, "break") == 0 ||
                strcmp(word, "static") == 0) {
                printf("\033[34m%s\033[0m", word); // Blue
            } else {
                printf("%s", word);
            }
        }
        else {
            putchar(*p++);
        }
    }
}

int main(int argc, char** argv) {
    int flag_lex = 0;
    int flag_ast = 0;
    int flag_emit_c = 0;
    int flag_version = 0;
    int flag_help = 0;
    const char* input_file = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--lex") == 0) {
            flag_lex = 1;
        } else if (strcmp(argv[i], "--ast") == 0) {
            flag_ast = 1;
        } else if (strcmp(argv[i], "--emit-c") == 0) {
            flag_emit_c = 1;
        } else if (strcmp(argv[i], "--version") == 0) {
            flag_version = 1;
        } else if (strcmp(argv[i], "--help") == 0) {
            flag_help = 1;
        } else if (argv[i][0] != '-') {
            input_file = argv[i];
        }
    }

    if (flag_help || argc < 2) {
        printf("Usage: gojo [options] <file.html>\n");
        printf("Options:\n");
        printf("  --lex      Run only the lexer and print tokens\n");
        printf("  --ast      Run parser and print AST\n");
        printf("  --emit-c   Generate and print C code, do not compile\n");
        printf("  --version  Print version\n");
        printf("  --help     Print help\n");
        return 1;
    }
    
    if (flag_version) {
        printf("gojo-compiler v0.1.0\n");
        return 0;
    }

    print_banner();

    if (!input_file) {
        printf("%sError%s    %s  cannot open file\n", c_red(), c_reset(), "unknown");
        return 1;
    }

    char* source = read_file(input_file);
    if (!source) {
        printf("%sError%s    %s%s:1:1%s  cannot open file\n", c_red(), c_reset(), c_gray(), input_file, c_reset());
        return 1;
    }

    if (flag_lex) {
        Lexer* lexer = lexer_init(source);
        Token token;
        int count = 0;
        
        do {
            token = lexer_next_token(lexer);
            printf("\033[90m[%d:%d]\033[0m ", token.line, token.col);
            
            char val_print[128];
            if (token.type == TOKEN_COMMENT && strlen(token.value) > 40) {
                strncpy(val_print, token.value, 37);
                val_print[37] = '\0';
                strcat(val_print, "...");
            } else {
                strncpy(val_print, token.value, sizeof(val_print)-1);
                val_print[sizeof(val_print)-1] = '\0';
            }
            
            const char* type_str = "UNKNOWN";
            switch(token.type) {
                case TOKEN_TAG_OPEN: type_str = "TOKEN_TAG_OPEN"; break;
                case TOKEN_TAG_CLOSE: type_str = "TOKEN_TAG_CLOSE"; break;
                case TOKEN_TAG_SELF_CLOSE: type_str = "TOKEN_TAG_SELF_CLOSE"; break;
                case TOKEN_ATTR_NAME: type_str = "TOKEN_ATTR_NAME"; break;
                case TOKEN_ATTR_VALUE: type_str = "TOKEN_ATTR_VALUE"; break;
                case TOKEN_TEXT: type_str = "TOKEN_TEXT"; break;
                case TOKEN_STYLE_BLOCK_START: type_str = "TOKEN_STYLE_BLOCK_START"; break;
                case TOKEN_STYLE_BLOCK_END: type_str = "TOKEN_STYLE_BLOCK_END"; break;
                case TOKEN_CSS_PROP: type_str = "TOKEN_CSS_PROP"; break;
                case TOKEN_CSS_VALUE: type_str = "TOKEN_CSS_VALUE"; break;
                case TOKEN_COMMENT: type_str = "TOKEN_COMMENT"; break;
                case TOKEN_DOCTYPE: type_str = "TOKEN_DOCTYPE"; break;
                case TOKEN_EOF: type_str = "TOKEN_EOF"; break;
            }
            
            printf("\033[33m%-24s\033[0m '%s'\n", type_str, val_print);
            count++;
        } while (token.type != TOKEN_EOF);

        printf("\nTotal: %d tokens\n", count);

        lexer_free(lexer);
        free(source);
        return 0;
    }

    if (flag_ast) {
        Lexer* lexer = lexer_init(source);
        Parser* parser = parser_init(lexer, input_file);
        
        ASTNode* root = parser_parse(parser);
        if (root) {
            ast_print(root, 0);
            ast_free(root);
        }
        
        parser_free(parser);
        lexer_free(lexer);
        free(source);
        return 0;
    }

    printf("%s[1/4]%s Lexing...\r", c_gray(), c_reset());
    fflush(stdout);
    Lexer* lexer = lexer_init(source);
    printf("%s[1/4]%s Lexing...     %sdone  âœ“%s\n", c_gray(), c_reset(), c_green(), c_reset());

    printf("%s[2/4]%s Parsing...\r", c_gray(), c_reset());
    fflush(stdout);
    Parser* parser = parser_init(lexer, input_file);
    ASTNode* root = parser_parse(parser);
    if (!root) {
        printf("%s[2/4]%s Parsing...    %sfailed âœ—%s\n", c_gray(), c_reset(), c_red(), c_reset());
        return 1;
    }
    printf("%s[2/4]%s Parsing...    %sdone  âœ“%s\n", c_gray(), c_reset(), c_green(), c_reset());

    char out_c[256];
    char out_exe[256];
    
    const char* name = strrchr(input_file, '/');
    if (!name) name = strrchr(input_file, '\\');
    if (name) name++; else name = input_file;
    
    char basename[256];
    strncpy(basename, name, sizeof(basename)-1);
    basename[sizeof(basename)-1] = '\0';
    char* ext = strrchr(basename, '.');
    if (ext) *ext = '\0';
    
    snprintf(out_c, sizeof(out_c), "%s.c", basename);
    snprintf(out_exe, sizeof(out_exe), "%s.exe", basename);

    printf("%s[3/4]%s Generating C...\r", c_gray(), c_reset());
    fflush(stdout);
    int codegen_res = codegen_generate(root, input_file, out_c);
    if (codegen_res != 0) {
        printf("%s[3/4]%s Generating C... %sfailed âœ—%s\n", c_gray(), c_reset(), c_red(), c_reset());
        return 1;
    }
    printf("%s[3/4]%s Generating C... %sdone  âœ“%s\n", c_gray(), c_reset(), c_green(), c_reset());

    if (flag_emit_c) {
        char* c_code = read_file(out_c);
        if (c_code) {
            print_highlighted_c(c_code);
            free(c_code);
        }
    } else {
        printf("%s[4/4]%s Compiling...\r", c_gray(), c_reset());
        fflush(stdout);
        
        remove(out_exe);
        
        int compile_res = codegen_compile(out_c, out_exe);
        
        if (compile_res == 0) {
            printf("%s[4/4]%s Compiling...  %sdone  âœ“%s\n", c_gray(), c_reset(), c_green(), c_reset());
            struct stat st;
            if (stat(out_exe, &st) == 0) {
                printf("\n%sâœ“ %s created  (%ld kb)%s\n", c_green(), out_exe, (long)(st.st_size / 1024), c_reset());
            } else {
                printf("\n%sâœ“ %s created%s\n", c_green(), out_exe, c_reset());
            }
        } else {
            printf("\n%sâœ— compilation failed%s\n", c_red(), c_reset());
        }
    }
    
    ast_free(root);
    parser_free(parser);
    lexer_free(lexer);
    free(source);

    return 0;
}
