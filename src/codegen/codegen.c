#include "codegen.h"
#include "../win32/mappings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int size;
    int weight;
    int index;
} FontDef;

static void collect_nodes(ASTNode* node, ASTNode** flat_nodes, int* flat_count) {
    if (!node) return;
    if (*flat_count < 1024) {
        flat_nodes[(*flat_count)++] = node;
    }
    for (int i = 0; i < node->child_count; i++) {
        collect_nodes(node->children[i], flat_nodes, flat_count);
    }
}

int codegen_generate(ASTNode* root, const char* html_filename, const char* output_c_path) {
    if (!root) return -1;
    
    int max_nodes = 1024;
    LayoutRect* rects = (LayoutRect*)calloc(max_nodes, sizeof(LayoutRect));
    if (!rects) return -1;
    
    int window_w = 400, window_h = 300;
    if (root->style.width != -1) window_w = root->style.width;
    if (root->style.height != -1) window_h = root->style.height;
    
    layout_calculate(root, window_w, window_h, rects);
    
    FILE* f = fopen(output_c_path, "w");
    if (!f) {
        free(rects);
        return -1;
    }
    
    fprintf(f, "#include <windows.h>\n");
    fprintf(f, "#include <commctrl.h>\n");
    fprintf(f, "#include <stdio.h>\n");
    fprintf(f, "#include <stdlib.h>\n");
    fprintf(f, "#define MAX_CONTROLS 1024\n\n");
    
    fprintf(f, "HWND controles[MAX_CONTROLS];\n");
    fprintf(f, "int n_controles = 0;\n\n");
    
    FontDef fonts[64];
    int font_count = 0;
    
    ASTNode* flat_nodes[1024];
    int flat_count = 0;
    
    collect_nodes(root, flat_nodes, &flat_count);
    
    for (int i = 0; i < flat_count; i++) {
        ASTNode* n = flat_nodes[i];
        if (node_to_win32_class(n) != NULL) {
            int fs = n->style.font_size;
            if (fs == -1) fs = 12;
            int fw = n->style.font_weight;
            if (fw == -1) fw = 400;
            
            int found = 0;
            for (int j = 0; j < font_count; j++) {
                if (fonts[j].size == fs && fonts[j].weight == fw) { found = 1; break; }
            }
            if (!found && font_count < 64) {
                fonts[font_count].size = fs;
                fonts[font_count].weight = fw;
                fonts[font_count].index = font_count;
                font_count++;
            }
        }
    }
    
    for (int i = 0; i < font_count; i++) {
        fprintf(f, "HFONT font_%dpt_%d;\n", fonts[i].size, fonts[i].weight);
    }
    fprintf(f, "\n");
    
    fprintf(f, "LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {\n");
    fprintf(f, "    switch(msg) {\n");
    fprintf(f, "        case WM_CREATE: {\n");
    
    for (int i = 0; i < font_count; i++) {
        fprintf(f, "            font_%dpt_%d = CreateFont(%d, 0, 0, 0, %d, 0,0,0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, \"Segoe UI\");\n", 
                fonts[i].size, fonts[i].weight, fonts[i].size, fonts[i].weight);
    }
    fprintf(f, "\n");
    
    for (int i = 0; i < flat_count; i++) {
        ASTNode* n = flat_nodes[i];
        const char* wc = node_to_win32_class(n);
        if (wc) {
            int node_idx = layout_node_index(root, n);
            LayoutRect r = rects[node_idx];
            DWORD style = node_to_win32_style(n);
            
            fprintf(f, "            /* gerado de <%s> id=\"%s\" */\n", n->tag_name, n->id);
            fprintf(f, "            controles[%d] = CreateWindowEx(\n", node_idx);
            fprintf(f, "                0, \"%s\", \"%s\",\n", wc, n->text_content);
            fprintf(f, "                %lu,\n", style);
            fprintf(f, "                %d, %d, %d, %d,\n", r.x, r.y, r.width, r.height);
            fprintf(f, "                hwnd, (HMENU)(intptr_t)%d, GetModuleHandle(NULL), NULL);\n", node_idx);
            fprintf(f, "            if (n_controles <= %d) n_controles = %d + 1;\n\n", node_idx, node_idx);
            
            int fs = n->style.font_size == -1 ? 12 : n->style.font_size;
            int fw = n->style.font_weight == -1 ? 400 : n->style.font_weight;
            fprintf(f, "            SendMessage(controles[%d], WM_SETFONT, (WPARAM)font_%dpt_%d, TRUE);\n\n", node_idx, fs, fw);
        }
    }
    
    fprintf(f, "            break;\n");
    fprintf(f, "        }\n");
    
    fprintf(f, "        case WM_CTLCOLORSTATIC:\n");
    fprintf(f, "        case WM_CTLCOLORBTN: {\n");
    fprintf(f, "            HDC hdc = (HDC)wParam;\n");
    fprintf(f, "            HWND ctrl = (HWND)lParam;\n");
    
    int has_color_logic = 0;
    for (int i = 0; i < flat_count; i++) {
        ASTNode* n = flat_nodes[i];
        if (node_to_win32_class(n) != NULL) {
            int node_idx = layout_node_index(root, n);
            if (n->style.has_color || n->style.has_bgcolor) {
                has_color_logic = 1;
                fprintf(f, "            if (ctrl == controles[%d]) {\n", node_idx);
                if (n->style.has_color) {
                    fprintf(f, "                SetTextColor(hdc, 0x%08X);\n", n->style.color);
                }
                if (n->style.has_bgcolor) {
                    fprintf(f, "                SetBkColor(hdc, 0x%08X);\n", n->style.background_color);
                    fprintf(f, "                static HBRUSH bg_%d = NULL;\n", node_idx);
                    fprintf(f, "                if (!bg_%d) bg_%d = CreateSolidBrush(0x%08X);\n", node_idx, node_idx, n->style.background_color);
                    fprintf(f, "                return (INT_PTR)bg_%d;\n", node_idx);
                } else {
                    fprintf(f, "                SetBkMode(hdc, TRANSPARENT);\n");
                    fprintf(f, "                return (INT_PTR)GetStockObject(NULL_BRUSH);\n");
                }
                fprintf(f, "            }\n");
            }
        }
    }
    if (!has_color_logic) {
        fprintf(f, "            return DefWindowProc(hwnd, msg, wParam, lParam);\n");
    } else {
        fprintf(f, "            break;\n");
    }
    fprintf(f, "        }\n");
    
    fprintf(f, "        case WM_DESTROY: {\n");
    for (int i = 0; i < font_count; i++) {
        fprintf(f, "            DeleteObject(font_%dpt_%d);\n", fonts[i].size, fonts[i].weight);
    }
    fprintf(f, "            PostQuitMessage(0);\n");
    fprintf(f, "            return 0;\n");
    fprintf(f, "        }\n");
    fprintf(f, "    }\n");
    fprintf(f, "    return DefWindowProc(hwnd, msg, wParam, lParam);\n");
    fprintf(f, "}\n\n");
    
    fprintf(f, "int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {\n");
    fprintf(f, "    InitCommonControls();\n");
    fprintf(f, "    WNDCLASS wc = {0};\n");
    fprintf(f, "    wc.lpfnWndProc = WndProc;\n");
    fprintf(f, "    wc.hInstance = hInstance;\n");
    
    unsigned int body_bg = 0x00F5F5F5;
    if (root->style.has_bgcolor) body_bg = root->style.background_color;
    fprintf(f, "    wc.hbrBackground = CreateSolidBrush(0x%08X);\n", body_bg);
    fprintf(f, "    wc.lpszClassName = \"GojoWindow\";\n");
    fprintf(f, "    wc.hCursor = LoadCursor(NULL, IDC_ARROW);\n");
    fprintf(f, "    RegisterClass(&wc);\n\n");
    
    char title[128] = "Gojo App";
    if (html_filename) {
        const char* name = strrchr(html_filename, '/');
        if (!name) name = strrchr(html_filename, '\\');
        if (name) name++; else name = html_filename;
        snprintf(title, sizeof(title), "%s", name);
    }
    
    fprintf(f, "    HWND hwnd = CreateWindowEx(0, \"GojoWindow\", \"%s\",\n", title);
    fprintf(f, "        WS_OVERLAPPEDWINDOW | WS_VISIBLE,\n");
    fprintf(f, "        CW_USEDEFAULT, CW_USEDEFAULT, %d, %d,\n", window_w, window_h);
    fprintf(f, "        NULL, NULL, hInstance, NULL);\n\n");
    
    fprintf(f, "    MSG msg;\n");
    fprintf(f, "    while(GetMessage(&msg, NULL, 0, 0)) {\n");
    fprintf(f, "        TranslateMessage(&msg);\n");
    fprintf(f, "        DispatchMessage(&msg);\n");
    fprintf(f, "    }\n");
    fprintf(f, "    return 0;\n");
    fprintf(f, "}\n");
    
    fclose(f);
    free(rects);
    return 0;
}

