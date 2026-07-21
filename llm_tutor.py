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

    def get_loop_nesting_depth(self, node, current_depth=0):
        """ Recursively calculates the maximum loop nesting depth inside an AST branch """
        max_child_depth = current_depth
        is_loop = node.kind in [clang.cindex.CursorKind.FOR_STMT, clang.cindex.CursorKind.WHILE_STMT]
        
        next_depth = current_depth + 1 if is_loop else current_depth
        
        for child in node.get_children():
            child_depth = self.get_loop_nesting_depth(child, next_depth)
            if child_depth > max_child_depth:
                max_child_depth = child_depth
                
        return max_child_depth

    def analyze_nodes(self, node, features, functions, complexity_map):
        """ Recursively processes the AST graph tree tokens safely """
        is_local = node.location.file and node.location.file.name == 'virtual_main.cpp'
        
        if is_local:
            if node.kind == clang.cindex.CursorKind.FOR_STMT:
                features.append(self.dataset["for"])
            elif node.kind == clang.cindex.CursorKind.WHILE_STMT:
                features.append(self.dataset["while"])
            elif node.kind == clang.cindex.CursorKind.IF_STMT:
                features.append(self.dataset["if"])
            elif node.kind == clang.cindex.CursorKind.CALL_EXPR:
                if node.spelling in self.dataset:
                    features.append(self.dataset[node.spelling])
                elif node.referenced and node.referenced.spelling in self.dataset:
                    features.append(self.dataset[node.referenced.spelling])
            
            # PROGRESSIVE UPGRADE: If a function definition is met, isolate its Big-O complexity signature
            elif node.kind == clang.cindex.CursorKind.FUNCTION_DECL and node.is_definition():
                func_name = node.spelling
                functions.append(f"👉 Function detected: {func_name}() [Type: {node.type.spelling}]")
                
                # Deduce maximum looping layout depth inside this function body wrapper
                loop_depth = self.get_loop_nesting_depth(node)
                
                if loop_depth == 0:
                    complexity_map[func_name] = "O(1) - Constant Time"
                elif loop_depth == 1:
                    complexity_map[func_name] = "O(N) - Linear Time"
                elif loop_depth == 2:
                    complexity_map[func_name] = "O(N^2) - Quadratic Time"
                else:
                    complexity_map[func_name] = f"O(N^{loop_depth}) - High-Order Polynomial Time"

        for child in node.get_children():
            self.analyze_nodes(child, features, functions, complexity_map)

    def process(self, code):
        try:
            tu = self.parse_ast_tree(code)
        except Exception as e:
            return f"=== SYNTAX CHECK ===\n❌ Local Clang Binder Error: {str(e)}"

        features = []
        functions = []
        complexity_map = {}
        syntax_errors = []
        suggestions = []

        self.analyze_nodes(tu.cursor, features, functions, complexity_map)

        for diagnostic in tu.diagnostics:
            if diagnostic.location.file and diagnostic.location.file.name == 'virtual_main.cpp':
                err_msg = f"❌ Line {diagnostic.location.line}, Col {diagnostic.location.column}: {diagnostic.spelling}"
                syntax_errors.append(err_msg)

        # Build clean complexity profiling outputs inside suggestions tab
        if complexity_map:
            suggestions.append("<b>📈 Algorithmic Big-O Complexity Profiling:</b>")
            for func, complex_str in complexity_map.items():
                suggestions.append(f" 🔹 Function <code>{func}()</code> runs in: <b>{complex_str}</b>")
            suggestions.append("")

        if "main" not in [n.spelling for n in tu.cursor.get_children() if n.kind == clang.cindex.CursorKind.FUNCTION_DECL]:
            suggestions.append("💡 Consider adding a compliant 'int main()' execution loop entry block.")
        
        if "printf" in code and "#include <stdio.h>" not in code:
            suggestions.append("💡 Missing compliance inclusion header: You need <code>#include &lt;stdio.h&gt;</code> for printf.")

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
