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
            "printf": "👉 printf() prints output to the standard console layout.",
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
        
        # CRITICAL PROTECTION BOUNDARY: Force libclang to ignore macro pollution from system headers
        # It checks if the parsed node belongs to our local virtual buffer file context
        is_local = node.location.file and node.location.file.name == 'virtual_main.cpp'
        
        if is_local:
            # 1. Capture strict loop control structural blocks
            if node.kind == clang.cindex.CursorKind.FOR_STMT:
                features.append(self.dataset["for"])
            elif node.kind == clang.cindex.CursorKind.WHILE_STMT:
                features.append(self.dataset["while"])
            elif node.kind == clang.cindex.CursorKind.IF_STMT:
                features.append(self.dataset["if"])
                
            # 2. Capture Functional Call Expressions
            elif node.kind == clang.cindex.CursorKind.CALL_EXPR:
                if node.spelling in self.dataset:
                    features.append(self.dataset[node.spelling])
                elif node.referenced and node.referenced.spelling in self.dataset:
                    features.append(self.dataset[node.referenced.spelling])
            
            # 3. Capture Precise Function Declarations
            elif node.kind == clang.cindex.CursorKind.FUNCTION_DECL:
                functions.append(f"👉 Function detected: {node.spelling}() [Type: {node.type.spelling}]")

        # Keep iterating down through children (some children might fall back into local context)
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

        # Traverse the compilation unit graph nodes
        self.analyze_nodes(tu.cursor, features, functions)

        # Extract true compiler diagnostic issues natively via the Clang Frontend
        for diagnostic in tu.diagnostics:
            if diagnostic.location.file and diagnostic.location.file.name == 'virtual_main.cpp':
                err_msg = f"❌ Line {diagnostic.location.line}, Col {diagnostic.location.column}: {diagnostic.spelling}"
                syntax_errors.append(err_msg)

        # Build clean, high-valuation product suggestions
        if "main" not in [n.spelling for n in tu.cursor.get_children() if n.kind == clang.cindex.CursorKind.FUNCTION_DECL]:
            suggestions.append("💡 Consider adding a compliant 'int main()' execution loop entry block.")
        
        if "printf" in code and "#include <stdio.h>" not in code:
            suggestions.append("💡 Missing compliance inclusion header: You need #include <stdio.h> for printf.")

        if not suggestions and not syntax_errors:
            suggestions.append("✅ Code structure satisfies base layout requirements.")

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
        output.extend(suggestions)
        
        return "\n".join(output)

if __name__ == "__main__":
    try:
        raw_code = sys.stdin.read()
        tutor = ClangAstTutor()
        print(tutor.process(raw_code))
    except Exception as e:
        print(f"=== SYNTAX CHECK ===\n❌ Fatal Compiler Wrapper Failure: {str(e)}")
