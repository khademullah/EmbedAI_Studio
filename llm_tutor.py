#!/usr/bin/env python3

import re
import sys


class CppTutor:
    def __init__(self):
        # ✅ Expandable dataset (you can keep growing this)
        self.dataset = {
            "for": "👉 A for-loop repeats code multiple times.",
            "while": "👉 A while-loop runs until condition becomes false.",
            "if": "👉 An if statement checks a condition.",
            "#include": "👉 Includes a library (header file).",
            "printf": "👉 printf prints output in C.",
            "cout": "👉 cout prints output in C++.",
            "return": "👉 Returns a value from a function.",
            "int": "👉 'int' stores integer values.",
            "float": "👉 'float' stores decimal numbers."
        }

    # -------------------------
    # Feature Detection
    # -------------------------
    def detect_features(self, code):
        results = []

        try:
            if re.search(r"\bfor\s*\(", code):
                results.append(self.dataset["for"])

            if re.search(r"\bwhile\s*\(", code):
                results.append(self.dataset["while"])

            if re.search(r"\bif\s*\(", code):
                results.append(self.dataset["if"])

            if "#include" in code:
                results.append(self.dataset["#include"])

            if "printf" in code:
                results.append(self.dataset["printf"])

            if "cout" in code:
                results.append(self.dataset["cout"])

            if "return" in code:
                results.append(self.dataset["return"])

        except Exception as e:
            results.append(f"Error detecting features: {str(e)}")

        return list(set(results))

    # -------------------------
    # Function Detection
    # -------------------------
    def detect_functions(self, code):
        functions = []

        try:
            matches = re.findall(r"\b\w+\s+\w+\s*\([^)]*\)\s*\{", code)

            for m in matches:
                clean = m.strip().replace("{", "")
                functions.append(f"👉 Function detected: {clean}")

        except Exception as e:
            functions.append(f"Error detecting functions: {str(e)}")

        return functions

    # -------------------------
    # Syntax Checking (basic)
    # -------------------------
    def check_syntax(self, code):
        errors = []

        # Missing semicolon
        lines = code.split("\n")
        for i, line in enumerate(lines):
            line = line.strip()

            if (
                line
                and not line.endswith(";")
                and not line.endswith("{")
                and not line.endswith("}")
                and not line.startswith("#")
            ):
                errors.append(f"⚠️ Line {i+1}: Possible missing ';'")

        return errors

    # -------------------------
    # Suggestions Engine
    # -------------------------
    def suggest(self, code):
        tips = []

        if "main(" not in code:
            tips.append("💡 Consider adding a main() function.")

        if "cout" in code and "std::" not in code:
            tips.append("💡 Use std::cout or add 'using namespace std;'")

        if "#include <iostream>" not in code and "cout" in code:
            tips.append("💡 You may need #include <iostream> for cout.")

        if "#include <stdio.h>" not in code and "printf" in code:
            tips.append("💡 You may need #include <stdio.h> for printf.")

        if not tips:
            tips.append("✅ Code looks good!")

        return tips

    # -------------------------
    # Dataset-based explanation
    # -------------------------
    def dataset_explain(self, code):
        explanations = []

        for key, value in self.dataset.items():
            if key in code:
                explanations.append(value)

        return list(set(explanations))

    # -------------------------
    # Main Processing
    # -------------------------
    def process(self, code):
        output = []

        output.append("=== FEATURES ===")
        features = self.detect_features(code)
        output.extend(features if features else ["None"])

        output.append("\n=== FUNCTIONS ===")
        funcs = self.detect_functions(code)
        output.extend(funcs if funcs else ["None"])

        output.append("\n=== DATASET KNOWLEDGE ===")
        data = self.dataset_explain(code)
        output.extend(data if data else ["No dataset match"])

        output.append("\n=== SYNTAX CHECK ===")
        syntax = self.check_syntax(code)
        output.extend(syntax if syntax else ["✅ No obvious syntax issues"])

        output.append("\n=== SUGGESTIONS ===")
        sugg = self.suggest(code)
        output.extend(sugg)

        return "\n".join(output)


# -------------------------
# MAIN ENTRY (CRITICAL)
# -------------------------
if __name__ == "__main__":
    try:
        # ✅ Read full code from Qt (stdin)
        code = sys.stdin.read()

        tutor = CppTutor()
        result = tutor.process(code)

        print(result)

    except Exception as e:
        print("❌ Fatal Error:", str(e))