int codegen_compile(const char* c_file_path, const char* exe_output_path) {
    char manifest_path[1024];
    snprintf(manifest_path, sizeof(manifest_path), "%s.manifest", exe_output_path);
    FILE* mf = fopen(manifest_path, "w");
    if (mf) {
        fprintf(mf, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n");
        fprintf(mf, "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">\n");
        fprintf(mf, "  <dependency>\n");
        fprintf(mf, "    <dependentAssembly>\n");
        fprintf(mf, "      <assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\" processorArchitecture=\"*\" publicKeyToken=\"6595b64144ccf1df\" language=\"*\" />\n");
        fprintf(mf, "    </dependentAssembly>\n");
        fprintf(mf, "  </dependency>\n");
        fprintf(mf, "</assembly>\n");
        fclose(mf);
    }

    char cmd[1024];
    
    // Try standard gcc first (hide error just in case)
    snprintf(cmd, sizeof(cmd), "gcc %s -o %s -mwindows -lgdi32 -luser32 -lcomctl32 > NUL 2>&1", c_file_path, exe_output_path);
    int ret = system(cmd);
    
    // If gcc wasn't found or failed, try the explicit msys2 path by setting PATH locally
    if (ret != 0) {
        snprintf(cmd, sizeof(cmd), "cmd /c \"set PATH=C:\\msys64\\ucrt64\\bin;%%PATH%% & gcc %s -o %s -mwindows -lgdi32 -luser32 -lcomctl32\"", c_file_path, exe_output_path);
        ret = system(cmd);
    }
    
    if (ret != 0) {
        printf("Compilation failed. Try running with --emit-c to debug.\n");
    }
    return ret;
}
