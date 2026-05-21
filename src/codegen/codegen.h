#ifndef CODEGEN_H
#define CODEGEN_H

#include "../parser/parser.h"

int codegen_generate(ASTNode* root, const char* html_filename, const char* output_c_path);
int codegen_compile(const char* c_file_path, const char* exe_output_path);

#endif // CODEGEN_H
