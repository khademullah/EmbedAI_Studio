#!/usr/bin/env python3
import sys
import os
import json
import clang.cindex

class ClangAstTutor:
    def __init__(self):
        # Auto-detect the absolute path of the host library dynamically
        possible_paths = [
            '/usr/lib/llvm-18/lib',
            '/usr/lib/llvm-16/lib',
            '/usr/lib/llvm-15/lib',
            '/usr/lib/llvm-14/lib',
            '/usr/lib/x86_64-linux-gnu'
        ]
        
        for path in possible_paths:
            if os.path.exists(path):
                try:
                    clang.cindex.Config.set_library_path(path)
                    clang.cindex.Index.create()
                    break
                except Exception:
                    continue
                    
        self.dataset = {
            "for": "👉 A 'for' loop is used to repeat actions a fixed number of times.",
            "while": "👉 A 'while' loop runs until a condition becomes false.",
            "if": "👉 An if statement checks a condition.",
            "printf": "👉 printf() prints output in C standard I/O compliance layout.",
            "int": "👉 'int' allocates signed 32-bit integer room inside the stack frame."
        }
        
        if os.path.exists("dataset.json"):
            try:
                with open("dataset.json", "r") as f:
                    self.dataset.update(json.load(f))
            except Exception:
                pass

    def parse_ast_tree(self, code_content):
        index = clang.cindex.Index.create()
        unsaved_files = [('virtual_main.cpp', code_content)]
        translation_unit = index.parse(
            'virtual_main.cpp', 
            args=['-std=c++17'], 
            unsaved_files=unsaved_files,
            options=clang.cindex.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD
        )
        return translation_unit

    def analyze_nodes(self, node, features, functions):
        """ Recursively processes the AST graph tree tokens safely """
        # 1. Capture strict loop structural blocks
        if node.kind == clang.cindex.CursorKind.FOR_STMT:
            features.append(self.dataset["for"])
        elif node.kind == clang.cindex.CursorKind.WHILE_STMT:
            features.append(self.dataset["while"])
        elif node.kind == clang.cindex.CursorKind.IF_STMT:
            features.append(self.dataset["if"])
            
        # 2. PROGRESSIVE UPGRADE: Capture True Hardware/Library Function Call Expressions
        elif node.kind == clang.cindex.CursorKind.CALL_EXPR:
            if node.spelling in self.dataset:
                features.append(self.dataset[node.spelling])
            # Fallback for unlinked or implicit declarations whose spelling maps to empty string
            elif node.referenced and node.referenced.spelling in self.dataset:
                features.append(self.dataset[node.referenced.spelling])
            elif node.displayname in self.dataset:
                features.append(self.dataset[node.displayname])
        
        # 3. Capture precise function declarations
        elif node.kind == clang.cindex.CursorKind.FUNCTION_DECL:
            if node.location.file and node.location.file.name == 'virtual_main.cpp':
                functions.append(f"👉 Function detected: {node.spelling}() [Type: {node.type.spelling}]")

        for child in node.get_children():
            self.analyze_nodes(child, features, functions)

    def process(self, code):
        try:
            tu = self.parse_ast_tree(code)
        except Exception as e:
            return f"=== SYNTAX CHECK ===\n❌ Local Clang Binder Error: {str(e)}"

        features = []
        functions = []
        syntax_errors = []
        suggestions = []

        self.analyze_nodes(tu.cursor, features, functions)

        for diagnostic in tu.diagnostics:
            if diagnostic.location.file and diagnostic.location.file.name == 'virtual_main.cpp':
                err_msg = f"❌ Line {diagnostic.location.line}, Col {diagnostic.location.column}: {diagnostic.spelling}"
                syntax_errors.append(err_msg)

        if "main" not in [n.spelling for n in tu.cursor.get_children() if n.kind == clang.cindex.CursorKind.FUNCTION_DECL]:
            suggestions.append("💡 Consider adding a compliant 'int main()' execution loop entry block.")
        
        if "printf" in code and "#include <stdio.h>" not in code:
            suggestions.append("💡 Missing compliance inclusion header: You need #include <stdio.h> for printf.")

        # If call expression didn't capture an implicit printf call due to header absence, inject via string fallback
        if "printf" in code and not any("printf" in f for f in features):
            features.append(self.dataset["printf"])

        output = []
        output.append("=== FEATURES ===")
        output.extend(list(set(features)) if features else ["None"])
        output.append("\n=== FUNCTIONS ===")
        output.extend(functions if functions else ["None"])
        output.append("\n=== DATASET KNOWLEDGE ===")
        data_matches = [v for k, v in self.dataset.items() if k in code]
        output.extend(list(set(data_matches)) if data_matches else ["No dataset match"])
        output.append("\n=== SYNTAX CHECK ===")
        output.extend(syntax_errors if syntax_errors else ["✅ Passed strict Clang compiler parsing validation gates."])
        output.append("\n=== SUGGESTIONS ===")
        output.extend(suggestions if suggestions else ["✅ Code structure satisfies base layout requirements."])
        
        return "\n".join(output)

if __name__ == "__main__":
    try:
        raw_code = sys.stdin.read()
        tutor = ClangAstTutor()
        print(tutor.process(raw_code))
    except Exception as e:
        print(f"=== SYNTAX CHECK ===\n❌ Fatal Compiler Wrapper Failure: {str(e)}")
